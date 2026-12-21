#include "huffman_archiver.h"

#include <array>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <limits>
#include <memory>
#include <stdexcept>

#include "compressor.h"
#include "directory_compressor.h"
#include "file_compressor.h"

namespace huffman {

namespace {

namespace fs = std::filesystem;

// Adapt the existing static FileCompressor API to the common interface.
class FileCompressionAdapter final : public Compressor {
public:
    void compress(const std::string& input_path,
                  const std::string& output_path) const override
    {
        FileCompressor::compress(input_path, output_path);
    }

    void decompress(const std::string& input_path,
                    const std::string& output_path) const override
    {
        FileCompressor::decompress(input_path, output_path);
    }
};

std::unique_ptr<Compressor> selectCompressor(const fs::path& source)
{
    const auto status = fs::symlink_status(source);

    if (fs::is_regular_file(status)) {
        return std::make_unique<FileCompressionAdapter>();
    }
    if (fs::is_directory(status)) {
        return std::make_unique<DirectoryCompressor>();
    }

    throw std::runtime_error("Input must be a regular file or directory");
}

std::unique_ptr<Compressor> selectDecompressor(const fs::path& source)
{
    if (!fs::is_regular_file(fs::symlink_status(source))) {
        throw std::runtime_error("Input must be a regular archive file");
    }

    std::ifstream input(source, std::ios::binary);
    if (!input) {
        throw std::runtime_error("Failed to open archive");
    }

    std::array<char, 4> magic{};
    input.read(magic.data(), magic.size());
    if (!input) {
        throw std::runtime_error("Incomplete archive header");
    }

    if (magic == std::array<char, 4>{'H', 'U', 'F', 'F'}) {
        return std::make_unique<FileCompressionAdapter>();
    }
    if (magic == std::array<char, 4>{'H', 'U', 'F', 'D'}) {
        return std::make_unique<DirectoryCompressor>();
    }

    throw std::runtime_error("Unknown archive format");
}

void addFileSize(std::uint64_t& total, const fs::path& path)
{
    const auto size = fs::file_size(path);
    if (size > std::numeric_limits<std::uint64_t>::max() - total) {
        throw std::runtime_error("Total size is too large");
    }

    total += static_cast<std::uint64_t>(size);
}

std::uint64_t totalSize(const fs::path& path)
{
    const auto status = fs::symlink_status(path);
    std::uint64_t total = 0;

    if (fs::is_regular_file(status)) {
        addFileSize(total, path);
        return total;
    }

    if (!fs::is_directory(status)) {
        throw std::runtime_error("Unsupported input type");
    }

    for (const auto& item : fs::recursive_directory_iterator(path)) {
        const auto item_status = item.symlink_status();
        if (fs::is_regular_file(item_status)) {
            addFileSize(total, item.path());
        } else if (!fs::is_directory(item_status)) {
            throw std::runtime_error("Symbolic links and special files are not supported");
        }
    }

    return total;
}

double elapsedSeconds(std::chrono::steady_clock::time_point start)
{
    return std::chrono::duration<double>(
        std::chrono::steady_clock::now() - start).count();
}

void checkOutputDoesNotExist(const fs::path& path)
{
    if (fs::exists(fs::symlink_status(path))) {
        throw std::runtime_error("Output path already exists");
    }
}

}

CompressionStats HuffmanArchiver::compress(const std::string& input_path,
                                           const std::string& output_path)
{
    checkOutputDoesNotExist(fs::path(output_path));
    auto compressor = selectCompressor(fs::path(input_path));
    const auto input_size = totalSize(fs::path(input_path));

    const auto start = std::chrono::steady_clock::now();
    compressor->compress(input_path, output_path);
    const auto elapsed = elapsedSeconds(start);

    return {input_size, totalSize(fs::path(output_path)), elapsed};
}

CompressionStats HuffmanArchiver::decompress(const std::string& input_path,
                                             const std::string& output_path)
{
    checkOutputDoesNotExist(fs::path(output_path));
    auto compressor = selectDecompressor(fs::path(input_path));
    const auto input_size = totalSize(fs::path(input_path));

    const auto start = std::chrono::steady_clock::now();
    compressor->decompress(input_path, output_path);
    const auto elapsed = elapsedSeconds(start);

    return {input_size, totalSize(fs::path(output_path)), elapsed};
}

}
