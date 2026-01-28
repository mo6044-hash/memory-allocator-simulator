#include "slab_allocator.h"
#include <cstring>
#include <algorithm>
#include <cstdlib>
#include <stdexcept>
#ifdef __APPLE__
#include <stdlib.h>
#endif

SlabAllocator::SlabAllocator(size_t slab_size, size_t object_size)
    : slab_size_(slab_size), object_size_(object_size), 
      total_allocated_(0), total_free_(0), free_slabs_(nullptr) {
    
    // Align object size
    object_size_ = align_size(object_size_);
    
    // Calculate how many objects fit in a slab
    size_t header_size = sizeof(Slab);
    size_t available_size = slab_size_ - header_size;
    object_count_per_slab_ = available_size / object_size_;
    
    if (object_count_per_slab_ == 0) {
        object_count_per_slab_ = 1;
    }
}

SlabAllocator::~SlabAllocator() {
    Slab* current = free_slabs_;
    while (current) {
        Slab* next = current->next;
        destroy_slab(current);
        current = next;
    }
}

size_t SlabAllocator::align_size(size_t size) {
    return (size + ALIGNMENT - 1) & ~(ALIGNMENT - 1);
}

SlabAllocator::Slab* SlabAllocator::create_slab() {
    void* memory = nullptr;
    #ifdef __APPLE__
        // macOS doesn't have std::aligned_alloc, use posix_memalign
        if (posix_memalign(&memory, ALIGNMENT, slab_size_) != 0) {
            return nullptr;
        }
    #else
        memory = std::aligned_alloc(ALIGNMENT, slab_size_);
        if (!memory) {
            return nullptr;
        }
    #endif
    
    Slab* slab = new Slab(memory, object_count_per_slab_);
    total_free_ += object_count_per_slab_;
    
    return slab;
}

void SlabAllocator::destroy_slab(Slab* slab) {
    if (slab && slab->memory) {
        free(slab->memory);
        delete slab;
    }
}

void* SlabAllocator::allocate_from_slab(Slab* slab) {
    for (size_t i = 0; i < slab->free_map.size(); ++i) {
        if (slab->free_map[i]) {
            slab->free_map[i] = false;
            slab->free_count--;
            return get_object(slab, i);
        }
    }
    return nullptr;
}

void SlabAllocator::deallocate_from_slab(Slab* slab, size_t index) {
    if (index < slab->free_map.size() && !slab->free_map[index]) {
        slab->free_map[index] = true;
        slab->free_count++;
    }
}

SlabAllocator::ObjectHeader* SlabAllocator::get_header(void* ptr) {
    // Not used - we track via hash map instead
    return nullptr;
}

void* SlabAllocator::get_object(Slab* slab, size_t index) {
    void* base = reinterpret_cast<char*>(slab->memory) + sizeof(Slab);
    return reinterpret_cast<char*>(base) + index * object_size_;
}

void* SlabAllocator::allocate() {
    // Find a slab with free objects
    Slab* current = free_slabs_;
    Slab* prev = nullptr;
    
    while (current) {
        if (current->free_count > 0) {
            void* obj = allocate_from_slab(current);
            if (obj) {
                total_allocated_++;
                total_free_--;
                
                // If slab is now full, remove it from free list
                if (current->free_count == 0) {
                    if (prev) {
                        prev->next = current->next;
                    } else {
                        free_slabs_ = current->next;
                    }
                    current->next = nullptr;
                }
                
                // Calculate index for tracking
                void* base = reinterpret_cast<char*>(current->memory) + sizeof(Slab);
                size_t idx = (reinterpret_cast<char*>(obj) - reinterpret_cast<char*>(base)) / object_size_;
                allocated_objects_[obj] = ObjectHeader{current, idx};
                return obj;
            }
        }
        prev = current;
        current = current->next;
    }
    
    // No free slabs, create a new one
    Slab* new_slab = create_slab();
    if (!new_slab) {
        return nullptr;
    }
    
    new_slab->next = free_slabs_;
    free_slabs_ = new_slab;
    
    void* obj = allocate_from_slab(new_slab);
    if (obj) {
        total_allocated_++;
        total_free_--;
        allocated_objects_[obj] = ObjectHeader{new_slab, 0};
    }
    
    return obj;
}

void SlabAllocator::deallocate(void* ptr) {
    if (!ptr) {
        return;
    }
    
    auto it = allocated_objects_.find(ptr);
    if (it == allocated_objects_.end()) {
        return;  // Invalid pointer
    }
    
    ObjectHeader header = it->second;
    allocated_objects_.erase(it);
    
    Slab* slab = header.slab;
    
    // Calculate index from pointer
    void* base = reinterpret_cast<char*>(slab->memory) + sizeof(Slab);
    size_t index = (reinterpret_cast<char*>(ptr) - reinterpret_cast<char*>(base)) / object_size_;
    
    deallocate_from_slab(slab, index);
    total_allocated_--;
    total_free_++;
    
    // If slab was full and now has free space, add it back to free list
    if (slab->free_count == 1 && slab->next == nullptr) {
        slab->next = free_slabs_;
        free_slabs_ = slab;
    }
}
