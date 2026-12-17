#pragma once

#include <array>
#include <cstdint>
#include <string>

namespace huffman {

class FileCompressor {
public:
    static constexpr int BYTE_VALUE_COUNT = 256;

    static std::array<std::uint64_t, BYTE_VALUE_COUNT>
           countFrequency(const std::string& file_path);
};

}