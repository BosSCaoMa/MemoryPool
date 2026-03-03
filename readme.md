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
✅ 通过 benchmark 与系统分配器对比，展示性能提升

📌 **阶段策略**：

- **当前阶段（V1）优先交付**：核心池 + 并发 + 测试 + benchmark
- **下一阶段（V2+）再补充**：STL Allocator 全量兼容、无锁化、后台回收、平台特化优化

------

## 4 关键技术栈（Key Technologies）

| 技术                     | 说明                      |
| ------------------------ | ------------------------- |
| C++17/20                 | 项目语言标准              |
| Slab/Chunk + Size Class  | 固定尺寸分级小块管理      |
| Intrusive Free List      | 空闲块链表 O(1) 分配/释放 |
| Thread-Local Cache (TLS) | 每线程缓存减少全局锁      |
| 分段锁                   | 并发保护                  |
| Benchmark & Unit Testing | 性能验证与正确性验证      |

> 备注：`STL Allocator` 作为下一阶段增强项，不作为当前阶段必做交付。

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

### 6.1 模块分层（直观版）

从调用路径看，AuroraPool 可以分成 4 层：

1. **接口层（对业务暴露）**
  - `MemoryPool`：统一入口，提供 `Allocate/Deallocate/Create/Destroy`。
  - （V2+）`AllocatorAdapter`：让 STL 容器可复用内存池。

2. **线程本地层（热点路径）**
  - `ThreadLocalCache`：每线程维护本地空闲块，优先在本线程 O(1) 分配/释放。
  - 目标：减少跨线程共享结构访问，降低锁竞争。

3. **全局协调层（跨线程共享）**
  - `GlobalPool`：按 size class 管理全局中心池，提供批量 `fetch/return`。
  - `SlabAllocator`：负责 slab 生命周期与块切分。
  - `FreeList`：维护空闲块链表（intrusive，O(1) push/pop）。

4. **规则与验证层（支撑能力）**
  - `SizeClass`：`size -> class` 映射、对齐策略、批量参数。
  - `Tests & Benchmark`：正确性、并发稳定性、性能对比。

### 6.2 架构图（请求路径）

```mermaid
flowchart TD
   A[业务代码] --> B[MemoryPool API]
   B --> C{size <= 8KB ?}
   C -- 否 --> Z[系统分配器 new/delete]
   C -- 是 --> D[ThreadLocalCache]

   D --> E{本地缓存是否命中}
  E -- 命中 --> F[直接返回/回收 O(1)]
   E -- 未命中 --> G[GlobalPool 批量获取/归还]

   G --> H[SlabAllocator]
   H --> I[FreeList]
   H --> J[Slab Chunk]
   K[SizeClass] --> D
   K --> G
```

### 6.3 一次分配/释放是怎么走的

- **分配（小对象）**：`MemoryPool` -> `ThreadLocalCache` 命中则直接返回；未命中时向 `GlobalPool` 批量领取，再回填本地。
- **释放（小对象）**：优先归还到当前线程 `ThreadLocalCache`；超过阈值再批量返还 `GlobalPool`。
- **大对象**：直接旁路系统分配器，不进入池内路径。

### 6.4 当前阶段与后续阶段边界

- **当前 V1 必做**：`MemoryPool`、`ThreadLocalCache`、`GlobalPool`、`SlabAllocator`、`FreeList`、`SizeClass`、`Tests & Benchmark`。
- **后续 V2+ 增强**：`AllocatorAdapter` 全量兼容、无锁化、后台回收、平台特化优化。

------

## 7 项目里程碑（Milestones）

