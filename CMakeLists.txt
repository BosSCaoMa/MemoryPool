cmake_minimum_required(VERSION 3.15)
project(MemoryPool VERSION 0.1.0 LANGUAGES CXX)

option(MEMORY_POOL_BUILD_TESTS "Build tests" ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(memory_pool
    src/MemoryPool.cpp
    src/PoolAllocator.cpp
)
add_library(MemoryPool::memory_pool ALIAS memory_pool)

target_include_directories(memory_pool
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

if(MEMORY_POOL_BUILD_TESTS)
    enable_testing()
    add_executable(memory_pool_tests tests/test_memory_pool.cpp)
    target_link_libraries(memory_pool_tests PRIVATE memory_pool)
    add_test(NAME MemoryPool.Basic COMMAND memory_pool_tests)
endif()

# Installation (optional)
install(TARGETS memory_pool EXPORT MemoryPoolTargets DESTINATION lib)
install(DIRECTORY include/ DESTINATION include)

export(EXPORT MemoryPoolTargets FILE MemoryPoolTargets.cmake NAMESPACE MemoryPool::)
