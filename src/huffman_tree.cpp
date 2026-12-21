#include "huffman_tree.h"

#include <memory>
#include <queue>
#include <stdexcept>
#include <vector>

#include "huffman_node.h"

namespace huffman {

namespace {

struct NodeCompare {
	bool operator()(const std::shared_ptr<HuffmanNode>& p1,
		const std::shared_ptr<HuffmanNode>& p2) const {
		return p1->frequency > p2->frequency;
	}
};

void generateCode(const HuffmanNode* node, std::string code,
	std::array < std::string, BYTE_VALUE_COUNT>& code_table) {
	if (node == nullptr) {
		return;
	}
	if (node->isleaf()) {
		// 判断code.empty()是为了处理只有一种字符的特殊情况
		code_table[node->byte] = code.empty() ? "0" : code;
		return;
	}
	generateCode(node->left.get(), code + "0", code_table);
	generateCode(node->right.get(), code + "1", code_table);
}  

void serializeNode(const HuffmanNode* node, BitWriter& writer)
{
	if (node->isleaf()) {
		// 写入叶节点标记
		writer.writeBit(1);
		for (int i = 7; i >= 0; --i) {
			writer.writeBit((node->byte >> i) & 1);
		}
		return;
	}
	// 写入内部节点标记
	writer.writeBit(0);
	serializeNode(node->left.get(), writer);
	serializeNode(node->right.get(), writer);
}

bool readRequiredBit(BitReader& reader) {
	bool bit;
	if (!reader.readBit(bit)) {
		throw std::runtime_error("Incomplete Huffman tree data");
	}
	return bit;
}

std::shared_ptr<HuffmanNode> deserializeNode(
	BitReader& reader,
	std::array<bool, BYTE_VALUE_COUNT>& seen,
	int depth)
{
	// 检查树的深度
	if (depth >= BYTE_VALUE_COUNT) {
		throw std::runtime_error("Invalid Huffman tree depth");
	}

	bool is_leaf = readRequiredBit(reader);

	if (is_leaf) {
		unsigned char byte = 0;

		for (int i = 0; i < 8; ++i) {
			byte <<= 1;
			byte |= readRequiredBit(reader);
		}

		// 检查是否存在重复字节
		if (seen[byte]) {
			throw std::runtime_error("Duplicate Huffman leaf");
		}

		seen[byte] = true;

		return std::make_shared<HuffmanNode>(byte, 0);
	}

	// 恢复内部节点
	auto left = deserializeNode(reader, seen, depth + 1);
	auto right = deserializeNode(reader, seen, depth + 1);

	return std::make_shared<HuffmanNode>(left, right);
}
}

void HuffmanTree::build(const std::array<std::uint64_t, BYTE_VALUE_COUNT>& frequencies)
{
	std::priority_queue<
		std::shared_ptr<HuffmanNode>, 
		std::vector<std::shared_ptr<HuffmanNode>>, 
		NodeCompare
	> pq;

	for (int i = 0; i < BYTE_VALUE_COUNT; ++i) {
		if (frequencies[i] > 0) {
			auto node = std::make_shared<HuffmanNode>(
				static_cast<unsigned char>(i),
				frequencies[i]
			);
			pq.push(node);
		}
	}

	while (pq.size() >= 2) {
		auto child1 = pq.top();
		pq.pop();
		auto child2 = pq.top();
		pq.pop();
		auto parent = std::make_shared<HuffmanNode>(child1, child2);
		pq.push(parent);
	}

	if (pq.empty()) {
		// 处理空文件。执行reset是防止根仍指向上一次构建时非空的树
		root_.reset();
	}
	else {
		root_ = pq.top();
	}
}

const HuffmanNode* HuffmanTree::getRoot() const
{
	return root_.get();
}

std::array<std::string, BYTE_VALUE_COUNT> HuffmanTree::generateCodeTable() const
{
	std::array<std::string, BYTE_VALUE_COUNT> code_table{};
	generateCode(root_.get(), "", code_table);
	return code_table;
}

void HuffmanTree::serialize(BitWriter& writer) const
{
	writer.writeBit(root_ != nullptr);
	if (root_) {
		serializeNode(root_.get(), writer);
	}
}

void HuffmanTree::deserialize(BitReader& reader)
{
	// 处理空树
	if (!readRequiredBit(reader)) {
		root_.reset();
		return;
	}
	// 增加代码的壮健性，防止有重复出现的节点
	std::array<bool, BYTE_VALUE_COUNT> seen{};

	root_ = deserializeNode(reader, seen, 0);
}


}
