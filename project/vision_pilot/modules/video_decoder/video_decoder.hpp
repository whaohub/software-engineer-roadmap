#pragma once
#include "common/common_types.hpp"
#include "ffdecoder.hpp"
#include "video_file_reader.hpp"
#include <deque>
#include <filesystem>
#include <optional>

namespace vision_pilot {
namespace video_decoder {

class VideoDecoder {
public:
  explicit VideoDecoder(const std::filesystem::path &path);

  std::optional<VideoFrame> DecodeNextFrame();

private:
  static constexpr std::size_t kReadChunkSize = 4096;
  FFDecoder ffdecoder_;
  VideoFileReader reader_;
  std::vector<char> buffer_;
  std::deque<VideoFrame> frame_queue_;
  bool is_finished=false;
};
} // namespace video_decoder
} // namespace vision_pilot