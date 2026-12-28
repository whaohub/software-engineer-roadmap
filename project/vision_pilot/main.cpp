#include "modules/video_decoder/video_decoder.hpp"
#include <cstdio>
#include <iostream>
#include <memory>
#include <stdexcept>
void DumpYuv(const vision_pilot::video_decoder::VideoFrame &frame) {
  std::unique_ptr<FILE, decltype(&std::fclose)> file(
      std::fopen("frame.yuv", "wb"), &std::fclose);
  if (!file) {
    throw std::runtime_error("Failed to open output file");
  }
  for (const auto &plane : frame.planes) {
    if (std::fwrite(plane.data.data(), 1, plane.data.size(), file.get()) !=
        plane.data.size()) {
      throw std::runtime_error("Failed to write YUV");
    }
  }
  if (std::fclose(file.release()) != 0) {
    throw std::runtime_error("Failed to close output file");
  }
}
int main(int argc, char **argv) {

  if (argc < 2) {
    std::cerr << "Usage: " << argv[0] << " <video_file>" << std::endl;
    return 1;
  }

  auto video_file = argv[1];

  try {
    vision_pilot::video_decoder::VideoDecoder decoder(video_file);

    int width = 0;
    int height = 0;
    std::size_t frame_count = 0;
    while (auto frame = decoder.DecodeNextFrame()) {
      if ((frame->format != AV_PIX_FMT_YUV420P &&
           frame->format != AV_PIX_FMT_YUVJ420P) ||
          frame->planes.size() != 3 || frame->width <= 0 ||
          frame->height <= 0) {
        throw std::runtime_error("Expected 8-bit YUV420 planar video");
      }
      if (frame_count == 0) {
        width = frame->width;
        height = frame->height;
      } else if (frame->width != width || frame->height != height) {
        throw std::runtime_error("Video dimensions changed");
      }
      ++frame_count;
    }
    if (frame_count == 0) {
      throw std::runtime_error("No video frame decoded");
    }
  } catch (const std::exception &e) {
    std::cerr << "Error decoding video: " << e.what() << std::endl;
    return 1;
  }

  return 0;
}