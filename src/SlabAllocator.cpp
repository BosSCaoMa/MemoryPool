#include "aurora/SlabAllocator.h"

#include <algorithm>
#include <new>

namespace aurora {

SlabAllocator::SlabAllocator(std::size_t blockSize)
    : blockSize_(std::max(blockSize, sizeof(void*))) {}

SlabAllocator::~SlabAllocator() {
    for (void* slab : slabs_) {
        ::operator delete(slab);
    }
}

BlockBatch SlabAllocator::FetchBatch(std::size_t batchSize) {
    std::lock_guard<std::mutex> lock(mutex_);
    while (freeList_.Size() < batchSize) {
        AllocateSlab();
    }
    return freeList_.PopRange(batchSize);
}

void SlabAllocator::ReturnBatch(const BlockBatch& batch) {
    if (batch.count == 0) {
        return;
    }
    std::lock_guard<std::mutex> lock(mutex_);
    freeList_.PushRange(batch.head, batch.tail, batch.count);
}

void SlabAllocator::AllocateSlab() {
    constexpr std::size_t kSlabBytes = 256 * 1024;
    const std::size_t blockCount = std::max<std::size_t>(64, kSlabBytes / blockSize_);
    const std::size_t totalBytes = blockCount * blockSize_;

    auto* slab = static_cast<unsigned char*>(::operator new(totalBytes));
    slabs_.push_back(slab);

    for (std::size_t i = 0; i < blockCount; ++i) {
        freeList_.Push(slab + (i * blockSize_));
    }
}

}  // namespace aurora
