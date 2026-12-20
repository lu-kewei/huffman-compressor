#pragma once

#include <istream>

namespace huffman {

class BitReader {
public:
    explicit BitReader(std::istream& input);

    bool readBit(bool& bit);

private:
    std::istream& input_;
    unsigned char buffer_ = 0;
    int remaining_bits_ = 0;
};

}