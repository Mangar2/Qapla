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
 * Index computation of the Nalimov format (spec section 4): from the squares of a
 * position in table orientation to the entry number of the side file.
 */

#pragma once

#include <cstdint>

#include "tables.h"

namespace QaplaNalimov::Detail {

	constexpr uint8_t NO_SQUARE = 64;

	/** Input of the index computation, spec 4.1. Real board squares. */
	struct IndexInput {
		uint8_t wk = 0;                 // king of the W side (first in the table name)
		uint8_t bk = 0;                 // king of the B side
		uint8_t w[3]{ NO_SQUARE, NO_SQUARE, NO_SQUARE };   // W side pieces in table order
		uint8_t b[2]{ NO_SQUARE, NO_SQUARE };              // B side pieces in table order
		bool invert = false;            // colours were swapped
		bool wToMove = true;            // side to move of the table
		uint8_t ep = NO_SQUARE;         // real en passant square if a capture is possible
	};

	/**
	 * Computes the index (spec 4.2 - 4.11).
	 * @returns false if the position has no index (a piece without square number,
	 *          an invalid king pair, a negative term). The index is not checked against
	 *          the table length here.
	 */
	bool computeIndex(const TableInfo& table, IndexInput input, uint64_t& index);

	/** Sum of the index ranges of the rows that apply to the table (spec 4.9, 4.11). */
	uint64_t indexRange(const TableInfo& table, int side);

}
