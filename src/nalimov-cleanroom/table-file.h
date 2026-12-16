/**
 * @license
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.

 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.

 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 * @Overview
 * One file of a table (one side file, or one extent of a split side file), spec
 * section 3: the compressed .emd container with its canonical Huffman code and
 * copy distances, or a plain uncompressed entry array.
 *
 * After open() every method is const and reads the mapped file only, so one
 * TableFile may serve any number of threads at the same time.
 */

#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "filemap.h"

namespace QaplaNalimov::Detail {

	/** Decoded block (chunk) size, spec 3.1. */
	constexpr uint32_t BLOCK_BITS = 13;
	constexpr uint32_t BLOCK_SIZE = 1u << BLOCK_BITS;
	/** Output buffers for decodeBlock need this many bytes: copies may write a few bytes ahead. */
	constexpr uint32_t BLOCK_BUFFER_SIZE = BLOCK_SIZE + 64;

	/** Canonical Huffman code, spec 3.6. */
	class HuffmanCode {
	public:
		static constexpr int MAX_LENGTH = 31;
		static constexpr int LUT_BITS = 12;

		/** Builds the code from one length per symbol; false if the lengths are not a valid code. */
		bool build(const uint8_t* lengths, int symbolAmount, bool withLut);

		/** -1 if the code needs bits; otherwise the symbol every decode returns without bits. */
		int fixedSymbol() const { return _fixedSymbol; }

		int maxLength() const { return _maxLength; }

		/**
		 * Decodes one symbol from the top bits of `top` (bit 63 = next bit).
		 * @param length set to the number of bits used
		 * @returns symbol, or -1 if the bits form no code
		 */
		int decode(uint64_t top, int& length) const {
			if (_fixedSymbol >= 0) { length = 0; return _fixedSymbol; }
			if (!_lut.empty()) {
				const uint16_t e = _lut[top >> (64 - LUT_BITS)];
				if (e >> 11) { length = e >> 11; return e & 0x7FF; }
			}
			return decodeLong(top, length);
		}

		/** Lookup table (symbol | length << 11), empty for codes built without one. */
		const uint16_t* lut() const { return _lut.empty() ? nullptr : _lut.data(); }

		/** Decodes a code longer than the lookup table, or any code without one. */
		int decodeLong(uint64_t top, int& length) const {
			for (int len = _lut.empty() ? 1 : LUT_BITS + 1; len <= _maxLength; ++len) {
				const uint32_t code = uint32_t(top >> (64 - len));
				const uint32_t rel = code - _first[len];
				if (rel < _count[len]) {
					length = len;
					return _sorted[_offset[len] + rel];
				}
			}
			return -1;
		}

	private:
		int _fixedSymbol = 0;
		int _maxLength = 0;
		std::array<uint32_t, MAX_LENGTH + 1> _first{};
		std::array<uint32_t, MAX_LENGTH + 1> _count{};
		std::array<uint32_t, MAX_LENGTH + 1> _offset{};
		std::vector<uint16_t> _sorted;
		std::vector<uint16_t> _lut;       // symbol | length << 11, length 0 = longer code
	};

	class TableFile {
	public:
		/**
		 * Maps and checks the file.
		 * @param compressed true for .emd, false for a plain entry array
		 * @param expectedDecodedSize the file's share of the table's decoded size
		 * @param error set to a message if the file is rejected
		 */
		bool open(const std::string& fileName, bool compressed, uint64_t expectedDecodedSize, std::string& error);

		bool isCompressed() const { return _compressed; }
		uint32_t blockCount() const { return _blockCount; }
		uint64_t decodedSize() const { return _decodedSize; }
		uint32_t decodedBlockSize(uint32_t block) const {
			return block + 1 < _blockCount ? BLOCK_SIZE : _lastBlockSize;
		}

		/**
		 * Decodes a block (spec 3.6).
		 * @param out buffer of BLOCK_BUFFER_SIZE bytes
		 * @param need decoding may stop as soon as this many bytes are written
		 * @returns false if the block is corrupt
		 */
		bool decodeBlock(uint32_t block, uint8_t* out, uint32_t need) const;

		/** Byte of an uncompressed file. */
		uint8_t rawByte(uint64_t pos) const { return _map.data()[pos]; }

		/** Offset of block n in the file and its compressed size. */
		uint64_t blockStart(uint32_t block) const;
		uint32_t compressedBlockSize(uint32_t block) const;

	private:
		FileMap _map;
		bool _compressed = true;
		uint32_t _blockCount = 0;
		uint32_t _lastBlockSize = 0;
		uint64_t _decodedSize = 0;
		uint64_t _headerSize = 0;
		uint64_t _sizeFieldBit = 0;            // bit position of size field 0
		std::array<uint32_t, 24> _distance{};
		HuffmanCode _code;
		static constexpr uint32_t CHECKPOINT_SHIFT = 5;
		std::vector<uint64_t> _checkpoint;     // start of every 32nd block

		uint32_t sizeField(uint64_t i) const;
		bool parseHeader(std::string& error);
	};

}
