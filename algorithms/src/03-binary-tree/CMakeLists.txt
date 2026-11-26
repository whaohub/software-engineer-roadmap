cmake_minimum_required(VERSION 3.14)
project(binary_tree)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_BUILD_TYPE Debug)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# BUILD_TEST_TARGET：只编译指定测试目标，空表示全部
# TEST_FILTER：由 ctest 运行时传给 gtest 的过滤模式
set(BUILD_TEST_TARGET "" CACHE STRING "Build only this test target (empty = all)")
set(TEST_FILTER "*" CACHE STRING "gtest filter pattern, e.g. 'TraversalTest.*'")
set(TOPIC_NAME "03-binary-tree")

# 一个源文件对应一种题目模式；当前只编译骨架，不做链接。
set(BINARY_TREE_SOURCES
  ${CMAKE_CURRENT_SOURCE_DIR}/01_traversal.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/02_recursive_properties.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/03_structure_path.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/04_construction.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/05_bst_ancestor.cpp
)

add_library(binary_tree_skeletons OBJECT ${BINARY_TREE_SOURCES})
target_include_directories(binary_tree_skeletons PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_options(binary_tree_skeletons PRIVATE
  $<$<CXX_COMPILER_ID:GNU,Clang,AppleClang>:-Wall;-Wextra>)

enable_testing()

function(add_single_test name src)
  if(NOT BUILD_TEST_TARGET OR BUILD_TEST_TARGET STREQUAL name)
    if(EXISTS ${src})
      add_executable(${name} ${src})
      target_link_libraries(${name} PRIVATE gtest_main gtest)
      target_include_directories(${name} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
      add_test(NAME ${name} COMMAND ${name} --gtest_filter=${TEST_FILTER})
    else()
      message(STATUS "${TOPIC_NAME}: 跳过 ${name}（源文件不存在: ${src}）")
    endif()
  endif()
endfunction()

file(GLOB BINARY_TREE_TESTS CONFIGURE_DEPENDS
  ${CMAKE_CURRENT_SOURCE_DIR}/tests/*_test.cpp)

if(BINARY_TREE_TESTS)
  # 与实现同轮补测试；骨架阶段没有测试源文件，不拉取 gtest。
  add_subdirectory(
    ${CMAKE_CURRENT_SOURCE_DIR}/../../../third_party
    ${CMAKE_BINARY_DIR}/third_party
  )

  foreach(test_src ${BINARY_TREE_TESTS})
    get_filename_component(test_name ${test_src} NAME_WE)
    add_single_test(${test_name} ${test_src})
  endforeach()
else()
  message(STATUS "${TOPIC_NAME}: tests/ 下暂无 *_test.cpp，仅构建骨架语法校验目标")
endif()
