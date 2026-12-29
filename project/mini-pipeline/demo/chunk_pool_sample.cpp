#include "mini_pipeline/chunk_pool.hpp"
#include "mini_pipeline/shared_chunk.hpp"

//内存池是为某种数据流服务的，而不是为了管理内存而管理内存
//如何利用 ChunkPool 实现一个生产者与多个消费者之间的零拷贝数据传递？
int main() {
  mp::ChunkPool pool(1024, 64); // 1024 bytes total, 64 bytes per chunk
  mp::SharedChunk chunk = pool.acquire();
  auto data = chunk.data();
  data[0] = std::byte{0}; // 示例操作：写入第一个字节
  
  return 0;
}