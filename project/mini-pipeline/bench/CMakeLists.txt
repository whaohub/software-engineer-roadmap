cmake_minimum_required(VERSION 3.14)
project(mp_bench CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# 性能实验独立于主工程：主工程 CMakeLists 里把构建类型写死为 Debug，
# 这里不跟随它，默认 Release；若命令行显式传 -DCMAKE_BUILD_TYPE 则以命令行为准。
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "构建类型" FORCE)
endif()

find_package(Threads REQUIRED)

# 直接复用主工程的实现与头文件，避免维护第二份构建配置
set(MP_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/..)

add_executable(bench_pool
  bench_pool.cpp
  ${MP_ROOT}/src/chunk_pool.cpp
  ${MP_ROOT}/src/shared_chunk.cpp)

target_include_directories(bench_pool PRIVATE ${MP_ROOT}/include)
target_link_libraries(bench_pool PRIVATE Threads::Threads)

# 显式带上 -O2：即使有人用 Debug 构建，也要保证测量对象是优化后的代码
target_compile_options(bench_pool PRIVATE
  $<$<CXX_COMPILER_ID:GNU,Clang,AppleClang>:-Wall;-Wextra;-Wpedantic;-O2;-g>)
