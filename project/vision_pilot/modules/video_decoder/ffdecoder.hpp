#pragma once
#include <fstream>
extern "C" {
#include <libavcodec/avcodec.h>
}
#include "common/common_types.hpp"
#include "ffmpeg_deleters.hpp"
#include <filesystem>
namespace vision_pilot {
namespace video_decoder {
class FFDecoder {
public:
  FFDecoder();
  ~FFDecoder() = default;
  std::vector<VideoFrame> Decode(const char *buffer, std::size_t size);
  std::vector<VideoFrame> Flush();

private:
  void SendPacketAndReceiveFrames(AVPacket *packet,
                                  std::vector<VideoFrame> &frames);
  VideoFrame CopyFrame(const AVFrame &src);

private:
  using AVPacketPtr = std::unique_ptr<AVPacket, AVPacketDeleter>;
  using AVFramePtr = std::unique_ptr<AVFrame, AVFrameDeleter>;
  using AVCodecContextPtr =
      std::unique_ptr<AVCodecContext, AVCodecContextDeleter>;
  using AVParserContextPtr =
      std::unique_ptr<AVCodecParserContext, AVParserContextDeleter>;

  const AVCodec *codec_ = nullptr;
  AVCodecContextPtr codec_context_ = nullptr;
  AVParserContextPtr parser_ = nullptr;
  AVFramePtr frame_ = nullptr;
  AVPacketPtr packet_ = nullptr;
};
} // namespace video_decoder
} // namespace vision_pilot