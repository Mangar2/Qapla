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
 */

#include "search.h"
#include "search-thread.h"
#include "whatIf.h"
#include "quiescence.h"
#include "rootmoves.h"
#include "tunable.h"
#include "passedpawn.h"
#include "lmr-base-table.h"
#include "../basics/materialbalance.h"
#include "../movegenerator/movegenerator.h"
#include "../basics/tablebase-value.h"
#include "../src/syzygy/tbposition-builder.h"
#include "../src/nalimov-cleanroom/nalimov-position-builder.h"

using namespace QaplaSearch;

#ifdef __APPLE__
#include <pthread.h>
#endif
#include <chrono>
#include <iostream>

void printStackInfo(const char* msg) {
#ifdef __APPLE__
    pthread_t self = pthread_self();

    void* base   = pthread_get_stackaddr_np(self);   // oberes Ende des Stacks
    size_t size  = pthread_get_stacksize_np(self);   // maximale Größe

    void* sp     = __builtin_frame_address(0);       // aktueller Stackpointer
    std::ptrdiff_t used = (char*)base - (char*)sp;   // Stack wächst abwärts

    std::cout << msg
              << " stack base=" << base
              << " size=" << size/1024 << " KB"
              << " used≈" << used/1024 << " KB\n";
#else
    // Stack info not implemented on this platform
    (void)msg;
#endif
}

template <Search::SearchRegion TYPE>
bool Search::checkEvalReleatedCutoffsAndSetEval(MoveGenerator& position, SearchStack& stack, SearchNode& node, ply_t depth, ply_t ply) {
	const auto evalBefore = ply > 1 ? stack[ply - 2].adjustedEval : NO_VALUE;
	if (position.isInCheck()) {
		node.adjustedEval = evalBefore;
		return false;
	}
	if (node.adjustedEval == NO_VALUE) {
		if (node.eval == NO_VALUE) {
			node.eval = Eval::eval(position, &_pawnTT);
		}
		// The static eval as the search has taught it for this pawn structure, material and previous move, see CorrectionHistory
		node.adjustedEval = _correctionHistory->correct(node.eval, position, node.previousMove);
		node.isImproving = node.adjustedEval > evalBefore && evalBefore != NO_VALUE;
	}
	// Must be after node.probeTT, because futility uses the information from TT
	// Tested 0.5.0-028-3: fail low futility on the evaluation (eval + margin <= alpha):
	// H0 accepted, bounds -3/+2, 514 games, 32.49 %. Removed.
	if (node.reverseFutilityPruning(position)) {
		node.setCutoff(Cutoff::REVERSE_FUTILITY);
		return true;
	} 
	// Tested 0.5.0-028-3: fail low futility on a null window quiescence value (qvalue <= alpha - margin):
	// undecided, bounds -3/+2, 20000 games. Removed.
	if (TYPE == SearchRegion::INNER && isNullmoveCutoff(position, stack, depth, ply)) {
		node.setCutoff(Cutoff::NULL_MOVE);
		return true;
	}
	// ProbCut, switched off - see Search::isProbCut for its SPRTs (Volker 2026-12-08: kept as code, not on a dead branch)
	// if (TYPE == SearchRegion::INNER && isProbCut(position, stack, depth, ply)) {
	// 	node.setCutoff(Cutoff::PROBCUT);
	// 	return true;
	// }
	return false;
}

void Search::computeMoves(MoveGenerator& position, SearchNode& node) {
	node.moveProvider.computeMoves(position);
	node.selectStage = node.pvMove.isEmpty() && node.ttMove.isEmpty() ? MoveType::WEIGHT_CAPTURES : MoveType::PV;
	node.bestValue = node.moveProvider.checkForGameEnd(position, node.ply);
	node.bestOrigin = Origin::NO_MOVES;
}

Move Search::selectNextMove(MoveGenerator& position, const SearchStack& stack, SearchNode& node) {
	node.movesTried++;
	MoveProvider& provider = node.moveProvider;
	Move move;
	// Every stage sets the next one first and returns its move if it has one, else it falls
	// through. Only GOOD_CAPTURES stays while it has captures left.
	switch (node.selectStage) {
	case MoveType::PV:
		node.selectStage = MoveType::WEIGHT_CAPTURES;
		move = provider.selectProposedMove(node.pvMove.isEmpty() ? node.ttMove : node.pvMove);
		node.pvMove.setEmpty();
		if (!move.isEmpty()) return move;
		[[fallthrough]];
	case MoveType::WEIGHT_CAPTURES:
		node.selectStage = MoveType::GOOD_CAPTURES;
		provider.weightCaptures(position, node.previousMove);
		[[fallthrough]];
	case MoveType::GOOD_CAPTURES:
		move = provider.selectGoodCapture(position);
		if (!move.isEmpty()) return move;
		node.selectStage = MoveType::KILLER1;
		[[fallthrough]];
	case MoveType::KILLER1:
		node.selectStage = MoveType::FOLLOW_UP_MOVE;
		move = provider.selectProposedMove(node.killerMove[0]);
		if (!move.isEmpty()) return move;
		[[fallthrough]];
	case MoveType::FOLLOW_UP_MOVE:
		// Tested 0.5.0-030: before the first killer: undecided, bounds -2/+3, 20000 games, 49.82 %, dead/followup-before-killer1
		// Tested 0.5.0-031: after the second killer: undecided, bounds -2/+3, 20000 games, 49.98 %, dead/followup-after-killer2
		// At tournament depth (19.5+0.1 on the M4) on 0.5.0-036: before the first killer against here: stopped undecided
		// after 10642 games, bounds -2/+3. The placement does not depend on the depth or on the history tables.
		node.selectStage = MoveType::KILLER2;
		move = provider.selectProposedMove(_continuationHistory->getFollowUpMove(stack, node.ply));
		if (!move.isEmpty()) return move;
		[[fallthrough]];
	case MoveType::KILLER2:
		node.selectStage = MoveType::SORT_MOVES;
		move = provider.selectProposedMove(node.killerMove[1]);
		if (!move.isEmpty()) return move;
		[[fallthrough]];
	case MoveType::SORT_MOVES:
		node.selectStage = MoveType::REMAINING_MOVES;
		provider.sortSilentMoves(*_butterflyBoard, node.continuationRows);
		[[fallthrough]];
	case MoveType::REMAINING_MOVES:
		return provider.selectRemainingMove();
	}
	return move;
}

/**
 * Asks the tablebases and cuts the node if the answer is usable.
 *
 * The order follows what each answer is worth. A Nalimov mate that fits into the fifty
 * move budget is exact and nothing can improve on it. Beyond the budget the Nalimov tables
 * only know "at least a draw", while the Syzygy tables know whether the win survives the
 * fifty move rule - so they come next, and the Nalimov bound is the last resort.
 */
bool Search::hasTablebaseCutoff(MoveGenerator& position, SearchNode& node, ply_t depth, ply_t ply) {

	// Cheapest test first: it is the one that rejects nearly every node of a real game,
	// and with no tables loaded the cardinalities are zero and nothing else is ever touched.
	const uint32_t pieceCount = uint32_t(popCount(position.getAllPiecesBB()));

	QaplaNalimov::ProbeResult nalimov{};
	if (pieceCount <= _nalimovCardinality) {
		nalimov = probeNalimov(position);
		if (hasNalimovExactCutoff(position, node, depth, ply, nalimov)) return true;
	}
	if (hasSyzygyCutoff(position, node, depth, pieceCount)) return true;
	return hasNalimovBoundCutoff(node, depth, nalimov);
}

/**
 * Asks the Nalimov tables. They store the distance to mate of every position, en passant
 * included, so - unlike the Syzygy entry - the answer does not depend on the move list.
 */
QaplaNalimov::ProbeResult Search::probeNalimov(MoveGenerator& position) {

	if (position.getBoardState().getCastlingRightsMask() != 0) return {};

	QaplaNalimov::TbPosition tbPosition{};
	if (!QaplaNalimov::buildTbPosition(position, tbPosition)) return {};

	const QaplaNalimov::ProbeResult result = QaplaNalimov::probe(tbPosition);
	if (result.status == QaplaNalimov::Status::Ok) _computingInfo._tbHits++;
	return result;
}

/**
 * Cuts on a Nalimov answer that is exact under the fifty move rule.
 *
 * The tables know nothing of the rule. A mate in n plies is nevertheless exact as long as
 * the halfmove counter cannot reach 100 before it: the winner forces the mate within n
 * plies, the loser cannot be mated sooner, and no node on the way gets drawn. The search
 * scores a node with a counter of 100 as a draw even when it is mate, so the counter of
 * the mated node, at most cnt50 + n, has to stay below 100. Such a value is an ordinary
 * mate value and cuts in any window, as does a draw, which the rule never changes.
 */
bool Search::hasNalimovExactCutoff(MoveGenerator& position, SearchNode& node, ply_t depth, ply_t ply,
	const QaplaNalimov::ProbeResult& result) {

	if (result.status != QaplaNalimov::Status::Ok) return false;

	value_t value = DRAW_VALUE;
	if (result.outcome != QaplaNalimov::Outcome::Draw) {
		const int32_t mateDistance = int32_t(ply) + int32_t(result.plies);
		if (position.getTotalHalfmovesWithoutPawnMoveOrCapture() + result.plies >= 100) return false;
		if (mateDistance >= MAX_VALUE - MIN_MATE_VALUE) return false;
		value = result.outcome == QaplaNalimov::Outcome::Win
			? MAX_VALUE - value_t(mateDistance)
			: -MAX_VALUE + value_t(mateDistance);
	}

	node.setCutoff(Cutoff::TABLEBASE, value);
	node.setTTEntry(node.positionHash, false, depth + SearchConfig::TABLEBASE_TT_DEPTH_BONUS,
		Move::EMPTY_MOVE, node.eval, value, node.alpha, node.beta);
	return true;
}

/**
 * Cuts on a Nalimov win or loss the fifty move rule may still turn into a draw - never
 * into anything worse, so it is a lower bound of DRAW_VALUE for the winner and an upper
 * bound of it for the loser.
 */
