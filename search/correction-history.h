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
 * Correction history: learns, per pawn structure and side to move, how far the search result of a node lies from its
 * static evaluation, and corrects the static evaluation by it.
 */

#pragma once

#include <array>
#include <algorithm>
#include <cstdint>
#include <cstdlib>

#include "../basics/types.h"
#include "../basics/evalvalue.h"
#include "search-config.h"
#include "tunable.h"

namespace QaplaSearch {

	/**
	 * SPRT 0.5.0-111 against release0.5 89cd626 at 13.5+0.07 (Studio, tournament depth): H1 accepted after 988 games,
	 * bounds -2/+3. A second SPRT of the same pairing with bounds 23/28: H1 accepted after 1693 games.
	 */
	class CorrectionHistory {
	public:
		/**
		 * Forgets everything learned, for a new game
		 */
		void clear() {
			_table.fill(0);
		}

		/**
		 * Corrects a static evaluation from the view of the side to move. Values near a win or a mate stay as they are.
		 */
		value_t correct(value_t eval, bool whiteToMove, uint64_t pawnHash) const {
			if (eval == NO_VALUE || eval >= WINNING_BONUS || eval <= -WINNING_BONUS) return eval;
			return eval + value_t(_table[index(whiteToMove, pawnHash)]
				/ tunable<SearchConfig::optimizeCorrectionHistory, "chGrain", 16, 2, 64>());
		}

		/**
		 * Learns the difference between the search result of a node and its corrected static evaluation. The bonus grows
		 * with the depth of the node and is limited; the entry moves towards it and never leaves +-LIMIT.
		 */
		void update(bool whiteToMove, uint64_t pawnHash, value_t difference, ply_t depth) {
			const int32_t bonus = std::clamp(int32_t(difference) * int32_t(depth)
				/ tunable<SearchConfig::optimizeCorrectionHistory, "chDepthDivisor", 8, 1, 32>(), -LIMIT / 4, LIMIT / 4);
			int16_t& entry = _table[index(whiteToMove, pawnHash)];
			entry = int16_t(entry + bonus - int32_t(entry) * std::abs(bonus) / LIMIT);
		}

	private:
		static constexpr uint32_t SIZE = 16384;
		static constexpr int32_t LIMIT = 1024;

		static uint32_t index(bool whiteToMove, uint64_t pawnHash) {
			return (whiteToMove ? 0 : SIZE) + uint32_t(pawnHash & (SIZE - 1));
		}

		std::array<int16_t, 2 * SIZE> _table{};
	};

}
