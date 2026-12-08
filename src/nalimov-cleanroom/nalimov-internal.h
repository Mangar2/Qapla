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
 * The steps of a probe one by one, for the tests: which table, side file and index
 * a position maps to, the stored entry, and its value on the 16 bit scale.
 */

#pragma once

#include <cstdint>

#include "nalimov.h"
#include "tables.h"

namespace QaplaNalimov::Detail {

	struct Location {
		Status status = Status::Invalid;
		bool bareKings = false;    // two kings only: a draw without table
		int table = -1;
		bool swapped = false;      // the colours were swapped (spec 2.3)
		int side = SIDE_W;         // side file
		uint64_t index = 0;
	};

	/** Table, orientation, side file and index of a position. Needs no table file. */
	Location locate(const TbPosition& pos);

	/** Whether the side file of a table is present (after setPath). */
	bool sideAvailable(int table, int side);

	/** Reads the stored entry (signed 8 or 16 bit). false if it cannot be read. */
	bool readStored(int table, int side, uint64_t index, int32_t& stored);

	/** Converts a stored entry into the common 16 bit value scale (spec 5.3, 5.4). */
	int32_t toValue16(const TableInfo& info, int side, uint64_t index, int32_t stored);

}
