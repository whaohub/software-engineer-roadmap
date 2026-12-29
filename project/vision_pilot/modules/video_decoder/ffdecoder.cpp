#include "ffdecoder.hpp"
#include <chrono>
#include <cstring>
#include <libavutil/frame.h>
extern "C" {
#include <libavcodec/avcodec.h>
#include <libavutil/imgutils.h>
}

namespace vision_pilot {
namespace video_decoder {
FFDecoder::FFDecoder() {
  codec_ = avcodec_find_decoder(AV_CODEC_ID_HEVC);
  if (!codec_) {
    throw std::runtime_error("Codec not found");
  }
  codec_context_.reset(avcodec_alloc_context3(codec_));
  if (!codec_context_) {
    throw std::runtime_error("Could not allocate codec context");
  }
  parser_.reset(av_parser_init(codec_->id));
  if (!parser_) {
    throw std::runtime_error("Could not allocate parser context");
  }

  frame_.reset(av_frame_alloc());
  if (!frame_) {
    throw std::runtime_error("Could not allocate frame");
  }
  packet_.reset(av_packet_alloc());
  if (!packet_) {
    throw std::runtime_error("Could not allocate packet");
  }

  if (avcodec_open2(codec_context_.get(), codec_, NULL) < 0) {
    throw std::runtime_error("Could not open codec");
  }
}

std::vector<VideoFrame> FFDecoder::Decode(const char *buffer,
                                          std::size_t size) {

  std::vector<VideoFrame> frames;
  while (size > 0) {
    /* use the parser to split the data into frames */
    auto used = av_parser_parse2(
        parser_.get(), codec_context_.get(), &packet_->data, &packet_->size,
        (const uint8_t *)buffer, size, AV_NOPTS_VALUE, AV_NOPTS_VALUE, 0);

    if (used < 0) {
      throw std::runtime_error("Error while parsing");
    }
    buffer += used;
    size -= used;

    if (packet_->size > 0) {
      SendPacketAndReceiveFrames(packet_.get(), frames);
    }
  }
  return frames;
}

void FFDecoder::SendPacketAndReceiveFrames(AVPacket *packet,
                                           std::vector<VideoFrame> &frames) {
  if (avcodec_send_packet(codec_context_.get(), packet) < 0) {
    throw std::runtime_error("Error sending packet to decoder");
  }
  while (true) {
    auto ret = avcodec_receive_frame(codec_context_.get(), frame_.get());
    if (ret == AVERROR(EAGAIN) || ret == AVERROR_EOF) {
      break;
    } else if (ret < 0) {
      throw std::runtime_error("Error receiving frame from decoder");
    }

    frames.push_back(CopyFrame(*frame_.get()));
    av_frame_unref(frame_.get());
  }
}

std::vector<VideoFrame> FFDecoder::Flush() {
  std::vector<VideoFrame> frames;

  // buf_size = 0：让 parser 输出最后一个不完整边界的包
  const int ret = av_parser_parse2(parser_.get(), codec_context_.get(),
                                   &packet_->data, &packet_->size, nullptr, 0,
                                   AV_NOPTS_VALUE, AV_NOPTS_VALUE, 0);
  if (ret < 0) {
    throw std::runtime_error("Error while flushing parser");
  }
  if (packet_->size > 0) {
    SendPacketAndReceiveFrames(packet_.get(), frames);
  }

  // nullptr：通知解码器输入结束，排空重排序缓存
  SendPacketAndReceiveFrames(nullptr, frames);
  return frames;
}
VideoFrame FFDecoder::CopyFrame(const AVFrame &src) {
  const auto format = static_cast<AVPixelFormat>(src.format);
  const AVPixFmtDescriptor *desc = av_pix_fmt_desc_get(format);
  const int plane_count = av_pix_fmt_count_planes(format);
  if (!desc || plane_count <= 0) {
    throw std::runtime_error("Unsupported pixel format");
  }

  static uint32_t next_frame_id = 0;
  VideoFrame dst;
  dst.width = src.width;
  dst.height = src.height;
  dst.format = src.format;
  dst.frame_id = static_cast<uint32_t>(next_frame_id++);
  dst.timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(
                      std::chrono::system_clock::now().time_since_epoch())
                      .count();
  dst.planes.reserve(static_cast<std::size_t>(plane_count));

  for (int i = 0; i < plane_count; ++i) {
    // 平面 1/2 是色度，行数按 log2_chroma_h 向上取整缩小
    const int shift = (i == 1 || i == 2) ? desc->log2_chroma_h : 0;
    const int rows = (src.height + (1 << shift) - 1) >> shift;
    const int row_bytes = av_image_get_linesize(format, src.width, i);
    if (row_bytes <= 0) {
      throw std::runtime_error("Invalid plane size");
    }

    VideoPlane plane;
    plane.stride = row_bytes;
    plane.data.resize(static_cast<std::size_t>(row_bytes) * rows);
    // 逐行复制有效像素，丢弃 FFmpeg 的行尾对齐填充
    av_image_copy_plane(plane.data.data(), row_bytes, src.data[i],
                        src.linesize[i], row_bytes, rows);
    dst.planes.push_back(std::move(plane));
  }
  return dst;
}

} // namespace video_decoder
} // namespace vision_pilot