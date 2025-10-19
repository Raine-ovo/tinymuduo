# CMake 的最低版本要求
cmake_minimum_required(VERSION 3.20)

# 项目名称
project(mymuduo)

# mymuduo 最终编译为 so 动态库，设置动态库的路径
# 放在根目录的 lib 文件夹下
set(LIBRARY_OUTPUT_PATH ${PROJECT_SOURCE_DIR}/lib)

# 设置调试信息 以及启动 C++20 语言标准
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -g -std=c++20")

# 定义参与编译的源代码文件
# 把当前目录所有文件放到 SRC_LIST 这个变量中
aux_source_directory(. SRC_LIST)

# 编译生成动态库 mymuduo，放在 lib 文件夹下
add_library(mymuduo SHARED ${SRC_LIST})