bool Search::hasNalimovBoundCutoff(SearchNode& node, ply_t depth, const QaplaNalimov::ProbeResult& result) {

	if (result.status != QaplaNalimov::Status::Ok) return false;
	if (result.outcome == QaplaNalimov::Outcome::Win && DRAW_VALUE < node.beta) return false;
	if (result.outcome == QaplaNalimov::Outcome::Loss && DRAW_VALUE > node.alpha) return false;
	// A draw has been cut as exact already, so only a bound that holds is left here.

	node.setCutoff(Cutoff::TABLEBASE, DRAW_VALUE);
	node.setTTEntry(node.positionHash, false, depth + SearchConfig::TABLEBASE_TT_DEPTH_BONUS,
		Move::EMPTY_MOVE, node.eval, DRAW_VALUE, node.alpha, node.beta);
	return true;
}

/**
 * Asks the Syzygy tables.
 *
 * The stored entry is only the true value of the position when nothing zeroing is
 * available - where a capture, an en passant capture or a promotion exists, the
 * generator was free to store whatever compresses best. That is what the non silent
 * move count decides, so this can only run after the moves have been generated.
 *
 * The value is a bound, not a score: the tables say "won", not "mate in seven". A win
 * may therefore only cut when it reaches beta and a loss only when it falls to alpha,
 * which matters all the more because a cursed win is worth barely a pawn here. A draw
 * is different: it is the exact value of the position, so it cuts in any window.
 */
bool Search::hasSyzygyCutoff(MoveGenerator& position, SearchNode& node, ply_t depth, uint32_t pieceCount) {

	// A root win found by the DTZ classification answers the fifty-move question differently
	// from this cutoff - running both would let a flat tablebase-win bound drown the actual
	// distance-to-mate signal the filtered root search is looking for (see rootmoves.h).
	if (_tbRootWin) return false;

	if (pieceCount > _tbCardinality) return false;

	// The depth limit only bites on the most expensive level; below it the tables are
	// small enough to be worth asking at any depth.
	if (pieceCount == _tbCardinality && depth < _tbProbeDepth) return false;

	if (node.getNonSilentMoveAmount() != 0) return false;
	if (position.getTotalHalfmovesWithoutPawnMoveOrCapture() != 0) return false;
	if (position.getBoardState().getCastlingRightsMask() != 0) return false;

	QaplaSyzygy::TbPosition tbPosition{};
	if (!QaplaSyzygy::buildTbPosition(position, tbPosition)) return false;

	const QaplaSyzygy::WdlEntry entry = QaplaSyzygy::probeWdlEntry(tbPosition);
	if (entry.status != QaplaSyzygy::Status::Ok) return false;

	_computingInfo._tbHits++;

	const value_t value = QaplaBasics::tablebaseWdlToValue(entry.value);

	// tb always returns a concrete value, there is no "unknown value" here.
	if (value > DRAW_VALUE && value < node.beta) {
		return false;
	}
	if (value < DRAW_VALUE && value > node.alpha) {
		return false;
	}

	// A draw is exact, not a bound: with best play there is nothing left to find here,
	// no win and no loss, so it cuts inside the window as well.
	node.setCutoff(Cutoff::TABLEBASE, value);

	// The answer does not depend on how deep the search is, so the entry gets a draft
	// well above the current one and survives long enough to spare the next probe.
	node.setTTEntry(node.positionHash, false, depth + SearchConfig::TABLEBASE_TT_DEPTH_BONUS,
		Move::EMPTY_MOVE, node.eval, value, node.alpha, node.beta);

	return true;
}

/**
 * Check, if it is reasonable to do a nullmove search
 */
bool Search::isNullmoveReasonable(MoveGenerator& position, SearchNode& node, ply_t depth, ply_t ply) {
	bool result = true;
	if (!SearchConfig::DO_NULLMOVE) {
		result = false;
	}
	/*
	else if (node.eval - 100 + 10 * depth < node.beta) {
		result = false;
	}
	*/
	// The null move only from a margin above beta, shrinking with the depth and when the position is improving:
	// eval >= beta - x * depth - y * improving + z, 5 / 20 / 75 from a CLOP (0 / 0 / 0 is the former eval >= beta).
	// SPRT 0.5.0-129 against Qapla HCE 1.0 at 19.5+0.1: H0 accepted after 9488 games, bounds -2/+3. Taken into 1.0-003
	// for the long time control: at 5 min + 1 s against Carp and Vajolet2 it recovered part of the loss (Volker).
	else if (node.adjustedEval < node.beta
		- tunable<SearchConfig::optimizeNullmove, "nullmoveEvalDepth", 5, 0, 20>() * depth
		- tunable<SearchConfig::optimizeNullmove, "nullmoveEvalImproving", 20, 0, 80>() * node.isImproving
		+ tunable<SearchConfig::optimizeNullmove, "nullmoveEvalConst", 75, 0, 400>()) {
		return false;
	}
	else if (position.getMaterialValue(position.isWhiteToMove()).midgame() + MaterialBalance::PAWN_VALUE_MG < node.beta) {
		result = false;
	}
	else if (node.remainingDepth <= SearchConfig::NULLMOVE_REMAINING_DEPTH) {
		result = false;
	}
	else if (node.noNullmove) {
		result = false;
	}
	else if (!position.sideToMoveHasQueenRookBishop(position.isWhiteToMove())) {
		result = false;
	}
	else if (position.isInCheck()) {
		result = false;
	}
	else if (node.beta >= MAX_VALUE - value_t(ply)) {
		result = false;
	}
	else if (node.beta <= -MAX_VALUE + value_t(ply)) {
		result = false;
	}
	else if (node.ttValue != NO_VALUE && node.isTTValueBelowBeta(position, ply)) {
		result = false;
	}
	else if (ply + depth < 3) {
		result = false;
	}
	else if (node.isPVNode()) {
		result = false;
	}

	return result;
}


/**
 * Check for a nullmove cutoff
 */
bool Search::isNullmoveCutoff(MoveGenerator& position, SearchStack& stack, ply_t depth, ply_t ply)
{
	SearchNode& node = stack[ply];
	if (!isNullmoveReasonable(position, node, depth, ply)) {
		return false;
	}
	assert(!position.isInCheck());
	SearchNode& childNode = stack[ply + 1];

	// Reduction in 1/1024 plies: a constant, a share of the depth and a share of the margin of the eval over beta, the
	// latter capped.
	// The verification depth is 10 (Volker: it is kept for zugzwang positions, never below 10).
	// SPRT 0.5.0-089 against 085 at 13.5+0.07 (Studio, tournament depth): H1 accepted, bounds -2/+3, 1524 games
	// Before (085 and earlier): a constant reduction of 4 plies and every cutoff verified.
	constexpr bool OPT = SearchConfig::optimizeNullmove;
	const int32_t evalMargin = node.adjustedEval - node.betaAtPlyStart;
	const int32_t reduction1024 = tunable<OPT, "nullmoveRConst", 2847, 0, 5694>()
		+ tunable<OPT, "nullmoveRDepth", 307, 0, 614>() * depth
		+ std::min(tunable<OPT, "nullmoveREval", 11, 0, 22>() * evalMargin, tunable<OPT, "nullmoveREvalCap", 3157, 0, 6314>());
	const ply_t R = reduction1024 / 1024;

	childNode.doMove(position, Move::NULL_MOVE);
	// isNullmoveCutoff is only reached from an INNER node, see checkEvalReleatedCutoffsAndSetEval
	{
		SearchDiagScope<SearchConfig::SEARCH_DIAG> diagScope(_computingInfo._diag, SearchDiag::NULL_MOVE);
		if constexpr (SearchConfig::SEARCH_DIAG) SearchEdges::set(SearchEdges::NULL_MOVE, depth);
		node.bestValue = -searchChild<SearchRegion::INNER>(
			position, stack, -node.beta, -node.beta + 1, depth - R - 1, ply + 1);
	}

	WhatIf::whatIf.moveSearched(position, _computingInfo, stack, Move::NULL_MOVE, depth - R - 1, ply, node.bestValue, "null");
	childNode.undoMove(position);
	bool isCutoff = node.bestValue >= node.beta;
	
	// A cutoff is verified by a search of the node itself from a minimum depth on
	if (isCutoff && depth - R - 1 >= 0 && depth >= tunable<OPT, "nullmoveVerifyDepth", 10, 0, 20>()) {
		position.computeAttackMasksForBothColors();
		// The verification searches this node again and overwrites its state, see VerificationSnapshot
		const auto snapshot = node.saveBeforeVerification();
		SearchDiagScope<SearchConfig::SEARCH_DIAG> diagScope(_computingInfo._diag, SearchDiag::VERIFY);
		const auto verify = negaMaxPreSearch(position, stack, node.alpha, node.beta, depth - R - 1, ply);
		node.restoreAfterVerification(snapshot);
		isCutoff = verify >= node.beta;
	}
	
	if (!isCutoff) {
		position.computeAttackMasksForBothColors();
		node.setToPlyStart();
	}
	// searchInfo.remainingDepth -= SearchConfig::getNullmoveVerificationDepthReduction(ply, searchInfo.remainingDepth);
	return isCutoff;
}

/**
 * ProbCut. A capture whose exchange value lifts the static eval to beta + margin is first searched by the quiescence
 * and then, if it still holds, by a search PROBCUT_REDUCTION plies shallower than the node, both with a null window
 * at beta + margin. If the reduced search holds as well, a full depth search would very probably reach beta, and the
 * node is cut. Only in non-PV inner nodes from PROBCUT_MIN_DEPTH on, not in check.
 * Margin 150 cp: SPRT 0.5.0-124 against 0.5.0-122 at 13.5+0.07 (Studio, tournament depth): stopped undecided after
 * 2810 games, bounds -2/+3.
 * Margin 210 cp: SPRT 0.5.0-125 against 0.5.0-122 at 13.5+0.07 (Studio, tournament depth): stopped undecided after
 * 10410 games, bounds -2/+3, LLR -1.40.
 * Switched off for that reason, the call in checkEvalReleatedCutoffsAndSetEval is commented out.
 */
