#include <exception>
#include <iostream>

#include "constants.h"
#include "file_compressor.h"

int main(int argc, char* argv[])
{
    if (argc != 2) {
        std::cerr << "Usage: huffman <input_file>\n";
        return 1;
    }

    try {
        auto frequencies = huffman::FileCompressor::countFrequency(argv[1]);

        for (int i = 0; i < huffman::BYTE_VALUE_COUNT; ++i) {
            if (frequencies[i] > 0) {
                std::cout << i << ": " << frequencies[i] << '\n';
            }
        }
    }
    catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }

    return 0;
}