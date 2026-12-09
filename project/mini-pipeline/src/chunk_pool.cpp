// mini-pipeline · M1 实现：定长块池
// 验收见 TASK.md：make test / test-asan / test-tsan 三条全绿（当前 39 用例）。
//
// 实现要点：
//   1. 池一次性分配连续内存；free list 存块索引（uint32），借还 O(1)
//   2. 引用计数数组放在池侧（atomic），句柄只存 pool_ + index_
//   3. free list 由 mutex_ 保护；统计计数用 relaxed 原子
#include "mini_pipeline/chunk_pool.hpp"

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <mutex>

namespace mp {

ChunkPool::ChunkPool(std::size_t block_size, std::uint32_t block_count)
    : block_size_(block_size), block_count_(block_count) {
  // 一次性分配；new[] 已满足 alignof(std::max_align_t)
  // free list 用「索引」而非「指针」，为阶段 C 的共享内存预留
  memory_ = new std::byte[block_size_ * block_count_];
  ref_counts_ = new std::atomic<std::uint32_t>[block_count]();

  free_idx_.reserve(block_count_);
  for (std::uint32_t i = 0; i < block_count_; ++i) {
    free_idx_.push_back(i);
  }
}

ChunkPool::~ChunkPool() {
  if (memory_)
    delete[] memory_;
  if (ref_counts_) {
    delete[] ref_counts_;
  }
}

SharedChunk ChunkPool::acquire() {
  std::lock_guard<std::mutex> lock_guard(mutex_);
  if (!free_idx_.empty()) {
    auto idx = free_idx_.back();
    free_idx_.pop_back();
    const std::uint32_t now =
        in_use_.fetch_add(1, std::memory_order_relaxed) + 1;

    peak_ = std::max(peak_.load(), now);

    return SharedChunk{this, idx};
  }
  return SharedChunk{};
}

void ChunkPool::release(std::uint32_t index) noexcept {
  std::lock_guard<std::mutex> lock_guard(mutex_);
  free_idx_.push_back(index);
  in_use_.fetch_sub(1, std::memory_order_relaxed);
}

std::size_t ChunkPool::block_size() const noexcept { return block_size_; }
std::uint32_t ChunkPool::capacity() const noexcept { return block_count_; }
ChunkPool::Stats ChunkPool::stats() const noexcept {
  return Stats{in_use_.load(), peak_.load(), block_count_};
}

ChunkPool &global_pool() {
  // 进程级单例；静态初始化/析构顺序的坑留给 M5
  static ChunkPool pool(1024, 256);
  return pool;
}

} // namespace mp
