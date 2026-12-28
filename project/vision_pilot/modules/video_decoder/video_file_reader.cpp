#include "video_file_reader.hpp"
#include <cstddef>

namespace vision_pilot {
namespace video_decoder {

VideoFileReader::VideoFileReader(const std::filesystem::path &path) {
  file_stream_.open(path, std::ios::binary);
  if (!file_stream_) {
    throw std::runtime_error("Could not open file");
  }
}

VideoFileReader::~VideoFileReader() {
  if (file_stream_.is_open()) {
    file_stream_.close();
  }
}

std::size_t VideoFileReader::ReadBytes(char *buffer, std::size_t size) {
  file_stream_.read(buffer, static_cast<std::streamsize>(size));
  if (file_stream_.bad()) {
    throw std::runtime_error("Could not read bytes from file");
  }
  // 读到文件尾时，最后一块可能不足 size；返回 0 表示已到 EOF
  return static_cast<std::size_t>(file_stream_.gcount());
}

} // namespace video_decoder
} // namespace vision_pilot