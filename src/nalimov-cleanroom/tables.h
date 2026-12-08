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
 * Registry of all 440 Nalimov tables (spec section 2, appendix tables.csv):
 * name, class, piece types, entry width, split, entry counts, and the lookup
 * from a material to its table and orientation.
 */

#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace QaplaNalimov::Detail {

	/**
	 * Piece types as used by the index (spec 1.3, 4.4). NONE is the type of a pawn that
	 * may attack the other king (a pawn of the side not to move inside a group); it sorts
	 * below PAWN.
	 */
	enum PieceType : uint8_t { NONE = 0, PAWN = 1, KNIGHT = 2, BISHOP = 3, ROOK = 4, QUEEN = 5, PIECE_TYPE_AMOUNT = 6 };

	/** Table class: pieces of the W side and of the B side, kings included (spec 4.9, 4.11.1). */
	enum class TableClass : uint8_t { T21, T22, T31, T32, T41, T33, T42 };

	/** Side files of a table: 0 = table-white to move (.nbw), 1 = table-black to move (.nbb). */
	constexpr int SIDE_W = 0;
	constexpr int SIDE_B = 1;

	struct TableInfo {
		std::string name;
		uint8_t pieces = 0;
		bool symmetric = false;
		uint8_t entryBytes = 1;
		bool split = false;
		std::array<uint64_t, 2> entries{};   // per side file
		TableClass tableClass = TableClass::T21;
		uint8_t wCount = 0;                  // non-king pieces of the W side
		uint8_t bCount = 0;                  // non-king pieces of the B side
		std::array<PieceType, 3> t{ NONE, NONE, NONE };   // W side types, descending
		std::array<PieceType, 2> u{ NONE, NONE };         // B side types, descending
		bool hasPawns = false;
		bool isKppkp = false;                // spec 5.4

		/** Number of extents of a side file: 1 if not split (spec 2.6, 3.2). */
		uint32_t extentCount(int side) const {
			if (!split) return 1;
			return uint32_t((entries[side] * entryBytes) >> 31) + 1;
		}
		/** Whether the side file exists in the format (symmetric tables have no .nbb). */
		bool hasSideFile(int side) const { return side == SIDE_W || !symmetric; }
	};

	/** All tables, in the order of the appendix. */
	const std::vector<TableInfo>& tables();

	/** Index of a table by its name, -1 if unknown. */
	int tableByName(const std::string& name);

	/**
	 * Material key: number of pieces per colour and type (PAWN ... QUEEN), three bits
	 * each. White types occupy bits 0..14, black types bits 15..29.
	 */
	inline uint32_t materialKeyAdd(uint32_t key, bool white, PieceType type) {
		return key + (1u << (3 * (type - 1) + (white ? 0 : 15)));
	}

	/**
	 * Looks up the table of a material.
	 * @param key material key (materialKeyAdd)
	 * @param whiteIsTableWhite set to true if the white pieces form the table's W side.
	 *        For equal material both orientations match; the caller decides (spec 2.4).
	 * @returns table index or -1
	 */
	int tableByMaterial(uint32_t key, bool& whiteIsTableWhite);

}
