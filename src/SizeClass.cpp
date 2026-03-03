#include "aurora/SizeClass.h"

#include <algorithm>
#include <cstdint>

namespace aurora {

const std::array<std::size_t, SizeClass::kNumClasses> SizeClass::kClassSizes = {
    8, 16, 32, 64, 128, 256, 512, 1024, 2048, 4096, 8192,
};

std::size_t SizeClass::RoundUp(std::size_t size) {
    if (size <= kMinSize) {
        return kMinSize;
    }
    if (size > kMaxSize) {
        return size;
    }

    std::size_t rounded = size - 1;
    rounded |= rounded >> 1;
    rounded |= rounded >> 2;
    rounded |= rounded >> 4;
    rounded |= rounded >> 8;
    rounded |= rounded >> 16;
    if constexpr (sizeof(std::size_t) == 8) {
        rounded |= rounded >> 32;
    }
    ++rounded;

    if (rounded < kMinSize) {
        rounded = kMinSize;
    }
    if (rounded > kMaxSize) {
        rounded = kMaxSize;
    }
    return rounded;
}

std::size_t SizeClass::ClassIndex(std::size_t size) {
    const std::size_t rounded = RoundUp(size);

    if (rounded <= kMinSize) {
        return 0;
    }

    std::size_t log2Value = 0;
    if constexpr (sizeof(std::size_t) == 8) {
        log2Value = 63ULL - static_cast<std::size_t>(__builtin_clzll(static_cast<unsigned long long>(rounded)));
    } else {
        log2Value = 31U - static_cast<std::size_t>(__builtin_clz(static_cast<unsigned int>(rounded)));
    }

    if (log2Value < 3) {
        return 0;
    }

    const std::size_t index = log2Value - 3;
    if (index >= kNumClasses) {
        return kNumClasses - 1;
    }
    return index;
}

std::size_t SizeClass::ClassSize(std::size_t classIndex) {
    return kClassSizes[classIndex];
}

std::size_t SizeClass::BatchSize(std::size_t classIndex) {
    const std::size_t blockSize = ClassSize(classIndex);
    constexpr std::size_t kTargetBytes = 4096;
    std::size_t count = kTargetBytes / blockSize;
    if (count < 8) {
        count = 8;
    }
    if (count > 128) {
        count = 128;
    }
    return count;
}

std::size_t SizeClass::LocalCacheLimit(std::size_t classIndex) {
    return BatchSize(classIndex) * 2;
}

}  // namespace aurora
