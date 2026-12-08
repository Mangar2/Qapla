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
 * See table-file.h. Section numbers refer to spec/nalimov-format.md.
 */

#include "table-file.h"

#include <cstring>

namespace QaplaNalimov::Detail {

	namespace {

		constexpr uint32_t PARAMETER_WORD = 0x004001F5;
		constexpr uint32_t DISTANCE_AMOUNT = 24;
		constexpr int MAIN_SYMBOLS = 1024;

		inline uint32_t readBE32(const uint8_t* p) {
			return (uint32_t(p[0]) << 24) | (uint32_t(p[1]) << 16) | (uint32_t(p[2]) << 8) | uint32_t(p[3]);
		}

		inline uint64_t readBE64(const uint8_t* p) {
			uint64_t v;
			std::memcpy(&v, p, 8);
#if defined(_MSC_VER) && !defined(__clang__)
			return _byteswap_uint64(v);
#else
			return __builtin_bswap64(v);
#endif
		}

		/**
		 * Bit reader for the header, spec 3.5: most significant bit first, bounds checked.
		 * Reading past the limit yields zero bits and sets `overrun`.
		 */
		class HeaderBits {
		public:
			HeaderBits(const uint8_t* data, uint64_t startByte, uint64_t endByte)
				: _data(data), _pos(startByte * 8), _end(endByte * 8) {}

			uint32_t get(int n) {
				uint32_t v = 0;
				for (int i = 0; i < n; ++i) v = (v << 1) | bit();
				return v;
			}
			uint32_t bit() {
				if (_pos >= _end) { overrun = true; return 0; }
				const uint32_t b = (_data[_pos >> 3] >> (7 - (_pos & 7))) & 1;
				++_pos;
				return b;
			}
			/** Decodes a symbol bit by bit with a code that has no lookup table. */
			int decode(const HuffmanCode& code) {
				if (code.fixedSymbol() >= 0) return code.fixedSymbol();
				uint64_t top = 0;
				for (int i = 0; i < code.maxLength(); ++i) {
					const uint64_t p = _pos + uint64_t(i);
					const uint64_t b = p < _end ? (_data[p >> 3] >> (7 - (p & 7))) & 1 : 0;
					top |= b << (63 - i);
				}
				int length = 0;
				const int symbol = code.decode(top, length);
				_pos += uint64_t(length);
				if (_pos > _end) overrun = true;
				return symbol;
			}
			uint64_t position() const { return _pos; }
			bool overrun = false;

		private:
			const uint8_t* _data;
			uint64_t _pos;
			uint64_t _end;
		};

		/** readLengths(n), spec 3.6 "Code lengths". */
		bool readLengths(HeaderBits& bits, int n, uint8_t* out) {
			std::memset(out, 0, size_t(n));
			if (bits.bit() == 1) return !bits.overrun;
			int i = 0;
			if (n <= 128) {
				const int width = int(bits.get(5));
				while (i < n) {
					const uint32_t length = bits.get(width);
					if (length > uint32_t(HuffmanCode::MAX_LENGTH)) return false;
					out[i++] = uint8_t(length);
					if (length == 0) {
						const int run = int(bits.get(4));
						for (int r = 0; r < run && i < n; ++r) out[i++] = 0;
					}
					if (bits.overrun) return false;
				}
				return true;
			}
			uint8_t helper[128];
			if (!readLengths(bits, 128, helper)) return false;
			HuffmanCode codeA, codeR;
			if (!codeA.build(helper, 64, false) || !codeR.build(helper + 64, 64, false)) return false;
			while (i < n) {
				const int s = bits.decode(codeA);
				if (s < 0) return false;
				if (s < 32) {
					out[i++] = uint8_t(s);
				}
				else {
					const int value = s - 32;
					const int t = bits.decode(codeR);
					if (t < 0) return false;
					int64_t run;
					if (t < 32) {
						run = t + 2;
					}
					else {
						const int e = t - 32;
						const uint32_t x = e > 0 ? bits.get(e) : 0;
						run = (int64_t(1) << e) + x + 33;
					}
					for (int64_t r = 0; r < run && i < n; ++r) out[i++] = uint8_t(value);
				}
				if (bits.overrun) return false;
			}
			return true;
		}

