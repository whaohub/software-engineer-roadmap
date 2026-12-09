# 实战项目：`mini-pipeline`（从单进程块池到跨进程 pub-sub）

> **为什么做这个**：`cpp/` 目录的 9 个专题是"知识点"，工程里它们是"同一坨代码的不同侧面"。
> 这个项目用**一个真实跑得起来的组件**把它们串起来：
> 一块共享内存池 → 一个引用计数句柄 → 一条有界队列（过载策略）→ 多订阅者 → 跨进程 pub-sub。
>
> **需求规格（做什么/怎么算通过）**：[REQUIREMENTS.md](./REQUIREMENTS.md)。
> **它是不是玩具**：内存管理与载荷零拷贝与 iceoryx / DPDK / Disruptor / Cyber RT / ROS 2 同源；
> 区别在通信模型，本项目从单进程队列演化到跨进程 pub-sub。
>
> **学习方式**：项目驱动。常见失败模式在下面列出，**遇到时对照**，不要求为了踩坑而踩坑。

> **2026-11-13 范围收敛（以此为准，与 [NEXT.md](../../NEXT.md) 一致）**
>
> | 里程碑 | 处理 |
> |---|---|
> | M1 块池与共享句柄 | **已完成**（2026-12-09 收尾，39 用例全绿） |
> | M2 队列与过载策略 | **下一步**：有界队列 + 拒绝/丢弃策略，默认不阻塞发布者 |
> | M3 多订阅者 | 一个 chunk 被多个订阅者持有，验证引用计数边界 |
> | M4 跨进程 pub-sub | 共享内存 + 偏移寻址 + 崩溃清理；与阶段 C 的 mini-ipc 合并 |
> | 取消与优雅关闭 | 横切能力，每个阶段都要成立，不单设里程碑 |
>
> 毕业标准：M1 用例全绿 + 能回答 4 个为什么（句柄为什么 ≤16B / 元数据为什么与数据区分置 / pub-sub 与 pipeline 对「满」的处理为何不同 / 进程崩溃后谁归还 chunk）。

---

## 1. 与 `cpp/` 目录的映射

| 里程碑 | 覆盖的 cpp/ 专题 | 你要写的核心机制 |
|:--:|---|---|
| **M1 块池与共享句柄** | 01 对象生命周期、02 内存管理、04 智能指针、05 STL 容器 | 定长块池（free list）、引用计数共享句柄（`<=16B`）、RAII 归还 |
| **M2 队列与过载策略** | 06 并发、09 现代特性 | 有界队列三实现（mutex / spin / SPSC ring）、过载策略、`atomic` 内存序 |
| **M3 多订阅者** | 04 智能指针、06 并发、09 现代特性 | topic → 每订阅者一条队列；一个 chunk 被多方持有时的引用计数 |
| **M4 跨进程 pub-sub** | 02 内存管理、08 编译链接、06 并发 | `shm_open`/`mmap`、偏移寻址、进程共享同步、崩溃清理 |
| **横切** | 01、06、09（`stop_token`） | 取消传播、看门狗超时、优雅关闭；每个阶段都要成立 |

> 每条至少交付：代码 + 测试 + **一个可复现的数据点**。复盘文档可选，不设固定格式。

## 2. 总目标（毕业标准）

> 指标编号与测量方法以 [REQUIREMENTS.md](./REQUIREMENTS.md) §5 为准（N1-N6）：Debug 构建的数字不采信。

1. `make test DIR=project/mini-pipeline` 全绿，且 `-fsanitize=address,undefined` 与 `=thread` 各跑一遍干净
2. 一条 3 阶段流水线：`读入 → 处理 → 输出`，处理 100 万条 1KB 消息，**端到端 p99 延迟与吞吐有数字**
3. `docs/` 里 5 篇问题复盘，每篇都有**工具输出**（ASan/TSan/perf/heaptrack 的原始片段）
4. 能在面试里 10 分钟讲完："为什么句柄只有 16 字节""为什么通道要三种实现""关闭顺序怎么定的"

---

## 3. M1 · 句柄与内存池（2 周，4h/周）

### 你要交付的 API

```cpp
namespace mp {
class ChunkPool;   // 定长块池：预分配 + free list

class SharedChunk {      // 句柄：拷贝增引用，最后一个析构归还池
 public:
  SharedChunk() noexcept;                       // 空句柄
  std::byte* data() const noexcept;
  std::size_t size() const noexcept;
  std::uint32_t use_count() const noexcept;
  void reset() noexcept;                   // 归还
  explicit operator bool() const noexcept;
};

ChunkPool& global_pool();                 // 单例，M5 讨论静态初始化顺序
}
```

### 硬性指标（不是"尽量"，是必须）

| 指标 | 要求 | 为什么 |
|---|:--:|---|
| `sizeof(mp::SharedChunk)` | **≤ 16** | 要能塞进通道的槽位，不然每来一条消息都要再分配 |
| `acquire()` 单线程 | 待论证（当前基线约 34.5 ns） | 先测本机基线，再按目标场景定阈值 |
| 多线程 8 线程并发 acquire/release | 无泄漏、无崩溃，`use_count` 正确 | 引用计数必须是原子的 |
| 池耗尽行为 | **明确定义**（返回空句柄 or 抛 `std::bad_alloc`），并有测试 | 工程里"静默返回野指针"是灾难 |

