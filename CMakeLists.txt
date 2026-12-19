cmake_minimum_required(VERSION 3.16)

project(HuffmanCompressor LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 构建主程序
add_executable(huffman
    "src/main.cpp"
    "src/file_compressor.cpp"
    "src/huffman_tree.cpp"
    "include/constants.h"
    "include/file_compressor.h"
    "include/huffman_node.h"
    "include/huffman_tree.h"
)

target_include_directories(huffman PRIVATE include)

# 构建测试程序
add_executable(test_huffman_tree
    "test/test_huffman_tree.cpp"
    "src/huffman_tree.cpp"
)

target_include_directories(test_huffman_tree PRIVATE include)