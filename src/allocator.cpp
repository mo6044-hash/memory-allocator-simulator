#include "allocator.h"
#include <algorithm>

CustomAllocator::CustomAllocator(size_t pool_size) 
    : logging_enabled_(true) {
    buddy_system_ = std::make_unique<BuddySystem>(pool_size);
}

CustomAllocator::~CustomAllocator() {
    slab_allocators_.clear();
    buddy_system_.reset();
}

size_t CustomAllocator::get_slab_size_for_object(size_t object_size) {
    // Round up to nearest power of 2 for efficient slab allocation
    size_t size = 16;
    while (size < object_size && size < SLAB_THRESHOLD) {
        size <<= 1;
    }
    return std::min(size, SLAB_THRESHOLD);
}

SlabAllocator* CustomAllocator::get_or_create_slab_allocator(size_t object_size) {
    size_t slab_object_size = get_slab_size_for_object(object_size);
    
    auto it = slab_allocators_.find(slab_object_size);
    if (it == slab_allocators_.end()) {
        auto allocator = std::make_unique<SlabAllocator>(SLAB_SIZE, slab_object_size);
        SlabAllocator* ptr = allocator.get();
        slab_allocators_[slab_object_size] = std::move(allocator);
        return ptr;
    }
    
    return it->second.get();
}

void* CustomAllocator::allocate(size_t size) {
    if (size == 0) {
        return nullptr;
    }
    
    void* ptr = nullptr;
    SlabAllocator* slab_allocator = nullptr;
    
    if (size <= SLAB_THRESHOLD) {
        // Use slab allocator for small objects
        slab_allocator = get_or_create_slab_allocator(size);
        ptr = slab_allocator->allocate();
    } else {
        // Use buddy system for large blocks
        ptr = buddy_system_->allocate(size);
        slab_allocator = nullptr;  // nullptr indicates buddy system
    }
    
    if (ptr) {
        pointer_to_allocator_[ptr] = slab_allocator;
        
        if (logging_enabled_) {
            logger_.log_allocation(ptr, size, get_total_size(), get_free_size());
        }
    }
    
    return ptr;
}

void CustomAllocator::deallocate(void* ptr) {
    if (!ptr) {
        return;
    }
    
    auto it = pointer_to_allocator_.find(ptr);
    if (it == pointer_to_allocator_.end()) {
        return;  // Invalid pointer
    }
    
    SlabAllocator* slab_allocator = it->second;
    pointer_to_allocator_.erase(it);
    
    if (slab_allocator) {
        slab_allocator->deallocate(ptr);
    } else {
        buddy_system_->deallocate(ptr);
    }
    
    if (logging_enabled_) {
        logger_.log_deallocation(ptr, get_total_size(), get_free_size());
    }
}

size_t CustomAllocator::get_total_size() const {
    size_t total = buddy_system_->get_total_size();
    for (const auto& pair : slab_allocators_) {
        total += pair.second->get_slab_size() * 
                 (pair.second->get_total_allocated() / pair.second->get_object_count_per_slab() + 1);
    }
    return total;
}

size_t CustomAllocator::get_used_size() const {
    size_t used = buddy_system_->get_used_size();
    for (const auto& pair : slab_allocators_) {
        used += pair.second->get_total_allocated() * pair.second->get_object_size();
    }
    return used;
}

size_t CustomAllocator::get_free_size() const {
    size_t free = buddy_system_->get_free_size();
    for (const auto& pair : slab_allocators_) {
        free += pair.second->get_total_free() * pair.second->get_object_size();
    }
    return free;
}
