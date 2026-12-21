#pragma once

#include "compressor.h"

namespace huffman {

class DirectoryCompressor final : public Compressor {
public:
    void compress(const std::string& input_path,
                  const std::string& output_path) const override;

    void decompress(const std::string& input_path,
                    const std::string& output_path) const override;
};

}
