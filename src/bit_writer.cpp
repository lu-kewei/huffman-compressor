#include "bit_writer.h"

#include<ostream>
#include <stdexcept>

namespace huffman{

BitWriter::BitWriter(std::ostream& output) 
	: output_(output){}

void BitWriter::writeBit(bool bit)
{
	buffer_ <<= 1;
	buffer_ |= bit;
	bit_count_++;
	if (bit_count_ == 8) {
		output_.put(static_cast<char>(buffer_));

		if (!output_) {
			throw std::runtime_error("Failed to write byte");
		}

		buffer_ = 0;
		bit_count_ = 0;
	}

}

void BitWriter::writeCode(const std::string& code)
{
	for (const char& ch : code) {
		if (ch != '0' && ch != '1') {
			throw std::invalid_argument("Invalid bit character");
		}

		writeBit(ch == '1');
	}
}

void BitWriter::padAndFlush()
{
	if (bit_count_ > 0) {
		buffer_ <<= (8 - bit_count_);
		output_.put(static_cast<char>(buffer_));

		if (!output_) {
			throw std::runtime_error("Failed to write byte");
		}

		buffer_ = 0;
		bit_count_ = 0;
	}
	output_.flush();

	if (!output_) {
		throw std::runtime_error("Failed to flush output stream");
	}
}


}