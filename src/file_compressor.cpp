#include "file_compressor.h"

#include <fstream>
#include <stdexcept>

namespace huffman {

std::array<std::uint64_t, FileCompressor::BYTE_VALUE_COUNT>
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

}