// bool Search::isProbCut(MoveGenerator& position, SearchStack& stack, ply_t depth, ply_t ply) {
// 	SearchNode& node = stack[ply];
// 	if (depth < SearchConfig::PROBCUT_MIN_DEPTH) return false;
// 	if (node.sideToMoveIsInCheck || node.isPVNode() || node.adjustedEval == NO_VALUE) return false;
// 	if (node.beta >= MIN_MATE_VALUE || node.beta <= -MIN_MATE_VALUE) return false;
// 	constexpr bool OPT = SearchConfig::optimizeProbCut;
// 	const value_t probCutBeta = node.beta + tunable<OPT, "probCutMargin", 210, 0, 400>();
// 	if (probCutBeta >= MIN_MATE_VALUE) return false;
// 	const value_t seeThreshold = probCutBeta - node.adjustedEval;
//
// 	SearchNode& childNode = stack[ply + 1];
// 	MoveList moveList;
// 	position.genNonSilentMovesOfMovingColor(moveList);
// 	value_t value = -MAX_VALUE;
// 	bool isCutoff = false;
// 	for (uint32_t moveNo = 0; moveNo < moveList.getNonSilentMoveAmount() && !isCutoff; moveNo++) {
// 		const Move move = moveList[moveNo];
// 		if (!move.isCapture()) continue;
// 		if (_pruningSee.valueOfMoveSideToMoveViewNearThreshold(position, move, seeThreshold) < seeThreshold) continue;
// 		childNode.doMove(position, move);
// 		value = -_quiescence.search(false, position, _computingInfo, move, -probCutBeta, -probCutBeta + 1, ply + 1);
// 		if (value >= probCutBeta) {
// 			// The quiescence leaves the attack masks of other positions behind
// 			position.computeAttackMasksForBothColors();
// 			value = -searchChild<SearchRegion::INNER>(
// 				position, stack, -probCutBeta, -probCutBeta + 1, depth - SearchConfig::PROBCUT_REDUCTION, ply + 1);
// 		}
// 		WhatIf::whatIf.moveSearched(position, _computingInfo, stack, move, depth - SearchConfig::PROBCUT_REDUCTION, ply,
// 			value, "probcut");
// 		childNode.undoMove(position);
// 		position.computeAttackMasksForBothColors();
// 		isCutoff = value >= probCutBeta;
// 	}
// 	if (isCutoff) {
// 		node.bestValue = value;
// 	}
// 	else {
// 		node.setToPlyStart();
// 	}
// 	return isCutoff;
// }

namespace {
	// Values of the move number curve of the reduction at LmrBaseTable::MOVE_POINTS (moves 2, 5, 9, 16, 30)
	// 0.5.0-054 with the values 0 / 25 / 48 / 55 / 55 and 7 / 13 / 21 / 35: H0 accepted against 038 at 19.5+0.1,
	// bounds -2/+3, 6285 games. 0.5.0-060 (Volker): monotone curves, the move curve no longer falls at its end
	// (move 30 = move 16 = 70), move 5 lower (10), move 2 at -2.
	// SPRT 0.5.0-060 against 038 at 13.5+0.07 (Studio, tournament depth): H1 accepted, bounds -2/+3, 11791 games.
	// 0.5.0-061 (on 0.5.0-055): moves -7 / 12 / 45 / 71 / 77, depths 9 / 18 / 20 / 31. Stopped undecided against 055
	// after 7231 games.
	// 0.5.0-063 (Volker): the values of 060 on 055, to be proven against 055 - a proof against 038 cannot be carried
	// over. SPRT 0.5.0-063 against 055 at 13.5+0.07 (Studio, tournament depth): H1 accepted, bounds -2/+3,
	// 3170 games.
	template <bool OPT>
	std::array<int32_t, LmrBaseTable::POINTS> lmrMoveValues() {
		return { tunable<OPT, "lmrMove2", -2, -30, 30>(), tunable<OPT, "lmrMove5", 10, 0, 50>(),
			tunable<OPT, "lmrMove9", 40, 0, 96>(), tunable<OPT, "lmrMove16", 70, 0, 110>(),
			tunable<OPT, "lmrMove30", 70, 0, 110>() };
	}

	// Values of the depth curve of the reduction at LmrBaseTable::DEPTH_POINTS (depths 1, 4, 8, 15, 30)
	template <bool OPT>
	std::array<int32_t, LmrBaseTable::POINTS> lmrDepthValues() {
		return { tunable<OPT, "lmrDepth1", 9, 0, 14>(), tunable<OPT, "lmrDepth4", 19, 0, 26>(),
			tunable<OPT, "lmrDepth8", 21, 0, 42>(), tunable<OPT, "lmrDepth15", 23, 0, 70>(),
			LmrBaseTable::DEPTH_LAST_VALUE };
	}

	const LmrBaseTable LMR_BASE_TABLE = [] {
		LmrBaseTable table;
		table.build(lmrMoveValues<false>(), lmrDepthValues<false>());
		return table;
	}();

	template <bool OPT>
	const LmrBaseTable& lmrBaseTable() {
		if constexpr (!OPT) {
			return LMR_BASE_TABLE;
		}
		else {
			// The values can be changed by UCI between searches. Every thread keeps its own table and rebuilds it
			// when they changed.
			thread_local LmrBaseTable table;
			thread_local std::array<int32_t, LmrBaseTable::POINTS> builtMoveValues{};
			thread_local std::array<int32_t, LmrBaseTable::POINTS> builtDepthValues{};
			thread_local bool built = false;
			const auto moveValues = lmrMoveValues<true>();
			const auto depthValues = lmrDepthValues<true>();
			if (!built || moveValues != builtMoveValues || depthValues != builtDepthValues) {
				table.build(moveValues, depthValues);
				builtMoveValues = moveValues;
				builtDepthValues = depthValues;
				built = true;
			}
			return table;
		}
	}
}

ply_t Search::computeLMR(SearchNode& node, MoveGenerator& position, ply_t depth, ply_t ply, Move move, bool losingCapture,
	bool isCheck)
{

	// Ability to disable history for a ply
	// if (node->mDisableHist) return 0;
	constexpr bool OPT = SearchConfig::optimizeLMR;

	constexpr ply_t MIN_PLY = 1;

	const int32_t moveNo = static_cast<int32_t>(node.movesTried);

	if (ply <= MIN_PLY) return 0;

	// A checking move - a checking capture included - has a reduction of its own: the base value less an offset,
	// divided by a divisor of its own. Release 1.1 topic 1: later checks are searched at full depth today and carry a
	// large share of the tree at high depth. At the default offset (above the largest base value) the reduction is 0,
	// as it was before the formula existed.
	if (isCheck) {
		constexpr bool OPT_CHECK = SearchConfig::optimizeLmrCheck;
		const int32_t checkNumerator = lmrBaseTable<OPT>().get(depth, moveNo)
			- tunable<OPT_CHECK, "lmrCheckOffset", 2048, 0, 2048>();
		return static_cast<ply_t>(std::max(checkNumerator, 0) / tunable<OPT_CHECK, "lmrCheckDivisor", 400, 133, 1024>());
	}

	// Captures that SEE does not rate as loosing are never reduced. A loosing capture is reduced by 1 ply, whatever it
	// takes. Tested 0.5.0-050 against 0.5.0-038: at 2+0.004 undecided after 20000 games, at tournament depth
	// (13.5+0.07, 12 engines) H1 accepted after 7336 games, bounds -2/+3.
	// Tested 0.5.0-047: reduced like a quiet move less one ply per 100 cp of the captured piece: H0 accepted,
	// bounds -2/+3, 8391 games. Tested 0.5.0-048: pawn 2, knight and bishop 1, rook and queen 0: undecided,
	// bounds -2/+3, 20000 games. Reducing the loosing ones by a tuned amount was tried in 0.4.0-049 and did not pay.
	// Only from the fourth move on, as tested: the LMR of quiet moves starts at the second move since the spline base.
	if (move.isCapture()) return losingCapture && moveNo > 3;

	// The base reduction is the product of a curve over the move number and one over the remaining depth, each a
	// monotone spline through five points (LmrBaseTable). Shared by all node types; only the divisor tells PV nodes
	// apart. It replaces two clamped linear ramps whose move ramp jumped from 23 to 51 between moves 6 and 7.
	int32_t numerator = lmrBaseTable<OPT>().get(depth, moveNo);

	// One divisor per node type: PV, a node that ever was on the PV (tt pv bit), cut and all. PV is reduced least, then
	// tt pv, all, cut most.
	constexpr bool OPT_DIVISOR = SearchConfig::optimizeLmrDivisor;
	int32_t divisor = node.isPVNode() ? tunable<OPT_DIVISOR, "lmrPvDivisor", 620, 256, 768>()
		: node.ttPv ? tunable<OPT_DIVISOR, "lmrTtPvDivisor", 432, 133, 768>()
		: node.isCutNode() ? tunable<OPT_DIVISOR, "lmrCutDivisor", 207, 133, 389>()
		: tunable<OPT_DIVISOR, "lmrAllDivisor", 280, 133, 389>();
	// A pawn no opponent pawn can stop is reduced less than another quiet move, and by the same
	// value it is also skipped later, as the move count pruning reads the reduction. A promotion
	// counts as such a push.
	// Tested 0.4.0-051: +6.0 Elo, 8883 games
	if (PassedPawn::isPassedPawnPush(position, move)) {
		divisor += tunable<OPT, "lmrPassedPawnDivisorAdd", 112, 0, 224>();
	}
	// Extra reduction where a reduction already happens and the position is not improving.
	if (!node.isImproving && numerator >= divisor) {
		numerator += tunable<OPT, "lmrNotImprovingAdd", 133, 0, 266>();
	}
	// A move with a good history is reduced less, one with a bad history more. The butterfly values saturate at about +-historyGravity (14000), so at a factor
	// of 19 the strongest history shifts the reduction by about one ply of a non PV node (divisor 261).
	// The factor belongs to the history group: its scale is the history's scale.
	// Tested on d225a32 (0.5.0-034 plus the futility cleanup): 40 against 0: H1 accepted, bounds -2/+3, 4257 games, 51.68 %
	// At tournament depth (CLAUDE.md), on 0.5.0-036: 52 against 40 at 13.5+0.07: H1 accepted, bounds -2/+3, 10714 games.
	constexpr bool OPT_HISTORY = SearchConfig::optimizeHistory;
	numerator -= _butterflyBoard->getValue(move) * tunable<OPT_HISTORY, "lmrHistoryFactor", 52, 0, 104>() / 1024;

	// Experiment (diag only): a least reduction for every later quiet move, 0 = unchanged
	const ply_t minQuiet = tunable<SearchConfig::SEARCH_DIAG, "lmrMinQuiet", 0, 0, 4>();
	return std::max(static_cast<ply_t>(std::max(numerator, 0) / divisor), minQuiet);
}

