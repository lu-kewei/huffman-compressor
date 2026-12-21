cmake_minimum_required(VERSION 3.16)

project(HuffmanCompressor LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 核心静态库
add_library(huffman_core STATIC
    src/file_compressor.cpp
    src/huffman_tree.cpp
    src/bit_writer.cpp
    src/bit_reader.cpp
    src/directory_compressor.cpp
    src/huffman_archiver.cpp

    include/constants.h
    include/file_compressor.h
    include/huffman_node.h
    include/huffman_tree.h
    include/bit_writer.h
    include/bit_reader.h
    include/compressor.h
    include/directory_compressor.h
    include/huffman_archiver.h
)

target_include_directories(huffman_core PUBLIC include)

# 主程序
add_executable(huffman src/main.cpp)
target_link_libraries(huffman PRIVATE huffman_core)

# 哈夫曼树测试
add_executable(test_huffman_tree test/test_huffman_tree.cpp)
target_link_libraries(test_huffman_tree PRIVATE huffman_core)

# 位流写入测试
add_executable(test_bit_writer test/test_bit_writer.cpp)
target_link_libraries(test_bit_writer PRIVATE huffman_core)

# 位流读写联合测试
add_executable(test_bit_stream test/test_bit_stream.cpp)
target_link_libraries(test_bit_stream PRIVATE huffman_core)