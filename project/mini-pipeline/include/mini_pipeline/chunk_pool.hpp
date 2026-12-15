// mini-pipeline · M1：定长块池
// 目标见 TASK.md。此文件是对外接口契约，实现见 src/chunk_pool.cpp。
//
// 约束（面试会追问）：
//   1) 池构造时一次性分配，acquire 路径上不得再分配
//   2) 池耗尽的行为：返回空句柄
#pragma once

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <mutex>
#include <vector>

#include "mini_pipeline/shared_chunk.hpp"

namespace mp {
constexpr std::size_t kBlockAlignment = alignof(std::max_align_t);
/// 定长块池：构造时一次性分配 block_size * block_count 连续内存。
class ChunkPool {
public:
  struct Stats {
    std::uint32_t in_use = 0;   ///< 当前被借出的块数
    std::uint32_t peak = 0;     ///< 历史峰值
    std::uint32_t capacity = 0; ///< 总块数
  };

  ChunkPool(std::size_t block_size, std::uint32_t block_count);
  ~ChunkPool();

  ChunkPool(const ChunkPool &) = delete;
  ChunkPool &operator=(const ChunkPool &) = delete;

  /// 借一个块；池耗尽时返回空句柄（若你选择抛
  /// std::bad_alloc，改这里并更新文档）
  SharedChunk acquire();

  std::size_t block_size() const noexcept;
  std::uint32_t capacity() const noexcept;
  Stats stats() const noexcept;

private:
  friend class SharedChunk;
  void release(std::uint32_t index) noexcept;
  size_t align_up(size_t size, size_t alignment) const noexcept {
    return size + (alignment - size % alignment) % alignment;
  }

  std::size_t stride_ = 0;
  std::mutex mutex_;
  std::byte *memory_;
  std::atomic<std::uint32_t> *ref_counts_;
  std::vector<std::uint32_t> free_idx_;
  std::atomic<std::uint32_t> in_use_{0};
  std::atomic<std::uint32_t> peak_{0};

  std::size_t block_size_ = 0;
  std::uint32_t block_count_ = 0;
};

/// 进程级全局池（M5 会讨论这里的静态初始化顺序问题）
ChunkPool &global_pool();

} // namespace mp
