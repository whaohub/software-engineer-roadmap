cmake_minimum_required(VERSION 3.16)
project(vision_pilot LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_STANDARD 17)

find_package(PkgConfig REQUIRED)
pkg_check_modules(FFMPEG REQUIRED IMPORTED_TARGET libavcodec)

add_executable(vision_pilot main.cpp)
target_link_libraries(vision_pilot PRIVATE PkgConfig::FFMPEG)