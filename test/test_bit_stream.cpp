#include <cassert>
#include <iostream>
#include <sstream>

#include "bit_writer.h"
#include "bit_reader.h"

int main()
{
    // 写入二进制位
    std::ostringstream output;
    huffman::BitWriter writer(output);

    writer.writeCode("10110011101");
    writer.padAndFlush();

    // 读取二进制位
    std::istringstream input(output.str());
    huffman::BitReader reader(input);

    std::string result;
    bool bit;

    while (reader.readBit(bit)) {
        result += bit ? '1' : '0';
    }

    assert(result == "1011001110100000");

    std::cout << "All tests passed.\n";

    return 0;
}