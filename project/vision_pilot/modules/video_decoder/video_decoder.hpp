#pragma once
#include "common/common_types.hpp"
#include "ffdecoder.hpp"
#include "video_file_reader.hpp"
#include <filesystem>

namespace vision_pilot {
namespace video_decoder {

class VideoDecoder {
public:
  explicit VideoDecoder(const std::filesystem::path &path);

  std::vector<VideoFrame> DecodeNextFrames();

private:
  static constexpr std::size_t kReadChunkSize = 4096;
  FFDecoder ffdecoder_;
  VideoFileReader reader_;
  std::vector<char> buffer_;
};
} // namespace video_decoder
} // namespace vision_pilot