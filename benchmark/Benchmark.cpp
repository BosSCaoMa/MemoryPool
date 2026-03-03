#include "aurora/MemoryPool.h"

#include <chrono>
#include <cstddef>
#include <iomanip>
#include <iostream>
#include <thread>
#include <vector>

namespace {

struct Result {
    const char* name;
    double seconds;
    double mops;
};

Result RunSystemAllocator(std::size_t threadCount, std::size_t iterationsPerThread, std::size_t size) {
    const auto start = std::chrono::steady_clock::now();
    std::vector<std::thread> workers;
    workers.reserve(threadCount);

    for (std::size_t i = 0; i < threadCount; ++i) {
        workers.emplace_back([iterationsPerThread, size]() {
            for (std::size_t n = 0; n < iterationsPerThread; ++n) {
                void* ptr = ::operator new(size);
                ::operator delete(ptr);
            }
        });
    }

    for (auto& worker : workers) {
        worker.join();
    }

    const auto end = std::chrono::steady_clock::now();
    const double seconds = std::chrono::duration<double>(end - start).count();
    const double totalOps = static_cast<double>(threadCount) * static_cast<double>(iterationsPerThread);
    return {"system new/delete", seconds, totalOps / seconds / 1e6};
}

Result RunAuroraPool(std::size_t threadCount, std::size_t iterationsPerThread, std::size_t size) {
    const auto start = std::chrono::steady_clock::now();
    std::vector<std::thread> workers;
    workers.reserve(threadCount);

    for (std::size_t i = 0; i < threadCount; ++i) {
        workers.emplace_back([iterationsPerThread, size]() {
            for (std::size_t n = 0; n < iterationsPerThread; ++n) {
                void* ptr = aurora::MemoryPool::Allocate(size);
                aurora::MemoryPool::Deallocate(ptr, size);
            }
        });
    }

    for (auto& worker : workers) {
        worker.join();
    }

    const auto end = std::chrono::steady_clock::now();
    const double seconds = std::chrono::duration<double>(end - start).count();
    const double totalOps = static_cast<double>(threadCount) * static_cast<double>(iterationsPerThread);
    return {"AuroraPool", seconds, totalOps / seconds / 1e6};
}

void PrintResult(const Result& result) {
    std::cout << std::left << std::setw(20) << result.name
              << " time=" << std::fixed << std::setprecision(4) << result.seconds << "s"
              << " throughput=" << std::setprecision(2) << result.mops << " Mops/s\n";
}

}  // namespace

int main(int argc, char** argv) {
    std::size_t threads = std::max<std::size_t>(4, std::thread::hardware_concurrency());
    std::size_t iterations = 1'000'000;
    std::size_t size = 64;

    if (argc >= 2) {
        threads = static_cast<std::size_t>(std::stoull(argv[1]));
    }
    if (argc >= 3) {
        iterations = static_cast<std::size_t>(std::stoull(argv[2]));
    }
    if (argc >= 4) {
        size = static_cast<std::size_t>(std::stoull(argv[3]));
    }

    std::cout << "[Benchmark] threads=" << threads << ", iterations/thread=" << iterations
              << ", size=" << size << " bytes\n";

    Result systemResult = RunSystemAllocator(threads, iterations, size);
    Result poolResult = RunAuroraPool(threads, iterations, size);

    PrintResult(systemResult);
    PrintResult(poolResult);

    const double speedup = poolResult.mops / systemResult.mops;
    std::cout << "speedup=" << std::fixed << std::setprecision(2) << speedup << "x\n";

    return 0;
}
