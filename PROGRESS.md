# PROGRESS — 进度与会话日志

> 每次收工在「会话日志」顶部追加一行（新的在最上面）。阶段状态在里程碑变化时更新。
> 计划详情见 [PLAN.md](./PLAN.md)；下一步见 [NEXT.md](./NEXT.md)。

## 阶段状态

| 阶段 | 周次 | 主题 | 状态 | 产物 |
|:--:|:--:|---|:--:|---|
| S0 | W1 | 仓库整顿 + 标准定稿 | ✅ 完成 | `AGENTS.md` `NEXT.md` `PROGRESS.md` `Makefile` `scripts/` `plans/` `interview/` `middleware/README.md` |
| A | W2-W6 | C++ 深水区（P1 M1 六单元 → P2 iceoryx → P3 二选一） | 🚧 进行中（5/6 单元；M1 功能完成，U6 与复盘待补） | `project/mini-pipeline/`（39 用例全绿；sizeof=16；ASan/UBSan、TSan 干净；probe RSS 6 MB） |
| B | W7-W11 | Linux 系统层 | 📋 未开始 | - |
| C | W12-W17 | 中间件 | 📋 未开始 | 目标：mini-ipc |
| D | W18-W22 | 性能与确定性 | 📋 未开始 | 目标：性能分析报告 |
| E | W23-W26 | 系统设计 + 面试冲刺 | 📋 未开始 | 目标：30 题 ✅ |

## 会话日志

| 日期 | 阶段 | 做了什么 | 产物 | 下一步 |
|---|---|---|---|---|
| 2026-12-14 | A | 为 M1 增加 `block_size=1/3/257/4097` 的多块起始地址对齐测试；测试已运行并暴露失败现象，暂不修实现 | `project/mini-pipeline/tests/chunk_pool_test.cpp` | 继续观察对齐测试现象；修复前不改实现 |
| 2026-12-08 | A | 搭 mini-pipeline 性能实验骨架 `bench/`（独立工程，复用主库，-O2 默认 Release，骨架含 layer0-5 插槽、编译屏障、noinline 隔离）；决策跳过 M1 性能欠账 N1（acquire≈34.5ns>30ns）与文档收尾，继续推进语义层 U6 对照 iceoryx | `project/mini-pipeline/bench/{CMakeLists.txt,bench_pool.cpp}` | U6：对照 iceoryx chunk_header / chunk_management / shared_chunk 写一页差异笔记（只读，不写码） |
| 2026-11-26 | A | 用户点名推进 algorithms/03：新建树与二叉树 5 类模式、24 道高频题骨架（25 个 TODO 入口，无算法实现），同步专题笔记、测试规划与总索引；GCC 9.4 `-Wall -Wextra` 构建零告警，`make check` 通过 | `algorithms/src/03-binary-tree/` `algorithms/docs/README.md` | 主线仍做 U6；算法侧后续实现 `01_traversal.cpp` + `traversal_test.cpp` |
| 2026-11-20 | A | M1 句柄与内存池收尾：修 `valid = empty` 幽灵引用（赋值后无条件置空）与 `stats()` 数据竞争（计数改 atomic）；补齐并发/生命周期用例至 39 个全绿；ASan/UBSan、TSan 干净；probe 通过（RSS 6 MB）；sizeof=16 | `project/mini-pipeline/{include,src,tests}` `.gitignore` | N1（acquire≈34.5 ns 未达 <30 ns）+ `docs/M1-*` 复盘 + U6 iceoryx 对照 |
| 2026-11-20 | A | 清理 `cpp/06-concurrency` demo 骨架（5 文档 + 10 桩 + 构建目录），README/CMake 还原至 HEAD，只保留 `demo_atomic`；改为遇问题再建 | `NEXT.md` `PROGRESS.md` | BufferPool 三处 P0（acquire 判空入锁、stats 无锁读、`valid=empty` 幽灵句柄） |
| 2026-11-13 | A | 计划收敛：P1 六单元 + P2 定向读 iceoryx + P3 二选一；砍 M3/M5；删除 4 份过期日计划；对齐 NEXT/PLAN/TASK | `NEXT.md` `plans/2026-11-13.md` | U1 池底层 + free list |
| 2026-11-09 | A | mini-pipeline 需求规格（R1-R16/N1-N6）+ 工业界对照；准入自测；Linux 前置与 `make probe`；修 `new-plan.sh` BSD date 与 bash 中文变量名两个 bug | `project/mini-pipeline/{REQUIREMENTS,PREREQ,LINUX-PREREQ}.md` `scripts/linux-probe.sh` `8b4500b 3152ee1` | M1 闸门（atomic + ADR-002） |
| 2026-11-09 | A | 链表：实现 `swapPairs`(LC24) + `isPalindrome`(LC234)，`03_reverse` TODO 5→1 | `03_reverse.cpp` `cf215d0` | 实现 `reverseListRecursive` |
| 2026-11-06 | A | 链表：实现 `reverseList`(LC206) + `reverseBetween`(LC92) | `03_reverse.cpp` `5ff698d` | 同上 |
| 2026-11-05 | A | `detectCycle`（Floyd）实现 → `two_pointers_test` 转绿；`cpp/04` 循环引用 demo（weak 版）可运行 | `02_two_pointers.cpp` `cpp/04/src/mini_shared_ptr.cpp` `3581abc` | demo 补三组对照 + `reverse_test` 转绿 |
| 2026-11-05 | S0 | 每日计划系统（`plans/`、`make plan`、`new-plan.sh`）与 IDE 入口 | `plans/` `Makefile` `scripts/new-plan.sh` `7fd3c87` | - |
| 2026-11-04 | S0 | 建立跨设备/跨 agent 操作层：工作契约、下一步指针、进度日志、三个脚本 | `AGENTS.md` `NEXT.md` `PROGRESS.md` `scripts/*.sh` | 跑通 linked-list 测试 |
| 2026-11-04 | S0 | 面试题库 checklist（6 板块 39 题）；中间件层骨架；清理构建产物跟踪 | `interview/README.md` `middleware/README.md` | - |
| 2026-11-02 | S0 | 学习规划定稿：五阶段（中间件 + 性能与确定性为主线，AUTOSAR 不在范围） | `PLAN.md` `README.md` | - |
