cmake_minimum_required(VERSION 3.16)
project(AuroraPool LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(AURORA_BUILD_TESTS "Build unit tests" ON)
option(AURORA_BUILD_BENCHMARK "Build benchmark" ON)

add_library(aurorapool
    src/FreeList.cpp
    src/SizeClass.cpp
    src/SlabAllocator.cpp
    src/GlobalPool.cpp
    src/ThreadLocalCache.cpp
    src/MemoryPool.cpp
)

target_include_directories(aurorapool PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_options(aurorapool PRIVATE -Wall -Wextra -Wpedantic)

if(AURORA_BUILD_TESTS)
    enable_testing()
    add_executable(aurora_tests test/MemoryPoolTest.cpp)
    target_link_libraries(aurora_tests PRIVATE aurorapool pthread)
    add_test(NAME aurora_tests COMMAND aurora_tests)
endif()

if(AURORA_BUILD_BENCHMARK)
    add_executable(aurora_benchmark benchmark/Benchmark.cpp)
    target_link_libraries(aurora_benchmark PRIVATE aurorapool pthread)
endif()
