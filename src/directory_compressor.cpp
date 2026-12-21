#include "directory_compressor.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <limits>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

#include "file_compressor.h"

namespace huffman {

namespace {

namespace fs = std::filesystem;

constexpr std::uint64_t MAX_ENTRIES = 1000000;
constexpr std::uint64_t MAX_PATH_BYTES = 65535;
constexpr unsigned char DIRECTORY_ENTRY = 0;
constexpr unsigned char FILE_ENTRY = 1;
constexpr char DIRECTORY_MAGIC[] = {'H', 'U', 'F', 'D'};

struct Entry {
    fs::path source;
    std::string relative_path;
    bool is_directory;
};

bool pathExists(const fs::path& path)
{
    // This also detects a dangling symbolic link.
    return fs::exists(fs::symlink_status(path));
}

fs::path checkedDestination(const std::string& path)
{
    fs::path destination = fs::absolute(fs::path(path));

    if (destination.filename().empty() ||
        destination.filename() == "." ||
        destination.filename() == "..") {
        throw std::runtime_error("Invalid output path");
    }

    destination = fs::canonical(destination.parent_path()) /
                  destination.filename();

    if (pathExists(destination)) {
        throw std::runtime_error("Output path already exists");
    }

    if (!fs::is_directory(destination.parent_path())) {
        throw std::runtime_error("Output parent is not a directory");
    }

    return destination;
}

// Work beside the output so the final rename stays on the same filesystem.
class TemporaryDirectory {
public:
    explicit TemporaryDirectory(const fs::path& parent)
    {
        std::random_device random;
        std::mt19937_64 generator(random());

        for (int attempt = 0; attempt < 64; ++attempt) {
            fs::path candidate = parent /
                (".huffman-temp-" + std::to_string(generator()));

            if (fs::create_directory(candidate)) {
                path_ = candidate;
                return;
            }
        }
        throw std::runtime_error("Failed to create temporary directory");
    }

    ~TemporaryDirectory()
    {
        std::error_code error;
        fs::remove_all(path_, error);
    }

    TemporaryDirectory(const TemporaryDirectory&) = delete;
    TemporaryDirectory& operator=(const TemporaryDirectory&) = delete;

