#ifndef SLAB_ALLOCATOR_H
#define SLAB_ALLOCATOR_H

#include <cstddef>
#include <cstdint>
#include <vector>
#include <unordered_map>

// Slab allocator for small objects (typically < 512 bytes)
class SlabAllocator {
public:
    explicit SlabAllocator(size_t slab_size, size_t object_size);
    ~SlabAllocator();

    // Disable copy and move
    SlabAllocator(const SlabAllocator&) = delete;
    SlabAllocator& operator=(const SlabAllocator&) = delete;
    SlabAllocator(SlabAllocator&&) = delete;
    SlabAllocator& operator=(SlabAllocator&&) = delete;

    void* allocate();
    void deallocate(void* ptr);
    
    size_t get_object_size() const { return object_size_; }
    size_t get_slab_size() const { return slab_size_; }
    size_t get_object_count_per_slab() const { return object_count_per_slab_; }
    size_t get_total_allocated() const { return total_allocated_; }
    size_t get_total_free() const { return total_free_; }

private:
    struct Slab {
        void* memory;
        std::vector<bool> free_map;
        size_t free_count;
        Slab* next;
        
        Slab(void* mem, size_t object_count) 
            : memory(mem), free_map(object_count, true), 
              free_count(object_count), next(nullptr) {}
    };

    struct ObjectHeader {
        Slab* slab;
        size_t index;
    };

    static constexpr size_t ALIGNMENT = 8;
    
    size_t slab_size_;
    size_t object_size_;
    size_t object_count_per_slab_;
    size_t total_allocated_;
    size_t total_free_;
    
    Slab* free_slabs_;  // Slabs with free objects
    std::unordered_map<void*, ObjectHeader> allocated_objects_;

    size_t align_size(size_t size);
    Slab* create_slab();
    void destroy_slab(Slab* slab);
    void* allocate_from_slab(Slab* slab);
    void deallocate_from_slab(Slab* slab, size_t index);
    ObjectHeader* get_header(void* ptr);
    void* get_object(Slab* slab, size_t index);
};

#endif // SLAB_ALLOCATOR_H
