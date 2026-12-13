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
 * @author Volker Böhm
 * @copyright Copyright (c) 2025 Volker Böhm
 * @Overview
 * Raw byte buffers to copy the memory of the engine - tables, histories - into one block and back.
 * The bytes are the in-memory layout: a block is only readable by the same build on the same platform.
 */

#pragma once

#include <cstdint>
#include <cstring>
#include <type_traits>
#include <vector>

namespace QaplaBasics {

	/**
	 * Appends raw bytes to a growing block. The block is kept between uses, so a writer that is
	 * cleared and refilled with the same amount does not allocate again.
	 */
	class ByteWriter {
	public:
		void clear() { _data.clear(); }

		void write(const void* source, size_t size) {
			const size_t start = _data.size();
			_data.resize(start + size);
			std::memcpy(_data.data() + start, source, size);
		}

		template <typename T>
		void write(const T& value) {
			static_assert(std::is_trivially_copyable_v<T>, "only trivially copyable values are written raw");
			write(&value, sizeof(T));
		}

		const std::vector<char>& data() const { return _data; }

	private:
		std::vector<char> _data;
	};

	/**
	 * Reads raw bytes back from a block written by ByteWriter. Reading past the end fails the reader
	 * for good; every later read fails too, so a caller checks ok() once at the end.
	 */
	class ByteReader {
	public:
		ByteReader(const char* data, size_t size) : _data(data), _size(size) {}

		bool read(void* target, size_t size) {
			if (!_ok || size > _size - _position) {
				_ok = false;
				return false;
			}
			std::memcpy(target, _data + _position, size);
			_position += size;
			return true;
		}

		template <typename T>
		bool read(T& value) {
			static_assert(std::is_trivially_copyable_v<T>, "only trivially copyable values are read raw");
			return read(&value, sizeof(T));
		}

		bool ok() const { return _ok; }
		bool atEnd() const { return _position == _size; }

	private:
		const char* _data;
		size_t _size;
		size_t _position = 0;
		bool _ok = true;
	};

}
