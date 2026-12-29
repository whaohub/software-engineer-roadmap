#include "frame_consumer.hpp"
#include <functional>
#include <iostream>
#include <mutex>
#include <ostream>

namespace vision_pilot {
namespace video_decoder {

FrameConsumer::FrameConsumer() {
  start = true;
  consumer_thread =
      std::make_unique<std::thread>(&FrameConsumer::FrameConsume, this);
}
FrameConsumer::~FrameConsumer() {
  {
    std::unique_lock<std::mutex> lock(frame_queue_mutex);
    start = false;
  }
  frame_queue_cv.notify_all();
  if (consumer_thread && consumer_thread->joinable()) {
    consumer_thread->join();
  }
}

void FrameConsumer::EnqueueFrame(const VideoFrame &frame) {
  {
    std::lock_guard<std::mutex> lock(frame_queue_mutex);
    frame_queue.push(std::move(frame));
  }
  frame_queue_cv.notify_one();
}
void FrameConsumer::FrameConsume() {
  while (true) {
    VideoFrame frame{};
    {
      std::unique_lock<std::mutex> lock(frame_queue_mutex);
      frame_queue_cv.wait(lock,
                          [this] { return !frame_queue.empty() || !start; });
      if (!start && frame_queue.empty()) {
        break;
      }
      frame = std::move(frame_queue.front());
      frame_queue.pop();
    }
    std::cout << "Consumed a frame 10hz" << std::endl;
    // Additional frame processing logic can be added here
    // print frame result
    std::cout << "Frame ID: " << frame.frame_id << std::endl;
    std::cout << "Frame Timestamp: " << frame.timestamp << std::endl;
    std::cout << "Frame Width: " << frame.width << std::endl;
    std::cout << "Frame Height: " << frame.height << std::endl;
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
  }
}

} // namespace video_decoder
} // namespace vision_pilot