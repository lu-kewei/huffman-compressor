#pragma once

#include <string>

namespace huffman {

class Compressor {
public:
    virtual ~Compressor() = default;

    virtual void compress(const std::string& input_path,
                          const std::string& output_path) const = 0;

    virtual void decompress(const std::string& input_path,
                            const std::string& output_path) const = 0;
};

}
