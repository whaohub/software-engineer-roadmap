// Demo 4 · 块地址对齐实验：对比"裸步长" vs "对齐后步长"
//
// 背景：ChunkPool 当前实现里 address(i) = base + i * block_size，
// 没有把 block_size 向上取整到 alignof(std::max_align_t)。
// gtest 已经让你看到了现象（余数非 0），这个 demo 让你自己把
// "为什么会偏""怎么修"做成可视化对比看，跑一次就能看见两条曲线的差别。
//
// 思考场景（先答完再写代码）：
//   1. operator new[] 返回的起始地址保证满足什么对齐？你怎么用代码验证
//      (base % alignof(std::max_align_t))？
//   2. 如果 block_size 本身不是 alignof(std::max_align_t) 的倍数，
//      "每一块的步长"应该用 block_size 还是用"向上取整后的 block_size"？
//      两者分配的总内存大小会不会不同？
//   3. 写一个 round_up(size, align) 函数：只允许 align 是 2 的幂，
//      用位运算还是取模实现？哪个更快、为什么？
//   4. print_comparison() 里分配 total_bytes 时，如果还是用
//      block_size * count（不取整），跑到最后几块会发生什么？
//   5. 跑一遍 block_size = {1, 3, 16, 17, 257, 4096, 4097}，
//      哪些值"天生对齐"，哪些值会产生偏移？偏移量和 block_size 有什么关系？
//
// Part 2（见文件下半部分）用 UBSan 的对齐检查把"有没有影响"从一串数字变成
// 可观测的运行时诊断——x86 上访问不对齐的地址不会崩，光看余数容易低估问题，
// UBSan 能在你真正"解引用"这个地址时告诉你它不满足哪种类型的对齐要求：
//   6. Part 2 里 AlignProbe 的 alignof 故意设成跟 kAlignment 一样大，
//      为什么要"凑一样"而不是随便用一个 double/int？
//   7. 为什么要通过 reinterpret_cast 解引用（哪怕只写 1 个字节），
//      而不是只做指针算术 + 取模？这两种检测方式本质区别是什么？
//
// 编译运行（Part 1，只看地址数字）：
//   g++ -std=c++17 -Wall -Wextra demo/mem_pool_demo4.cpp -o /tmp/mpd4 &&
//   /tmp/mpd4
//
// 编译运行（Part 2，必须加 -fsanitize=alignment 才能看到诊断信息，
// 默认不中断程序，方便一次看完所有诊断）：
//   g++ -std=c++17 -Wall -Wextra -fsanitize=undefined -fsanitize=alignment
//   demo/mem_pool_demo4.cpp -o /tmp/mpd4_ubsan && /tmp/mpd4_ubsan

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>

namespace align_demo {

constexpr std::size_t kAlignment = alignof(std::max_align_t);

// TODO(你)：把 size 向上取整到 align 的倍数（align 保证是 2 的幂）
// 提示：想清楚取整公式，再决定用位运算还是取模
std::size_t round_up(std::size_t size, std::size_t align) {
  return (size + align - 1) & ~(align - 1);
}

// 已实现：完全不取整，复现当前 ChunkPool 的真实行为
std::byte *raw_address(std::byte *base, std::uint32_t index,
                       std::size_t block_size) {
  return base + index * block_size;
}

// 依赖 round_up：步长先取整，再乘 index 得到第 index 块的起始地址
std::byte *aligned_address(std::byte *base, std::uint32_t index,
                           std::size_t block_size) {
  const std::size_t stride = round_up(block_size, kAlignment);
  return base + index * stride;
}

} // namespace align_demo

// 打印一张对比表：同一个 block_size，raw vs aligned 两种寻址方式
// 各打印 count 个块的地址、对 kAlignment 取模的余数
void print_comparison(std::size_t block_size, std::uint32_t count) {
  using namespace align_demo;

  // TODO(你)：total_bytes 该怎么算才不会让 aligned 版本越界？
  // （下面这行是一个明显不安全的 fallback，提醒自己这不是最终答案）
  std::size_t total_bytes = 0; // TODO
  auto stride = round_up(block_size, kAlignment);
  auto *base = new std::byte[total_bytes ? total_bytes : stride * count * 2];

  std::printf("\n=== block_size=%zu (alignment=%zu) ===\n", block_size,
              kAlignment);
  std::printf("%-6s %-18s %-8s %-18s %-10s\n", "index", "raw addr", "raw%16",
              "aligned addr", "aligned%16");
  for (std::uint32_t i = 0; i < count; ++i) {
    auto *ra = raw_address(base, i, block_size);
    auto *aa = aligned_address(base, i, block_size);
    std::printf("%-6u %-18p %-8zu %-18p %-10zu\n", i, (void *)ra,
                reinterpret_cast<std::uintptr_t>(ra) % kAlignment, (void *)aa,
                reinterpret_cast<std::uintptr_t>(aa) % kAlignment);
  }
  delete[] base;
}

// ═══════════════════════════════════════════════════════════════════════
// Part 2 · 用 UBSan 的对齐检查验证"访问不对齐地址"确实会被判定为问题
// ═══════════════════════════════════════════════════════════════════════

namespace align_demo {

// 对齐要求人为设成 kAlignment，这样 UBSan 报错里 "requires N byte
// alignment" 的 N 就直接等于 kAlignment，方便和上面的余数对照
struct alignas(kAlignment) AlignProbe {
  unsigned char bytes[kAlignment];
};

// TODO(你)：把 addr 转成 AlignProbe*，往里面写 1 个字节
// （哪怕只写 1 字节，只要类型是 AlignProbe，UBSan 就会检查整个对象的对齐）
void touch_as_probe(std::byte *addr) {
  AlignProbe *probe = reinterpret_cast<AlignProbe *>(addr);
  probe->bytes[0] = 1;
}

} // namespace align_demo

// 对某个 block_size，分别通过 raw_address / aligned_address 解引用一次，
// 对比 UBSan 的诊断输出有什么不同（必须用 -fsanitize=alignment 编译）
void verify_alignment_impact(std::size_t block_size) {
  using namespace align_demo;

  auto *base = new std::byte[block_size * 8];
  std::printf("\n=== 用 UBSan 验证 block_size=%zu 的对齐影响 ===\n",
              block_size);

  std::printf("-- 通过 raw_address(index=1) 解引用 --\n");
  touch_as_probe(raw_address(base, 1, block_size));

  std::printf("-- 通过 aligned_address(index=1) 解引用 --\n");
  touch_as_probe(aligned_address(base, 1, block_size));

  std::printf("（没看到 UBSan 报错 = 这次访问是对齐的；看到 'misaligned "
              "address ... requires %zu byte alignment' = 不对齐）\n",
              kAlignment);
  delete[] base;
}

int main() {
  const std::size_t sizes[] = {1, 3, 16, 17, 257, 4096, 4097};
  for (auto s : sizes) {
    print_comparison(s, 6);
  }
  std::printf("\n🎉 当 aligned%%16 那一列全部是 0 时，Part 1 才算跑通\n");

  verify_alignment_impact(3); // 3 不是 16 的倍数，最适合观察对齐影响

  return 0;
}
