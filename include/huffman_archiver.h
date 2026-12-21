#pragma once

#include <cstdint>
#include <string>

namespace huffman {

struct CompressionStats {
    std::uint64_t input_size;
    std::uint64_t output_size;
    double elapsed_seconds;
};

class HuffmanArchiver {
public:
    static CompressionStats compress(const std::string& input_path,
                                     const std::string& output_path);

    static CompressionStats decompress(const std::string& input_path,
                                       const std::string& output_path);
};

}
