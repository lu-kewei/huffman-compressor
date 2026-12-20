#include "bit_reader.h"

#include<istream>
#include<stdexcept>

namespace huffman {

BitReader::BitReader(std::istream& input)
	: input_(input){}

bool BitReader::readBit(bool& bit)
{
	if (remaining_bits_ == 0) {
		char ch;

		if (!input_.get(ch)) {
			if (input_.bad() || !input_.eof()) {
				throw std::runtime_error("Failed to read byte");
			}
			return false;
		}

		buffer_ = static_cast<unsigned char>(ch);
		remaining_bits_ = 8;
	}
	--remaining_bits_;
	bit = (buffer_ >> remaining_bits_) & 1;
	return true;
}

}