### 常见失败模式（遇到时对照，不要求刻意踩）

1. **双释放**：引用计数用 `int` 而不是 `atomic` → 8 线程压测下 `double free`
   → 定位：`-fsanitize=thread` 报告 data race；`-fsanitize=address` 报告 heap-use-after-free
2. **块归还竞态**：free list 用 `std::vector::push_back` 且不加锁 → 结构损坏
   → 定位：ASan 的 `container-overflow` / 随机崩溃；改用"索引 + 原子 CAS"或每线程独立缓存
3. **池与句柄的析构顺序**：全局池先于句柄析构（静态析构顺序）
   → 定位：退出时 crash；`cpp/08` 里要讲清 `atexit` 与 `__cxa_atexit` 的顺序
4. **句柄膨胀**：控制块放堆上会让 `sizeof(SharedChunk)` 超过 16
   → 可选方向：元数据外置到池侧数组（当前实现），或内联到块头；两条路各有代价，自行权衡

### 验收

```bash
make test DIR=project/mini-pipeline                 # 单测全绿
make test-asan DIR=project/mini-pipeline            # ASan+UBSan 干净
make test-tsan DIR=project/mini-pipeline            # TSan 无 data race
make probe DIR=project/mini-pipeline                # Linux 侧：RSS / brk-mmap / page-fault
```

### 起步：测试已写好（起步时是红的，现已全绿）

`tests/chunk_pool_test.cpp` 共 39 个用例（起步时 12 个，补全并发/生命周期边界后增至 39），覆盖：
句柄大小 ≤16 / acquire 计数 / copy-move 语义 / 归还后 `use_count==0` /
池耗尽语义 / 单线程 1e6 次无泄漏 / 8 线程压测 / 块数据不串味 / 对齐检查 / 空句柄安全 / 统计峰值。

**你的任务**：让它们变绿，并且**在 `docs/M1-句柄与内存池.md` 里记录你踩的坑**。

---

## 4. M2 · 队列与过载策略（2 周）

```cpp
template <class T>
class BoundedQueue {             // 有界、可关闭，满时按过载策略处理
 public:
  enum class Policy { Fail, DropOldest, DropNewest };  // 默认不阻塞发布者
  explicit BoundedQueue(std::size_t cap, Policy p);
  bool push(T v);                // false = 被策略拒绝或丢弃
  bool pop(T& out);              // false = 已关闭且空
  void close();
};
```

- 三种实现：`MutexQueue` / `SpinQueue` / `SpscRingQueue`，用 benchmark 对比**延迟分位**与**吞吐**
- 过载语义：pub-sub 下满时**不阻塞发布者**；阻塞模式只作为单进程过渡能力保留
- 常见失败模式：条件变量虚假唤醒与丢失唤醒（`notify` 在读之前）、`relaxed` 内存序导致元素乱序可见、
  统计计数器与队列索引**同一条 cache line** → false sharing（`perf c2c` 或自写微基准量化）
- 验收：三种实现的 p50/p99 与取舍理由

## 5. M3 · 多订阅者（1-2 周）

`Topic`：发布者写一次，N 个订阅者各持一个 `SharedChunk`。
- 核心问题：引用计数要覆盖全部订阅者，最后一个释放才归还；订阅者中途退出如何减引用
- 验收：1 发布者 + 3 订阅者用例，全部释放后 `in_use == 0`

## 6. M4 · 跨进程 pub-sub（2-3 周，与阶段 C 的 mini-ipc 合并）

共享内存段承载块区与元数据：`shm_open` + `mmap`，所有跨进程引用用偏移。
- 核心问题：替换进程私有 `std::mutex`、裸指针改偏移、进程崩溃后 chunk 回收
- 验收：两个进程能传递 chunk；杀掉一端后另一端能回收其持有的块

## 7. 取消与优雅关闭（横切，不单设里程碑）

按依赖顺序启动 → 运行 → `stop_token` → 排空在途 → 逐级 close → join。
- 常见失败模式：丢最后一条数据、join 顺序死锁、看门狗误杀慢阶段
- 验收：关闭时序可复述 + 在途数据计数为 0

---

## 8. 工具与命令

| 目的 | 命令 |
|---|---|
| 单测 | `make test DIR=project/mini-pipeline` |
| 内存/UB | `make test-asan DIR=project/mini-pipeline` |
| 数据竞争 | `make test-tsan DIR=project/mini-pipeline` |
| 泄漏 | `heaptrack ./build/chunk_pool_test`（Linux/容器内） |
| 性能 | `perf record -g ./build/bench && perf report` |
| 火焰图 | `perf script \| stackcollapse-perf.pl \| flamegraph.pl > f.svg` |

> macOS 上 ASan/UBSan/TSan 都可用；`heaptrack`/`perf` 需 Linux（容器或远端机，见 `scripts/bootstrap.sh`）。

## 9. 纪律（和 AGENTS.md 一致）

- 一次只推一个里程碑，**M1 没全绿不碰 M2**
- 每个坑必须留下"工具原始输出"片段，禁止写"我修好了"这种结论
- 代码与文档分开提交：`feat(pipeline): ...` / `docs(pipeline): ...`
- 不为了炫技加功能（网络、序列化、服务发现不在本项目范围）
