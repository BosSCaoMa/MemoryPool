# MemoryPool 内存池库

一个简单的 C++17 固定块内存池与 STL 兼容分配器示例，实现：
- 固定大小块的快速分配 / 释放（O(1)）
- 线程安全（内部使用 mutex）
- 提供 `PoolAllocator<T>` 可与部分 STL 容器（需要单对象分配的场景）配合使用

## 目录结构
```
include/memory_pool/MemoryPool.h      核心内存池类
include/memory_pool/PoolAllocator.h   STL 兼容分配器
src/MemoryPool.cpp                    实现
src/PoolAllocator.cpp                 仅占位
tests/test_memory_pool.cpp            简单自测
```

## 构建
```bash
mkdir build
cd build
cmake .. -DMEMORY_POOL_BUILD_TESTS=ON
cmake --build . --config Release
ctest -C Release
```
(Windows PowerShell 可直接执行上述命令)

## 使用示例
```cpp
#include <memory_pool/MemoryPool.h>
#include <memory_pool/PoolAllocator.h>
#include <vector>

int main() {
    mp::MemoryPool pool(sizeof(int), 128);
    // 手动分配
    int* p = static_cast<int*>(pool.allocate());
    *p = 42;
    pool.deallocate(p);

    // 分配器示例（仅适合单对象场景）
    mp::PoolAllocator<int> alloc(pool);
    int* q = alloc.allocate(1);
    *q = 7;
    alloc.deallocate(q, 1);
}
```

## 后续计划
- 自适应大小块支持
- lock-free 版本
- 内存统计与调试接口
- Benchmark & 文档

## 许可证
自定义或添加开源许可证（如 MIT）。
