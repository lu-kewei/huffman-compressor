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
};

}