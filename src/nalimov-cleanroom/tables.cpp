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
 * Table registry, see tables.h.
 */

#include "tables.h"

#include <stdexcept>
#include <unordered_map>

namespace QaplaNalimov::Detail {

	namespace {

		struct RegistryRow {
			const char* name;
			int pieces;
			bool symmetric;
			int entryBytes;
			bool split;
			uint64_t entriesWtm;
			uint64_t entriesBtm;
		};

		constexpr RegistryRow REGISTRY[] = {
#include "registry.inc"
		};

		PieceType typeFromLetter(char c) {
			switch (c) {
			case 'p': return PAWN;
			case 'n': return KNIGHT;
			case 'b': return BISHOP;
			case 'r': return ROOK;
			case 'q': return QUEEN;
			default: throw std::logic_error(std::string("bad piece letter in table name: ") + c);
			}
		}

		TableClass classOf(int w, int b) {
			if (w == 1 && b == 0) return TableClass::T21;
			if (w == 1 && b == 1) return TableClass::T22;
			if (w == 2 && b == 0) return TableClass::T31;
			if (w == 2 && b == 1) return TableClass::T32;
			if (w == 3 && b == 0) return TableClass::T41;
			if (w == 2 && b == 2) return TableClass::T33;
			if (w == 3 && b == 1) return TableClass::T42;
			throw std::logic_error("table class not part of the format");
		}

		struct Registry {
			std::vector<TableInfo> list;
			std::unordered_map<std::string, int> byName;
			std::unordered_map<uint32_t, int> byMaterial;   // key of the W side as white

			Registry() {
				for (const RegistryRow& row : REGISTRY) {
					TableInfo info;
					info.name = row.name;
					info.pieces = uint8_t(row.pieces);
					info.symmetric = row.symmetric;
					info.entryBytes = uint8_t(row.entryBytes);
					info.split = row.split;
					info.entries = { row.entriesWtm, row.entriesBtm };

					// "k" + W side pieces + "k" + B side pieces
					const std::string& n = info.name;
					const size_t secondKing = n.find('k', 1);
					std::string wSide = n.substr(1, secondKing - 1);
					std::string bSide = n.substr(secondKing + 1);
					info.wCount = uint8_t(wSide.size());
					info.bCount = uint8_t(bSide.size());
					uint32_t key = 0;
					for (size_t i = 0; i < wSide.size(); ++i) {
						info.t[i] = typeFromLetter(wSide[i]);
						key = materialKeyAdd(key, true, info.t[i]);
					}
					for (size_t i = 0; i < bSide.size(); ++i) {
						info.u[i] = typeFromLetter(bSide[i]);
						key = materialKeyAdd(key, false, info.u[i]);
					}
					info.tableClass = classOf(info.wCount, info.bCount);
					info.hasPawns = wSide.find('p') != std::string::npos || bSide.find('p') != std::string::npos;
					info.isKppkp = (n == "kppkp");
					if (int(info.pieces) != 2 + info.wCount + info.bCount) {
						throw std::logic_error("piece count does not match table name " + n);
					}
					const int id = int(list.size());
					byName[n] = id;
					byMaterial[key] = id;
					list.push_back(std::move(info));
				}
			}
		};

		const Registry& registry() {
			static const Registry instance;
			return instance;
		}

		/** Exchanges the white and the black half of a material key. */
		uint32_t swapColours(uint32_t key) {
			return ((key & 0x7FFF) << 15) | (key >> 15);
		}
	}

	const std::vector<TableInfo>& tables() {
		return registry().list;
	}

	int tableByName(const std::string& name) {
		const auto& map = registry().byName;
		auto it = map.find(name);
		return it == map.end() ? -1 : it->second;
	}

	int tableByMaterial(uint32_t key, bool& whiteIsTableWhite) {
		const auto& map = registry().byMaterial;
		auto it = map.find(key);
		if (it != map.end()) {
			whiteIsTableWhite = true;
			return it->second;
		}
		it = map.find(swapColours(key));
		if (it != map.end()) {
			whiteIsTableWhite = false;
			return it->second;
		}
		return -1;
	}

}
