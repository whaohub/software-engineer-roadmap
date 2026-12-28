#include "modules/video_decoder/video_decoder.hpp"
#include <iostream>
int main(int argc, char **argv) {

  if (argc < 2) {
    std::cerr << "Usage: " << argv[0] << " <video_file>" << std::endl;
    return 1;
  }

  auto video_file = argv[1];

  vision_pilot::video_decoder::VideoDecoder decoder(video_file);

  auto frames = decoder.DecodeNextFrames();

  // dump  5 frames to pgm images
  for (size_t i = 0; i < frames.size() && i < 5; ++i) {
    auto &frame = frames[i];
    std::string filename = "frame_" + std::to_string(i) + ".pgm";
    std::ofstream ofs(filename, std::ios::binary);
    ofs << "P5\n" << frame.width << " " << frame.height << "\n255\n";
    ofs.write(reinterpret_cast<const char *>(frame.planes.data()),
              frame.planes.size());
  }
  return 0;
}