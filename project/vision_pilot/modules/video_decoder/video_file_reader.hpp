#pragma once

#include <cstddef>
#include <filesystem>
#include <fstream>
namespace vision_pilot {
namespace video_decoder {

class VideoFileReader {
public:
  VideoFileReader(const std::filesystem::path &path);
  std::size_t ReadBytes(char *buffer, std::size_t size);
  ~VideoFileReader();

private:
  std::ifstream file_stream_;
};
} // namespace video_decoder

} // namespace vision_pilot