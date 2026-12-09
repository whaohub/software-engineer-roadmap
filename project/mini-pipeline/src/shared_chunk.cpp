// mini-pipeline · M1：SharedChunk 实现
//
// 引用计数与空闲块管理都在 ChunkPool 侧，本文件只负责句柄的
// 拷贝/移动/析构语义（计数加减与归还）。
#include "mini_pipeline/shared_chunk.hpp"

#include "mini_pipeline/chunk_pool.hpp"

namespace mp {

SharedChunk::SharedChunk() noexcept = default;

SharedChunk::SharedChunk(const SharedChunk &other) noexcept
    : pool_(other.pool_), index_(other.index_) {
  if (other.pool_)
    pool_->ref_counts_[index_].fetch_add(1);
}

SharedChunk &SharedChunk::operator=(const SharedChunk &other) noexcept {
  if (this == &other)
    return *this;

  if (pool_ && pool_->ref_counts_[index_].fetch_sub(1) == 1) {
    pool_->release(index_);
  }

  pool_ = nullptr;
  index_ = 0;

  if (other.pool_) {
    pool_ = other.pool_;
    index_ = other.index_;
    pool_->ref_counts_[index_].fetch_add(1);
  }

  return *this;
}

SharedChunk::SharedChunk(SharedChunk &&other) noexcept
    : pool_(other.pool_), index_(other.index_) {
  other.pool_ = nullptr;
  other.index_ = 0;
}

SharedChunk &SharedChunk::operator=(SharedChunk &&other) noexcept {
  if (this == &other)
    return *this;
  if (pool_ && pool_->ref_counts_[index_].fetch_sub(1) == 1) {
    pool_->release(index_);
  }

  pool_ = nullptr;
  index_ = 0;

  if (other.pool_) {
    pool_ = other.pool_;
    index_ = other.index_;
    other.pool_ = nullptr;
    other.index_ = 0;
  }
  return *this;
}

SharedChunk::~SharedChunk() {
  if (pool_ && (pool_->ref_counts_[index_].fetch_sub(1) == 1)) {
    pool_->release(index_);
  }
}

std::byte *SharedChunk::data() const noexcept {
  if (pool_)
    return pool_->memory_ + index_ * pool_->block_size_;
  return nullptr;
}

std::size_t SharedChunk::size() const noexcept {
  return pool_ ? pool_->block_size_ : 0;
}

std::uint32_t SharedChunk::use_count() const noexcept {
  return pool_ ? pool_->ref_counts_[index_].load() : 0;
}

void SharedChunk::reset() noexcept {
  if (pool_) {
    if (pool_->ref_counts_[index_].fetch_sub(1) == 1) {
      pool_->release(index_);
    }
    pool_ = nullptr;
    index_ = 0;
  }
}

SharedChunk::operator bool() const noexcept { return pool_ != nullptr; }

SharedChunk::SharedChunk(ChunkPool *pool, std::uint32_t index)
    : pool_(pool), index_(index) {
  pool_->ref_counts_[index_].fetch_add(1);
}

} // namespace mp
