#include <cassert>
#include <iostream>
#include <sstream>

#include "bit_writer.h"

int main()
{
    std::ostringstream output;
    huffman::BitWriter writer(output);

    writer.writeCode("10110011101");
    writer.padAndFlush();

    std::string result = output.str();

    assert(result.size() == 2);
    assert(static_cast<unsigned char>(result[0]) == 0xB3);
    assert(static_cast<unsigned char>(result[1]) == 0xA0);

    std::cout << "All tests passed.\n";

    return 0;
}
