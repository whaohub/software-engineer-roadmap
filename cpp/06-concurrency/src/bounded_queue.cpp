#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <iostream>
#include <mutex>
#include <optional>
#include <queue>
#include <thread>
#include <vector>
template <typename T> class BoundedQueue {
public:
  explicit BoundedQueue(std::size_t cap) : capacity(cap) {}
  ~BoundedQueue() { Close(); }

  bool Push(T value) {
    {
      std::unique_lock<std::mutex> lock(mutex_);
      not_full_.wait(lock, [&] { return closed || queue.size() < capacity; });
      if (closed)
        return false;
      queue.push(std::move(value));
    }
    not_empty_.notify_one();
    return true;
  }

  std::optional<T> Pop() {
    std::optional<T> result;
    {
      std::unique_lock<std::mutex> lock(mutex_);
      not_empty_.wait(lock, [&] { return closed || !queue.empty(); });
      // 已关闭且已取空：没有腾出空位，无需通知生产者
      if (queue.empty()) {
        return std::nullopt;
      }
      result.emplace(std::move(queue.front()));
      queue.pop();
    }
    not_full_.notify_one();
    return result;
  }

  void Close() {
    {
      std::lock_guard<std::mutex> lock(mutex_);
      closed = true;
    }
    not_empty_.notify_all();
    not_full_.notify_all();
  }

private:
  size_t capacity;
  std::mutex mutex_;
  std::condition_variable not_empty_;
  std::condition_variable not_full_;
  bool closed = false;
  std::queue<T> queue;
};

bool TestSpsc() {
  BoundedQueue<int> bd(10);
  long long sum = 0;
  std::thread producer([&] {
    for (int i = 0; i < 100; ++i) {
      bd.Push(i);
    }
    bd.Close();
  });
  std::thread consumer([&] {
    while (auto v = bd.Pop()) {
      sum += *v;
    }
  });

  producer.join();
  consumer.join();
  std::cout << "[spsc] sum=" << sum << "\n";
  return sum == 4950;
}

// 元素编码为 producer_id * per_producer + seq，消费端据此还原来源与顺序
bool TestMpmc(int producers, int consumers, std::size_t capacity,
              int per_producer) {
  BoundedQueue<long long> bd(capacity);
  std::vector<long long> consumed_count(consumers, 0);
  std::vector<long long> consumed_sum(consumers, 0);
  std::vector<char> order_ok(consumers, 1);

  const auto begin = std::chrono::steady_clock::now();
  std::vector<std::thread> consumer_threads;
  for (int c = 0; c < consumers; ++c) {
    consumer_threads.emplace_back([&, c] {
      // 同一消费者看到的同一生产者序号必须严格递增（FIFO 性质）
      std::vector<long long> last_seq(producers, -1);
      while (auto v = bd.Pop()) {
        const int p = static_cast<int>(*v / per_producer);
        const long long seq = *v % per_producer;
        if (seq <= last_seq[p]) {
          order_ok[c] = 0;
        }
        last_seq[p] = seq;
        ++consumed_count[c];
        consumed_sum[c] += *v;
      }
    });
  }

  std::vector<std::thread> producer_threads;
  for (int p = 0; p < producers; ++p) {
    producer_threads.emplace_back([&, p] {
      for (int i = 0; i < per_producer; ++i) {
        bd.Push(static_cast<long long>(p) * per_producer + i);
      }
    });
  }

  for (auto &t : producer_threads) {
    t.join();
  }
  bd.Close();
  for (auto &t : consumer_threads) {
    t.join();
  }
  const auto elapsed = std::chrono::duration<double, std::milli>(
                           std::chrono::steady_clock::now() - begin)
                           .count();

  const long long total = static_cast<long long>(producers) * per_producer;
  const long long expected_sum = total * (total - 1) / 2;
  long long count = 0;
  long long sum = 0;
  bool order = true;
  for (int c = 0; c < consumers; ++c) {
    count += consumed_count[c];
    sum += consumed_sum[c];
    order = order && order_ok[c];
  }

  const bool ok = count == total && sum == expected_sum && order;
  std::cout << "[mpmc] P=" << producers << " C=" << consumers
            << " cap=" << capacity << " count=" << count << "/" << total
            << " sum=" << (sum == expected_sum ? "ok" : "BAD")
            << " order=" << (order ? "ok" : "BAD") << " time=" << elapsed
            << "ms " << (ok ? "PASS" : "FAIL") << "\n";
  return ok;
}

int main() {
  bool ok = TestSpsc();
  ok =
      TestMpmc(4, 4, 1, 100000) && ok; // 容量 1：最大化 not_full/not_empty 交替
  ok = TestMpmc(4, 4, 64, 100000) && ok; // 常规容量
  ok = TestMpmc(8, 2, 4, 50000) && ok; // 生产多于消费：压 not_full 等待
  ok = TestMpmc(2, 8, 4, 50000) && ok; // 消费多于生产：压 not_empty 等待
  return ok ? 0 : 1;
}