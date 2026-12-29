#pragma once

#include "common/common_types.hpp"
#include <atomic>
#include <condition_variable>
#include <mutex>
#include <queue>
#include <thread>
namespace vision_pilot {
namespace video_decoder {
class FrameConsumer {
public:
  FrameConsumer();
  ~FrameConsumer();
  void EnqueueFrame(const VideoFrame &frame);
private:
  void FrameConsume();

private:
  std::unique_ptr<std::thread> consumer_thread;
  std::mutex frame_queue_mutex;
  std::condition_variable frame_queue_cv;
  std::queue<VideoFrame> frame_queue;
  bool start = false;
};

} // namespace video_decoder
} // namespace vision_pilot