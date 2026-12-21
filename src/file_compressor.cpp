#include "file_compressor.h"

#include <array>
#include <cstdint>
#include <fstream>
#include <istream>
#include <filesystem>
#include <numeric>
#include <ostream>
#include <stdexcept>
#include <string>

#include "bit_reader.h"
#include "bit_writer.h"
#include "huffman_tree.h"

namespace huffman {

namespace {

void writeHeader(std::ostream& output, std::uint64_t original_size)
{
    std::array<unsigned char, 16> header{
        'H', 'U', 'F', 'F',  // 魔数
        1,                  // 版本号
        0,                  // 标志位
        0, 0                // 保留字节
    };

    // 采用小端序，低位字节在前，高位字节在后
    for (int i = 0; i < 8; ++i) {
        // 把uint64_t类型的数据用8个unsigned char存储
        header[8 + i] = static_cast<unsigned char>(
            (original_size >> (8 * i)) & 0xFF
            );
    }

    output.write(
        reinterpret_cast<const char*>(header.data()),
        header.size()
    );

    if (!output) {
        throw std::runtime_error("Failed to write file header");
    }
}

std::uint64_t readHeader(std::istream& input)
{
    std::array<unsigned char, 16> header{};

    input.read(
        reinterpret_cast<char*>(header.data()),
        header.size()
    );

    if (!input) {
        throw std::runtime_error("Failed to read file header");
    }

    // 检查魔数
    if (header[0] != 'H' || header[1] != 'U' ||
        header[2] != 'F' || header[3] != 'F') {
        throw std::runtime_error("Invalid file magic");
    }

    // 检查版本号
    if (header[4] != 1) {
        throw std::runtime_error("Unsupported file version");
    }

    // 检查标志位和保留字段
    if (header[5] != 0 || header[6] != 0 || header[7] != 0) {
        throw std::runtime_error("Unsupported header fields");
    }

    // 按小端字节序恢复原始文件大小
    std::uint64_t original_size = 0;

    for (int i = 0; i < 8; ++i) {
        original_size |=
            static_cast<std::uint64_t>(header[8 + i]) << (8 * i);
    }

    return original_size;
}

unsigned char decodeByte(BitReader& reader, const HuffmanNode* root)
{
    const HuffmanNode* node = root;
    bool bit;

    // 处理只有一种字节的情况，其编码规定为 0
    if (node->isleaf()) {
        if (!reader.readBit(bit) || bit) {
            throw std::runtime_error("Invalid compressed data");
        }

        return node->byte;
    }

    // 根据编码沿哈夫曼树向下查找
    while (!node->isleaf()) {
        if (!reader.readBit(bit)) {
            throw std::runtime_error("Incomplete compressed data");
        }

        if (bit) {
            node = node->right.get();
        }
        else {
            node = node->left.get();
        }
    }

    return node->byte;
}

}

std::array<std::uint64_t, BYTE_VALUE_COUNT>
FileCompressor::countFrequency(const std::string& file_path)
{
    std::ifstream file(file_path, std::ios::binary);
    if (!file.is_open()) {
        throw std::runtime_error("Failed to open file: " + file_path);
    }

    std::array<std::uint64_t, BYTE_VALUE_COUNT> frequencies{};

    char ch;
    while (file.get(ch)) {
        frequencies[static_cast<unsigned char>(ch)]++;
    }

    if (file.bad() || !file.eof()) {
        throw std::runtime_error("Failed to read file: " + file_path);
    }

    return frequencies;
}

void FileCompressor::compress(const std::string& input_path,
    const std::string& output_path)
{
    // 防止覆盖已有文件
    if (std::filesystem::exists(output_path)) {
        throw std::runtime_error("Output file already exists");
    }

    // 统计字节频率及原始文件大小
    auto frequencies = countFrequency(input_path);

    auto original_size = std::accumulate(
        frequencies.begin(), frequencies.end(),
        std::uint64_t{ 0 }
    );

    // 构建哈夫曼树及编码表
    HuffmanTree tree;
    tree.build(frequencies);

    auto codes = tree.generateCodeTable();

    // 打开输入文件和输出文件
    std::ifstream input(input_path, std::ios::binary);
    if (!input) {
        throw std::runtime_error("Failed to open input file");
    }

    std::ofstream output(output_path, std::ios::binary);
    if (!output) {
        throw std::runtime_error("Failed to open output file");
    }

    // 写入文件头
    writeHeader(output, original_size);

    // 序列化哈夫曼树
    BitWriter writer(output);
    tree.serialize(writer);

    // 将原始数据转换为哈夫曼编码
    std::uint64_t remaining = original_size;
    char ch;

    while (input.get(ch)) {
        const std::string& code = codes[static_cast<unsigned char>(ch)];

        if (remaining == 0 || code.empty()) {
            throw std::runtime_error("Input file changed");
        }

        writer.writeCode(code);
        --remaining;
    }

    if (input.bad() || !input.eof()) {
        throw std::runtime_error("Failed to read input file");
    }

    if (remaining != 0) {
        throw std::runtime_error("Input file changed");
    }

    // 补零并完成写入
    writer.padAndFlush();

    output.close();
    if (!output) {
        throw std::runtime_error("Failed to close output file");
    }
}

void FileCompressor::decompress(const std::string& input_path,
    const std::string& output_path)
{
    // 防止覆盖已有文件
    if (std::filesystem::exists(output_path)) {
        throw std::runtime_error("Output file already exists");
    }

    // 打开压缩文件
    std::ifstream input(input_path, std::ios::binary);
    if (!input) {
        throw std::runtime_error("Failed to open input file");
    }

    // 读取文件头
    auto original_size = readHeader(input);

    // 恢复哈夫曼树
    BitReader reader(input);

    HuffmanTree tree;
    tree.deserialize(reader);

    const HuffmanNode* root = tree.getRoot();

    // 检查树与原始文件大小是否一致
    if ((root == nullptr) != (original_size == 0)) {
        throw std::runtime_error("Invalid Huffman tree");
    }

    // 打开输出文件
    std::ofstream output(output_path, std::ios::binary);
    if (!output) {
        throw std::runtime_error("Failed to open output file");
    }

    // 逐个恢复原始字节
    for (std::uint64_t i = 0; i < original_size; ++i) {
        unsigned char byte = decodeByte(reader, root);

        output.put(static_cast<char>(byte));

        if (!output) {
            throw std::runtime_error("Failed to write byte");
        }
    }

    // 验证末尾填充位
    bool bit;
    int padding_count = 0;

    while (reader.readBit(bit)) {
        if (bit || ++padding_count > 7) {
            throw std::runtime_error("Invalid padding");
        }
    }

    output.close();

    if (!output) {
        throw std::runtime_error("Failed to close output file");
    }
}

}