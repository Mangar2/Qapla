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
 * Read-only memory mapping of a whole file. Taken from the TBFile class of Qapla's
 * Syzygy layer (src/syzygy/tbprobe.cpp), without the Syzygy specific checks.
 * A mapped file may be read by any number of threads at the same time.
 */

#pragma once

#include <cstdint>
#include <string>

namespace QaplaNalimov::Detail {

	class FileMap {
	public:
		FileMap() = default;
		~FileMap() { unmap(); }
		FileMap(const FileMap&) = delete;
		FileMap& operator=(const FileMap&) = delete;

		/** Maps the file; false (and a message on stderr) if that fails. */
		bool map(const std::string& fileName);
		void unmap();

		const uint8_t* data() const { return _data; }
		uint64_t size() const { return _size; }

	private:
		const uint8_t* _data = nullptr;
		uint64_t _size = 0;
		uint64_t _mapping = 0;   // Windows: mapping handle
	};

}
