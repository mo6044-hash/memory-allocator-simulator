#ifndef BUDDY_SYSTEM_H
#define BUDDY_SYSTEM_H

#include <cstddef>
#include <cstdint>
#include <vector>
#include <unordered_map>

// Buddy system allocator for large blocks
class BuddySystem {
public:
    explicit BuddySystem(size_t pool_size);
    ~BuddySystem();

    // Disable copy and move
    BuddySystem(const BuddySystem&) = delete;
    BuddySystem& operator=(const BuddySystem&) = delete;
    BuddySystem(BuddySystem&&) = delete;
    BuddySystem& operator=(BuddySystem&&) = delete;

    void* allocate(size_t size);
    void deallocate(void* ptr);
    
    size_t get_total_size() const { return pool_size_; }
    size_t get_free_size() const;
    size_t get_used_size() const { return pool_size_ - get_free_size(); }

private:
    struct BlockHeader {
        size_t size;
        bool is_free;
        BlockHeader* next;
        BlockHeader* prev;
    };

    static constexpr size_t MIN_BLOCK_SIZE = 64;  // Minimum block size (power of 2)
    static constexpr size_t ALIGNMENT = 8;        // Memory alignment

    size_t pool_size_;
    void* pool_;
    std::vector<BlockHeader*> free_lists_;  // Head pointers indexed by order (log2 of size)
    std::unordered_map<void*, BlockHeader*> allocated_blocks_;

    size_t align_size(size_t size);
    size_t get_order(size_t size);
    size_t get_block_size(size_t order);
    BlockHeader* split_block(BlockHeader* block, size_t target_order);
    BlockHeader* find_buddy(BlockHeader* block);
    void coalesce(BlockHeader* block);
    void add_to_free_list(BlockHeader* block);
    void remove_from_free_list(BlockHeader* block);
    BlockHeader* get_header(void* ptr);
    void* get_data(BlockHeader* header);
};

#endif // BUDDY_SYSTEM_H
