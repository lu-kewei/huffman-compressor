#pragma once

#include <array>
#include <cstdint>
#include <string>

#include "constants.h"

namespace huffman {

class FileCompressor {
public:

    static std::array<std::uint64_t, BYTE_VALUE_COUNT>
           countFrequency(const std::string& file_path);
    static void compress(const std::string& input_path,
                     const std::string& output_path);
    static void decompress(const std::string& input_path,
        const std::string& output_path);
};

}