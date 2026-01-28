#include "../src/allocator.h"
#include "../src/logger.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <map>
#include <algorithm>
#include <iomanip>
#include <cstdint>

struct MemoryRegion {
    uintptr_t start;
    uintptr_t end;
    bool allocated;
    size_t size;
    size_t timestamp;
};

void generate_heatmap(const std::string& log_file, const std::string& output_file) {
    std::ifstream log(log_file);
    if (!log.is_open()) {
        std::cerr << "Error: Could not open log file: " << log_file << std::endl;
        return;
    }
    
    std::vector<MemoryRegion> regions;
    std::map<void*, MemoryRegion> active_allocations;
    size_t timestamp = 0;
    
    std::string line;
    while (std::getline(log, line)) {
        std::istringstream iss(line);
        std::string op;
        void* addr;
        size_t size, heap_size, free_size, time_ms;
        
        if (iss >> op >> std::hex >> addr >> size >> heap_size >> free_size >> time_ms) {
            timestamp++;
            uintptr_t addr_val = reinterpret_cast<uintptr_t>(addr);
            
            if (op == "ALLOC") {
                MemoryRegion region;
                region.start = addr_val;
                region.end = addr_val + size;
                region.allocated = true;
                region.size = size;
                region.timestamp = timestamp;
                active_allocations[addr] = region;
            } else if (op == "FREE") {
                auto it = active_allocations.find(addr);
                if (it != active_allocations.end()) {
                    regions.push_back(it->second);
                    active_allocations.erase(it);
                }
            }
        }
    }
    
    // Add remaining active allocations
    for (const auto& pair : active_allocations) {
        regions.push_back(pair.second);
    }
    
    if (regions.empty()) {
        std::cerr << "Warning: No memory regions found in log file\n";
        return;
    }
    
    // Find min and max addresses
    uintptr_t min_addr = regions[0].start;
    uintptr_t max_addr = regions[0].end;
    for (const auto& region : regions) {
        min_addr = std::min(min_addr, region.start);
        max_addr = std::max(max_addr, region.end);
    }
    
    // Generate Graphviz DOT file
    std::ofstream dot(output_file);
    if (!dot.is_open()) {
        std::cerr << "Error: Could not create output file: " << output_file << std::endl;
        return;
    }
    
    dot << "digraph MemoryHeatmap {\n";
    dot << "  rankdir=LR;\n";
    dot << "  node [shape=box, style=filled];\n\n";
    
    // Create heatmap representation
    const size_t num_buckets = 100;
    uintptr_t range = max_addr - min_addr;
    std::vector<size_t> allocated_buckets(num_buckets, 0);
    std::vector<size_t> free_buckets(num_buckets, 0);
    
    for (const auto& region : regions) {
        size_t bucket_start = ((region.start - min_addr) * num_buckets) / range;
        size_t bucket_end = ((region.end - min_addr) * num_buckets) / range;
        bucket_start = std::min(bucket_start, num_buckets - 1);
        bucket_end = std::min(bucket_end, num_buckets - 1);
        
        for (size_t i = bucket_start; i <= bucket_end; ++i) {
            if (region.allocated) {
                allocated_buckets[i]++;
            } else {
                free_buckets[i]++;
            }
        }
    }
    
    // Find max for normalization
    size_t max_allocated = *std::max_element(allocated_buckets.begin(), allocated_buckets.end());
    size_t max_free = *std::max_element(free_buckets.begin(), free_buckets.end());
    size_t max_val = std::max(max_allocated, max_free);
    
    if (max_val == 0) max_val = 1;
    
    // Generate nodes for each bucket
    for (size_t i = 0; i < num_buckets; ++i) {
        double allocated_ratio = static_cast<double>(allocated_buckets[i]) / max_val;
        double free_ratio = static_cast<double>(free_buckets[i]) / max_val;
        
        // Color: red for allocated, green for free
        int r = static_cast<int>(allocated_ratio * 255);
        int g = static_cast<int>(free_ratio * 255);
        int b = 0;
        
        std::ostringstream color;
        color << "#" << std::hex << std::setfill('0') << std::setw(2) << r
              << std::setw(2) << g << std::setw(2) << b;
        
        dot << "  bucket" << i << " [label=\"\", width=0.1, height=2, fillcolor=\"" 
            << color.str() << "\"];\n";
        
        if (i > 0) {
            dot << "  bucket" << (i-1) << " -> bucket" << i << " [style=invis];\n";
        }
    }
    
    dot << "\n  label=\"Memory Allocation Heatmap\\n";
    dot << "Red = Allocated regions, Green = Free regions\\n";
    dot << "Intensity indicates frequency\";\n";
    dot << "}\n";
    
    dot.close();
    std::cout << "Heatmap generated: " << output_file << std::endl;
    std::cout << "To convert to SVG: dot -Tsvg " << output_file << " > " 
              << output_file.substr(0, output_file.find_last_of('.')) << ".svg\n";
}

int main(int argc, char* argv[]) {
    std::string log_file = "allocation.log";
    std::string output_file = "heatmap.dot";
    
    if (argc >= 2) {
        log_file = argv[1];
    }
    if (argc >= 3) {
        output_file = argv[2];
    }
    
    std::cout << "Memory Allocation Visualization\n";
    std::cout << "===============================\n\n";
    std::cout << "Input log file: " << log_file << "\n";
    std::cout << "Output file: " << output_file << "\n\n";
    
    // Run a test allocation to generate log
    CustomAllocator allocator(64 * 1024 * 1024);
    allocator.enable_logging(true);
    
    std::vector<void*> pointers;
    std::mt19937 rng(42);
    std::uniform_int_distribution<size_t> size_dist(64, 1024);
    
    std::cout << "Generating test allocations...\n";
    for (int i = 0; i < 1000; ++i) {
        size_t size = size_dist(rng);
        void* ptr = allocator.allocate(size);
        if (ptr) {
            pointers.push_back(ptr);
        }
        
        // Periodically free some
        if (i % 5 == 0 && !pointers.empty()) {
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
    
    std::cout << "Generating heatmap...\n";
    generate_heatmap(log_file, output_file);
    
    return 0;
}
