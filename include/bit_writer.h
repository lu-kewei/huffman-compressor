#pragma once

#include<ostream>
#include<string>

namespace huffman {

class BitWriter {
public:
	explicit BitWriter(std::ostream& output);
	void writeBit(bool bit);
	void writeCode(const std::string& code);
	void padAndFlush();

private:
	std::ostream& output_;
	unsigned char buffer_ = 0;
	int bit_count_ = 0;
};


}