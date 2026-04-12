cmake_minimum_required(VERSION 3.14)
project(SoftHeapDijkstra VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Optimizaciones de rendimiento
set(CMAKE_CXX_FLAGS_RELEASE "-O2")
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# Include directories
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/include)

# Executable Dijkstra
add_executable(soft_heap_dijkstra
    benchmarks/benchmark_runner.cpp
    src/soft_heap.cpp
    src/dijkstra.cpp
)

# Executable MST (Prim)
add_executable(soft_heap_mst
    benchmarks/mst_benchmark.cpp
    src/soft_heap.cpp
    src/mst.cpp
)

# Executable Cache Sabotage
add_executable(soft_heap_cache
    benchmarks/cache_sabotage_benchmark.cpp
    src/soft_heap.cpp
    src/dijkstra.cpp
)

# Executable Cache-Evicting MST Benchmark
add_executable(soft_heap_cache_mst
    benchmarks/cache_evict_mst_benchmark.cpp
    src/soft_heap.cpp
    src/mst.cpp
)

# Executable Dualidad Benchmark (Conteo Teorico vs Tiempo Real)
add_executable(soft_heap_dual
    benchmarks/dualidad_bench.cpp
    src/soft_heap.cpp
)
target_compile_definitions(soft_heap_dual PRIVATE ENABLE_OP_COUNT)

# Executable Dualidad Prim MST Benchmark
add_executable(soft_heap_dual_prim
    benchmarks/dualidad_prim_bench.cpp
    src/soft_heap.cpp
)
target_compile_definitions(soft_heap_dual_prim PRIVATE ENABLE_OP_COUNT)

# If we want to add tests later, we can add them here
# enable_testing()
# add_subdirectory(tests)

# Executable for Visual Demo Backend Server
add_executable(soft_heap_viz_server visual_demo/backend/server.cpp pure_impl/soft_heap_clean.cpp)
if(WIN32)
    target_link_libraries(soft_heap_viz_server ws2_32)
endif()
