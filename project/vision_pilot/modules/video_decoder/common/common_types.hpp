#pragma once

#include <cstdint>
#include <vector>
namespace vision_pilot {
namespace video_decoder {
struct VideoPlane {
  std::vector<uint8_t> data;
  int stride = 0; // 每行字节数（紧凑排列，无对齐填充）
};

struct VideoFrame {
  int width = 0;
  int height = 0;
  int format = -1; // 暂用 AVPixelFormat 值，后续可映射为项目枚举
  uint32_t frame_id = 0; // 帧 ID
  int64_t timestamp = 0; // 帧时间戳（微秒）
  std::vector<VideoPlane> planes;
};
} // namespace video_decoder

} // namespace vision_pilot