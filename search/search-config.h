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
 * Implements functions and constants for search parameters
 */

#ifndef __SEARCH_CONFIG_H
#define __SEARCH_CONFIG_H

#include "searchdef.h"
#include "../basics/evalvalue.h"

using namespace QaplaBasics;

namespace QaplaSearch {
	class SearchConfig {
	public:

		/**
		 * Calculates the depth for nullmove verification searches
		 */
		constexpr static uint32_t getNullmoveVerificationDepthReduction(
			[[maybe_unused]]ply_t ply, 
			[[maybe_unused]]int32_t remainingSearchDepth) {
			return 5;
		}


		/**
		 * Calculates the late move reduction
		 */
		constexpr static ply_t getLateMoveReduction(bool pv, ply_t ply, uint32_t moveNo) {
			return 0;
			ply_t res = 0;
			if (ply >= 3) {
				if (moveNo > 8) {
					res++;
				}
				if (ply > 8 && moveNo > 5) {
					res++;
				}
				if (pv && res > 0) {
					res--;
				}
			}
			return res;
		}

		static const uint32_t MAX_SEARCH_DEPTH = 128;
		// Tested 0.4.0-037 and 0.4.0-041: 14 instead of 7: flat both times, 20000 games each
		// At tournament depth (19.5+0.1 on the M4) on 7bc4736 (0.5.0-036 + contHist + lmrHistoryFactor 52): all silent
		// moves sorted against 7: H0 accepted, bounds -2/+3, 6094 games.
		static const uint32_t AMOUNT_OF_SORTED_NON_CAPTURE_MOVES = 7;
		// Distances of the continuation history: a node reads and fills the rows of the moves 1 up to
		// this many plies back
		static constexpr uint32_t CONTINUATION_HISTORY_PLIES = 2;

		static const bool DO_NULLMOVE = true;
		static const ply_t NULLMOVE_REMAINING_DEPTH = 0;

		// Internal iterative reduction, replaces the internal iterative deepening. Both values are
		// ply counts and stay constants, a tuning run gets no signal out of a range of a few plies.
		// Tested 0.4.0-054: IIR instead of the IID pre search: +3.2 Elo, 17559 games
		static const bool DO_IIR = true;
		static const ply_t IIR_MIN_DEPTH = 4;
		// Tested 0.4.0-055: 2 in pv nodes: -7.6 Elo, 6255 games
		// Tested 0.4.0-056: 2 in cut nodes with an upper bound tt value: -3.4 Elo, 13138 games
		static const ply_t IIR_REDUCTION = 1;

		// Set to true to make the late move reduction and move count pruning parameters
		// settable by UCI, see tunable.h
		static constexpr bool optimizeLMR = false;
		// Set to true to make the four late move reduction divisors (PV, tt pv, cut, all) settable by UCI
		static constexpr bool optimizeLmrDivisor = false;
		// Set to true to make the two coefficients of the reduction of checking moves settable by UCI
		static constexpr bool optimizeLmrCheck = false;

		static const bool USE_HASH_IN_QUIESCENSE = true;
		static const bool EVADES_CHECK_IN_QUIESCENSE = true;
		// Set to true to make the quiescence parameters settable by UCI, see tunable.h
		static constexpr bool optimizeQS = false;

		static const bool DO_MOVE_ORDERING_STATISTIC = false;
		static const bool CLEAR_ORDERING_STATISTIC_BEFORE_EACH_MOVE = false;

		static const bool DO_CHECK_EXTENSIONS = true;

		static const bool DO_SE_EXTENSION = true;
		// The singular extension in non pv nodes costs search depth. Switched off while the
		// engine searches shallower than its opponents, see se(). The values tuned for it are
		// the defaults of seNonPvMargin*, seTTMinDepthReduction 3 and seDepthDivisor 263,
		// they belong to tag 0.4.0-032 and have to come back when this is switched on again.
		static constexpr bool DO_SE_IN_NON_PV = false;
		// Set to true to make the singular extension parameters settable by UCI, see tunable.h
		static constexpr bool optimizeSE = false;

