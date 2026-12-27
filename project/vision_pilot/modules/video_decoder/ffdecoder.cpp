#include "ffdecoder.hpp"

namespace vision_pilot {
namespace video_decoder {
  FFDecoder::FFDecoder(const std::filesystem::path &path) {
   
    codec_ = avcodec_find_decoder(AV_CODEC_ID_HEVC); // Example for HEVC codec
    if (!codec_) {
      throw std::runtime_error("Codec not found");
    }
    parser_ = av_parser_init(codec_->id);
    if (!parser_) {
      throw std::runtime_error("Parser not found");
    }
    c_ = avcodec_alloc_context3(codec_);
    if (!c_) {
      throw std::runtime_error("Could not allocate codec context");
    }
    frame_ = av_frame_alloc();
    if (!frame_) {
      throw std::runtime_error("Could not allocate frame");
    }

    pkt_ = av_packet_alloc();
    if (!pkt_) {
      throw std::runtime_error("Could not allocate packet");
    }

    if (avcodec_open2(c_, codec_, nullptr) < 0) {
      throw std::runtime_error("Could not open codec");
    }

  }

  FFDecoder::~FFDecoder() {
    if (pkt_) {
      av_packet_free(&pkt_);
    }
    if (frame_) {
      av_frame_free(&frame_);
    }
    if (c_) {
      avcodec_free_context(&c_);
    }
    if (parser_) {
      av_parser_close(parser_);
    }
  }
}}