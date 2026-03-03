#include "aurora/MemoryPool.h"

#include <atomic>
#include <cassert>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <random>
#include <thread>
#include <vector>

namespace {

void TestSmallAllocFree() {
    for (std::size_t size = 1; size <= 8192; size *= 2) {
        void* ptr = aurora::MemoryPool::Allocate(size);
        assert(ptr != nullptr);
        assert((reinterpret_cast<std::uintptr_t>(ptr) % alignof(void*)) == 0);
        std::memset(ptr, 0xAB, size);
        aurora::MemoryPool::Deallocate(ptr, size);
    }
}

void TestFallbackLargeObject() {
    constexpr std::size_t kLarge = 16384;
    void* ptr = aurora::MemoryPool::Allocate(kLarge);
    assert(ptr != nullptr);
    std::memset(ptr, 0xCD, kLarge);
    aurora::MemoryPool::Deallocate(ptr, kLarge);
}

void TestMultithreadedStress() {
    const std::size_t threadCount = std::max<std::size_t>(4, std::thread::hardware_concurrency());
    const std::size_t iterations = 25000;

    std::atomic<bool> failed{false};
    std::vector<std::thread> workers;
    workers.reserve(threadCount);

    for (std::size_t tid = 0; tid < threadCount; ++tid) {
        workers.emplace_back([tid, iterations, &failed]() {
            std::mt19937_64 rng(12345 + tid);
            std::uniform_int_distribution<std::size_t> sizeDist(1, 8192);

            std::vector<std::pair<void*, std::size_t>> live;
            live.reserve(256);

            for (std::size_t i = 0; i < iterations; ++i) {
                std::size_t size = sizeDist(rng);
                void* ptr = aurora::MemoryPool::Allocate(size);
                if (ptr == nullptr) {
                    failed.store(true, std::memory_order_relaxed);
                    return;
                }

                static_cast<unsigned char*>(ptr)[0] = static_cast<unsigned char>(size & 0xFF);
                live.emplace_back(ptr, size);

                if (live.size() >= 128) {
                    auto [oldPtr, oldSize] = live.back();
                    live.pop_back();
                    aurora::MemoryPool::Deallocate(oldPtr, oldSize);
                }
            }

            for (auto& [ptr, size] : live) {
                aurora::MemoryPool::Deallocate(ptr, size);
            }
        });
    }

    for (auto& worker : workers) {
        worker.join();
    }

    assert(!failed.load(std::memory_order_relaxed));
}

}  // namespace

int main() {
    TestSmallAllocFree();
    TestFallbackLargeObject();
    TestMultithreadedStress();

    std::cout << "[OK] all MemoryPool tests passed\n";
    return 0;
}