value_t Search::negaMaxPreSearch(MoveGenerator& position, SearchStack& stack, value_t alpha, value_t beta, ply_t depth, ply_t ply) {
	SearchNode& node = stack[ply];
	SearchNode& childNode = stack[ply + 1];
	node.setFromParentNode(position, stack[ply - 1], alpha, beta, depth, false);
	// The verification of a null move cutoff searches the node's own moves, so the side to move has to play a real move
	// first. Below that move null moves are allowed again: the verification must not search its whole subtree without
	// them (0.5.0-094 did, 0.5.0-138 removed it as a bug, Volker 2026-12-12).
	// Must be after setFromParentNode
	node.probeTT(false, alpha, beta, depth, ply);
	computeMoves(position, node);
	Move curMove;
	while (!(curMove = selectNextMove(position, stack, node)).isEmpty()) {

		childNode.doMove(position, curMove);
		if constexpr (SearchConfig::SEARCH_DIAG) SearchEdges::set(SearchEdges::VERIFY, depth);
		const auto result = -negaMax<SearchRegion::INNER>(position, stack, -node.alpha - 1, -node.alpha, depth - 1, ply + 1);
		node.setSearchResult(result, childNode, curMove);
		WhatIf::whatIf.moveSearched(position, _computingInfo, stack, curMove, depth - 1, ply, result, "PRE");
		childNode.undoMove(position);

		if (node.isFailHigh()) break;
	}

	// Attack masks are lazily computed. Dont forget to recreate them, if you search again
	return node.bestValue;
}

/**
 * Compute internal iterative deepening
 * IID modifies variables from stack[ply] (like move counter, search depth, ...)
 * Thus it must be called before setting the stack in negamax (setFromPreviousPly).
 */
template <Search::SearchRegion TYPE>
ply_t Search::iir(const SearchStack& stack, ply_t depth, ply_t ply) {
	// A near leaf node never reaches the minimal depth below
	if constexpr (TYPE == SearchRegion::NEAR_LEAF) return 0;
	else {
		const SearchNode& node = stack[ply];

		if (!SearchConfig::DO_IIR) return 0;
		if (depth <= SearchConfig::IIR_MIN_DEPTH) return 0;
		// Any move worth trying first is enough, from the hash or from the previous iteration.
		if (!node.getTTMove().isEmpty()) return 0;
		if (node.hasPVMove()) return 0;
		// Every node is reduced: PV, cut and all nodes. Up to 0.5.0-066 the node types were swapped (see
		// childNodeType) and the condition here read "cut" - so the IIR reduced the real all nodes only, and
		// 0.5.0-067 kept that with corrected types. Moving it to the cut nodes only
		// lost: 0.5.0-070, H0 after 2503 games, with node count +57 %. In Qapla the reduction in all nodes saves
		// most, as every move of an all node is searched.
		// TODO: test a reduction for all nodes in the LMR - it may do better what the IIR does in all nodes here,
		// and then the IIR could leave all nodes out.
		// Tested 0.4.0-060: PV nodes only, (real) all nodes left out: -8.4 Elo, 5597 games
		// Tested 0.4.0-053: the same idea as a pre search (IID) in (real) all nodes: -7.0 Elo, 7049 games

		return SearchConfig::IIR_REDUCTION;
	}
}

template <Search::SearchRegion TYPE>
ply_t Search::se(MoveGenerator& position, SearchStack& stack, value_t alpha, value_t beta, ply_t depth, ply_t ply) {
	// Near leaf nodes are searched with a depth below the minimal depth required below
	if constexpr (TYPE == SearchRegion::NEAR_LEAF) return 0;
	constexpr bool IS_PV = TYPE == SearchRegion::PV;
	// The extension in non pv nodes is switchable as a whole, see search-config.h
	// Tested 0.5.0-078: also in non pv nodes with the tt pv bit (non pv margins): H0 accepted, bounds -2/+3, 3542 games
	// Tested 0.5.0-079: also in cut nodes (non pv margins): H0 accepted, bounds -2/+3, 890 games
	if constexpr (!IS_PV && !SearchConfig::DO_SE_IN_NON_PV) return 0;
	if (!SearchConfig::DO_SE_EXTENSION) return 0;
	SearchNode& node = stack[ply];
	SearchNode& childNode = stack[ply + 1];
	SearchNode& parentNode = stack[ply - 1];

	// Do not double extend check moves
	if (SearchConfig::DO_CHECK_EXTENSIONS && node.sideToMoveIsInCheck) return 0;

	// We need a certain search depth left to efficiently calculate a singular extension
	if (depth < 4) return 0;

	// Limit maximal extension depth
	if (ply + depth > std::min(stack[0].remainingDepth * 2, int(SearchConfig::MAX_SEARCH_DEPTH))) return 0;

	node.setFromParentNode(position, parentNode, alpha, beta, depth, false);
	
	// Must be after setFromParentNode
	node.probeTT(false, alpha, beta, depth, ply);

	// No se, if tt does not have a good move value (> alpha). With a tt value <= alpha the
	// value is an upper bound only, thus other moves failing below it prove nothing.
	if (node.ttValueIsLessOrEqualAlpha) return 0;
	// We need a ttValue to have something to search for
	if (node.ttValue == NO_VALUE) return 0;

	// Singular extension based on tt move. Only, if the search found a value > alpha it found a "best move" in the position and is able to store it to
	// the transposition table
	auto ttMove = node.getTTMove();
	// Minimal depth the tt move must have been searched with to be tested at all,
	// a constant distance to the current depth instead of a share of it
	const ply_t ttMinDepth =
		depth - tunable<SearchConfig::optimizeSE, "seTTMinDepthReduction", 6, 0, 12>();
	// Depth used to search the remaining moves against the singular margin
	const ply_t seDepth =
		depth * 100 / tunable<SearchConfig::optimizeSE, "seDepthDivisor", 200, 100, 300>();
	if (ttMove.isEmpty()) return 0;
	// We require a certain search depth for the tt move to be considered for a singular extension
	if (node.ttDepth < ttMinDepth) return 0;
	// No se, if the tt already shows a mate or equivalent value
	if (node.ttValue != NO_VALUE && (node.ttValue < -MIN_MATE_VALUE || node.ttValue > MIN_MATE_VALUE)) return 0;

	// The margin the remaining moves must fail below to make the tt move singular. PV and non
	// PV nodes get their own values, the tt value is a much weaker information in a non PV node
	node.setSE(IS_PV
		? tunable<SearchConfig::optimizeSE, "sePvMarginConst", 1, -100, 300>()
			+ tunable<SearchConfig::optimizeSE, "sePvMarginFactor", 4, 0, 100>() * depth
		: tunable<SearchConfig::optimizeSE, "seNonPvMarginConst", 0, -100, 300>()
			+ tunable<SearchConfig::optimizeSE, "seNonPvMarginFactor", 4, 0, 100>() * depth);
	_computingInfo._nodesSearched++;
	if constexpr (SearchConfig::SEARCH_DIAG) {
		_computingInfo._diag.node(false);
		_computingInfo._diag.treeNode(ply, seDepth);
	}

	// Cutoffs checks all kind of cutoffs including futility, nullmove, bitbase and others 
	if (checkEvalReleatedCutoffsAndSetEval<SearchRegion::NEAR_LEAF>(position, stack, node, seDepth, ply)) return 0;

	// A pv node is never cut. Its value is needed exactly, and the reduced se search is no
	// basis to drop the pv move without having searched it
	constexpr bool doMultiCut = SearchConfig::DO_MULTI_CUT && !IS_PV;

	computeMoves(position, node);
	Move curMove;
	while (!(curMove = selectNextMove(position, stack, node)).isEmpty()) {
		if (curMove == ttMove) continue;

		childNode.doMove(position, curMove);
		SearchDiagScope<SearchConfig::SEARCH_DIAG> diagScope(_computingInfo._diag, SearchDiag::SE);
		if constexpr (SearchConfig::SEARCH_DIAG) SearchEdges::set(SearchEdges::SE, seDepth);
		const auto result = -negaMax<SearchRegion::INNER>(position, stack, -node.alpha - 1, -node.alpha, seDepth - 1, ply + 1);
		node.setSearchResult(result, childNode, curMove);
		WhatIf::whatIf.moveSearched(position, _computingInfo, stack, curMove, seDepth - 1, ply, result, "SE");
		childNode.undoMove(position);

		// A move reaching beta ends the search, the tt move is not singular either way
		if (doMultiCut && result >= beta) break;

		if (node.isFailHigh()) break;
	}

	// Attack masks are lazily computed. We need to make sure to recompute them, if we like to search twice in the same position
	position.computeAttackMasksForBothColors();

	// Multi cut: the tt move is expected to fail high and one more move reached beta as well.
	// Two moves above beta, thus the node is not singular but expected to fail high itself and
	// the whole subtree is cut. The search is already done, this costs nothing extra. Mate
	// values are left out, the reduced search is far too shallow to claim a mate.
	// The caller returns this value instead of searching the node, see negaMax step 5
	if (doMultiCut && node.bestValue >= beta && node.bestValue < MIN_MATE_VALUE) {
		node.setCutoff(Cutoff::MULTI_CUT, node.bestValue);
		return 0;
	}

	return node.isFailHigh() ? 0: 1;
}

