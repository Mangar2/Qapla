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
 * See filemap.h.
 */

#include "filemap.h"

#include <iostream>

#ifndef _WIN32
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#else
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace QaplaNalimov::Detail {

	bool FileMap::map(const std::string& fileName) {
		unmap();
#ifndef _WIN32
		const int fd = ::open(fileName.c_str(), O_RDONLY);
		if (fd == -1) return false;
		struct stat statbuf;
		if (fstat(fd, &statbuf) != 0 || statbuf.st_size == 0) {
			::close(fd);
			return false;
		}
		void* base = mmap(nullptr, size_t(statbuf.st_size), PROT_READ, MAP_SHARED, fd, 0);
		::close(fd);
		if (base == MAP_FAILED) {
			std::cerr << "info string could not mmap " << fileName << std::endl;
			return false;
		}
#if defined(MADV_RANDOM)
		madvise(base, size_t(statbuf.st_size), MADV_RANDOM);
#endif
		_data = static_cast<const uint8_t*>(base);
		_size = uint64_t(statbuf.st_size);
		return true;
#else
		HANDLE fd = CreateFileA(fileName.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
			OPEN_EXISTING, FILE_FLAG_RANDOM_ACCESS, nullptr);
		if (fd == INVALID_HANDLE_VALUE) return false;
		DWORD sizeHigh;
		const DWORD sizeLow = GetFileSize(fd, &sizeHigh);
		const uint64_t size = (uint64_t(sizeHigh) << 32) | sizeLow;
		if (size == 0) {
			CloseHandle(fd);
			return false;
		}
		HANDLE mapping = CreateFileMapping(fd, nullptr, PAGE_READONLY, sizeHigh, sizeLow, nullptr);
		CloseHandle(fd);
		if (!mapping) {
			std::cerr << "info string CreateFileMapping failed for " << fileName << std::endl;
			return false;
		}
		void* base = MapViewOfFile(mapping, FILE_MAP_READ, 0, 0, 0);
		if (!base) {
			std::cerr << "info string MapViewOfFile failed for " << fileName << std::endl;
			CloseHandle(mapping);
			return false;
		}
		_data = static_cast<const uint8_t*>(base);
		_size = size;
		_mapping = uint64_t(mapping);
		return true;
#endif
	}

	void FileMap::unmap() {
		if (!_data) return;
#ifndef _WIN32
		munmap(const_cast<uint8_t*>(_data), size_t(_size));
#else
		UnmapViewOfFile(_data);
		CloseHandle(HANDLE(_mapping));
#endif
		_data = nullptr;
		_size = 0;
		_mapping = 0;
	}

}
