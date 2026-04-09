cmake_minimum_required(VERSION 3.14)
project(SoftHeapDijkstra VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Include directories
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/include)

# Executable
add_executable(soft_heap_dijkstra
    src/main.cpp
    src/soft_heap.cpp
    src/dijkstra.cpp
)

# If we want to add tests later, we can add them here
# enable_testing()
# add_subdirectory(tests)
