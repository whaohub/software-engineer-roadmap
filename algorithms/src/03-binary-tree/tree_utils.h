// ============================================================
// 树与二叉树公共定义 —— tree_utils.h
// ============================================================
// TreeNode 放在全局命名空间，与 LeetCode 官方函数签名保持一致。
// 当前仅提供结点定义；构造、序列化与释放工具随测试同轮补充。
// ============================================================

#ifndef ALGORITHMS_BINARY_TREE_UTILS_H
#define ALGORITHMS_BINARY_TREE_UTILS_H

struct TreeNode {
  int val;
  TreeNode *left;
  TreeNode *right;
  TreeNode() : val(0), left(nullptr), right(nullptr) {}
  TreeNode(int x) : val(x), left(nullptr), right(nullptr) {}
  TreeNode(int x, TreeNode *left, TreeNode *right)
      : val(x), left(left), right(right) {}
};

#endif // ALGORITHMS_BINARY_TREE_UTILS_H