/**
 * Checks for a cutoff not requiering search or eval
 */
template <Search::SearchRegion TYPE>
bool Search::nonSearchingCutoff(MoveGenerator& position, SearchStack& stack, SearchNode& node, value_t alpha, value_t beta, ply_t depth, ply_t ply) {
	assert(ply >= 1);

	node.cutoff = Cutoff::NONE;
	node.setHashSignature(position);

	// The bound itself is unreachable as well - the best value reachable at ply q is
	// MAX_VALUE - q - 1 - so it belongs inside the test, as in Quiescence::search.
	// Tested 0.5.0-018, SPRT h0 = -10, h1 = 0: H0 accepted once, H1 accepted in both repeats.
	if (TYPE != SearchRegion::PV && alpha >= MAX_VALUE - value_t(ply)) {
		node.setCutoff(Cutoff::FASTER_MATE_FOUND, MAX_VALUE - value_t(ply));
	}
	else if (TYPE != SearchRegion::PV && beta <= -MAX_VALUE + value_t(ply)) {
		node.setCutoff(Cutoff::FASTER_MATE_FOUND, -MAX_VALUE + value_t(ply));
	}
	// Insufficient material is a draw of the position: DRAW_VALUE. The repetition and the fifty move rule are the
	// only draws by rule and the only sources of a 0 in the whole search; their 0 is never stored (see DRAW_VALUE).
	else if (position.drawDueToMissingMaterial()) {
		node.setCutoff(Cutoff::NOT_ENOUGH_MATERIAL, DRAW_VALUE);
	}
	else if (stack.isDrawByRepetitionInSearchTree(position, ply)) {
		node.setCutoff(Cutoff::DRAW_BY_REPETITION, 0);
	}
	else if (position.getTotalHalfmovesWithoutPawnMoveOrCapture() >= 100) {
		node.setCutoff(Cutoff::DRAW_BY_50_MOVES_RULE, 0);
	}
	else if (ply >= SearchConfig::MAX_SEARCH_DEPTH) {
		node.setCutoff(Cutoff::MAX_SEARCH_DEPTH, Eval::eval(position, &_pawnTT, ply));
	}
	else if (TYPE != SearchRegion::NEAR_LEAF && stack[0].remainingDepth > 1 && _isMaster && _clockManager->emergencyAbort()) {
		node.setCutoff(Cutoff::ABORT, -MAX_VALUE);
	}
	else if (_isMaster ? _clockManager->stopOnNodeTarget(_computingInfo.getTotalNodes()) : isSearchStopped()) {
		node.setCutoff(Cutoff::ABORT, -MAX_VALUE);
	}

	WhatIf::whatIf.cutoff(position, _computingInfo, stack, ply, node.cutoff);
	return node.cutoff != Cutoff::NONE;
}

/**
 * Negamax algorithm for plys 1..n
 */
template <Search::SearchRegion TYPE>
value_t Search::negaMax(MoveGenerator& position, SearchStack& stack, value_t alpha, value_t beta, ply_t depth, ply_t ply) {

	SearchNode& node = stack[ply];
	node.pv.setEmpty(ply);
	// Diagnostic: counted before any cutoff (tt, draw, mate distance), where Stockfish counts its search() nodes
	if constexpr (SearchConfig::SEARCH_DIAG) {
		if (depth >= 0) {
			_computingInfo._diag.treeNode(ply, depth);
			SearchEdges::count(depth);
		}
		else SearchEdges::kind = SearchEdges::UNKNOWN;
	}

	// 1. Detect direct cutoffs without requiring search or eval
	// This includes checking the hash and setting the hash information like ttMove
	if (nonSearchingCutoff<TYPE>(position, stack, node, alpha, beta, depth, ply)) {
		switch (node.cutoff) {
		case Cutoff::FASTER_MATE_FOUND: lastOrigin = Origin::MATE; break;
		case Cutoff::NOT_ENOUGH_MATERIAL: lastOrigin = Origin::DRAW; break;
		case Cutoff::DRAW_BY_REPETITION: case Cutoff::DRAW_BY_50_MOVES_RULE: lastOrigin = Origin::DRAW_RULE; break;
		case Cutoff::MAX_SEARCH_DEPTH: lastOrigin = Origin::EVAL; break;
		default: lastOrigin = Origin::ABORT; break;
		}
		return node.bestValue;
	}
	SearchNode& parentNode = stack[ply - 1];

	// 2. Quiescense search
	if (depth < 0) {
		return _quiescence.search(TYPE == SearchRegion::PV, position, _computingInfo, node.previousMove, alpha, beta, ply);
	}

	[[maybe_unused]] const auto nodesSearched = _computingInfo._nodesSearched;
	/*
	if (nodesSearched == 161) {
		position.print();
		for (int i = 0; i < ply; i++) {
			stack[i].printTTEntry();
		}
	}
	*/
	_computingInfo._nodesSearched++;
	if constexpr (SearchConfig::SEARCH_DIAG) {
		_computingInfo._diag.node(false, TYPE == SearchRegion::PV);
	}

	// 3. Probe the hash table. This will set the hash information to the node.
	// The required hash signature is set in nonSearchingCutoff
	if (node.probeTT(TYPE == SearchRegion::PV, alpha, beta, depth, ply)) {
		node.setCutoff(Cutoff::HASH);
		lastOrigin = Origin::TT;
		return node.bestValue;
	}
	WhatIf::whatIf.moveSelected(position, _computingInfo, stack, node.previousMove, depth, ply);

	// 4. Internal iterative reduction. A node with no move to try first is expensive and its
	// result unreliable, so it is searched shallower. Must be before node.setFromParentNode,
	// which hands the depth on to the node.
	depth -= iir<TYPE>(stack, depth, ply);

	// From here on the node orders its quiet moves: in the singular extension search, the null move
	// verification and the move loop. They read the rows of the continuation history for the moves
	// played after the move into this node and after the moves before it.
	_continuationHistory->setRows(stack, ply, node.continuationRows);

	// 5. Singular extension for the tt move, computed for PV and non PV nodes, see se()
	const auto seExtension = se<TYPE>(position, stack, alpha, beta, depth, ply);

	// se() cuts the node, if it finds a second move above beta, see multi cut in se().
	// Must be before setFromParentNode, as that resets the cutoff
	if (node.cutoff == Cutoff::MULTI_CUT) {
		WhatIf::whatIf.cutoff(position, _computingInfo, stack, ply, node.cutoff);
		lastOrigin = Origin::MULTI_CUT;
		return node.bestValue;
	}

	// 6. Setting node values from parent node, must be after seExtensions
	// We need only stable information from parent node; the node type and the previous move.
	node.setFromParentNode(position, parentNode, alpha, beta, depth, TYPE == SearchRegion::PV);
	

	// 7. Check all kind of early cutoffs including futility, nullmove and others
	// Additionally set eval. This is done as late as possible, as it is very time consuming. Some cutoff checks needs eval.
	if (checkEvalReleatedCutoffsAndSetEval<TYPE>(position, stack, node, depth, ply)) {
		WhatIf::whatIf.cutoff(position, _computingInfo, stack, ply, node.cutoff);
		lastOrigin = node.cutoff == Cutoff::REVERSE_FUTILITY ? Origin::RFP : Origin::NULL_MOVE;
		return node.bestValue;
	}

	computeMoves(position, node);

	// 7b. Ask the tablebases. It has to be here and not earlier: the move list decides whether
	// the stored entry is exact, the hash probe above keeps a repeated position cheap, and the
	// eval the value builds on has just been set.
	if (hasTablebaseCutoff(position, node, depth, ply)) {
		WhatIf::whatIf.cutoff(position, _computingInfo, stack, ply, node.cutoff);
		lastOrigin = Origin::TABLEBASE;
		return node.bestValue;
	}

	node.computeCheckGivingSquares(position);
	node.computeOpponentAttackMask(position);
	// 8. Calculate additional node wide search extensions
	if (TYPE == SearchRegion::PV) depth = node.extendSearch(position, stack[0].remainingDepth);

	moveLoop<TYPE, false>(position, stack, node, depth, seExtension, ply, Move::EMPTY_MOVE, false, 0);

	// 6. Update tt and killer, but not if search is aborted as then bestValue and bestMove may be wrong.
	// Every cutoff has returned above and the first move is always searched (pruning needs a
	// bestValue), so the move loop leaves a real value. bestMove stays empty on a fail low.
	if (!isSearchStopped()) {
		assert(node.cutoff == Cutoff::NONE && node.bestValue != -MAX_VALUE);
		if constexpr (SearchConfig::SEARCH_DIAG) {
			_computingInfo._diag.treeOutcome(uint32_t(node.getNodeType()), node.bestValue >= node.beta,
				node.movesTried == 1, depth);
		}
		// The node owns the hash of its own position: it was stored on entry, and by the
		// time the ply terminates every move tried below has been taken back.
		assert(node.positionHash == position.computeBoardHash());
		node.setTTEntry(node.positionHash, TYPE == SearchRegion::PV);
		updateCorrectionHistory(position, node, depth);
		if (!node.bestMove.isEmpty()) {
			node.killerMove.setKiller(node.bestMove);
			// The best move of a node in check is an evasion: it says little about the quiet moves of the
			// positions without check, so it does not enter the history tables (Volker 2026-11-19, 0.5.0-046)
			// SPRT 0.5.0-046 against 038 at 29+0.15 (Linux, tournament depth): H1 accepted, bounds -2/+3, 13967 games
			if (!node.sideToMoveIsInCheck) {
				_butterflyBoard->newBestMove(node.bestMove, depth,
					node.moveProvider.getTriedMoves(), node.moveProvider.getTriedMovesAmount());
				_continuationHistory->newBestMove(node.continuationRows, node.bestMove, depth,
					node.moveProvider.getTriedMoves(), node.moveProvider.getTriedMovesAmount());
			}
			// Quiet moves only: a capture would only take the place of a quiet answer, the
			// capture stages order captures
			if (!node.bestMove.isCaptureOrPromote()) {
				_continuationHistory->setMove(stack, ply, node.bestMove);
			}
		}
	}
	// Inform the user about advances in search
	if (TYPE != SearchRegion::NEAR_LEAF && _isMaster) {
		_computingInfo.setHashFullInPermill(node.getHashFillRateInPermill());
		collectThreadTotals();
		_computingInfo.printSearchInfo(_clockManager->isTimeToSendNextInfo());
	}
	lastOrigin = node.bestOrigin;
	return node.bestValue;
}