		/**
		 * Bit reader for block data with a 64 bit buffer. The top `_bits` bits of `_buf`
		 * are valid; reading beyond the end of the file yields zero bytes.
		 */
		class BlockBits {
		public:
			BlockBits(const uint8_t* p, const uint8_t* end) : _p(p), _end(end) { refill(); }

			void refill() {
				if (_end - _p >= 8) {
					_buf |= readBE64(_p) >> _bits;
					_p += (63 - _bits) >> 3;
					_bits |= 56;
				}
				else {
					while (_bits <= 56) {
						_buf |= uint64_t(_p < _end ? *_p : 0) << (56 - _bits);
						++_p;
						_bits += 8;
					}
				}
			}
			uint64_t top() const { return _buf; }
			int available() const { return _bits; }
			void consume(int n) { _buf <<= n; _bits -= n; }
			/** n bits, 1 ... 56, after a refill. */
			uint64_t get(int n) {
				const uint64_t v = _buf >> (64 - n);
				consume(n);
				return v;
			}

		private:
			const uint8_t* _p;
			const uint8_t* _end;
			uint64_t _buf = 0;
			int _bits = 0;
		};
	}

	// ----------------------------------------------------------------------
	// HuffmanCode
	// ----------------------------------------------------------------------

	bool HuffmanCode::build(const uint8_t* lengths, int symbolAmount, bool withLut) {
		_count.fill(0);
		_first.fill(0);
		_offset.fill(0);
		_sorted.clear();
		_lut.clear();
		_maxLength = 0;
		int occurring = 0;
		int lastSymbol = 0;
		for (int s = 0; s < symbolAmount; ++s) {
			if (lengths[s] > MAX_LENGTH) return false;
			if (lengths[s] == 0) continue;
			++_count[lengths[s]];
			++occurring;
			lastSymbol = s;
			if (lengths[s] > _maxLength) _maxLength = lengths[s];
		}
		if (occurring == 0) { _fixedSymbol = 0; return true; }
		if (occurring == 1) { _fixedSymbol = lastSymbol; return true; }
		_fixedSymbol = -1;

		// Kraft sum must be exactly one
		uint64_t kraft = 0;
		for (int len = 1; len <= MAX_LENGTH; ++len) kraft += uint64_t(_count[len]) << (MAX_LENGTH - len);
		if (kraft != (uint64_t(1) << MAX_LENGTH)) return false;

		uint32_t code = 0;
		uint32_t offset = 0;
		for (int len = 1; len <= MAX_LENGTH; ++len) {
			_first[len] = code;
			_offset[len] = offset;
			offset += _count[len];
			code = (code + _count[len]) << 1;
		}
		_sorted.resize(size_t(occurring));
		std::array<uint32_t, MAX_LENGTH + 1> fill = _offset;
		for (int s = 0; s < symbolAmount; ++s) {
			if (lengths[s] != 0) _sorted[fill[lengths[s]]++] = uint16_t(s);
		}

		if (withLut) {
			_lut.assign(size_t(1) << LUT_BITS, 0);
			for (int len = 1; len <= LUT_BITS && len <= _maxLength; ++len) {
				for (uint32_t j = 0; j < _count[len]; ++j) {
					const uint32_t c = _first[len] + j;
					const uint16_t entry = uint16_t(_sorted[_offset[len] + j] | (len << 11));
					const uint32_t base = c << (LUT_BITS - len);
					const uint32_t span = 1u << (LUT_BITS - len);
					for (uint32_t k = 0; k < span; ++k) _lut[base + k] = entry;
				}
			}
		}
		return true;
	}

