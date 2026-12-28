#include "video_decoder.hpp"
#include "common/common_types.hpp"
#include "ffdecoder.hpp"
#include <cstddef>
#include <libavcodec/defs.h>

namespace vision_pilot {
namespace video_decoder {

VideoDecoder::VideoDecoder(const std::filesystem::path &path)
    : ffdecoder_(), reader_(path),
      buffer_(kReadChunkSize + AV_INPUT_BUFFER_PADDING_SIZE) {}

std::vector<VideoFrame> VideoDecoder::DecodeNextFrames() {
  const std::size_t n = reader_.ReadBytes(buffer_.data(), kReadChunkSize);

  auto frames = ffdecoder_.Decode(buffer_.data(), n);
  return frames;
}
} // namespace video_decoder
} // namespace vision_pilot