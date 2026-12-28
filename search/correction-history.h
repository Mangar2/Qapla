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
 * Correction history: learns, per pawn structure, per material signature and per previous move (moving piece and target
 * square), each with the side to move, how far the search result of a node lies from its static evaluation, and
 * corrects the static evaluation by it.
 */

#pragma once

#include <array>
#include <algorithm>
#include <cstdint>
#include <cstdlib>

#include "../basics/types.h"
#include "../basics/evalvalue.h"
#include "../basics/board.h"
#include "../basics/move.h"
#include "search-config.h"
#include "tunable.h"

namespace QaplaSearch {

	/**
	 * One table of the correction history: entries by side to move and the low bits of a key, in fixed units of
	 * 1/UNITS_PER_CP centipawn. Three values shape it, each in the unit it acts in: MAX_CORRECTION is the largest
	 * correction in centipawns an entry can reach, MAX_STEP the largest change of one update in centipawns, LEARN_RATE
	 * (in 1/1024) how much of difference times depth one update learns.
	 */
	template <ParamName MAX_CORRECTION, int32_t MAX_CORRECTION_DEFAULT, ParamName MAX_STEP, int32_t MAX_STEP_DEFAULT,
		ParamName LEARN_RATE, int32_t LEARN_RATE_DEFAULT>
	class CorrectionTable {
	public:
		void clear() {
			_table.fill(0);
		}

		/**
		 * The correction in centipawns for the side to move, weighted by weight / weightDivisor
		 */
		int32_t correction(bool whiteToMove, uint64_t key, int32_t weight, int32_t weightDivisor) const {
			return _table[index(whiteToMove, key)] * weight / (weightDivisor * UNITS_PER_CP);
		}

		/**
		 * Learns the difference between the search result of a node and its corrected static evaluation. The step grows
		 * with the depth of the node and is capped; the entry moves towards it and never leaves the largest correction.
		 */
		void update(bool whiteToMove, uint64_t key, value_t difference, ply_t depth) {
			const int32_t limit = UNITS_PER_CP
				* tunable<SearchConfig::optimizeCorrectionHistory, MAX_CORRECTION, MAX_CORRECTION_DEFAULT, 4, 1000>();
			// A step above the limit could push an entry past it
			const int32_t maxStep = std::min(limit, UNITS_PER_CP
				* tunable<SearchConfig::optimizeCorrectionHistory, MAX_STEP, MAX_STEP_DEFAULT, 1, 1000>());
			const int64_t learned = int64_t(difference) * int64_t(depth)
				* tunable<SearchConfig::optimizeCorrectionHistory, LEARN_RATE, LEARN_RATE_DEFAULT, 1, 4096>() / 1024;
			const int32_t step = int32_t(std::clamp(learned, int64_t(-maxStep), int64_t(maxStep)));
			int16_t& entry = _table[index(whiteToMove, key)];
			entry = int16_t(entry + step - int32_t(entry) * std::abs(step) / limit);
		}

	private:
		static constexpr uint32_t SIZE = 16384;
		static constexpr int32_t UNITS_PER_CP = 16;

		static uint32_t index(bool whiteToMove, uint64_t key) {
			return (whiteToMove ? 0 : SIZE) + uint32_t(key & (SIZE - 1));
		}

		std::array<int16_t, 2 * SIZE> _table{};
	};

	/**
	 * All three tables: SPRT 0.5.0-115 against 0.5.0-113 at 19.5+0.1 (M4, tournament depth): H1 accepted after 4589
	 * games, bounds -2/+3.
	 * Previous move table: SPRT 0.5.0-114 against 0.5.0-112 at 19.5+0.1 (M4, tournament depth): H1 accepted after 2080
	 * games, bounds -2/+3.
	 * Material table: SPRT 0.5.0-113 against 0.5.0-112 at 13.5+0.07 (Studio, tournament depth): H1 accepted after 3170
	 * games, bounds -2/+3.
	 * Pawn table: SPRT 0.5.0-111 against release0.5 89cd626 at 13.5+0.07 (Studio, tournament depth): H1 accepted after
	 * 988 games, bounds -2/+3. A second SPRT of the same pairing with bounds 23/28: H1 accepted after 1693 games.
	 */
	class CorrectionHistory {
	public:
		/**
		 * Forgets everything learned, for a new game
		 */
		void clear() {
			_pawn.clear();
			_material.clear();
			_continuation.clear();
		}

