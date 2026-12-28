#pragma once

extern "C" {
#include <libavcodec/avcodec.h>
}

namespace vision_pilot {
namespace video_decoder {
struct AVPacketDeleter {
  void operator()(AVPacket *pkt) const {
    if (pkt) {
      av_packet_free(&pkt);
    }
  }
};

struct AVFrameDeleter {
  void operator()(AVFrame *frame) const {
    if (frame) {
      av_frame_free(&frame);
    }
  }
};

struct AVCodecContextDeleter {
  void operator()(AVCodecContext *c) const {
    if (c) {
      avcodec_free_context(&c);
    }
  }
};

struct AVParserContextDeleter {
  void operator()(AVCodecParserContext *parser) const {
    if (parser) {
      av_parser_close(parser);
    }
  }
};
} // namespace video_decoder
} // namespace vision_pilot