    const fs::path& path() const { return path_; }

private:
    fs::path path_;
};

void publishOutput(const fs::path& staged, const fs::path& destination)
{
    if (pathExists(destination)) {
        throw std::runtime_error("Output path already exists");
    }
    fs::rename(staged, destination);
}

void rejectOutputInsideSource(const fs::path& source,
                              const fs::path& destination)
{
    // Compare existing directories, not strings (important on Windows).
    fs::path parent = destination.parent_path();
    while (true) {
        if (fs::equivalent(parent, source)) {
            throw std::runtime_error("Archive output is inside source directory");
        }
        const fs::path next = parent.parent_path();
        if (next == parent || next.empty()) {
            break;
        }
        parent = next;
    }
}

bool isWindowsDeviceName(const std::string& component)
{
    std::string stem = component.substr(0, component.find('.'));
    while (!stem.empty() && (stem.back() == ' ' || stem.back() == '.')) {
        stem.pop_back();
    }

    for (char& ch : stem) {
        if (ch >= 'a' && ch <= 'z') {
            ch = static_cast<char>(ch - 'a' + 'A');
        }
    }

    if (stem == "CON" || stem == "PRN" || stem == "AUX" ||
        stem == "NUL" || stem == "CONIN$" || stem == "CONOUT$" ||
        stem == "CLOCK$") {
        return true;
    }

    if (stem.compare(0, 3, "COM") == 0 ||
        stem.compare(0, 3, "LPT") == 0) {
        const std::string suffix = stem.substr(3);
        return (suffix.size() == 1 && suffix[0] >= '0' && suffix[0] <= '9') ||
               suffix == "\xC2\xB9" || suffix == "\xC2\xB2" ||
               suffix == "\xC2\xB3";
    }

    return false;
}

// Archive paths use UTF-8, slash separators and relative components only.
fs::path validateRelativePath(const std::string& text)
{
    if (text.empty() || text.size() > MAX_PATH_BYTES) {
        throw std::runtime_error("Invalid archive path length");
    }

    fs::path result;
    std::size_t begin = 0;

    while (true) {
        const auto end = text.find('/', begin);
        const std::string component = text.substr(
            begin, end == std::string::npos ? std::string::npos : end - begin);

        if (component.empty() || component == "." || component == ".." ||
            component.back() == '.' || component.back() == ' ' ||
            component.find_first_of("\\:<>|\"?*") != std::string::npos ||
            isWindowsDeviceName(component)) {
            throw std::runtime_error("Unsafe archive path");
        }

        for (unsigned char ch : component) {
            if (ch < 32) {
                throw std::runtime_error("Unsafe archive path");
            }
        }

        const fs::path part = fs::u8path(component);
        if (part.empty() || part.has_root_path() || part.filename() != part) {
            throw std::runtime_error("Unsafe archive path");
        }

        result /= part;

        if (end == std::string::npos) {
            break;
        }
        begin = end + 1;
    }

    return result;
}

std::vector<Entry> collectEntries(const fs::path& root)
{
    std::vector<Entry> entries;

    for (const auto& item : fs::recursive_directory_iterator(root)) {
        const auto status = item.symlink_status();

        if (fs::is_symlink(status) ||
            (!fs::is_regular_file(status) && !fs::is_directory(status))) {
            throw std::runtime_error("Symbolic links and special files are not supported");
        }

        std::string relative = item.path().lexically_relative(root).generic_u8string();
        validateRelativePath(relative);

        if (entries.size() >= MAX_ENTRIES) {
            throw std::runtime_error("Too many archive entries");
        }

        entries.push_back({item.path(), relative, fs::is_directory(status)});
    }

    // Lexicographic ordering places parents before their children.
    std::sort(entries.begin(), entries.end(),
              [](const Entry& a, const Entry& b) {
                  return a.relative_path < b.relative_path;
              });

    return entries;
}

void writeBytes(std::ostream& output, const char* data, std::streamsize count)
{
    output.write(data, count);
    if (!output) {
        throw std::runtime_error("Failed to write directory archive");
    }
}

void readBytes(std::istream& input, char* data, std::streamsize count)
{
    input.read(data, count);
    if (!input) {
        throw std::runtime_error("Incomplete directory archive");
    }
}

// All integer fields are stored in little-endian byte order.
void writeNumber(std::ostream& output, std::uint64_t value, int bytes)
{
    for (int i = 0; i < bytes; ++i) {
        const auto byte = static_cast<unsigned char>((value >> (i * 8)) & 0xFF);
        writeBytes(output, reinterpret_cast<const char*>(&byte), 1);
    }
}

std::uint64_t readNumber(std::istream& input, int bytes)
{
    std::uint64_t value = 0;
    for (int i = 0; i < bytes; ++i) {
        char ch;
        readBytes(input, &ch, 1);
        value |= static_cast<std::uint64_t>(static_cast<unsigned char>(ch))
                 << (i * 8);
    }
    return value;
}

std::uint64_t fileSize(const fs::path& path)
{
    const auto size = fs::file_size(path);
    if (size > std::numeric_limits<std::uint64_t>::max()) {
        throw std::runtime_error("File is too large");
    }
    return static_cast<std::uint64_t>(size);
}

void copyBytes(std::istream& input, std::ostream& output, std::uint64_t size)
{
    std::array<char, 65536> buffer{};

    while (size > 0) {
        const auto count = static_cast<std::streamsize>(
            std::min(size, static_cast<std::uint64_t>(buffer.size())));

        readBytes(input, buffer.data(), count);
        writeBytes(output, buffer.data(), count);
        size -= static_cast<std::uint64_t>(count);
    }
}

void closeOutput(std::ofstream& output)
{
    output.close();
    if (!output) {
        throw std::runtime_error("Failed to close output file");
    }
}

void writeDirectoryHeader(std::ostream& output, std::uint64_t count)
{
    writeBytes(output, DIRECTORY_MAGIC, 4);
    writeNumber(output, 1, 1); // Version
    writeNumber(output, 0, 3); // Flags and reserved bytes
    writeNumber(output, count, 8);
}

std::uint64_t readDirectoryHeader(std::istream& input)
{
    std::array<char, 4> magic{};
    readBytes(input, magic.data(), 4);

    if (!std::equal(magic.begin(), magic.end(), DIRECTORY_MAGIC)) {
        throw std::runtime_error("Invalid directory archive magic");
    }

    if (readNumber(input, 1) != 1 || readNumber(input, 3) != 0) {
        throw std::runtime_error("Unsupported directory archive version or flags");
    }

    const auto count = readNumber(input, 8);
    if (count > MAX_ENTRIES) {
        throw std::runtime_error("Too many archive entries");
    }

    return count;
}

void writeEntryHeader(std::ostream& output, const Entry& entry)
{
    writeNumber(output, entry.is_directory ? DIRECTORY_ENTRY : FILE_ENTRY, 1);
    writeNumber(output, entry.relative_path.size(), 4);
    writeBytes(output, entry.relative_path.data(),
               static_cast<std::streamsize>(entry.relative_path.size()));
}

std::uint64_t bytesRemaining(std::istream& input, std::uint64_t archive_size)
{
    const auto position = input.tellg();
    if (position == std::streampos(-1)) {
        throw std::runtime_error("Invalid archive position");
    }

    const auto offset = static_cast<std::streamoff>(position);
    if (offset < 0 || static_cast<std::uint64_t>(offset) > archive_size) {
        throw std::runtime_error("Invalid archive length");
    }
    return archive_size - static_cast<std::uint64_t>(offset);
}

}

void DirectoryCompressor::compress(const std::string& input_path,
                                   const std::string& output_path) const
{
    const fs::path source(input_path);
    const auto status = fs::symlink_status(source);
    if (!fs::is_directory(status)) {
        throw std::runtime_error("Input must be a directory");
    }

    const fs::path root = fs::canonical(source);
    const fs::path destination = checkedDestination(output_path);
    rejectOutputInsideSource(root, destination);

    const auto entries = collectEntries(root);
    TemporaryDirectory work(destination.parent_path());
    const fs::path staged_archive = work.path() / "archive.hufd";
    const fs::path member = work.path() / "member.huf";

    std::ofstream archive(staged_archive, std::ios::binary);
    if (!archive) {
        throw std::runtime_error("Failed to create directory archive");
    }

    writeDirectoryHeader(archive, entries.size());

    for (const auto& entry : entries) {
        writeEntryHeader(archive, entry);

        if (entry.is_directory) {
            continue; // Empty directories are stored as entries, too.
        }

        // Reuse the existing single-file compressor.
        FileCompressor::compress(entry.source.string(), member.string());

        const std::uint64_t compressed_size = fileSize(member);
        writeNumber(archive, compressed_size, 8);

        {
            std::ifstream input(member, std::ios::binary);
            if (!input) {
                throw std::runtime_error("Failed to open compressed member");
            }
            copyBytes(input, archive, compressed_size);
        }

        fs::remove(member);
    }

    closeOutput(archive);
    publishOutput(staged_archive, destination);
}

void DirectoryCompressor::decompress(const std::string& input_path,
                                     const std::string& output_path) const
{
    const fs::path source(input_path);
    if (!fs::is_regular_file(fs::symlink_status(source))) {
        throw std::runtime_error("Input must be a regular archive file");
    }

    const fs::path destination = checkedDestination(output_path);
    const std::uint64_t archive_size = fileSize(source);

    std::ifstream archive(source, std::ios::binary);
    if (!archive) {
        throw std::runtime_error("Failed to open directory archive");
    }

    const auto entry_count = readDirectoryHeader(archive);

    TemporaryDirectory work(destination.parent_path());
    const fs::path restored = work.path() / "restored";
    const fs::path member = work.path() / "member.huf";
    fs::create_directory(restored);

    for (std::uint64_t i = 0; i < entry_count; ++i) {
        const auto type = readNumber(archive, 1);
        if (type != DIRECTORY_ENTRY && type != FILE_ENTRY) {
            throw std::runtime_error("Invalid archive entry type");
        }

        const auto path_size = readNumber(archive, 4);
        if (path_size == 0 || path_size > MAX_PATH_BYTES ||
            path_size > bytesRemaining(archive, archive_size)) {
            throw std::runtime_error("Invalid archive path length");
        }

        std::string relative(static_cast<std::size_t>(path_size), '\0');
        readBytes(archive, relative.data(), static_cast<std::streamsize>(path_size));

        const fs::path target = restored / validateRelativePath(relative);

        // Parent directories must have appeared earlier in the archive.
        if (!fs::is_directory(fs::symlink_status(target.parent_path())) ||
            pathExists(target)) {
            throw std::runtime_error("Invalid or duplicate archive entry");
        }

        if (type == DIRECTORY_ENTRY) {
            if (!fs::create_directory(target)) {
                throw std::runtime_error("Failed to restore directory");
            }
            continue;
        }

        const std::uint64_t compressed_size = readNumber(archive, 8);
        if (compressed_size < 17 ||
            compressed_size > bytesRemaining(archive, archive_size)) {
            throw std::runtime_error("Invalid compressed member length");
        }

        {
            std::ofstream output(member, std::ios::binary);
            if (!output) {
                throw std::runtime_error("Failed to create compressed member");
            }
            copyBytes(archive, output, compressed_size);
            closeOutput(output);
        }

        FileCompressor::decompress(member.string(), target.string());
        fs::remove(member);
    }

    if (bytesRemaining(archive, archive_size) != 0) {
        throw std::runtime_error("Unexpected data at end of directory archive");
    }

    // Only publish the restored directory after all entries succeed.
    publishOutput(restored, destination);
}

}
