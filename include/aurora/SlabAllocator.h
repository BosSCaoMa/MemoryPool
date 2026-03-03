#pragma once

#include <cstddef>
#include <mutex>
#include <vector>

#include "aurora/FreeList.h"

namespace aurora {

class SlabAllocator {
public:
    explicit SlabAllocator(std::size_t blockSize);
    ~SlabAllocator();

    BlockBatch FetchBatch(std::size_t batchSize);
    void ReturnBatch(const BlockBatch& batch);

private:
    void AllocateSlab();

    std::size_t blockSize_;
    std::vector<void*> slabs_;
    FreeList freeList_;
    std::mutex mutex_;
};

}  // namespace aurora
