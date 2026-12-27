#pragma once
extern "C" {
#include <libavcodec/avcodec.h>
}
#include <filesystem>
namespace vision_pilot {
namespace video_decoder {
class FFDecoder {
public:
  FFDecoder(const std::filesystem::path &path);
  ~FFDecoder();

private:
  const AVCodec *codec_;
  AVCodecParserContext *parser_;
  AVCodecContext *c_ = NULL;
  AVFrame *frame_;
  AVPacket *pkt_;
  std::filesystem::path file_path_;
};
} // namespace video_decoder
} // namespace vision_pilot