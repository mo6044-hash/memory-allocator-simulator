#include "../src/allocator.h"
#include <iostream>
#include <chrono>
#include <vector>
#include <random>
#include <cstdlib>
#include <iomanip>
#include <limits>

struct BenchmarkResult {
    double avg_time_ns;
    double min_time_ns;
    double max_time_ns;
    size_t operations;
    size_t total_bytes;
};

BenchmarkResult benchmark_custom_allocator(size_t num_ops, double fragmentation_ratio) {
    CustomAllocator allocator(64 * 1024 * 1024);  // 64MB pool
    allocator.enable_logging(false);
    
    std::vector<void*> pointers;
    std::mt19937 rng(42);
    std::uniform_int_distribution<size_t> size_dist(16, 2048);
    std::uniform_real_distribution<double> frag_dist(0.0, 1.0);
    
    auto start = std::chrono::high_resolution_clock::now();
    double min_time = std::numeric_limits<double>::max();
    double max_time = 0.0;
    size_t total_bytes = 0;
    
    // Allocate and deallocate to create fragmentation
    for (size_t i = 0; i < num_ops; ++i) {
        auto op_start = std::chrono::high_resolution_clock::now();
        
        if (pointers.empty() || frag_dist(rng) < fragmentation_ratio) {
            // Allocate
            size_t size = size_dist(rng);
            void* ptr = allocator.allocate(size);
            if (ptr) {
                pointers.push_back(ptr);
                total_bytes += size;
            }
        } else {
            // Deallocate
            if (!pointers.empty()) {
                size_t idx = rng() % pointers.size();
                void* ptr = pointers[idx];
                pointers.erase(pointers.begin() + idx);
                allocator.deallocate(ptr);
            }
        }
        
        auto op_end = std::chrono::high_resolution_clock::now();
        double op_time_ns = std::chrono::duration<double, std::nano>(op_end - op_start).count();
        min_time = std::min(min_time, op_time_ns);
        max_time = std::max(max_time, op_time_ns);
    }
    
    // Clean up remaining pointers
    for (void* ptr : pointers) {
        allocator.deallocate(ptr);
    }
    
    auto end = std::chrono::high_resolution_clock::now();
    double total_time_ns = std::chrono::duration<double, std::nano>(end - start).count();
    
    BenchmarkResult result;
    result.avg_time_ns = total_time_ns / num_ops;
    result.min_time_ns = min_time;
    result.max_time_ns = max_time;
    result.operations = num_ops;
    result.total_bytes = total_bytes;
    
    return result;
}

BenchmarkResult benchmark_glibc_malloc(size_t num_ops, double fragmentation_ratio) {
    std::vector<void*> pointers;
    std::mt19937 rng(42);
    std::uniform_int_distribution<size_t> size_dist(16, 2048);
    std::uniform_real_distribution<double> frag_dist(0.0, 1.0);
    
    auto start = std::chrono::high_resolution_clock::now();
    double min_time = std::numeric_limits<double>::max();
    double max_time = 0.0;
    size_t total_bytes = 0;
    
    for (size_t i = 0; i < num_ops; ++i) {
        auto op_start = std::chrono::high_resolution_clock::now();
        
        if (pointers.empty() || frag_dist(rng) < fragmentation_ratio) {
            // Allocate
            size_t size = size_dist(rng);
            void* ptr = std::malloc(size);
            if (ptr) {
                pointers.push_back(ptr);
                total_bytes += size;
            }
        } else {
            // Deallocate
            if (!pointers.empty()) {
                size_t idx = rng() % pointers.size();
                void* ptr = pointers[idx];
                pointers.erase(pointers.begin() + idx);
                std::free(ptr);
            }
        }
        
        auto op_end = std::chrono::high_resolution_clock::now();
        double op_time_ns = std::chrono::duration<double, std::nano>(op_end - op_start).count();
        min_time = std::min(min_time, op_time_ns);
        max_time = std::max(max_time, op_time_ns);
    }
    
    // Clean up
    for (void* ptr : pointers) {
        std::free(ptr);
    }
    
    auto end = std::chrono::high_resolution_clock::now();
    double total_time_ns = std::chrono::duration<double, std::nano>(end - start).count();
    
    BenchmarkResult result;
    result.avg_time_ns = total_time_ns / num_ops;
    result.min_time_ns = min_time;
    result.max_time_ns = max_time;
    result.operations = num_ops;
    result.total_bytes = total_bytes;
    
    return result;
}

int main() {
    const size_t num_operations = 10000;
    const double fragmentation_ratio = 0.7;  // 70% fragmentation
    
    std::cout << "Memory Allocator Benchmark\n";
    std::cout << "==========================\n\n";
    std::cout << "Operations: " << num_operations << "\n";
    std::cout << "Fragmentation Ratio: " << (fragmentation_ratio * 100) << "%\n\n";
    
    std::cout << "Running Custom Allocator benchmark...\n";
    BenchmarkResult custom_result = benchmark_custom_allocator(num_operations, fragmentation_ratio);
    
    std::cout << "Running glibc malloc benchmark...\n";
    BenchmarkResult glibc_result = benchmark_glibc_malloc(num_operations, fragmentation_ratio);
    
    std::cout << "\nResults:\n";
    std::cout << "--------\n\n";
    
    std::cout << std::fixed << std::setprecision(2);
    std::cout << "Custom Allocator:\n";
    std::cout << "  Average time per operation: " << custom_result.avg_time_ns << " ns\n";
    std::cout << "  Min time: " << custom_result.min_time_ns << " ns\n";
    std::cout << "  Max time: " << custom_result.max_time_ns << " ns\n";
    std::cout << "  Total bytes allocated: " << custom_result.total_bytes << "\n\n";
    
    std::cout << "glibc malloc:\n";
    std::cout << "  Average time per operation: " << glibc_result.avg_time_ns << " ns\n";
    std::cout << "  Min time: " << glibc_result.min_time_ns << " ns\n";
    std::cout << "  Max time: " << glibc_result.max_time_ns << " ns\n";
    std::cout << "  Total bytes allocated: " << glibc_result.total_bytes << "\n\n";
    
    double speedup = ((glibc_result.avg_time_ns - custom_result.avg_time_ns) / glibc_result.avg_time_ns) * 100.0;
    std::cout << "Performance Improvement: " << speedup << "% ";
    if (speedup > 0) {
        std::cout << "(Custom allocator is faster)\n";
    } else {
        std::cout << "(glibc malloc is faster)\n";
    }
    
    return 0;
}
