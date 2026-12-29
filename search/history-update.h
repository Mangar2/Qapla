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
 * How the history tables learn from the best move of a node, the same for every table: the best move is raised,
 * the moves tried before it are lowered.
 */

#pragma once

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include "searchdef.h"
#include "search-config.h"
#include "tunable.h"
#include "../basics/move.h"

namespace QaplaSearch {

	using statistic_t = int32_t;

	class HistoryUpdate {
	public:

		/**
		 * Raises the entry of the best move and lowers the entries of the moves tried before it. A move the table does
		 * not hold is left out, the best move included.
		 * @param isInTable tells whether the table holds a move
		 * @param entryOf returns the entry of a move the table holds
		 */
		template<typename IsInTable, typename EntryOf>
		static void learn(QaplaBasics::Move bestMove, ply_t depth, const QaplaBasics::Move* triedMoves, uint32_t triedMovesAmount,
			IsInTable isInTable, EntryOf entryOf) {
			const auto change = computeChange(depth + 1);
			if (change <= 0) {
				return;
			}
			if (isInTable(bestMove)) {
				add(entryOf(bestMove), change);
			}
			for (uint32_t i = 0; i < triedMovesAmount && triedMoves[i] != bestMove; i++) {
				if (isInTable(triedMoves[i])) {
					subtract(entryOf(triedMoves[i]), change);
				}
			}
		}

	private:

		// A change against the sign of the entry first halves it; then gravity pulls the entry towards
		// zero by |change| / gravity of its value, so the entries saturate at +-gravity.
		static void add(statistic_t& entry, statistic_t value) {
			if (entry < 0) {
				entry /= 2;
			}
			entry += value - entry * std::abs(value) / gravity();
		}

		static void subtract(statistic_t& entry, statistic_t value) {
			if (entry > 0) {
				entry /= 2;
			}
			entry += -value - entry * std::abs(value) / gravity();
		}

		// The change grows linearly with the depth up to a cap. The slope 128 is fixed: the values only sort
		// moves, so scaling every constant of the update by one factor changes nothing, and one of them has
		// to stay fixed for the others to be tunable. The cap is reached at depth 20 only, which test games
		// at short time controls never search, so it cannot be tuned there and stays a constant.
		// Test of the weakness at long time controls (Volker 2026-12-12): cap at depth 10 instead of 20, so a
		// single update of a deep search moves an entry far less (about 9 % of the gravity instead of 17 %).
		static statistic_t computeChange(ply_t depth) {
			constexpr bool OPT = SearchConfig::optimizeHistory;
			return std::min<statistic_t>(128 * depth - tunable<OPT, "historyBonusOffset", 131, 0, 262>(),
				128 * 10);
		}

		// Gravity: every update pulls the entry towards zero by |change| / gravity of its value, the
		// entries saturate at +-gravity.
		static statistic_t gravity() {
			constexpr bool OPT = SearchConfig::optimizeHistory;
			return tunable<OPT, "historyGravity", 14000, 7000, 21000>();
		}
	};
}
