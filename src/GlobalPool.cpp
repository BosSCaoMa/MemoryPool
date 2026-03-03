#include "aurora/GlobalPool.h"

#include <cassert>

namespace aurora {

GlobalPool& GlobalPool::Instance() {
    static GlobalPool pool;
    return pool;
}

GlobalPool::GlobalPool() {
    for (std::size_t i = 0; i < SizeClass::kNumClasses; ++i) {
        allocators_[i] = std::make_unique<SlabAllocator>(SizeClass::ClassSize(i));
    }
}

BlockBatch GlobalPool::FetchBatch(std::size_t classIndex, std::size_t batchSize) {
    assert(classIndex < SizeClass::kNumClasses);
    return allocators_[classIndex]->FetchBatch(batchSize);
}

void GlobalPool::ReturnBatch(std::size_t classIndex, const BlockBatch& batch) {
    if (batch.count == 0) {
        return;
    }
    assert(classIndex < SizeClass::kNumClasses);
    allocators_[classIndex]->ReturnBatch(batch);
}

}  // namespace aurora
