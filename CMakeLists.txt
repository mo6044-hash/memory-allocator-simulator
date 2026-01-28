cmake_minimum_required(VERSION 3.10)
project(MemoryAllocatorSimulator VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Compiler flags
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -O3")
set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} -g -O0")

# Source files
set(SOURCES
    src/allocator.cpp
    src/buddy_system.cpp
    src/slab_allocator.cpp
    src/logger.cpp
)

set(HEADERS
    src/allocator.h
    src/buddy_system.h
    src/slab_allocator.h
    src/logger.h
)

# Main allocator library
add_library(allocator_lib STATIC ${SOURCES} ${HEADERS})
target_include_directories(allocator_lib PUBLIC ${CMAKE_SOURCE_DIR}/src)

# Benchmark executable
add_executable(benchmark tests/benchmark.cpp)
target_link_libraries(benchmark allocator_lib)

# Stress test executable
add_executable(stress_test tests/stress_test.cpp)
target_link_libraries(stress_test allocator_lib)

# Visualization tool executable
add_executable(visualize tests/visualization.cpp)
target_link_libraries(visualize allocator_lib)

# Example executable
add_executable(example example.cpp)
target_link_libraries(example allocator_lib)

# Install targets
install(TARGETS allocator_lib benchmark stress_test visualize example
    ARCHIVE DESTINATION lib
    LIBRARY DESTINATION lib
    RUNTIME DESTINATION bin
)

install(FILES ${HEADERS} DESTINATION include)
