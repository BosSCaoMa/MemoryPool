#include "aurora/ThreadLocalCache.h"

#include <new>

#include "aurora/FreeList.h"
#include "aurora/GlobalPool.h"

namespace aurora {

namespace {

inline void*& Next(void* block) {
    return *reinterpret_cast<void**>(block);
}

inline void PushOne(void*& head, void* block) {
    Next(block) = head;
    head = block;
}

inline void* PopOne(void*& head) {
    if (head == nullptr) {
        return nullptr;
    }
    void* top = head;
    head = Next(top);
    return top;
}

inline void PushBatch(void*& head, const BlockBatch& batch) {
    if (batch.count == 0) {
        return;
    }
    Next(batch.tail) = head;
    head = batch.head;
}

inline BlockBatch PopBatch(void*& head, std::size_t count) {
    BlockBatch batch;
    if (count == 0 || head == nullptr) {
        return batch;
    }

    void* batchHead = head;
    void* cursor = head;
    std::size_t taken = 1;

    while (taken < count && Next(cursor) != nullptr) {
        cursor = Next(cursor);
        ++taken;
    }

    void* rest = Next(cursor);
    Next(cursor) = nullptr;
    head = rest;

    batch.head = batchHead;
    batch.tail = cursor;
    batch.count = taken;
    return batch;
}

}  // namespace

ThreadLocalCache& ThreadLocalCache::Instance() {
    thread_local ThreadLocalCache cache;
    return cache;
}

void* ThreadLocalCache::Allocate(std::size_t size) {
    if (size > SizeClass::kMaxSize) {
        return ::operator new(size);
    }

    std::size_t classIndex;
    if (size == lastAllocSize_) {
        classIndex = lastAllocClass_;
    } else {
        classIndex = SizeClass::ClassIndex(size);
        lastAllocSize_ = size;
        lastAllocClass_ = classIndex;
    }

    auto& local = caches_[classIndex];

    if (local.count == 0) {
        BlockBatch batch = GlobalPool::Instance().FetchBatch(classIndex, SizeClass::BatchSize(classIndex));
        PushBatch(local.head, batch);
        local.count += batch.count;
    }

    void* ptr = PopOne(local.head);
    --local.count;
    return ptr;
}

void ThreadLocalCache::Deallocate(void* ptr, std::size_t size) {
    if (ptr == nullptr) {
        return;
    }

    if (size > SizeClass::kMaxSize) {
        ::operator delete(ptr);
        return;
    }

    std::size_t classIndex;
    if (size == lastDeallocSize_) {
        classIndex = lastDeallocClass_;
    } else {
        classIndex = SizeClass::ClassIndex(size);
        lastDeallocSize_ = size;
        lastDeallocClass_ = classIndex;
    }

    auto& local = caches_[classIndex];

    PushOne(local.head, ptr);
    ++local.count;

    const std::size_t limit = SizeClass::LocalCacheLimit(classIndex);
    if (local.count > limit) {
        BlockBatch batch = PopBatch(local.head, SizeClass::BatchSize(classIndex));
        local.count -= batch.count;
        GlobalPool::Instance().ReturnBatch(classIndex, batch);
    }
}

ThreadLocalCache::~ThreadLocalCache() {
    for (std::size_t i = 0; i < SizeClass::kNumClasses; ++i) {
        auto& local = caches_[i];
        if (local.count == 0) {
            continue;
        }
        BlockBatch batch = PopBatch(local.head, local.count);
        local.count = 0;
        GlobalPool::Instance().ReturnBatch(i, batch);
    }
}

}  // namespace aurora