bool Search::seePrune(MoveGenerator& position, Move move, bool isCheck, value_t losingCaptureValue,
	bitBoard_t opponentAttacks, ply_t depth, ply_t lmr)
{
	constexpr bool OPT = SearchConfig::optimizeSeePruning;
	// Quiet moves use lmrDepth, the depth of the reduced search
	// A promotion is never pruned this way: SEE does not see the gain of the promotion
	if (move.isPromote()) return false;
	// A non capturing move loses nothing, unless the opponent attacks its destination - or its departure: a slider
	// behind the moving piece reaches the destination through the square it leaves. Neither attacked, the exchange
	// value is 0 and the move is never pruned, so the SEE is not computed. The attack mask is computed with the own
	// king removed and holds every attack the SEE sees.
	if (!move.isCapture()
		&& (opponentAttacks & (squareToBB(move.getDestination()) | squareToBB(move.getDeparture()))) == 0) {
		return false;
	}
	if (move.isCapture()) {
		// A capture the ordering did not defer has the value 0 here and is never pruned
		if constexpr (!SearchConfig::DO_SEE_PRUNING_CAPTURES) return false;
		// SPRT 0.5.0-081 against 072 at 29+0.15 (Linux, tournament depth): H1 accepted, bounds -2/+3, 2817 games
		else return losingCaptureValue < -tunable<OPT, "seePruneCapture", 114, 0, 228>() * depth;
	}
	if (isCheck) {
		if constexpr (!SearchConfig::DO_SEE_PRUNING_CHECKS) return false;
		else return _pruningSee.valueOfMoveSideToMoveView(position, move)
			// SPRT 0.5.0-083 against 081 at 29+0.15 (Linux, tournament depth): H1 accepted, bounds -2/+3, 17755 games
			// SPRT 0.5.0-085 (the same on 082) against 082 at 29+0.15 (Linux): H1 accepted, bounds -2/+3, 5351 games
			< -tunable<OPT, "seePruneCheck", 77, 0, 154>() * depth;
	}
	if constexpr (!SearchConfig::DO_SEE_PRUNING_QUIET) return false;
	else {
		const value_t lmrDepth = std::max(0, depth - 1 - lmr);
		return _pruningSee.valueOfMoveSideToMoveView(position, move)
			// SPRT 0.5.0-082 against 081 at 13.5+0.07 (Studio, tournament depth): H1 accepted, bounds -2/+3, 11181 games
			< -tunable<OPT, "seePruneQuiet", 14, 0, 28>() * lmrDepth * lmrDepth;
	}
}

template <Search::SearchRegion TYPE, bool SPLIT>
void Search::moveLoop(MoveGenerator& position, SearchStack& stack, SearchNode& splitNode,
	ply_t depth, ply_t seExtension, ply_t ply, Move firstMove, bool firstLosingCapture, value_t firstLosingCaptureValue)
{
	SearchNode& node = stack[ply];
	SearchNode& childNode = stack[ply + 1];
	value_t result;
	Move curMove = firstMove;
	bool curLosingCapture = firstLosingCapture;
	value_t curLosingCaptureValue = firstLosingCaptureValue;
	[[maybe_unused]] const int32_t diagType = node.isPVNode() ? 0 : node.isCutNode() ? 1 : 2;
	[[maybe_unused]] bool diagMcp = false;
	if constexpr (SearchConfig::SEARCH_DIAG && !SPLIT) SearchEdges::loopNode(diagType, depth);

	// Loop through all moves
	while (true) {
		// Take the next move from the node that owns the list. At a split point the list, the
		// window and the best value are shared, so they are read under the lock together.
		if (curMove.isEmpty()) {
			SplitLock<SPLIT> lock(splitNode.splitMutex);
			if constexpr (SPLIT) {
				if (splitNode.isFailHigh()) break;
			}
			curMove = selectNextMove(position, stack, splitNode);
			if (curMove.isEmpty()) break;
			// A capture handed out in the last stage is one that SEE rated as loosing; read with the move,
			// under the same lock
			curLosingCapture = curMove.isCapture() && splitNode.selectStage == MoveType::REMAINING_MOVES;
			curLosingCaptureValue = curLosingCapture ? splitNode.moveProvider.loosingCaptureValueSideToMoveView() : 0;
			if constexpr (SPLIT) {
				node.alpha = splitNode.alpha;
				node.bestValue = splitNode.bestValue;
				node.movesTried = splitNode.movesTried;
			}
		}

		// A node with enough depth left opens itself as split point when a thread waits for
		// work: the helper joins this loop and takes moves from the same list, see
		// helpAtSplitPoint. Never on the first move - its result sets the window the others
		// are searched with - and never on the last, this thread would only wait for it. The
		// rest of the loop runs in the split instantiation, this one is done then. Near leaf
		// nodes carry none of this.
		if constexpr (TYPE != SearchRegion::NEAR_LEAF && !SPLIT) {
			if (_threads && depth >= 3 && node.movesTried > 1 && !node.isLastMove()
				&& _threads->hasWaitingThread()
				&& openSplitPoint(stack, node, depth, seExtension, ply, TYPE == SearchRegion::PV)) {
				moveLoop<TYPE, true>(position, stack, node, depth, seExtension, ply, curMove, curLosingCapture,
					curLosingCaptureValue);
				closeSplitPoint(position, stack, node, ply);
				return;
			}
		}

		// The singular extension belongs to the move se() proved to be singular, not to the node.
		// It cannot add on top of the check extension, as se() returns 0 for a node in check.
		const ply_t moveExtension = curMove == node.getTTMove() ? seExtension : 0;
		const ply_t moveDepth = moveExtension > 0 ?
			std::min(depth + moveExtension, stack[0].remainingDepth * 2) : depth;
		SearchDiagScope<SearchConfig::SEARCH_DIAG> extendedScope(_computingInfo._diag, SearchDiag::EXTENDED, moveDepth > depth);

		// Late move reduction from the second move on, checks included; futility and move count pruning from the fourth,
		// never for a check
		const bool isLaterMove = node.movesTried > 1;
		const bool isCheck = isLaterMove && node.isCheckMove(position, curMove);
		const bool doMovePrunings = isLaterMove && !isCheck && node.movesTried > 3;
		// lmr is needed for move count pruning and late move reduction search
		const auto lmr = isLaterMove ? computeLMR(node, position, depth, ply, curMove, curLosingCapture, isCheck) : 0;
		// Diagnostic: the subtree of a move searched without reduction, by the reason it is not reduced
		SearchDiagScope<SearchConfig::SEARCH_DIAG> firstScope(_computingInfo._diag, SearchDiag::FIRST_MOVE,
			node.movesTried == 1);
		SearchDiagScope<SearchConfig::SEARCH_DIAG> checkScope(_computingInfo._diag, SearchDiag::CHECK_FULL,
			isCheck && lmr == 0);
		SearchDiagScope<SearchConfig::SEARCH_DIAG> captureScope(_computingInfo._diag, SearchDiag::CAPTURE_FULL,
			isLaterMove && !isCheck && lmr == 0 && curMove.isCapture());
		SearchDiagScope<SearchConfig::SEARCH_DIAG> quietScope(_computingInfo._diag, SearchDiag::QUIET_FULL,
			isLaterMove && !isCheck && lmr == 0 && !curMove.isCapture());
		// Never skip moves when escaping from mate and in positions with pawns only.
		if (doMovePrunings && node.bestValue > -MIN_MATE_VALUE && position.hasMoreThanPawns()) {
			
			// 1. Futility pruning: skip quiet moves in late move loop when position is too bad
			if (node.canPruneFutility(position, curMove)) {
				curMove.setEmpty();
				continue;
			}

			// 2. Move count pruning, for quiet moves only: a loosing capture is reduced, never skipped
			if (lmr > 0 && depth - lmr < 0 && !curMove.isCapture()) {
				if constexpr (SearchConfig::SEARCH_DIAG) {
					if (!diagMcp) SearchEdges::mcpStart(diagType, depth, node.movesTried);
					diagMcp = true;
				}
				curMove.setEmpty();
				continue;
			}
		}

		// 3. SEE pruning, from the second move on and for checks as well
		if constexpr (SearchConfig::DO_SEE_PRUNING_CAPTURES || SearchConfig::DO_SEE_PRUNING_CHECKS
			|| SearchConfig::DO_SEE_PRUNING_QUIET) {
			if (isLaterMove && node.bestValue > -MIN_MATE_VALUE && position.hasMoreThanPawns()
				&& seePrune(position, curMove, isCheck, curLosingCaptureValue, node.opponentAttackMask, depth, lmr)) {
				curMove.setEmpty();
				continue;
			}
		}

		[[maybe_unused]] const uint64_t pvChangeStart = _computingInfo._nodesSearched;
		childNode.doMove(position, curMove);

		// 3. Late move reduction search
		// We continue with the next move, if the lmr search returns a value less than alpha
		if (lmr > 0) {
			{
				SearchDiagScope<SearchConfig::SEARCH_DIAG> diagScope(_computingInfo._diag, SearchDiag::LMR);
				if constexpr (SearchConfig::SEARCH_DIAG) SearchEdges::set(SearchEdges::LMR, depth, node.movesTried,
					node.isPVNode() ? 0 : node.isCutNode() ? 1 : 2);
				result = -searchChild<TYPE>(
					position, stack, -node.alpha - 1, -node.alpha, moveDepth - 1 - lmr, ply + 1);
			}
			WhatIf::whatIf.moveSearched(position, _computingInfo, stack, curMove, moveDepth - 1 - lmr, ply, result, "LMR");
			if (result <= node.alpha) {
				childNode.undoMove(position);
				// A stopped search returns no value worth keeping, at a split point it must not
				// reach the owner's node
				if constexpr (SPLIT) {
					if (isSearchStopped()) break;
				}
				// We improve value on lmr result. Especially important to not get false mate values due to skipped escape moves
				SplitLock<SPLIT> lock(splitNode.splitMutex);
				if (result > splitNode.bestValue) {
					splitNode.bestValue = result;
					splitNode.bestOrigin = lastOrigin;
				}
				curMove.setEmpty();
				continue;
			}
			// searching modifies the attack masks. But they are required for the next move generation
			position.computeAttackMasksForBothColors();
			// Another thread may have raised the window meanwhile
			if constexpr (SPLIT) node.alpha = splitNode.alpha;
		}
		// 4. Searching with null window either because of non pv search or because it is not the first move in pv.
		// Additionally we do not go to null window search on PV, if depth is 1 or 0
		// We do not return fail high from a null window search in PV node
		bool isDirectPVWindowSearch = TYPE == SearchRegion::PV && (node.movesTried == 1 || depth <= 1);
		if (!isDirectPVWindowSearch) {
			SearchDiagScope<SearchConfig::SEARCH_DIAG> diagScope(_computingInfo._diag, SearchDiag::LMR_RESEARCH, lmr > 0);
			constexpr value_t margin = TYPE == SearchRegion::PV ? SearchConfig::PV_RESEARCH_MARGIN : 0;
			if constexpr (SearchConfig::SEARCH_DIAG) SearchEdges::set(node.movesTried == 1 ? SearchEdges::FIRST
				: lmr > 0 ? SearchEdges::LMR_RESEARCH : isCheck ? SearchEdges::LATER_CHECK
				: curMove.isCapture() ? SearchEdges::LATER_CAPTURE : SearchEdges::LATER_FULL, depth, node.movesTried,
				node.isPVNode() ? 0 : node.isCutNode() ? 1 : 2);
			result = -searchChild<TYPE>(
				position, stack, -node.alpha - margin - 1, -node.alpha - margin, moveDepth - 1, ply + 1);
			WhatIf::whatIf.moveSearched(position, _computingInfo, stack, curMove, moveDepth - 1, ply, result, TYPE == SearchRegion::PV ? "ZeroW" : "Std.");
			if constexpr (SPLIT) node.alpha = splitNode.alpha;
			// Experiment: a move not better than alpha by more than the margin is not searched again
			if (margin > 0 && result > node.alpha && result <= node.alpha + margin) result = node.alpha;
		}
		// 5. Full window PV search or research the move with full window, if result is better than alpha
		if (TYPE == SearchRegion::PV && (isDirectPVWindowSearch || result > node.alpha)) {
			const ply_t adjustedDepth = moveDepth <= 0 && curMove == node.getTTMove() && ply < stack[0].remainingDepth * 2 ? 1 : moveDepth;
			if (!isDirectPVWindowSearch) {
				position.computeAttackMasksForBothColors();
			}
			[[maybe_unused]] const uint64_t diagStart = _computingInfo._diag.pvResearchStart();
			[[maybe_unused]] const value_t diagNw = result;
			[[maybe_unused]] const Origin diagNwOrigin = lastOrigin;
			{
				SearchDiagScope<SearchConfig::SEARCH_DIAG> diagScope(_computingInfo._diag, SearchDiag::PV_RESEARCH,
					!isDirectPVWindowSearch);
				if constexpr (SearchConfig::SEARCH_DIAG) SearchEdges::set(!isDirectPVWindowSearch ? SearchEdges::PV_RESEARCH
					: node.movesTried == 1 ? SearchEdges::FIRST : isCheck ? SearchEdges::LATER_CHECK
					: curMove.isCapture() ? SearchEdges::LATER_CAPTURE : SearchEdges::LATER_FULL, depth, node.movesTried,
					node.isPVNode() ? 0 : node.isCutNode() ? 1 : 2);
				result = -negaMax<SearchRegion::PV>(position, stack, -node.beta, -node.alpha, adjustedDepth - 1, ply + 1);
			}
			if constexpr (SearchConfig::SEARCH_DIAG) {
				if (!isDirectPVWindowSearch && !isSearchStopped()) {
					_computingInfo._diag.pvResearchDone(diagStart, result > node.alpha);
					if (SearchConfig::SEARCH_DIAG_RESEARCH_LINES && adjustedDepth >= 4) {
						_computingInfo._diag.printResearch(ply, adjustedDepth, diagNw, result, node.alpha, node.beta,
							diagStart, diagNwOrigin, lastOrigin);
					}
				}
			}
			WhatIf::whatIf.moveSearched(position, _computingInfo, stack, curMove, adjustedDepth - 1, ply, result, "PV");
		}

		if constexpr (SPLIT) {
			if (isSearchStopped()) {
				childNode.undoMove(position);
				break;
			}
		}
		if constexpr (SearchConfig::PV_CHANGE_DIAG && TYPE == SearchRegion::PV && !SPLIT) {
			if (node.movesTried > 1 && result > node.alpha && !isSearchStopped()) {
				printPVChange(ply, depth, node.movesTried, node.bestMove, curMove, result >= node.beta,
					pvChangeStart);
			}
		}
		{
			SplitLock<SPLIT> lock(splitNode.splitMutex);
			if (result > splitNode.bestValue) splitNode.bestOrigin = lastOrigin;
			splitNode.setSearchResult(result, childNode, curMove);
		}

		childNode.undoMove(position);
		if (splitNode.isFailHigh()) break;
		curMove.setEmpty();
	}
}