	// ----------------------------------------------------------------------
	// TableFile
	// ----------------------------------------------------------------------

	bool TableFile::open(const std::string& fileName, bool compressed, uint64_t expectedDecodedSize, std::string& error) {
		_compressed = compressed;
		if (!_map.map(fileName)) {
			error = "cannot map " + fileName;
			return false;
		}
		if (!compressed) {
			_decodedSize = _map.size();
			_blockCount = uint32_t((_decodedSize + BLOCK_SIZE - 1) >> BLOCK_BITS);
			_lastBlockSize = uint32_t(_decodedSize - (uint64_t(_blockCount - 1) << BLOCK_BITS));
		}
		else if (!parseHeader(error)) {
			error = fileName + ": " + error;
			_map.unmap();
			return false;
		}
		if (_decodedSize != expectedDecodedSize) {
			error = fileName + ": decoded size " + std::to_string(_decodedSize) + " does not match the table ("
				+ std::to_string(expectedDecodedSize) + ")";
			_map.unmap();
			return false;
		}
		return true;
	}

	bool TableFile::parseHeader(std::string& error) {
		const uint8_t* d = _map.data();
		const uint64_t fileSize = _map.size();
		if (fileSize < 84) { error = "file too short"; return false; }
		_headerSize = readBE32(d + 64);
		const uint32_t blockBits = d[70];
		const uint32_t distanceAmount = d[71];
		_blockCount = readBE32(d + 72);
		const uint32_t parameter = readBE32(d + 76);
		if (blockBits != BLOCK_BITS) { error = "block size is not 8192"; return false; }
		if (distanceAmount != DISTANCE_AMOUNT) { error = "distance table size is not 24"; return false; }
		if (parameter != PARAMETER_WORD) { error = "unknown coding parameters"; return false; }
		if (_blockCount == 0) { error = "no blocks"; return false; }
		const uint64_t fieldStart = 80 + 8 * uint64_t(_blockCount);
		if (_headerSize < fieldStart + 4 || _headerSize > fileSize) { error = "bad header size"; return false; }

		// N + 1 size fields and 24 distances, B bits each
		_sizeFieldBit = fieldStart * 8;
		HeaderBits bits(d, fieldStart, _headerSize - 4);
		std::vector<uint32_t> sizes(_blockCount);
		for (uint32_t i = 0; i < _blockCount; ++i) {
			const uint32_t v = bits.get(BLOCK_BITS);
			sizes[i] = v == 0 ? BLOCK_SIZE : v;
		}
		const uint32_t last = bits.get(BLOCK_BITS);
		_lastBlockSize = last == 0 ? BLOCK_SIZE : last;
		for (uint32_t i = 0; i < DISTANCE_AMOUNT; ++i) _distance[i] = bits.get(BLOCK_BITS);
		if (bits.overrun) { error = "header too short for the block table"; return false; }

		// main code lengths start at the next byte boundary
		const uint64_t codeStart = fieldStart + (uint64_t(_blockCount + 1 + DISTANCE_AMOUNT) * BLOCK_BITS + 7) / 8;
		HeaderBits codeBits(d, codeStart, _headerSize - 4);
		uint8_t lengths[MAIN_SYMBOLS];
		if (!readLengths(codeBits, MAIN_SYMBOLS, lengths)) { error = "bad code lengths"; return false; }
		if (!_code.build(lengths, MAIN_SYMBOLS, true)) { error = "code lengths do not form a code"; return false; }

		// block starts: a checkpoint every 32 blocks, the rest is summed up from the fields
		_checkpoint.clear();
		uint64_t start = _headerSize;
		for (uint32_t i = 0; i < _blockCount; ++i) {
			if ((i & ((1u << CHECKPOINT_SHIFT) - 1)) == 0) _checkpoint.push_back(start);
			start += sizes[i];
		}
		if (start > fileSize) { error = "blocks exceed the file"; return false; }

		_decodedSize = (uint64_t(_blockCount - 1) << BLOCK_BITS) + _lastBlockSize;
		return true;
	}

