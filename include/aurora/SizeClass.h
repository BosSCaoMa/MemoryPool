#pragma once

#include <array>
#include <cstddef>

namespace aurora {

class SizeClass {
public:
    static constexpr std::size_t kMinSize = 8;
    static constexpr std::size_t kMaxSize = 8192;
    static constexpr std::size_t kNumClasses = 11;

    static std::size_t RoundUp(std::size_t size);
    static std::size_t ClassIndex(std::size_t size);
    static std::size_t ClassSize(std::size_t classIndex);
    static std::size_t BatchSize(std::size_t classIndex);
    static std::size_t LocalCacheLimit(std::size_t classIndex);

private:
    static const std::array<std::size_t, kNumClasses> kClassSizes;
};

}  // namespace aurora
