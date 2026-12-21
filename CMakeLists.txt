cmake_minimum_required(VERSION 3.16)

project(HuffmanCompressor LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 构建主程序
add_executable(huffman
    "src/main.cpp"
    "src/file_compressor.cpp"
    "src/huffman_tree.cpp"
    "src/bit_writer.cpp"
    "src/bit_reader.cpp"
    "include/constants.h"
    "include/file_compressor.h"
    "include/huffman_node.h"
    "include/huffman_tree.h"
    "include/bit_writer.h"
    "include/bit_reader.h" 
)

target_include_directories(huffman PRIVATE include)

# 构建哈夫曼树测试程序
add_executable(test_huffman_tree
    "test/test_huffman_tree.cpp"
    "src/huffman_tree.cpp"
)

target_include_directories(test_huffman_tree PRIVATE include)

# 构建位写入器测试程序
add_executable(test_bit_writer
    test/test_bit_writer.cpp
    src/bit_writer.cpp
)

target_include_directories(test_bit_writer PRIVATE include)

# 构建位写入器和读入器测试程序
add_executable(test_bit_stream
    test/test_bit_stream.cpp
    src/bit_writer.cpp
    src/bit_reader.cpp
)

target_include_directories(test_bit_stream PRIVATE include)