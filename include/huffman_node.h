#pragma once

#include <cstdint>
#include <memory>

namespace huffman {

struct HuffmanNode {
	unsigned char byte;
	std::uint64_t frequency;

	std::shared_ptr<HuffmanNode> left;
	std::shared_ptr<HuffmanNode> right;

	// 叶子节点构造函数
	HuffmanNode(unsigned char byte, std::uint64_t frequency)
		: byte(byte), frequency(frequency) {}

	// 内部节点构造函数
	HuffmanNode(std::shared_ptr<HuffmanNode> left, std::shared_ptr<HuffmanNode> right)
		: byte(0),frequency(left->frequency + right->frequency),
		  left(left), right(right) {}

	bool isleaf() const
	{
		return !left && !right;
	}
};

}