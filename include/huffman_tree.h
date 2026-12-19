#pragma once

#include <array>
#include <cstdint>
#include <memory>
#include <string>

#include "constants.h"
#include "huffman_node.h"

namespace huffman {

class HuffmanTree {
public:
	void build(const std::array<std::uint64_t, BYTE_VALUE_COUNT>& frequencies);
	const HuffmanNode* getRoot() const;
	std::array<std::string, BYTE_VALUE_COUNT> generateCodeTable() const;

private:
	std::shared_ptr<HuffmanNode> root_;
};
}