#include "../src/allocator.h"
#include <iostream>
#include <vector>
#include <random>
#include <chrono>
#include <cassert>

void stress_test_basic() {
    std::cout << "Running basic stress test...\n";
    CustomAllocator allocator(64 * 1024 * 1024);
    
    std::vector<void*> pointers;
    const size_t num_ops = 10000;
    
    // Allocate
    for (size_t i = 0; i < num_ops; ++i) {
        void* ptr = allocator.allocate(64);
        assert(ptr != nullptr);
        pointers.push_back(ptr);
    }
    
    // Deallocate
    for (void* ptr : pointers) {
        allocator.deallocate(ptr);
    }
    
    std::cout << "  ✓ Basic stress test passed (" << num_ops << " allocations/deallocations)\n";
}

void stress_test_random() {
    std::cout << "Running random size stress test...\n";
    CustomAllocator allocator(64 * 1024 * 1024);
    
    std::vector<void*> pointers;
    std::mt19937 rng(12345);
    std::uniform_int_distribution<size_t> size_dist(16, 4096);
    std::uniform_int_distribution<int> op_dist(0, 1);
    const size_t num_ops = 10000;
    
    for (size_t i = 0; i < num_ops; ++i) {
        if (pointers.empty() || op_dist(rng) == 0) {
            // Allocate
            size_t size = size_dist(rng);
            void* ptr = allocator.allocate(size);
            if (ptr) {
                pointers.push_back(ptr);
            }
        } else {
            // Deallocate random pointer
            size_t idx = rng() % pointers.size();
            void* ptr = pointers[idx];
            pointers.erase(pointers.begin() + idx);
            allocator.deallocate(ptr);
        }
    }
    
    // Clean up remaining
    for (void* ptr : pointers) {
        allocator.deallocate(ptr);
    }
    
    std::cout << "  ✓ Random size stress test passed\n";
}

void stress_test_fragmentation() {
    std::cout << "Running fragmentation stress test...\n";
    CustomAllocator allocator(64 * 1024 * 1024);
    
    std::vector<void*> pointers;
    std::mt19937 rng(54321);
    std::uniform_int_distribution<size_t> size_dist(32, 512);
    const size_t num_ops = 10000;
    
    // Create fragmentation by allocating and freeing in patterns
    for (size_t i = 0; i < num_ops; ++i) {
        // Allocate
        size_t size = size_dist(rng);
        void* ptr = allocator.allocate(size);
        if (ptr) {
            pointers.push_back(ptr);
        }
        
        // Periodically free some pointers to create holes
        if (i % 10 == 0 && !pointers.empty()) {
            size_t idx = rng() % pointers.size();
            void* ptr = pointers[idx];
            pointers.erase(pointers.begin() + idx);
            allocator.deallocate(ptr);
        }
    }
    
    // Clean up
    for (void* ptr : pointers) {
        allocator.deallocate(ptr);
    }
    
    std::cout << "  ✓ Fragmentation stress test passed\n";
}

void stress_test_alignment() {
    std::cout << "Running alignment stress test...\n";
    CustomAllocator allocator(64 * 1024 * 1024);
    
    std::vector<void*> pointers;
    std::vector<size_t> sizes = {1, 7, 8, 15, 16, 31, 32, 63, 64, 127, 128, 255, 256};
    
    for (size_t size : sizes) {
        void* ptr = allocator.allocate(size);
        assert(ptr != nullptr);
        uintptr_t addr = reinterpret_cast<uintptr_t>(ptr);
        assert(addr % 8 == 0);  // Should be 8-byte aligned
        pointers.push_back(ptr);
    }
    
    for (void* ptr : pointers) {
        allocator.deallocate(ptr);
    }
    
    std::cout << "  ✓ Alignment stress test passed\n";
}

int main() {
    std::cout << "Memory Allocator Stress Tests\n";
    std::cout << "=============================\n\n";
    
    auto start = std::chrono::high_resolution_clock::now();
    
    try {
        stress_test_basic();
        stress_test_random();
        stress_test_fragmentation();
        stress_test_alignment();
        
        auto end = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
        
        std::cout << "\n✓ All stress tests passed!\n";
        std::cout << "Total time: " << duration.count() << " ms\n";
        
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "\n✗ Stress test failed: " << e.what() << "\n";
        return 1;
    }
}
