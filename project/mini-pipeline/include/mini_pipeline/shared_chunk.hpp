// mini-pipeline · M1：共享所有权的块句柄
//
// 约束（面试会追问）：
//   1) sizeof(mp::SharedChunk) <= 16  —— 句柄必须能塞进通道槽位
//   2) 拷贝/析构是引用计数操作，必须线程安全
//   3) 空句柄的所有操作安全
#pragma once

#include <cstddef>
#include <cstdint>

namespace mp {

class ChunkPool;

/// 定长块句柄：拷贝增引用，最后一个句柄析构时把块归还池。
class SharedChunk {
public:
  /// 空句柄（不持有任何块）
  SharedChunk() noexcept;
  SharedChunk(const SharedChunk &other) noexcept;
  SharedChunk &operator=(const SharedChunk &other) noexcept;
  SharedChunk(SharedChunk &&other) noexcept;
  SharedChunk &operator=(SharedChunk &&other) noexcept;
  ~SharedChunk();

  /// 块起始地址；空句柄返回 nullptr
  std::byte *data() const noexcept;
  std::size_t size() const noexcept;
  /// 当前引用数；空句柄为 0
  std::uint32_t use_count() const noexcept;
  /// 手动归还（等价于置空）
  void reset() noexcept;
  explicit operator bool() const noexcept;

private:
  SharedChunk(ChunkPool *, std::uint32_t index);
  friend class ChunkPool;
  // 控制块（引用计数数组）放在池侧，句柄只存归属与索引：
  // 16B = pool_ 8B + index_ 4B + 对齐 padding 4B
  ChunkPool *pool_ = nullptr;
  std::uint32_t index_ = 0;
};

} // namespace mp
