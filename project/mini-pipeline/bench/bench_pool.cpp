// mini-pipeline · N1 性能实验
//
// 构建与运行：
//   cmake -S project/mini-pipeline/bench -B project/mini-pipeline/bench/build
//   cmake --build project/mini-pipeline/bench/build -j8
//   ./project/mini-pipeline/bench/build/bench_pool [层号] [每轮迭代数]

#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace {

#if defined(__GNUC__) || defined(__clang__)
#define MP_NOINLINE __attribute__((noinline))
#else
#define MP_NOINLINE
#endif

// 编译屏障：让 sink 的累加对编译器可见，避免"测出来全是 0"的假数据
inline void keep(std::uint64_t &value) noexcept {
#if defined(__GNUC__) || defined(__clang__)
  __asm__ __volatile__("" : "+r"(value) : : "memory");
#endif
}

/// 每层的返回值。必须被上层消耗，否则循环可能被整体优化掉。
struct Sink {
  std::uint64_t value = 0;
};

// ── 分层插槽：数量与内容由你的实验设计决定，可任意增删 ──────────

MP_NOINLINE Sink layer0(std::uint64_t iters) {
  // TODO(你)：校准层。先只留循环与累加，确认测量框架自身的噪声可接受。
  (void)iters;
  return Sink{};
}

MP_NOINLINE Sink layer1(std::uint64_t iters) {
  // TODO(你)：只比 layer0 多一个动作。
  (void)iters;
  return Sink{};
}

MP_NOINLINE Sink layer2(std::uint64_t iters) {
  // TODO(你)：只比 layer1 多一个动作。
  (void)iters;
  return Sink{};
}

MP_NOINLINE Sink layer3(std::uint64_t iters) {
  // TODO(你)：只比 layer2 多一个动作。
  (void)iters;
  return Sink{};
}

MP_NOINLINE Sink layer4(std::uint64_t iters) {
  // TODO(你)：只比 layer3 多一个动作。
  (void)iters;
  return Sink{};
}

MP_NOINLINE Sink layer5(std::uint64_t iters) {
  // TODO(你)：最接近真实使用路径的一层。
  (void)iters;
  return Sink{};
}

// 按层号分发。新增层时同步这里。
MP_NOINLINE Sink run_layer(int layer, std::uint64_t iters) {
  switch (layer) {
  case 0:
    return layer0(iters);
  case 1:
    return layer1(iters);
  case 2:
    return layer2(iters);
  case 3:
    return layer3(iters);
  case 4:
    return layer4(iters);
  case 5:
    return layer5(iters);
  default:
    return Sink{};
  }
}

} // namespace

int main(int argc, char **argv) {
  const int layer = argc > 1 ? std::atoi(argv[1]) : 0;
  const std::uint64_t iters =
      argc > 2 ? std::strtoull(argv[2], nullptr, 10) : 1000;

  if (layer < 0 || layer > 5) {
    std::fprintf(stderr, "层号范围 0..5，收到 %d\n", layer);
    return 1;
  }

  // TODO(你)：预热、多轮重复、计时方式、统计口径（min / median / p99）、输出格式。
  // 当前只做占位调用，保证骨架可构建、可运行。
  Sink sink = run_layer(layer, iters);
  keep(sink.value);

  std::printf("layer=%d iters=%llu sink=%llu\n", layer,
              static_cast<unsigned long long>(iters),
              static_cast<unsigned long long>(sink.value));
  return 0;
}
