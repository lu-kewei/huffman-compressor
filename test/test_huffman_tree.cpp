#include <cassert>
#include <iostream>

#include "huffman_tree.h"

int main()
{
    std::array<std::uint64_t, huffman::BYTE_VALUE_COUNT> frequencies{};

    huffman::HuffmanTree tree;

    // ²âÊÔÆÕÍ¨¹ş·òÂüÊ÷
    frequencies['A'] = 1;
    frequencies['B'] = 2;
    frequencies['C'] = 3;
    frequencies['D'] = 4;

    tree.build(frequencies);
    assert(tree.getRoot() != nullptr);
    assert(tree.getRoot()->frequency == 10);

    auto codes = tree.generateCodeTable();

    assert(codes['A'].size() == 3);
    assert(codes['B'].size() == 3);
    assert(codes['C'].size() == 2);
    assert(codes['D'].size() == 1);

    // ²âÊÔµ¥½ÚµãÊ÷
    frequencies.fill(0);
    frequencies['A'] = 5;

    tree.build(frequencies);
    assert(tree.getRoot() != nullptr);
    assert(tree.getRoot()->frequency == 5);
    assert(tree.getRoot()->isleaf());

    // ²âÊÔ¿ÕÊ÷
    frequencies.fill(0);

    tree.build(frequencies);
    assert(tree.getRoot() == nullptr);

    std::cout << "All tests passed.\n";

    return 0;
}