#include <exception>
#include <iomanip>
#include <iostream>
#include <string>

#include "huffman_archiver.h"

namespace {

void printUsage()
{
    std::cout
        << "Usage:\n"
        << "  huffman compress <input_file_or_directory> <archive>\n"
        << "  huffman decompress <archive> <output_file_or_directory>\n"
        << "  huffman --help\n";
}

void printStats(const huffman::CompressionStats& stats, bool compressing)
{
    std::cout << "Input size:  " << stats.input_size << " bytes\n"
              << "Output size: " << stats.output_size << " bytes\n"
              << std::fixed << std::setprecision(3)
              << "Elapsed:     " << stats.elapsed_seconds << " s\n";

    const auto original = compressing ? stats.input_size : stats.output_size;
    const auto archived = compressing ? stats.output_size : stats.input_size;

    if (original == 0) {
        std::cout << "Compression ratio: N/A (empty input)\n";
        return;
    }

    const double ratio = 100.0 * static_cast<double>(archived) /
                         static_cast<double>(original);

    std::cout << std::setprecision(2)
              << "Compression ratio (archive/original): " << ratio << "%\n"
              << "Space saved: " << 100.0 - ratio << "%\n";
}

}

int main(int argc, char* argv[])
{
    if (argc == 2 && std::string(argv[1]) == "--help") {
        printUsage();
        return 0;
    }

    if (argc != 4) {
        printUsage();
        return 1;
    }

    const std::string command = argv[1];

    try {
        if (command == "compress" || command == "c") {
            const auto stats = huffman::HuffmanArchiver::compress(argv[2], argv[3]);
            std::cout << "Compression completed.\n";
            printStats(stats, true);
        } else if (command == "decompress" || command == "d") {
            const auto stats = huffman::HuffmanArchiver::decompress(argv[2], argv[3]);
            std::cout << "Decompression completed.\n";
            printStats(stats, false);
        } else {
            std::cerr << "Unknown command: " << command << '\n';
            printUsage();
            return 1;
        }
    }
    catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }

    return 0;
}