uint64_t Search::helperNodes() const {
	uint64_t nodes = 0;
	for (uint32_t index = 1; index < _threads->size(); index++) {
		nodes += (*_threads)[index].search.getNodesSearched();
	}
	return nodes;
}

uint64_t Search::helperTbHits() const {
	uint64_t tbHits = 0;
	for (uint32_t index = 1; index < _threads->size(); index++) {
		tbHits += (*_threads)[index].search.getTbHits();
	}
	return tbHits;
}

void Search::collectThreadTotals() {
	if (_threads) {
		_computingInfo.setHelperNodes(helperNodes());
		_computingInfo.setHelperTbHits(helperTbHits());
	}
	if (_extraSearchTotals) {
		_computingInfo.setExtraTotals(_extraSearchTotals->getTotalNodes(),
			_extraSearchTotals->getTotalTbHits());
	}
}

void Search::printPVChange(ply_t ply, ply_t depth, uint32_t moveNo, Move oldBest, Move newBest, bool failHigh,
	uint64_t startNodes) const
{
	std::cout << "info string pvchange ply " << int32_t(ply) << " depth " << int32_t(depth) << " moveno " << moveNo
		<< " old " << oldBest.getLAN() << " new " << newBest.getLAN()
		<< (failHigh ? " failhigh" : "") << " start " << startNodes << " end " << _computingInfo._nodesSearched
		<< std::endl;
}

bool Search::isSearchStopped() const {
	return _clockManager->isSearchStopped() || (_self && _self->hasFailedHighSplitPoint());
}

bool Search::openSplitPoint(SearchStack& stack, SearchNode& node, ply_t depth, ply_t seExtension, ply_t ply, bool pvNode) {
	node.owner = _self;
	node.split.node = &node;
	node.split.stack = &stack;
	node.split.ply = ply;
	node.split.depth = depth;
	node.split.seExtension = seExtension;
	node.split.pvNode = pvNode;
	node.helpers = 0;
	node.isSplitPoint = true;
	// Every booked thread counts from now on, so that the node is not left before it has
	// fetched what it reads here.
	const int32_t booked = _threads->bookAll(*_self, node.split);
	if (booked == 0) {
		node.isSplitPoint = false;
		node.owner = nullptr;
		return false;
	}
	node.helpers.fetch_add(booked, std::memory_order_acq_rel);
	_self->addSplit(&node, ply);
	return true;
}

void Search::closeSplitPoint(MoveGenerator& position, SearchStack& stack, SearchNode& node, ply_t ply) {
	{
		std::lock_guard<std::mutex> lock(node.splitMutex);
		node.isSplitPoint = false;
	}
	waitForHelpers(*_self, node, position, stack, ply);
	_self->removeSplitsAbove(ply - 1);
	node.owner = nullptr;
}

void Search::waitForHelpers(SearchThread& self, SearchNode& node, MoveGenerator& position, SearchStack& stack, ply_t ply) {
	// A helper that owns a split point inside its job waits here as well: it becomes
	// bookable for the time being and is its job's again afterwards
	SearchNode* const outerWaitingAt = self.waitingAt;
	self.waitingAt = &node;
	std::unique_lock<std::mutex> lock(self.mutex);
	while (node.helpers.load(std::memory_order_acquire) > 0) {
		self.waiting = true;
		_threads->enterWaiting();
		const auto start = std::chrono::steady_clock::now();
		self.cv.wait(lock, [&] { return self.hasJob || node.helpers.load(std::memory_order_acquire) == 0; });
		_waitMicroseconds += std::chrono::duration_cast<std::chrono::microseconds>(
			std::chrono::steady_clock::now() - start).count();
		self.waiting = false;
		_threads->leaveWaiting();
		if (self.hasJob) {
			self.hasJob = false;
			lock.unlock();
			runJob(self, position, stack, ply);
			lock.lock();
		}
	}
	self.waitingAt = outerWaitingAt;
}

