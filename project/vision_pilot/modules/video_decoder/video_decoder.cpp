#include "video_decoder.hpp"
#include "common/common_types.hpp"
#include "ffdecoder.hpp"
#include <algorithm>
#include <cstddef>
#include <iostream>
#include <libavcodec/defs.h>
#include <optional>
#include <utility>

namespace vision_pilot {
namespace video_decoder {

VideoDecoder::VideoDecoder(const std::filesystem::path &path)
    : ffdecoder_(), reader_(path),
      buffer_(kReadChunkSize + AV_INPUT_BUFFER_PADDING_SIZE) {}

std::optional<VideoFrame> VideoDecoder::DecodeNextFrame() {
  while (frame_queue_.empty() && !is_finished) {

    const std::size_t n = reader_.ReadBytes(buffer_.data(), kReadChunkSize);
    std::vector<VideoFrame> frames;
    if (n == 0) {
      frames = ffdecoder_.Flush();
      is_finished = true;
    } else {
      std::fill_n(buffer_.data() + n, AV_INPUT_BUFFER_PADDING_SIZE, 0);
      frames = ffdecoder_.Decode(buffer_.data(), n);
    }

    for (auto &frame : frames) {
      frame_queue_.push_back(std::move(frame));
    }
  }
  if (frame_queue_.empty()) {
    return std::nullopt;
  }

  auto frame = std::move(frame_queue_.front());
  frame_queue_.pop_front();
  return frame;
}
} // namespace video_decoder
} // namespace vision_pilot