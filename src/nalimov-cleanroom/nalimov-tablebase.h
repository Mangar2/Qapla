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
 * @copyright Copyright (c) 2026 Volker Böhm
 * @Overview
 * The engine side of the Nalimov tables: the two options the UCI specification
 * defines for them, NalimovPath and NalimovCache.
 *
 * The format layer in nalimov.h finds and maps the files and knows nothing about
 * the engine, the same split as src/syzygy/tablebase.h.
 */

#pragma once

#include <algorithm>
#include <iostream>

#include "nalimov.h"
#include "../../interface/uci-option-provider.h"

namespace QaplaNalimov {

	class Tablebase : public QaplaInterface::UciOptionProvider {
	public:
		static Tablebase& getUciAccess() {
			static Tablebase instance;
			return instance;
		}

		std::vector<QaplaInterface::UciOption> getUciOptions() const override {
			using QaplaInterface::UciOption;
			return {
				UciOption::string("NalimovPath"),
				UciOption::spin("NalimovCache", DEFAULT_CACHE_MB, 0, MAX_CACHE_MB)
			};
		}

		bool setUciOption(const std::string& name, const std::string& value) override {

			if (name == "NalimovPath") {
				_path = toLibraryPath(value);
				const LoadResult loaded = QaplaNalimov::setPath(_path);
				if (!_path.empty()) {
					std::cout << "info string nalimov tablebases: " << loaded.tables << " tables in "
						<< loaded.files << " files, up to " << loaded.maxCardinality << " pieces" << std::endl;
				}
				return true;
			}

			if (name == "NalimovCache") {
				const int32_t mb = std::clamp(QaplaInterface::uciValueToInt(value, DEFAULT_CACHE_MB), 0, MAX_CACHE_MB);
				QaplaNalimov::setCacheSize(std::size_t(mb) << 20);
				return true;
			}

			return false;
		}

		/** Frees everything, including the path. */
		static void release() {
			getUciAccess()._path.clear();
			QaplaNalimov::release();
		}

		/** Highest piece count of a loaded table, 0 if none are loaded. */
		static uint32_t cardinality() {
			return QaplaNalimov::maxCardinality();
		}

	private:
		static constexpr int32_t DEFAULT_CACHE_MB = 64;
		static constexpr int32_t MAX_CACHE_MB = 65536;

		/**
		 * The UCI specification separates directories with ';' on every system. The
		 * format layer follows the platform (':' outside Windows, like SyzygyPath), so
		 * ';' is translated there. "<empty>" is how some GUIs send an empty string.
		 */
		static std::string toLibraryPath(std::string value) {
			if (value == "<empty>") return "";
#ifndef _WIN32
			std::replace(value.begin(), value.end(), ';', ':');
#endif
			return value;
		}

		std::string _path;
	};

}