	uint32_t TableFile::sizeField(uint64_t i) const {
		const uint64_t bit = _sizeFieldBit + i * BLOCK_BITS;
		const uint8_t* q = _map.data() + (bit >> 3);
		const uint32_t v = (uint32_t(q[0]) << 16) | (uint32_t(q[1]) << 8) | uint32_t(q[2]);
		return (v >> (24 - (bit & 7) - BLOCK_BITS)) & (BLOCK_SIZE - 1);
	}

	uint32_t TableFile::compressedBlockSize(uint32_t block) const {
		const uint32_t v = sizeField(block);
		return v == 0 ? BLOCK_SIZE : v;
	}

	uint64_t TableFile::blockStart(uint32_t block) const {
		const uint32_t cp = block >> CHECKPOINT_SHIFT;
		uint64_t start = _checkpoint[cp];
		for (uint32_t i = cp << CHECKPOINT_SHIFT; i < block; ++i) start += compressedBlockSize(i);
		return start;
	}

	bool TableFile::decodeBlock(uint32_t block, uint8_t* out, uint32_t need) const {
		if (block >= _blockCount) return false;
		const uint32_t size = decodedBlockSize(block);
		if (need > size) need = size;

		if (!_compressed) {
			std::memcpy(out, _map.data() + (uint64_t(block) << BLOCK_BITS), size);
			return true;
		}

		const uint64_t start = blockStart(block);
		const uint32_t packed = compressedBlockSize(block);
		const uint8_t* fileEnd = _map.data() + _map.size();
		if (start + packed > _map.size()) return false;
		const uint8_t* p = _map.data() + start;

		if (packed == size) {   // stored block
			std::memcpy(out, p, size);
			return true;
		}

		BlockBits bits(p, fileEnd);
		const uint16_t* lut = _code.lut();
		uint32_t pos = 0;
		while (pos < need) {
			// a code has at most 31 bits; the buffer holds at least 56 after a refill
			if (bits.available() < HuffmanCode::MAX_LENGTH) bits.refill();
			int length;
			int symbol;
			const uint64_t top = bits.top();
			const uint16_t e = lut ? lut[top >> (64 - HuffmanCode::LUT_BITS)] : 0;
			if (e >> 11) {
				length = e >> 11;
				symbol = e & 0x7FF;
			}
			else {
				symbol = _code.decode(top, length);
				if (symbol < 0) return false;
			}
			bits.consume(length);
			if (symbol < 256) {
				out[pos++] = uint8_t(symbol);
				continue;
			}
			const uint32_t c = uint32_t(symbol - 256);
			const uint32_t slot = c >> 5;
			const uint32_t lengthCode = c & 31;
			uint64_t copyLength;
			if (lengthCode <= 14) {
				copyLength = lengthCode + 1;
			}
			else {
				int k = int(lengthCode) - 14;
				if (k == 17) {
					bits.refill();
					k = 17 + int(bits.get(5));
				}
				bits.refill();
				const uint64_t x = bits.get(k);
				copyLength = (uint64_t(1) << k) + x + 14;
			}
			if (slot >= DISTANCE_AMOUNT) return false;
			const uint32_t distance = _distance[slot];
			if (distance == 0 || distance > pos || copyLength > size - pos) return false;
			uint8_t* dst = out + pos;
			const uint8_t* src = dst - distance;
			const uint32_t len = uint32_t(copyLength);
			if (distance >= 8) {
				for (uint32_t i = 0; i < len; i += 8) std::memcpy(dst + i, src + i, 8);
			}
			else if (distance == 1) {
				std::memset(dst, src[0], len);
			}
			else {
				for (uint32_t i = 0; i < len; ++i) dst[i] = src[i];
			}
			pos += len;
		}
		return true;
	}

}
