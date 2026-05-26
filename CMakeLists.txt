cmake_minimum_required(VERSION 3.10)
project(BrixGuard_Assistant C)

set(CMAKE_C_STANDARD 99)

# 1. 指定头文件搜索路径
include_directories(include)

# 2. 自动搜集 src 目录下的所有 .c 文件
file(GLOB SOURCES "src/*.c")

# 3. 声明生成的可执行程序目标
add_executable(BrixGuard_Assistant ${SOURCES})

# 4. 链接第三方网络库 libcurl（大模型通信核心依赖）
find_package(CURL REQUIRED)
target_link_libraries(BrixGuard_Assistant PRIVATE CURL::libcurl)