#include "huffman_tree.h"

#include <memory>
#include <queue>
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


}
