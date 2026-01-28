#include "buddy_system.h"
#include <algorithm>
#include <cstring>
#include <cmath>
#include <cstdlib>
#include <stdexcept>
#include <new>
#ifdef __APPLE__
#include <stdlib.h>
#endif

BuddySystem::BuddySystem(size_t pool_size) : pool_size_(pool_size) {
    // Round up to nearest power of 2
    size_t actual_size = 1;
    while (actual_size < pool_size) {
        actual_size <<= 1;
    }
    pool_size_ = actual_size;

    // Allocate aligned memory
    #ifdef __APPLE__
        // macOS doesn't have std::aligned_alloc, use posix_memalign
        if (posix_memalign(&pool_, ALIGNMENT, pool_size_) != 0) {
            throw std::bad_alloc();
        }
    #else
        pool_ = std::aligned_alloc(ALIGNMENT, pool_size_);
        if (!pool_) {
            throw std::bad_alloc();
        }
    #endif

    // Initialize free lists (one for each order)
    size_t max_order = get_order(pool_size_);
    free_lists_.resize(max_order + 1, nullptr);

    // Initialize the entire pool as one free block
    BlockHeader* header = static_cast<BlockHeader*>(pool_);
    header->size = pool_size_;
    header->is_free = true;
    header->next = nullptr;
    header->prev = nullptr;
    
    add_to_free_list(header);
}

BuddySystem::~BuddySystem() {
    if (pool_) {
        free(pool_);
    }
}

size_t BuddySystem::align_size(size_t size) {
    // Add header size and align
    size_t total_size = size + sizeof(BlockHeader);
    return (total_size + ALIGNMENT - 1) & ~(ALIGNMENT - 1);
}

size_t BuddySystem::get_order(size_t size) {
    size_t aligned = align_size(size);
    if (aligned < MIN_BLOCK_SIZE) {
        aligned = MIN_BLOCK_SIZE;
    }
    
    size_t order = 0;
    size_t block_size = MIN_BLOCK_SIZE;
    while (block_size < aligned && order < free_lists_.size() - 1) {
        block_size <<= 1;
        order++;
    }
    return order;
}

size_t BuddySystem::get_block_size(size_t order) {
    return MIN_BLOCK_SIZE << order;
}

BuddySystem::BlockHeader* BuddySystem::split_block(BlockHeader* block, size_t target_order) {
    size_t current_order = get_order(block->size);
    
    while (current_order > target_order) {
        remove_from_free_list(block);
        
        size_t half_size = block->size / 2;
        
        // Create buddy block
        BlockHeader* buddy = reinterpret_cast<BlockHeader*>(
            reinterpret_cast<char*>(block) + half_size);
        buddy->size = half_size;
        buddy->is_free = true;
        buddy->next = nullptr;
        buddy->prev = nullptr;
        
        block->size = half_size;
        add_to_free_list(buddy);
        
        current_order--;
    }
    
    return block;
}

BuddySystem::BlockHeader* BuddySystem::find_buddy(BlockHeader* block) {
    size_t block_size = block->size;
    uintptr_t block_addr = reinterpret_cast<uintptr_t>(block);
    uintptr_t pool_addr = reinterpret_cast<uintptr_t>(pool_);
    
    uintptr_t offset = block_addr - pool_addr;
    uintptr_t buddy_offset = offset ^ block_size;
    uintptr_t buddy_addr = pool_addr + buddy_offset;
    
    if (buddy_addr < pool_addr || buddy_addr + block_size > pool_addr + pool_size_) {
        return nullptr;
    }
    
    return reinterpret_cast<BlockHeader*>(buddy_addr);
}

void BuddySystem::coalesce(BlockHeader* block) {
    while (true) {
        BlockHeader* buddy = find_buddy(block);
        
        if (!buddy || !buddy->is_free || buddy->size != block->size) {
            break;
        }
        
        // Merge with buddy
        remove_from_free_list(block);
        remove_from_free_list(buddy);
        
        // Keep the lower address block
        if (buddy < block) {
            std::swap(block, buddy);
        }
        
        block->size *= 2;
        add_to_free_list(block);
    }
}

void BuddySystem::add_to_free_list(BlockHeader* block) {
    size_t order = get_order(block->size);
    if (order >= free_lists_.size()) {
        return;
    }
    
    block->next = free_lists_[order];
    block->prev = nullptr;
    if (free_lists_[order]) {
        free_lists_[order]->prev = block;
    }
    free_lists_[order] = block;
}

void BuddySystem::remove_from_free_list(BlockHeader* block) {
    size_t order = get_order(block->size);
    if (order >= free_lists_.size()) {
        return;
    }
    
    if (block->prev) {
        block->prev->next = block->next;
    } else {
        // This is the head of the list
        free_lists_[order] = block->next;
    }
    if (block->next) {
        block->next->prev = block->prev;
    }
}

BuddySystem::BlockHeader* BuddySystem::get_header(void* ptr) {
    return static_cast<BlockHeader*>(ptr);
}

void* BuddySystem::get_data(BlockHeader* header) {
    return reinterpret_cast<char*>(header) + sizeof(BlockHeader);
}

void* BuddySystem::allocate(size_t size) {
    if (size == 0) {
        return nullptr;
    }
    
    size_t order = get_order(size);
    
    // Find a block of appropriate size
    for (size_t i = order; i < free_lists_.size(); ++i) {
        if (free_lists_[i] != nullptr) {
            BlockHeader* block = free_lists_[i];
            remove_from_free_list(block);
            
            // Split if necessary
            if (i > order) {
                block = split_block(block, order);
            }
            
            block->is_free = false;
            void* data = get_data(block);
            allocated_blocks_[data] = block;
            
            return data;
        }
    }
    
    return nullptr;  // Out of memory
}

void BuddySystem::deallocate(void* ptr) {
    if (!ptr) {
        return;
    }
    
    auto it = allocated_blocks_.find(ptr);
    if (it == allocated_blocks_.end()) {
        return;  // Invalid pointer
    }
    
    BlockHeader* block = it->second;
    allocated_blocks_.erase(it);
    
    block->is_free = true;
    add_to_free_list(block);
    coalesce(block);
}

size_t BuddySystem::get_free_size() const {
    size_t total_free = 0;
    for (size_t i = 0; i < free_lists_.size(); ++i) {
        BlockHeader* block = free_lists_[i];
        while (block) {
            total_free += block->size;
            block = block->next;
        }
    }
    return total_free;
}
