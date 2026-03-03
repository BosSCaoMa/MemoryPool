#pragma once

#include <array>
#include <cstddef>
#include <memory>

#include "aurora/FreeList.h"
#include "aurora/SizeClass.h"
#include "aurora/SlabAllocator.h"

namespace aurora {

class GlobalPool {
public:
    static GlobalPool& Instance();

    BlockBatch FetchBatch(std::size_t classIndex, std::size_t batchSize);
    void ReturnBatch(std::size_t classIndex, const BlockBatch& batch);

private:
    GlobalPool();

    std::array<std::unique_ptr<SlabAllocator>, SizeClass::kNumClasses> allocators_;
};

}  // namespace aurora
