#pragma once

#include <array>
#include <cstddef>

#include "aurora/SizeClass.h"

namespace aurora {

class ThreadLocalCache {
public:
    static ThreadLocalCache& Instance();

    void* Allocate(std::size_t size);
    void Deallocate(void* ptr, std::size_t size);
    ~ThreadLocalCache();

private:
    struct LocalClassCache {
        void* head{nullptr};
        std::size_t count{0};
    };

    std::array<LocalClassCache, SizeClass::kNumClasses> caches_;

    std::size_t lastAllocSize_{0};
    std::size_t lastAllocClass_{0};
    std::size_t lastDeallocSize_{0};
    std::size_t lastDeallocClass_{0};
};

}  // namespace aurora
