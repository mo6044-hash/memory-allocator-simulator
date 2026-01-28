#ifndef LOGGER_H
#define LOGGER_H

#include <string>
#include <fstream>
#include <mutex>
#include <chrono>
#include <vector>

enum class AllocationType {
    ALLOCATE,
    DEALLOCATE
};

struct AllocationEvent {
    AllocationType type;
    void* address;
    size_t size;
    std::chrono::high_resolution_clock::time_point timestamp;
    size_t heap_size;
    size_t free_size;
};

class Logger {
public:
    Logger(const std::string& log_file = "allocation.log");
    ~Logger();

    void log_allocation(void* address, size_t size, size_t heap_size, size_t free_size);
    void log_deallocation(void* address, size_t heap_size, size_t free_size);
    
    std::vector<AllocationEvent> get_events() const { return events_; }
    void clear();
    void flush();

private:
    std::ofstream log_file_;
    std::vector<AllocationEvent> events_;
    mutable std::mutex mutex_;
    std::string log_file_path_;
};

#endif // LOGGER_H