		/**
		 * Corrects a static evaluation from the view of the side to move. Values near a win or a mate stay as they are.
		 */
		value_t correct(value_t eval, const QaplaBasics::Board& position, QaplaBasics::Move previousMove) const {
			if (eval == NO_VALUE || eval >= WINNING_BONUS || eval <= -WINNING_BONUS) return eval;
			const bool whiteToMove = position.isWhiteToMove();
			// Without pawns the pawn hash is the same for every position: its entry would mix all pawnless endgames
			const int32_t pawnCorrection = hasPawns(position)
				? _pawn.correction(whiteToMove, position.getPawnHash(),
					tunable<SearchConfig::optimizeCorrectionHistory, "chPawnWeight", 654, 0, 1000>(), WEIGHT_DIVISOR)
				: 0;
			const value_t corrected = eval + value_t(pawnCorrection
				+ _material.correction(whiteToMove, materialKey(position),
					tunable<SearchConfig::optimizeCorrectionHistory, "chMaterialWeight", 565, 0, 1000>(), WEIGHT_DIVISOR)
				+ _continuation.correction(whiteToMove, continuationKey(previousMove),
					tunable<SearchConfig::optimizeCorrectionHistory, "chMoveWeight", 614, 0, 1000>(), WEIGHT_DIVISOR));
			// A 0 comes only from the draws by rule, an evaluation is never 0: keep the side of the uncorrected value (see DRAW_VALUE)
			if (corrected == 0) return eval < 0 ? -1 : 1;
			return corrected;
		}

		/**
		 * Both tables learn the same difference between search result and corrected static evaluation
		 */
		void update(const QaplaBasics::Board& position, QaplaBasics::Move previousMove, value_t difference, ply_t depth) {
			const bool whiteToMove = position.isWhiteToMove();
			if (hasPawns(position)) _pawn.update(whiteToMove, position.getPawnHash(), difference, depth);
			_material.update(whiteToMove, materialKey(position), difference, depth);
			_continuation.update(whiteToMove, continuationKey(previousMove), difference, depth);
		}

	private:
		static bool hasPawns(const QaplaBasics::Board& position) {
			return (position.getPieceBB(QaplaBasics::WHITE_PAWN) | position.getPieceBB(QaplaBasics::BLACK_PAWN)) != 0;
		}

		/**
		 * Spreads the 24 bit material signature over the table index bits
		 */
		static uint64_t materialKey(const QaplaBasics::Board& position) {
			return (uint64_t(position.getPiecesSignature()) * 0x9E3779B97F4A7C15ULL) >> 40;
		}

		/**
		 * Moving piece and target square of the previous move; the root, a null move and no move share slot 0
		 */
		static uint64_t continuationKey(QaplaBasics::Move previousMove) {
			if (previousMove.isEmpty() || previousMove.isNullMove()) return 0;
			return 1 + uint64_t(previousMove.getMovingPiece()) * QaplaBasics::BOARD_SIZE + uint64_t(previousMove.getDestination());
		}

		// The three corrections are weighted, not simply added: all three learn the same difference, so a plain sum
		// moves by three steps per update. Weight 1000 of WEIGHT_DIVISOR is the plain sum.
		static constexpr int32_t WEIGHT_DIVISOR = 1000;

		// One set of values for all three tables: the learning does not differ in kind between the keys
		CorrectionTable<"chMaxCorrection", 92, "chMaxStep", 15, "chLearnRate", 100> _pawn;
		CorrectionTable<"chMaxCorrection", 92, "chMaxStep", 15, "chLearnRate", 100> _material;
		CorrectionTable<"chMaxCorrection", 92, "chMaxStep", 15, "chLearnRate", 100> _continuation;
	};

}
