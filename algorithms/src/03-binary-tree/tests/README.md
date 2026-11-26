# 树与二叉树测试规划

> 当前没有 `*_test.cpp`，所有算法入口仍为 TODO。
> 实现某个模式时，必须在同轮新增对应测试并跑绿；不要把骨架的零值返回当作有效结果。

## 计划文件

| 未来测试文件 | 被测源文件 | 覆盖题目 |
|:-------------|:-----------|:---------|
| `traversal_test.cpp` | `../01_traversal.cpp` | LC 144 / 94 / 145 / 102 / 199 |
| `recursive_properties_test.cpp` | `../02_recursive_properties.cpp` | LC 104 / 111 / 110 / 543 / 112 |
| `structure_path_test.cpp` | `../03_structure_path.cpp` | LC 100 / 572 / 101 / 226 / 257 |
| `construction_test.cpp` | `../04_construction.cpp` | LC 105 / 106 / 108 / 297 |
| `bst_ancestor_test.cpp` | `../05_bst_ancestor.cpp` | LC 98 / 230 / 450 / 235 / 236 |

## 命名与注册

```text
tests/<target>_test.cpp → 可执行目标 <target>_test
```

- 直接 `#include "../NN_pattern.cpp"`，不额外拆被测头文件。
- `CMakeLists.txt` 自动扫描 `tests/*_test.cpp`，新增后重新 configure 即可。
- TEST 组名用函数名首字母大写的 PascalCase + `Test`，用例名描述场景。

## 每个函数的覆盖矩阵

1. **常规**：至少两个用例，包含题面样例。
2. **边界**：空树（若约束允许）、单结点、只有左子树、只有右子树。
3. **易错**：按题目陷阱设计，例如最小深度的单侧链、BST 的重复值、LCA 的祖先即目标。
4. **规模**：链式树与平衡树各至少一类；实现声称 O(n) 时用大规模输入检查未退化为重复扫描。
5. **所有权**：原地修改、创建新树、删除结点分别注明释放责任；禁止重复释放共享子树。

## 专题专属用例

| 题目 | 必须覆盖的陷阱 |
|:-----|:---------------|
| LC 111 | 根只有一侧子树，最近叶子不在缺失侧 |
| LC 543 | 最长路径不经过整棵树的根 |
| LC 112 / 257 | 非叶结点路径和命中但不能结束；左右单侧路径 |
| LC 100 / 101 / 572 | 值相同但结构不同；一空一非空；子树必须含全部后代 |
| LC 105 / 106 | 左斜树、右斜树，验证区间切分与构造顺序 |
| LC 297 | 空树、负值、非完全二叉树的空子树标记 |
| LC 98 | 非法相等值、INT_MIN/INT_MAX、远层祖先值域被破坏 |
| LC 235 / 236 | p 是 q 的祖先；目标分处左右子树 |
| LC 450 | 删除叶子、单子树根、双子树根、删除不存在的 key |

## 运行

```bash
cd algorithms/src/03-binary-tree
cmake -S . -B build && cmake --build build -j8
ctest --test-dir build --output-on-failure

# 单个测试目标 / 单个 TEST 组
cmake -S . -B build -DBUILD_TEST_TARGET=traversal_test
cmake --build build
./build/traversal_test --gtest_filter='LevelOrderTest.*'
```
