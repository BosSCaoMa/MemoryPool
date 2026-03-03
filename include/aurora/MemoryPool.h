#pragma once

#include <cstddef>
#include <new>
#include <utility>

namespace aurora {

class MemoryPool {
public:
    static void* Allocate(std::size_t size);
    static void Deallocate(void* ptr, std::size_t size);

    template <typename T, typename... Args>
    static T* Create(Args&&... args) {
        void* memory = Allocate(sizeof(T));
        try {
            return new (memory) T(std::forward<Args>(args)...);
        } catch (...) {
            Deallocate(memory, sizeof(T));
            throw;
        }
    }

    template <typename T>
    static void Destroy(T* obj) {
        if (obj == nullptr) {
            return;
        }
        obj->~T();
        Deallocate(static_cast<void*>(obj), sizeof(T));
    }
};

}  // namespace aurora