void Search::helperLoop(SearchThread& self) {
	std::unique_lock<std::mutex> lock(self.mutex);
	for (;;) {
		self.waiting = true;
		_threads->enterWaiting();
		// Tells waitUntilIdle
		self.cv.notify_all();
		self.cv.wait(lock, [&self] { return self.hasJob || self.stop; });
		self.waiting = false;
		_threads->leaveWaiting();
		if (self.stop) break;
		self.hasJob = false;
		lock.unlock();
		runJob(self, self.position, self.stack, 0);
		lock.lock();
	}
}

void Search::runJob(SearchThread& self, MoveGenerator& position, SearchStack& stack, ply_t fromPly) {
	const auto start = std::chrono::steady_clock::now();
	if (self.job.pvNode) {
		helpAtSplitPoint<SearchRegion::PV>(self, position, stack, fromPly);
	}
	else {
		helpAtSplitPoint<SearchRegion::INNER>(self, position, stack, fromPly);
	}
	_helpMicroseconds += std::chrono::duration_cast<std::chrono::microseconds>(
		std::chrono::steady_clock::now() - start).count();
}

template <Search::SearchRegion TYPE>
void Search::helpAtSplitPoint(SearchThread& self, MoveGenerator& position, SearchStack& stack, ply_t fromPly) {
	const SplitJob job = self.job;
	SearchNode& splitNode = *job.node;
	SearchThread& owner = *splitNode.owner;
	const ply_t ply = job.ply;
	SearchNode& node = stack[ply];

	// The split points the owner works under are this thread's now as well: a thread waiting
	// at one of them may be booked from here, and a fail high at one of them stops this
	// search too
	self.takeSplitsFrom(owner, ply);
	self.addSplit(&splitNode, ply);

	// Fetch the line and the node's constants from the owner's stack, then reach the node on
	// the own board. No lock: the owner stays in the node while helpers work there.
	Move line[SearchConfig::MAX_SEARCH_DEPTH + 1];
	stack.fetchForHandover(*job.stack, fromPly, ply, line);
	stack.replayLine(position, line, fromPly, ply);
	node.computeCheckGivingSquares(position);
	node.computeOpponentAttackMask(position);

	moveLoop<TYPE, true>(position, stack, splitNode, job.depth, job.seExtension, ply, Move::EMPTY_MOVE, false, 0);

	stack.undoLine(position, fromPly, ply);
	self.removeSplitsAbove(fromPly);

	// The last one to leave wakes the owner
	if (splitNode.helpers.fetch_sub(1, std::memory_order_acq_rel) == 1) {
		owner.wake();
	}
}

void Search::storePVToTT(MoveGenerator& position, SearchStack& stack, const RootMove& rootMove, ply_t ply) {
	if (ply >= stack.size()) {
		return; // No stack for this ply
	}
	SearchNode& node = stack[ply];
	auto move = rootMove.getPV()[ply];
	if (move.isEmpty()) return;
	auto alpha = ply % 2 == 0 ? rootMove.getAlpha() : -rootMove.getBeta();
	auto beta = ply % 2 == 0 ? rootMove.getBeta() : -rootMove.getAlpha();
	auto value = ply % 2 == 0 ? rootMove.getValue() : -rootMove.getValue();
	auto depth = rootMove.getDepth() - ply;
	auto hashKey = position.computeBoardHash();
	node.setTTEntry(hashKey, true, depth, move, NO_VALUE, value, alpha, beta);
	stack[ply + 1].doMove(position, move);
	storePVToTT(position, stack, rootMove, ply + 1);
	stack[ply + 1].undoMove(position);
}

/**
 * Negamax algorithm for the first ply
 */
void Search::negaMaxRoot(MoveGenerator& position, SearchStack& stack, uint32_t skipMoves, ClockManager& clockManager) {
	if (skipMoves >= _computingInfo.getMovesAmount()) return;

	_quiescence.setTT(stack[0].getTT());
	_clockManager = &clockManager;
	position.computeAttackMasksForBothColors();
	SearchNode& node = stack[0];
	value_t result;

	ply_t depth = node.remainingDepth;

	// we use the movelist from rootmoves. computeMoves is only to initialize other variables
	computeMoves(position, node);
	_computingInfo.nextIteration(node);
	WhatIf::whatIf.moveSelected(position, _computingInfo, stack, Move::EMPTY_MOVE, depth, 0);
    //printStackInfo("stack size: ");
#ifdef USE_STOCKFISH_EVAL
	Stockfish::Engine::set_position(position.getFen());
#endif
	// Every move in the tablebase win bucket gets searched, plus - only if MultiPV asks for more
	// lines than the win bucket has moves - as many more (next-best bucket first, per the sort
	// order) as needed to reach it. Without a root win this is every legal move, as before.
	for (uint32_t triedMoves = 0; triedMoves < _tbSearchableMoves; ++triedMoves) {

		RootMove& rootMove = _computingInfo.getRootMoves().getMove(triedMoves);
		if (rootMove.isPVSearchedInWindow(depth) && triedMoves < skipMoves) {
			continue;
		}
		stack.setPV(rootMove.getPV());
	
		const Move curMove = rootMove.getMove();
		_computingInfo.setCurrentMove(triedMoves, curMove);

		[[maybe_unused]] const uint64_t pvChangeStart = _computingInfo._nodesSearched;
		stack[1].doMove(position, curMove);
		auto pvSearch = depth <= 1 || triedMoves <= skipMoves;
		if constexpr (SearchConfig::SEARCH_DIAG) SearchEdges::set(SearchEdges::ROOT, depth);
		result = pvSearch ?
			-negaMax<SearchRegion::PV>(position, stack, -node.beta, -node.alpha, depth - 1, 1):
			-negaMax<SearchRegion::INNER>(position, stack, -node.alpha - 1, -node.alpha, depth - 1, 1);
		stack[1].undoMove(position);

		// AbortSearch must be checked first. If it is true, we do not have a valid search result
		if (_clockManager->isSearchStopped()) break;

		if (result > node.alpha && !pvSearch) {
			WhatIf::whatIf.moveSearched(position, _computingInfo, stack, curMove, depth - 1, 0, result);
			pvSearch = true;
			node.setPVWindow();
			stack[1].doMove(position, curMove);
			[[maybe_unused]] const uint64_t diagStart = _computingInfo._diag.pvResearchStart();
			[[maybe_unused]] const value_t diagNw = result;
			[[maybe_unused]] const Origin diagNwOrigin = lastOrigin;
			{
				SearchDiagScope<SearchConfig::SEARCH_DIAG> diagScope(_computingInfo._diag, SearchDiag::PV_RESEARCH);
				if constexpr (SearchConfig::SEARCH_DIAG) SearchEdges::set(SearchEdges::ROOT, depth);
				result = -negaMax<SearchRegion::PV>(position, stack, -node.beta, -node.alpha, depth - 1, 1);
			}
			if constexpr (SearchConfig::SEARCH_DIAG) {
				if (!_clockManager->isSearchStopped()) {
					_computingInfo._diag.pvResearchDone(diagStart, result > node.alpha);
					if (SearchConfig::SEARCH_DIAG_RESEARCH_LINES) {
						_computingInfo._diag.printResearch(0, depth, diagNw, result, node.alpha, node.beta, diagStart,
							diagNwOrigin, lastOrigin);
					}
				}
			}
			stack[1].undoMove(position);
		}

		// AbortSearch must be checked first. If it is true, we do not have a valid search result
		if (_clockManager->isSearchStopped()) break;
			
		if constexpr (SearchConfig::PV_CHANGE_DIAG) {
			if (triedMoves > 0 && result > node.alpha) {
				printPVChange(0, depth, triedMoves + 1, node.bestMove, curMove, result >= node.beta, pvChangeStart);
			}
		}
		// We need to set the result to the root move before we update the node variables. 
		// The root move will check for a fail low and thus needs the alpha value not updated
		rootMove.set(result, stack, pvSearch);
		node.setSearchResult(result, stack[1], curMove);
		WhatIf::whatIf.moveSearched(position, _computingInfo, stack, curMove, depth - 1, 0, result);

		if (depth >= 2) {
			node.setNullWindow();
		}

		_clockManager->setSearchedRootMove(node.isFailLow(), node.bestValue);
		if (_clockManager->shouldAbort()) break;
		_computingInfo.printNewPV(triedMoves);
		if (node.isFailHigh()) break;
	}

	_computingInfo.setDebug(-1);

	// No move searched (all skipped, or an abort before the first result) leaves -MAX_VALUE: nothing to store
	if (!_clockManager->isSearchStopped() && node.bestValue != -MAX_VALUE) {
		assert(node.positionHash == position.computeBoardHash());
		node.setTTEntry(node.positionHash, true);
		// No killer here: the root takes its moves from the root move list, its move provider
		// never selects a move and would never read it.
		// Known flaw, left as it is: for the same reason the tried moves of the root are empty,
		// so newBestMove only raises the best move and never lowers the root moves tried
		// before it. One update per iteration cannot have a measurable effect on playing strength.
		if (!node.bestMove.isEmpty()) {
			_butterflyBoard->newBestMove(node.bestMove, depth,
				node.moveProvider.getTriedMoves(), node.moveProvider.getTriedMovesAmount());
		}
	}
	_computingInfo.getRootMoves().bubbleSort(0);
	_computingInfo.setHashFullInPermill(node.getHashFillRateInPermill());
	collectThreadTotals();
	_computingInfo.printSearchResult();
	// Only the master reports: an extra search writes to the same stream from its own thread
	if (_isMaster && _threads && _threads->size() > 1) {
		// Test output while the parallel search is being built
		const auto elapsed = std::max<int64_t>(1, _computingInfo.getTimeSpentInMilliseconds());
		std::cout << "info string master waited " << (_waitMicroseconds / 10 / elapsed) << "%"
			<< " helped " << (_helpMicroseconds / 10 / elapsed) << "%";
		for (uint32_t index = 1; index < _threads->size(); index++) {
			const Search& helper = (*_threads)[index].search;
			std::cout << " | helper " << index << " nodes " << helper.getNodesSearched()
				<< " busy " << (helper.getHelpMicroseconds() / 10 / elapsed) << "%";
		}
		std::cout << std::endl;
	}
}


