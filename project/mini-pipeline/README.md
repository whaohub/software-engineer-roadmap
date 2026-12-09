# mini-pipeline

面向 C++ 专题的**实战项目**：从单进程块池演化到跨进程 pub-sub 的共享内存消息通路。

- 需求规格（R1-R16 功能 / N1-N6 指标 / 真实系统对照）：**[REQUIREMENTS.md](./REQUIREMENTS.md)**
- 任务书（里程碑、内置的坑、动手顺序）：**[TASK.md](./TASK.md)**
- 当前进度：**M1 已完成，P2 定向读 iceoryx 进行中** → 见 [../../NEXT.md](../../NEXT.md)

## 快速开始

```bash
# 从仓库根目录
make test DIR=project/mini-pipeline        # 单测（39 个用例，应全绿）
make test-asan DIR=project/mini-pipeline   # ASan + UBSan
make test-tsan DIR=project/mini-pipeline   # TSan（数据竞争）
make probe DIR=project/mini-pipeline       # Linux 侧验收（需 Linux/容器，mac 会给 docker 命令）

# 或者直接 cmake
cmake -S project/mini-pipeline -B project/mini-pipeline/build \
  -DFETCHCONTENT_SOURCE_DIR_GOOGLETEST=$PWD/algorithms/src/01-array-string/build/_deps/googletest-src
cmake --build project/mini-pipeline/build -j8
cd project/mini-pipeline/build && ctest --output-on-failure
```

## 结构

```
project/mini-pipeline/
├── REQUIREMENTS.md               需求规格（功能/非功能/工业界对照）
├── TASK.md                       任务书（5 个里程碑 + 内置的坑）
├── docs/                         M1 复盘等文档
├── scripts/linux-probe.sh        M1 的 Linux 侧验收（RSS / syscall / page-fault）
├── CMakeLists.txt
├── include/mini_pipeline/        对外头文件（接口契约）
├── src/                          实现（M1 已完成）
└── tests/                        gtest 用例（先写测试，再实现）
```

## M1 验收清单（缺一不可）

- [x] `sizeof(mp::SharedChunk) <= 16`（实测 16）
- [x] 单测 39 个用例全绿（普通 / ASan+UBSan / TSan 三套构建）
- [x] ASan/UBSan 干净（无 double free、无 use-after-free）
- [x] TSan 干净（引用计数与 free list 无线程竞争）
- [x] 8 线程 × 2 万次 acquire/release 后 `stats().in_use == 0`
- [x] `make probe` 通过（最大 RSS 达标、热路径无 brk/mmap）
- [ ] `docs/M1-句柄与内存池.md`：记录你踩的坑（现象 → 工具输出 → 根因 → 修复 → 数据）
