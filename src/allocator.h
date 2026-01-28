#ifndef ALLOCATOR_H
#define ALLOCATOR_H

#include "buddy_system.h"
#include "slab_allocator.h"
#include "logger.h"
#include <cstddef>
#include <memory>
#include <unordered_map>

// Main allocator combining buddy system (large blocks) and slab allocator (small objects)
class CustomAllocator {
public:
    explicit CustomAllocator(size_t pool_size = 64 * 1024 * 1024);  // Default 64MB
    ~CustomAllocator();

    // Disable copy and move
    CustomAllocator(const CustomAllocator&) = delete;
    CustomAllocator& operator=(const CustomAllocator&) = delete;
    CustomAllocator(CustomAllocator&&) = delete;
    CustomAllocator& operator=(CustomAllocator&&) = delete;

    void* allocate(size_t size);
    void deallocate(void* ptr);
    
    // Statistics
    size_t get_total_size() const;
    size_t get_used_size() const;
    size_t get_free_size() const;
    
    // Logging
    Logger& get_logger() { return logger_; }
    void enable_logging(bool enable) { logging_enabled_ = enable; }

private:
    static constexpr size_t SLAB_THRESHOLD = 512;  // Use slab for objects <= 512 bytes
    static constexpr size_t SLAB_SIZE = 4096;      // 4KB slabs
    
    std::unique_ptr<BuddySystem> buddy_system_;
    std::unordered_map<size_t, std::unique_ptr<SlabAllocator>> slab_allocators_;
    std::unordered_map<void*, SlabAllocator*> pointer_to_allocator_;  // nullptr means buddy system
    Logger logger_;
    bool logging_enabled_;
    
    size_t get_slab_size_for_object(size_t object_size);
    SlabAllocator* get_or_create_slab_allocator(size_t object_size);
};

#endif // ALLOCATOR_H
