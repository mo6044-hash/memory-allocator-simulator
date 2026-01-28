#include "logger.h"
#include <iostream>
#include <iomanip>

Logger::Logger(const std::string& log_file) : log_file_path_(log_file) {
    log_file_.open(log_file, std::ios::out | std::ios::trunc);
    if (!log_file_.is_open()) {
        std::cerr << "Warning: Could not open log file: " << log_file << std::endl;
    }
}

Logger::~Logger() {
    flush();
    if (log_file_.is_open()) {
        log_file_.close();
    }
}

void Logger::log_allocation(void* address, size_t size, size_t heap_size, size_t free_size) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    AllocationEvent event;
    event.type = AllocationType::ALLOCATE;
    event.address = address;
    event.size = size;
    event.timestamp = std::chrono::high_resolution_clock::now();
    event.heap_size = heap_size;
    event.free_size = free_size;
    
    events_.push_back(event);
    
    if (log_file_.is_open()) {
        auto time_ms = std::chrono::duration_cast<std::chrono::microseconds>(
            event.timestamp.time_since_epoch()).count();
        log_file_ << "ALLOC " << address << " " << size << " " 
                  << heap_size << " " << free_size << " " << time_ms << "\n";
        log_file_.flush();
    }
}

void Logger::log_deallocation(void* address, size_t heap_size, size_t free_size) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    AllocationEvent event;
    event.type = AllocationType::DEALLOCATE;
    event.address = address;
    event.size = 0;
    event.timestamp = std::chrono::high_resolution_clock::now();
    event.heap_size = heap_size;
    event.free_size = free_size;
    
    events_.push_back(event);
    
    if (log_file_.is_open()) {
        auto time_ms = std::chrono::duration_cast<std::chrono::microseconds>(
            event.timestamp.time_since_epoch()).count();
        log_file_ << "FREE " << address << " " << heap_size << " " 
                  << free_size << " " << time_ms << "\n";
        log_file_.flush();
    }
}

void Logger::clear() {
    std::lock_guard<std::mutex> lock(mutex_);
    events_.clear();
}

void Logger::flush() {
    std::lock_guard<std::mutex> lock(mutex_);
    if (log_file_.is_open()) {
        log_file_.flush();
    }
}
