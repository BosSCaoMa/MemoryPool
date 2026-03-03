#include "aurora/MemoryPool.h"

#include "aurora/ThreadLocalCache.h"

namespace aurora {

void* MemoryPool::Allocate(std::size_t size) {
    return ThreadLocalCache::Instance().Allocate(size);
}

void MemoryPool::Deallocate(void* ptr, std::size_t size) {
    ThreadLocalCache::Instance().Deallocate(ptr, size);
}

}  // namespace aurora