| 版本                   | 目标                                                         | 时间 |
| ---------------------- | ------------------------------------------------------------ | ---- |
| **V0 – 核心池**        | Slab + Size Class + FreeList                                 | 3 天 |
| **V1 – 并发与验证**    | Thread Local Cache + 分段锁 + 单测/并发测试                 | 4 天 |
| **V1.5 – Benchmark**   | 压测与性能报告（对比系统分配器）                             | 1 天 |
| **V2 – 功能增强（可选）** | AllocatorAdapter（先做 vector 场景）                         | 2 天 |
| **V3 – 高阶优化（后续）** | 无锁化改造 / 后台回收与复杂生命周期 / 平台特化优化（NUMA 等） | 视资源安排 |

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
相比默认分配器提升 40% 吞吐；并通过 benchmark 输出可复现性能结论。
```

------

## 10 风险与简化策略（Risk & Scope Control）

❌ 不实现：

- 完整工业级 allocator（如 jemalloc/tcmalloc）
- AllocatorAdapter 全量兼容（阶段延期）
- 无锁化改造（阶段延期）
- 后台回收 / 复杂生命周期管理（阶段延期）
- 过度平台优化（NUMA/hugepage/绑核等，阶段延期）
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

------

## 12 实现步骤（Implementation Plan, Updated）

### Step 1. 工程初始化与接口冻结

- 建立目录结构：`include/`、`src/`、`test/`、`benchmark/`
- 定义统一接口：`allocate(size_t)`、`deallocate(void*, size_t)`
- 明确边界：`<= 8KB` 走内存池，`> 8KB` 旁路系统分配器

**产出**：可编译工程骨架 + API 头文件

### Step 2. 实现 SizeClass 映射（M1）

- 完成 `size -> class` 映射与对齐规则
- 输出 class 参数：块大小、批量拉取大小、单 slab 容量

**产出**：映射模块 + 边界单测（0、1、8、9、8192、8193）

### Step 3. 实现 FreeList + Slab（M2/M3）

- 实现 intrusive free list（O(1) push/pop）
- 支持按 class 切分 slab 并挂接到 free list

**产出**：单线程稳定分配/释放 + 基础正确性测试

### Step 4. 实现 GlobalPool（M5）

- 管理每个 class 的全局中心池
- 使用分段锁保护 class 级共享状态
- 提供批量接口：`fetchBatch` / `returnBatch`

**产出**：全局池可稳定服务多线程请求

### Step 5. 实现 ThreadLocalCache（M4）

- 每线程维护 per-class 本地缓存
- 本地不足时批量向全局领取；超阈值时批量归还

**产出**：显著降低锁竞争，形成核心性能路径

### Step 6. 测试与稳定性验证（M7）

- 单元测试：功能正确性与边界
- 并发测试：多线程随机分配/释放
- 工具链校验：`ASan` / `TSan`（按环境启用）

**产出**：可复现的稳定性报告

### Step 7. Benchmark 与结果沉淀（M7）

- 对比系统分配器：吞吐、延迟（可选 P50/P99）、线程扩展性
- 分场景测试：小对象高频、混合对象、不同线程数

**产出**：性能表格 + 结论图表（用于 README/简历）

### Step 8. 文档交付与下一阶段规划

- 固化 README：设计、接口、测试、性能结果
- 明确下一阶段 backlog：
  1) AllocatorAdapter（先做 `vector`）
  2) 无锁化实验
  3) 后台回收机制
  4) 平台特化优化

**产出**：可展示、可复现、可扩展的项目版本（V1）

------

## 13 当前实现状态（Code Status）

✅ 已完成（V1 可交付）：

- `SizeClass`：`8 ~ 8192` 的 size class 映射与 batch 参数
- `FreeList`：intrusive free list，支持批量 push/pop
- `SlabAllocator`：按 class 申请 slab 并切分块
- `GlobalPool`：每 class 全局中心池
- `ThreadLocalCache`：每线程缓存 + 批量领取/归还
- `MemoryPool`：统一接口 `Allocate/Deallocate/Create/Destroy`
- `test`：基础正确性 + 大对象旁路 + 多线程压力测试
- `benchmark`：与系统分配器吞吐对比

📌 延后到下一阶段（V2+/V3）：

- `AllocatorAdapter` 全量兼容
- 无锁化改造
- 后台回收/复杂生命周期管理
- 平台特化优化（NUMA/hugepage/绑核）

------

## 14 快速上手（Quick Start）

### 14.1 编译（Release）

```bash
cmake -S . -B build-release -DCMAKE_BUILD_TYPE=Release
cmake --build build-release -j
```

### 14.2 运行测试

```bash
ctest --test-dir build-release --output-on-failure
```

### 14.3 运行基准测试

```bash
./build-release/aurora_benchmark
./build-release/aurora_benchmark 4 1000000 64
```

参数含义：

- 第 1 个参数：线程数
- 第 2 个参数：每线程迭代次数
- 第 3 个参数：对象大小（字节）

### 14.4 最新实测样例（Release, 64B）

> 环境不同会有波动，以下为当前机器一次实测结果：

| 线程数 | 系统分配器吞吐 | AuroraPool 吞吐 | Speedup |
| ------ | -------------- | --------------- | ------- |
| 1      | 67.31 Mops/s   | 98.04 Mops/s    | 1.46x   |
| 4      | 156.97 Mops/s  | 206.17 Mops/s   | 1.31x   |
| 8      | 153.17 Mops/s  | 201.85 Mops/s   | 1.32x   |

------

## 15 推荐源码阅读顺序

1. `include/aurora/MemoryPool.h`
2. `include/aurora/SizeClass.h` + `src/SizeClass.cpp`
3. `include/aurora/FreeList.h` + `src/FreeList.cpp`
4. `include/aurora/SlabAllocator.h` + `src/SlabAllocator.cpp`
5. `include/aurora/GlobalPool.h` + `src/GlobalPool.cpp`
6. `include/aurora/ThreadLocalCache.h` + `src/ThreadLocalCache.cpp`
7. `test/MemoryPoolTest.cpp`
8. `benchmark/Benchmark.cpp`

------

## 16 本轮性能优化复盘（面试可讲）

### 16.1 这次具体改了什么

本轮是一次 **热点路径微架构优化**，只改 `ThreadLocalCache` 本地快路径，不改整体架构：

1. 将 TLS 本地缓存从 `FreeList` 封装调用，改为更轻量的 thread-local intrusive 单链表操作（`PushOne/PopOne`）。
2. 在 `allocate/deallocate` 路径中增加最近一次 `size -> class` 映射缓存，减少重复映射计算。
3. 保持中心池不变：`GlobalPool + SlabAllocator + mutex` 机制原样保留，降低改动风险。

涉及文件：

- `include/aurora/ThreadLocalCache.h`
- `src/ThreadLocalCache.cpp`

### 16.2 为什么提升会这么明显

优化前，主要开销在“高频小对象”路径上的函数层次与分支判断；优化后把绝大多数请求压到线程本地 O(1) 指针操作，减少了每次分配/释放的指令数量：

- 更短的调用链（减少封装层开销）
- 更少的分支与状态判断
- 更低的 size class 计算频率
- 同时保持 TLS 批量领取/归还策略不变，避免频繁进入全局锁路径

### 16.3 结果对比（同一台机器样例）

`Release`、对象大小 `64B`、每线程 `500000` 次：

| 线程数 | 优化前 Speedup | 优化后 Speedup |
| ------ | -------------- | -------------- |
| 1      | 0.74x          | 1.46x          |
| 4      | 0.80x          | 1.31x          |
| 8      | 0.83x          | 1.32x          |

> 说明：benchmark 对 CPU、编译器、系统 allocator 实现较敏感，绝对值会波动，但趋势可复现。

### 16.4 面试建议话术

可重点表达三点：

- 我优先优化了 `ThreadLocalCache` 的热点快路径，而不是盲目上无锁。
- 我通过缩短调用链和减少重复计算，把小对象分配的常数项显著压低。
- 我保留了中心池与锁模型，先拿到“可验证性能收益 + 低风险改动”，再规划下一阶段高阶优化。

