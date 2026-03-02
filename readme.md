# 🚀 项目书：C++ 高性能小对象内存池（Resume-Friendly Edition）

------

## 1 项目名称（Project Name）

**AuroraPool — C++ 高性能小对象内存池**

📌 **副标题**：面向高频分配的 Slab + TLS 内存池实现

------

## 2 项目背景与动机（Background & Motivation）

现代 C++ 应用中，高频小对象的频繁创建/销毁会导致通用分配器（如 `new/delete`、`malloc/free`）性能瓶颈：

- **锁竞争**：多线程下频繁分配/释放导致锁竞争严重
- **碎片化**：小对象分配存在大量碎片
- **吞吐受限**：尤其在高 QPS 场景下影响性能

为此，本项目实现了一个 **简洁版高性能内存池**，以提高小对象的分配效率和多线程吞吐表现。

------

## 3 项目目标（Objectives）

本项目旨在设计并实现一个：

✅ 面向小对象（8 B ~ 8 KB）的高效内存池
✅ 支持多线程并发分配/释放
✅ 使用线程局部缓存减少锁竞争
✅ 提供兼容 STL 容器的自定义分配器
✅ 通过 benchmark 与系统分配器对比，展示性能提升

------

## 4 关键技术栈（Key Technologies）

| 技术                     | 说明                      |
| ------------------------ | ------------------------- |
| C++17/20                 | 项目语言标准              |
| Slab/Chunk + Size Class  | 固定尺寸分级小块管理      |
| Intrusive Free List      | 空闲块链表 O(1) 分配/释放 |
| Thread-Local Cache (TLS) | 每线程缓存减少全局锁      |
| 分段锁                   | 并发保护                  |
| STL Allocator            | 与容器适配                |
| Benchmark & Unit Testing | 性能验证与正确性验证      |

------

## 5 核心原理（Core Design）

------

### 📌 5.1 Size Class + Slab

- **Size Class**
  请求分配大小被映射为预定义尺寸级别：
  `8 → 16 → 32 → 64 → … → 8192`
- **Slab/Chunk**
  每个 Size Class 维护多个大块内存（slab），
  内部分割成固定大小的小块用于对象分配。

------

### 📌 5.2 Intrusive Free List

- 空闲块使用自身内存保存指针
- 分配/释放 O(1)，无外部额外结构
- 不需额外 heap 分配

------

### 📌 5.3 Thread-Local Cache (TLS)

为减少全局锁竞争：

- 每线程维护 per-class 缓存
- 缓存空闲块数量阈值
  - 不足时 batch 从全局获取
  - 过多时 batch 归还全局

------

### 📌 5.4 大对象旁路（Fallback）

若请求大于阈值（如 8 KB），
则直接调用系统分配器，不进入内存池。

------

## 6 模块设计（Module Structure）

------

### 📌 M1. SizeClass Module

**职责**：

- 管理 size → class 映射
- 定义增长策略

------

### 📌 M2. SlabAllocator Module

**职责**：

- 维护每个 size class 的 slab
- 分派小块给 free list

------

### 📌 M3. FreeList Module

**职责**：

- 管理 intrusive free list
- 实现 `allocate()` / `deallocate()`

------

### 📌 M4. ThreadLocalCache

**职责**：

- 每线程分配缓存
- 提供批量接口对接全局池

------

### 📌 M5. GlobalPool

**职责**：

- 管理全局 slab 生命周期
- 分段锁保护全局状态

------

### 📌 M6. AllocatorAdapter

**职责**：

- 提供 STL allocator 接口
- 使自定义内存池可用于 vector/string 等容器

------

### 📌 M7. Tests & Benchmark

**职责**：

- 单元测试覆盖边界情况
- 多线程压力测试比较性能
- 输出性能数据对比

------

## 7 项目里程碑（Milestones）

| 版本               | 目标                         | 时间 |
| ------------------ | ---------------------------- | ---- |
| **V0 – 核心池**    | Slab + Size Class + FreeList | 3 天 |
| **V1 – 并发支持**  | Thread Local Cache + 分段锁  | 4 天 |
| **V2 – STL 适配**  | 实现 custom Allocator        | 2 天 |
| **V3 – Benchmark** | 压测 & 性能报告              | 1 天 |

✅ **总预计开发时间：2 ~ 3 周**

------

## 8 性能预期（Expected Results）

基于 benchmark 环境（多线程 & 高频分配）

| 场景           | 系统分配器 | AuroraPool       | 优势           |
| -------------- | ---------- | ---------------- | -------------- |
| 多线程小对象   | baseline   | ↑ ~40 % 吞吐提升 | 少锁竞争       |
| 单线程中等对象 | baseline   | ≈ 类似           | 手工优化可提升 |
| 大对象         | baseline   | ≈ 相同           | 内存池旁路     |

（实际数字需通过 benchmark 测量）

------

## 9 简历展示语范例（Resume Bullet）

```text
实现了基于 Slab + Size Class 的高性能 C++ 小对象内存池，
通过线程局部缓存减少锁竞争，在多线程高频分配场景下
相比默认分配器提升 40% 吞吐；并提供 STL allocator 适配。
```

------

## 10 风险与简化策略（Risk & Scope Control）

❌ 不实现：

- 完整工业级 allocator（如 jemalloc/tcmalloc）
- 无锁结构
- 自动内存回收与后台清理
- 高对齐请求支持

✅ 实现边界清晰：

- 只针对小对象优化
- 可控并发优化
- 可测试可验证

------

## 11 学习与面试价值（Why This Project）

📌 掌握 C++ 内存管理机制
📌 理解 allocator 内部实现
📌 实践 lock + TLS 并发
📌 能写 benchmark 并分析性能
📌 可直接产出简历可量化成果
