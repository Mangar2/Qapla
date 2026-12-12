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

		static const bool USE_HASH_IN_QUIESCENSE = true;
		static const bool EVADES_CHECK_IN_QUIESCENSE = true;

		static const bool DO_MOVE_ORDERING_STATISTIC = false;
		static const bool CLEAR_ORDERING_STATISTIC_BEFORE_EACH_MOVE = false;

		static const bool DO_CHECK_EXTENSIONS = true;

		static const bool DO_SE_EXTENSION = true;
		// The singular extension in non pv nodes costs search depth. Switched off while the
		// engine searches shallower than its opponents, see se(). The values tuned for it are
		// the defaults of seNonPvMargin*, seTTMinDepthReduction 3 and seDepthDivisor 263,
		// they belong to tag 0.4.0-032 and have to come back when this is switched on again.
		static constexpr bool DO_SE_IN_NON_PV = false;

		// Multi cut, computed within the singular extension search, see se(). Switched off
		// together with the non pv singular extension, it lives inside that search
		static const bool DO_MULTI_CUT = false;

		static const bool DO_PASSED_PAWN_EXTENSIONS = false;

		// SEE pruning (Volker 2026-11-28): a move whose static exchange value falls below a margin is skipped.
		// Three kinds, each switchable on its own: captures (the value comes from the move ordering,
		// only captures it deferred as loosing have one below 0), non capturing checks and the other quiet moves.
		// Promotions are never pruned this way.
		static constexpr bool DO_SEE_PRUNING_CAPTURES = true;
		static constexpr bool DO_SEE_PRUNING_CHECKS = true;
		static constexpr bool DO_SEE_PRUNING_QUIET = true;
		// ProbCut searches the capture this many plies shallower than the node; from this depth on, so that the
		// reduced search is at least one ply deep
		static constexpr ply_t PROBCUT_REDUCTION = 4;
		static constexpr ply_t PROBCUT_MIN_DEPTH = 5;

		/**
		 * Extra draft a tablebase answer is stored with. The answer does not depend on
		 * the depth it was found at, so the entry may outlive the subtree that produced
		 * it and spare the next probe of the same position.
		 */
		static constexpr ply_t TABLEBASE_TT_DEPTH_BONUS = 6;

		// Futility Pruning (in move loop) - predicts the reverse futility pruning will cut
		static const ply_t FUTILITY_DEPTH = 7;
		static const uint32_t FUTILITY_PRUNING_MIN_MOVE_NUMBER = 3;

		static const Rank PASSED_PAWN_EXTENSION_WHITE_MIN_TARGET_RANK = Rank::R7;
		static const Rank PASSED_PAWN_EXTENSION_BLACK_MIN_TARGET_RANK = Rank::R2;


		// =============================================================================================================
		// Tuning groups (Volker 2026-12-12)
		//
		// Every tunable search value (tunable<FLAG, "name", default, min, max>(), see tunable.h) belongs to exactly one
		// group below. Setting a group flag to true makes all values of the group UCI options; a CLOP tunes one group
		// at a time (never more than 10 values, see CLAUDE.md). Each group names the time control it must be tuned
		// at, so that a value is never tuned at a depth it does not reach:
		//
		//   SHORT       5 s + 0.01 s, Linux, 30 games in parallel - the value acts at every depth a short game
		//               reaches
		//   TOURNAMENT  20 s + 0.1 s, Linux, 15 games in parallel - the value depends on the depth, directly or
		//               through state the search builds up (history tables)
		//   LONG        5 min + 1.1 s, Linux, 15 games in parallel - the value acts at depths only long games reach
		//               (the long time control weakness, 2026-12-12)
		//
		// The time controls hold for one engine at the Linux nodes per second of its setting; on another machine the
		// time is scaled by the nodes per second (CLAUDE.md, "Short time control or tournament depth"):
		//   Linux, 15 in parallel: about 2.7 M nodes/s per engine (qet --systemtest)
		//   Linux, 30 in parallel: about 1.9 M nodes/s per engine (derived from 20+0.1 at 15 = 29+0.15 at 30; to be
		//                          measured with qet --systemtest)
		//
		// ANCHOR: a value that must not be tuned together with the rest of its group, because scaling it against
		// the others gives the same search. It is exposed by the group flag like the others, but a CLOP run takes
		// it alone (only its --clopvalue) - the others then serve as its anchor.
		// =============================================================================================================

		// LMR - LONG. The reduction table and its adjustments (search.cpp lmrMoveValues, lmrDepthValues,
		// computeLmr): lmrMove2, lmrMove5, lmrMove9, lmrMove16, lmrMove30, lmrDepth1, lmrDepth4, lmrDepth8,
		// lmrDepth15, lmrPassedPawnDivisorAdd, lmrNotImprovingAdd - 11 values, more than one run takes: split it.
		// The table also drives move count pruning and the quiet SEE pruning depth. LONG because lmrDepth15 acts at
		// depth 15 and beyond only, and the move curve acts at every depth.
		// ANCHOR: lmrDepth30, the depth curve at depth 30 (default LmrBaseTable::DEPTH_LAST_VALUE). Tested: 0.5.0-131
		// (40) stopped after 212 games; 0.5.0-132 (26, with lmrDepth15 23) against the focus group at 5 min + 1.1 s.
		static constexpr bool optimizeLMR = false;

		// LMR divisors - TOURNAMENT. lmrPvDivisor, lmrTtPvDivisor, lmrCutDivisor, lmrAllDivisor (search.cpp).
		// Never in one run with LMR: the divisors scale the table the curves build (numerator and denominator).
		static constexpr bool optimizeLmrDivisor = false;

		// Quiescence - SHORT. qsAlphaSafetyMargin (quiescencese.cpp). No depth in it.
		static constexpr bool optimizeQS = false;

		// Singular extension - TOURNAMENT. seTTMinDepthReduction, seDepthDivisor, sePvMarginConst, sePvMarginFactor,
		// seNonPvMarginConst, seNonPvMarginFactor (search.cpp se()). seNonPv* are not reached while
		// DO_SE_IN_NON_PV is false - leave them out of a run then. The margin grows with the depth, but the
		// extension acts from depth 4 on, so tournament depth covers most of its range; it brings very little and
		// is not worth a long tuning run (Volker 2026-12-12; 0.5.0-133, margin factor 1 instead of 4, showed no gain
		// at 5 min + 1.1 s).
		static constexpr bool optimizeSE = false;

		// Correction history - TOURNAMENT. chPawnWeight, chMaterialWeight, chMoveWeight, chMaxCorrection, chMaxStep,
		// chLearnRate (correction-history.h). The tables are filled by the search.
		static constexpr bool optimizeCorrectionHistory = false;

		// Futility - TOURNAMENT. Reverse futility rfpDepthLimit, rfpMargin, rfpDepthFactor, rfpBase,
		// rfpImprovingBonus, rfpBestValueDivisor; move loop futility futDepthFactor, futBase, futImprovingMalus
		// (search-node.h) - 9 values. The margins grow with the depth up to depth 12 (reverse) and 7 (move loop).
		static constexpr bool optimizeFutility = false;

		// SEE pruning - TOURNAMENT. seePruneCapture, seePruneCheck, seePruneQuiet (search.cpp). The margins are
		// multiplied by the depth (quiet moves: by the reduced depth squared).
		static constexpr bool optimizeSeePruning = false;

		// Null move - LONG. Reduction and verification: nullmoveRConst, nullmoveRDepth, nullmoveREval,
		// nullmoveREvalCap, nullmoveVerifyDepth (search.cpp). Margin of the eval over beta: nullmoveEvalDepth,
		// nullmoveEvalImproving, nullmoveEvalConst, default 0 / 0 / 0 (the plain eval >= beta); 0.5.0-129 tested
		// 5 / 20 / 75 (H0 at 19.5+0.1, positive against the focus group at 5 min + 1 s). 8 values. The reduction
		// grows with the depth, the verification starts at depth 10.
		static constexpr bool optimizeNullmove = false;

		// ProbCut - TOURNAMENT. probCutMargin (search.cpp). ProbCut is switched off, see Search::isProbCut.
		static constexpr bool optimizeProbCut = false;

		// History - LONG. historyBonusOffset, historyBonusCapDepth, historyGravity (butterfly-boards.h),
		// contHistWeight, contHistWeight2 (moveprovider.h), lmrHistoryFactor (search.cpp) - 6 values. The tables are
		// built by the search (0.5.0-036 won at a short time control and was worth nothing at tournament depth);
		// historyBonusCapDepth (20) is reached at depth 20 only - 0.5.0-135 (10) against the focus group at
		// 5 min + 1.1 s.
		// The slope 128 of the bonus (butterfly-boards.h computeChange) is the fixed scale of all of them and no
		// tunable: scaling every constant of the update by one factor changes nothing.
		static constexpr bool optimizeHistory = false;

		// Aspiration window - TOURNAMENT. awDepthFactor, awValueFactor, awRetryFactor, awMinSize
		// (aspirationwindow.h). The window depends on the depth.
		static constexpr bool optimizeAspiration = false;

		// Time management - TOURNAMENT. timeNormalFactor, timeCriticalFactor, timeSuddenDeathFactor, timeBookFactor
		// (searchstate.h), movesToGoStart, movesToGoKeep, movesToGoSmoothing, timeShareMin, timeShareMax,
		// timeShareHalfTime (clockmanager.h) - 10 values. Tuned at the time control it is meant for.
		static constexpr bool optimizeTime = false;
	};
}

#endif // __SEARCH_CONFIG_H