		// Diagnostic, never on in a playing build: prints "info string pvchange" whenever a move
		// other than the first one raises alpha in a PV node - the best move of that PV node
		// changes and a new subtree becomes the PV. Gives ply, remaining depth, the move number,
		// both moves and the node counter before and after searching the new move.
		static constexpr bool PV_CHANGE_DIAG = false;

		// Diagnostic, never on in a playing build: counts per iteration where the nodes come from,
		// see search-diag.h, and prints "info string searchdiag" after every iteration.
		static constexpr bool SEARCH_DIAG = false;
		// With SEARCH_DIAG: one "info string research" line per PV re-search; off for game logs, which get too large
		static constexpr bool SEARCH_DIAG_RESEARCH_LINES = true;
		// Experiment: a later move in a PV node gets its full window search only when its null window
		// search beats alpha by more than this, 0 = always
		static constexpr value_t PV_RESEARCH_MARGIN = 0;

		// Multi cut, computed within the singular extension search, see se(). Switched off
		// together with the non pv singular extension, it lives inside that search
		static const bool DO_MULTI_CUT = false;

		static const bool DO_PASSED_PAWN_EXTENSIONS = false;

		// Set to true to make the correction history values settable by UCI, see tunable.h and correction-history.h
		static constexpr bool optimizeCorrectionHistory = false;

		// Set to true to make the futility margins settable by UCI, see tunable.h
		static constexpr bool optimizeFutility = false;

		// SEE pruning (Volker 2026-11-28): a move whose static exchange value falls below a margin is skipped.
		// Three kinds, each switchable on its own: captures (the value comes from the move ordering,
		// only captures it deferred as loosing have one below 0), non capturing checks and the other quiet moves.
		// Promotions are never pruned this way.
		static constexpr bool DO_SEE_PRUNING_CAPTURES = true;
		static constexpr bool DO_SEE_PRUNING_CHECKS = true;
		static constexpr bool DO_SEE_PRUNING_QUIET = true;
		// Set to true to make the SEE pruning margins settable by UCI, see tunable.h
		static constexpr bool optimizeSeePruning = false;
		// Set to true to make the null move reduction and verification depth settable by UCI, see tunable.h
		static constexpr bool optimizeNullmove = false;

		// Set to true to make the ProbCut margin settable by UCI, see tunable.h (ProbCut is switched off, see
		// Search::isProbCut)
		static constexpr bool optimizeProbCut = false;
		// ProbCut searches the capture this many plies shallower than the node; from this depth on, so that the
		// reduced search is at least one ply deep
		static constexpr ply_t PROBCUT_REDUCTION = 4;
		static constexpr ply_t PROBCUT_MIN_DEPTH = 5;

		// Set to true to make the history (butterfly board) bonus and gravity settable by UCI, see tunable.h
		static constexpr bool optimizeHistory = false;

		// Set to true to make the aspiration window size settable by UCI, see tunable.h
		static constexpr bool optimizeAspiration = false;

		/**
		 * Extra draft a tablebase answer is stored with. The answer does not depend on
		 * the depth it was found at, so the entry may outlive the subtree that produced
		 * it and spare the next probe of the same position.
		 */
		static constexpr ply_t TABLEBASE_TT_DEPTH_BONUS = 6;

		// Set to true to make the time management settable by UCI, see tunable.h
		static constexpr bool optimizeTime = false;

		// Futility Pruning (in move loop) - predicts the reverse futility pruning will cut
		static const ply_t FUTILITY_DEPTH = 7;
		static const uint32_t FUTILITY_PRUNING_MIN_MOVE_NUMBER = 3;

		static const Rank PASSED_PAWN_EXTENSION_WHITE_MIN_TARGET_RANK = Rank::R7;
		static const Rank PASSED_PAWN_EXTENSION_BLACK_MIN_TARGET_RANK = Rank::R2;

	};
}

#endif // __SEARCH_CONFIG_H
