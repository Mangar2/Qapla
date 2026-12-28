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
 * Implements all needed variables for search in one structure
 */

#ifndef __SEARCH_NODE_H
#define __SEARCH_NODE_H

#include <atomic>
#include <mutex>
#include <string>
#include "../basics/types.h"
#include "../basics/move.h"
#include "../movegenerator/movegenerator.h"
#include "killermove.h"
#include "pv.h"
#include "moveprovider.h"
#include "tt.h"
#include "butterfly-boards.h"
#include "search-config.h"
#include "tunable.h"
#include "extension.h"
#include "../eval/eval.h"

#ifdef USE_STOCKFISH_EVAL
#include "../nnue/engine.h"
#endif
#ifdef QAPLA_USE_NNUE
#include "../src/nnue/nnue-accumulator.h"
#endif

#include <iomanip>

using namespace std;
using namespace QaplaMoveGenerator;
using namespace ChessEval;

enum class Cutoff {
	NONE, DRAW_BY_REPETITION, DRAW_BY_50_MOVES_RULE, HASH, FASTER_MATE_FOUND, RAZORING, NOT_ENOUGH_MATERIAL,
	NULL_MOVE, REVERSE_FUTILITY, TABLEBASE, LOST_WINNING_BONUS, MAX_SEARCH_DEPTH, ABORT, MULTI_CUT, PROBCUT,
	COUNT
};

namespace QaplaSearch {
	struct SearchThread;
	struct SearchNode;
	class SearchStack;

	/**
	 * A split point to join: the node, the stack it lives in and what the move loop needs
	 * to know about it.
	 */
	struct SplitJob {
		SearchNode* node = nullptr;
		SearchStack* stack = nullptr;
		ply_t ply = 0;
		// Remaining depth of the node, extensions included, and the singular extension it
		// computed for its tt move
		ply_t depth = 0;
		ply_t seExtension = 0;
		// The node is a PV node, else an inner node; near leaf nodes open no split point
		bool pvNode = false;
	};

	/**
	 * The order of move selection is defined by the MoveType enum, the stages are run
	 * through in enum order by Search::selectNextMove. The stage is state of the node,
	 * the move list and its tools are the MoveProvider.
	 *
	 * Two kinds of stages exist. A selecting stage returns one move per call and stays
	 * active until it runs out of moves. A preparing stage returns no move at all, it
	 * only sets weights and immediately falls through to the next stage.
	 */
	enum class MoveType {
		PV, 							// Selects the PV move, else the tt move
		WEIGHT_CAPTURES, 				// Prepares: weights every capture. Nothing is sorted, the order
										// emerges from searching the maximum on every single selection
		GOOD_CAPTURES, 					// Selects the captures that SEE does not rate as loosing, highest
										// weight first. Weight is the value of the captured piece plus the
										// recapture bonus, the capturing piece does not take part.
										// Loosing captures are dropped here and reappear in REMAINING_MOVES
		KILLER1, 						// Selects the first killer, thus only after the good captures are used up
		FOLLOW_UP_MOVE,					// Selects the follow-up move, see ContinuationHistory
		KILLER2, 						// Selects the second killer
		SORT_MOVES, 					// Prepares: weights the silent moves by butterfly value and sorts
										// the first few of them
		REMAINING_MOVES,				// Selects everything still left in list order: first the loosing
										// captures dropped by GOOD_CAPTURES, unsorted, then the silent moves
	};


	struct SearchNode {

		/**
		 * Node type, set by the caller of the search of the node
		 */
		enum class NodeType {
			PV, CUT, ALL, COUNT
		};

		enum class SearchFinding {
			PV, NULL_WINDOW, PV_LMR, NORMAL, LMR, NULLMOVE, VERIFY, IID, SE,
			AMOUNT
		};

		typedef uint32_t pvIndex_t;

		SearchNode() {
			cutoff = Cutoff::NONE;
		};

		/**
		 * Adds a move to the primary variant
		 */
		void setPVMove(Move move) {
			pvMove = move;
		}

		/**
		 * Clears what the move ordering keeps from search to search: killers and pv move
		 */
		void clearMoveOrdering() {
			killerMove.clear();
			pvMove.setEmpty();
			//moveProvider = MoveProvider();
		}

		/**
		 * @returns true, if the current search is a PV search
		 */
		inline bool isWindowZero() const { return alpha + 1 == beta;  }
		inline bool isPVNode() const { return _nodeType == NodeType::PV;  }
		inline bool isOldPVNode() const { return alphaAtPlyStart + 1 < betaAtPlyStart; }

		void setWindowAtPlyStart(value_t newAlpha, value_t newBeta) {
			alphaAtPlyStart = alpha = newAlpha;
			betaAtPlyStart = beta = newBeta;
		}	

		/**
		 * Sets all variables from previous ply
		 */
		void setFromParentNode(MoveGenerator& position, const SearchNode& parentNode, value_t alpha, value_t beta, ply_t depth, NodeType nodeType) {
			pv.setEmpty(ply);
			pv.setEmpty(ply + 1);
			bestMove.setEmpty();
			bestValue = -MAX_VALUE;
			cutoff = Cutoff::NONE;
			// The tt bound flags are not reset here. They belong to the position, are set by
			// probeTT and are read afterwards, for example by the futility pruning.
			adjustedEval = NO_VALUE;
			isImproving = false;
			remainingDepth = depth;
			remainingDepthAtPlyStart = depth;
			setWindowAtPlyStart(alpha, beta);
			movesTried = 0;
			_nodeType = nodeType;
			noNullmove = parentNode.previousMove.isNullMove() || previousMove.isNullMove();
		}

		/**
		 * Takes over what a thread joining this node's move loop reads from its own copy of
		 * the node: the window, the depth, the tt move, the evals, the flags a child derives
		 * from its parent. The move list, the best value and the results are shared at the
		 * owner's node and never copied; hash and previous move come from replaying the line.
		 */
		void copyForHandover(const SearchNode& from) {
			alpha = from.alpha;
			beta = from.beta;
			alphaAtPlyStart = from.alphaAtPlyStart;
			betaAtPlyStart = from.betaAtPlyStart;
			bestValue = from.bestValue;
			movesTried = from.movesTried;
			remainingDepth = from.remainingDepth;
			remainingDepthAtPlyStart = from.remainingDepthAtPlyStart;
			ttMove = from.ttMove;
			eval = from.eval;
			adjustedEval = from.adjustedEval;
			isImproving = from.isImproving;
			sideToMoveIsInCheck = from.sideToMoveIsInCheck;
			_nodeType = from._nodeType;
			ttPv = from.ttPv;
			noNullmove = from.noNullmove;
		}

		/**
		 * What the null move verification overwrites when it searches this node again at a lower depth
		 * (setFromParentNode, probeTT, the move selection), see Search::isNullmoveCutoff. Without restoring it the
		 * node went on after a failed verification with adjustedEval NO_VALUE (every quiet move from the fourth on cut
		 * by the move loop futility), isImproving false and the depth of the verification in the tt entry.
		 * Bug fix SPRT, the buggy 089 against 0.5.0-092 at 13.5+0.07 (Studio): stopped undecided after 23748 games,
		 * bounds -2/+3, LLR -1.99; the fix stays.
		 */
		struct VerificationSnapshot {
			value_t eval;
			value_t adjustedEval;
			bool isImproving;
			ply_t remainingDepth;
			ply_t remainingDepthAtPlyStart;
			value_t alphaAtPlyStart;
			value_t betaAtPlyStart;
			Cutoff cutoff;
			NodeType nodeType;
			bool noNullmove;
			Move bestMove;
			Move pvMove;
			Move ttMove;
			value_t ttValue;
			ply_t ttDepth;
			bool ttPv;
			bool ttValueIsGreaterOrEqualBeta;
			bool ttValueIsLessOrEqualAlpha;
		};

		VerificationSnapshot saveBeforeVerification() const {
			return {
				.eval = eval,
				.adjustedEval = adjustedEval,
				.isImproving = isImproving,
				.remainingDepth = remainingDepth,
				.remainingDepthAtPlyStart = remainingDepthAtPlyStart,
				.alphaAtPlyStart = alphaAtPlyStart,
				.betaAtPlyStart = betaAtPlyStart,
				.cutoff = cutoff,
				.nodeType = _nodeType,
				.noNullmove = noNullmove,
				.bestMove = bestMove,
				.pvMove = pvMove,
				.ttMove = ttMove,
				.ttValue = ttValue,
				.ttDepth = ttDepth,
				.ttPv = ttPv,
				.ttValueIsGreaterOrEqualBeta = ttValueIsGreaterOrEqualBeta,
				.ttValueIsLessOrEqualAlpha = ttValueIsLessOrEqualAlpha
			};
		}

		void restoreAfterVerification(const VerificationSnapshot& snapshot) {
			eval = snapshot.eval;
			adjustedEval = snapshot.adjustedEval;
			isImproving = snapshot.isImproving;
			remainingDepth = snapshot.remainingDepth;
			remainingDepthAtPlyStart = snapshot.remainingDepthAtPlyStart;
			alphaAtPlyStart = snapshot.alphaAtPlyStart;
			betaAtPlyStart = snapshot.betaAtPlyStart;
			cutoff = snapshot.cutoff;
			_nodeType = snapshot.nodeType;
			noNullmove = snapshot.noNullmove;
			bestMove = snapshot.bestMove;
			pvMove = snapshot.pvMove;
			ttMove = snapshot.ttMove;
			ttValue = snapshot.ttValue;
			ttDepth = snapshot.ttDepth;
			ttPv = snapshot.ttPv;
			ttValueIsGreaterOrEqualBeta = snapshot.ttValueIsGreaterOrEqualBeta;
			ttValueIsLessOrEqualAlpha = snapshot.ttValueIsLessOrEqualAlpha;
		}

		void setToPlyStart() {
			pv.setEmpty(ply);
			pv.setEmpty(ply + 1);
			bestValue = -MAX_VALUE;
			remainingDepth = remainingDepthAtPlyStart;
			alpha = alphaAtPlyStart;
			beta = betaAtPlyStart;
			movesTried = 0;
		}

		/**
		 * Initializes all variables to start search
		 */
		void initSearchAtRoot(MoveGenerator& position, value_t initialAlpha, value_t initialBeta, ply_t searchDepth, ChessEval::PawnTT* pawnTT) {
			position.computeAttackMasksForBothColors();
			remainingDepthAtPlyStart = remainingDepth = searchDepth;
			movesTried = 0;
			alpha = initialAlpha;
			beta = initialBeta;
			alphaAtPlyStart = alpha;
			betaAtPlyStart = beta;
			bestMove.setEmpty();
			bestValue = -MAX_VALUE;
			_nodeType = NodeType::PV;
			noNullmove = true;
			cutoff = Cutoff::NONE;
			positionHash = position.computeBoardHash();
			ttValueIsGreaterOrEqualBeta = false;
			ttValueIsLessOrEqualAlpha = false;
			sideToMoveIsInCheck = position.isInCheck();
#ifdef QAPLA_USE_NNUE
			// The bottom of the accumulator stack, computed from nothing. Before the evaluation of the root:
			// the stack still stands at the root of the search before.
			QaplaNnue::accumulators.reset(position);
#endif
			eval = adjustedEval = sideToMoveIsInCheck ? NO_VALUE : Eval::eval(position, pawnTT); 
			isImproving = false;
		}

		/**
		 * Applies a move
		 */
		void doMove(MoveGenerator& position, Move previousPlyMove) {
			previousMove = previousPlyMove;
			snapshotBeforeMove = position.getSnapshot();
			position.doMove(previousMove);
			sideToMoveIsInCheck = position.isInCheck();
#ifdef USE_STOCKFISH_EVAL
			Stockfish::Engine::doMove(previousMove, si);
#endif
#ifdef QAPLA_USE_NNUE
			QaplaNnue::accumulators.push(position, previousMove);
#endif
		}

		/**
		 * Take back the previously applied move
		 */
		void undoMove(MoveGenerator& position) {
			if (previousMove.isEmpty()) {
				return;
			}
			position.undoMove(previousMove, snapshotBeforeMove);
#ifdef USE_STOCKFISH_EVAL
			Stockfish::Engine::undoMove(previousMove);
#endif
#ifdef QAPLA_USE_NNUE
			QaplaNnue::accumulators.pop();
#endif
		}

		/**
		 * Gets an entry from the transposition table
		 */
		bool probeTT(bool isPVNode, value_t alpha, value_t beta, ply_t depth, ply_t ply) {
			assert(positionHash != 0);
			uint32_t ttIndex = ttPtr->getEntryIndex(positionHash);
			ttMove = Move::EMPTY_MOVE;
			ttValue = NO_VALUE;
			eval = NO_VALUE;
			ttValueIsGreaterOrEqualBeta = false;
			ttValueIsLessOrEqualAlpha = false;
			ttPv = isPVNode;
			if (ttIndex == TT::INVALID_INDEX) return false;

			ttPtr->touch(ttIndex);
			const TTEntry entry = ttPtr->getEntry(ttIndex);
			// The node is or ever was on the PV; the bit is sticky in the tt
			ttPv = isPVNode || entry.isPV();
			ttMove = entry.getMove();
			eval = entry.getEval();
			if (entry.isMaxDephtEntry()) {
				bestValue = entry.getPositionValue(ply);
				return true;
			}

			ttValueIsGreaterOrEqualBeta = entry.isGreaterOrEqualBeta();
			ttValueIsLessOrEqualAlpha = entry.isLessOrEqualAlpha();
			if (entry.isExact()) {
				adjustedEval = entry.getPositionValue(ply);
			}

			ttValue = entry.getPositionValue(ply);
			ttDepth = entry.getComputedDepth();
			// We do not need to keep bestmove, as the tt will not overwrite a move with an empty move
			// bestMove = move;
			if (!isPVNode) {
				const auto cutoffValue = entry.getTTCutoffValue(alpha, beta, depth, ply);
				// A stored 0 is a searched draw by rule below this position and cuts off like any value (see DRAW_VALUE)
				if (cutoffValue != NO_VALUE) {
					bestValue = cutoffValue;
					return true;
				}
			}

			return false;
		}

		void setHashSignature(MoveGenerator& position) {
			positionHash = position.computeBoardHash();
			ttPtr->prefetch(positionHash);
		}

		void printTTEntry() {
			ttPtr->printHash(positionHash);
		}

		/**
		 * Cutoff the current search
		 */
		inline void setCutoff(Cutoff cutoffType, value_t cutoffResult) {
			cutoff = cutoffType;
			bestValue = cutoffResult;
		}

		/**
		 * Cutoff the current search
		 */
		inline void setCutoff(Cutoff cutoffType) {
			cutoff = cutoffType;
		}

		inline bool isFailHigh() { 
			return bestValue >= betaAtPlyStart; 
		}

		inline bool isNullWindowFailHigh() {
			return bestValue >= beta;
		}

		/**
		 * Extend the current search. Node wide extensions only, the singular extension
		 * applies to a single move and is thus not handled here.
		 */
		auto extendSearch(MoveGenerator& position, ply_t depthAtRoot) {
			searchDepthExtension = Extension::calculateExtension(position, previousMove, remainingDepth);
			remainingDepth += searchDepthExtension;
			return std::min(remainingDepth, depthAtRoot * 2);
		}

		/**
		 * Reverse futility pruning: cuts the node before its move loop when the evaluation lies a depth dependent
		 * margin above beta
		 */
		inline bool reverseFutilityPruning(MoveGenerator& position) {
			constexpr bool OPT = SearchConfig::optimizeFutility;
			// Tested 0.5.0-028-3: 12 instead of 10: H1 accepted, bounds -3/+2, 16509 games, 50.33 %
			// 1.1-023: 18, together with the flat part of the margin below, no pruning with the tt pv bit and the move loop
			// futility on the reduced depth: SPRT 29+0.15 H1 accepted after 6065 games, bounds -2/+3. Each of the three alone
			// (1.1-018 to 1.1-020): stopped undecided.
			if (tunable<OPT, "rfpDepthLimit", 18, 0, 36>() <= remainingDepth) return false;
			// We prune, if eval - margin is >= beta. This term prevents pruning below beta on negative futility margins.
			if (adjustedEval < beta) return false;
			if (adjustedEval - tunable<OPT, "rfpMargin", 0, -50, 50>() < beta) return false;
			// We do not prune in PV nodes. 
			if (isPVNode()) return false;
			// Nor in a node that ever was on the PV (tt pv bit)
			if (ttPv) return false;
			// We do not prune, if we have a silent TT move, because silent TT moves are only available, if they have been in the search window before.
			// Tested 0.5.0-028-3: without this line: undecided, bounds -3/+2, 20000 games, 50.10 %
			if (!getTTMove().isEmpty() && !getTTMove().isCapture()) return false;
			// Tested 0.4.0-081: no futility pruning when the tt value is <= alpha: flat at
			// 50.0 %, undecided after 20000 games
			// if (ttValueIsLessOrEqualAlpha) return false;
			// Avoids discarding moves solely because no special-case loss evaluation applies. 
			if (beta < -WINNING_BONUS) return false;
			// Avoid trusting unproven winning scores to prevent pruning of forced wins.
			if (alpha > MIN_MATE_VALUE) return false;

			// Each influence carries its own coefficient. The depth term and the constant part are
			// separate, so a run can change the slope without moving the whole line.
			// Tested 0.5.0-028-3: 90 / 84 / 122 instead of 83 / 69 / 101: H1 accepted, bounds -3/+2, 15304 games, 50.39 %
			// From depth 4 on only 40 per ply: at 90 per ply the margin is out of reach for deep nodes.
			// Tested 1.1-015, a smaller margin at low depth too (30 per ply + 20 - 60 improving): SPRT 29+0.15 H0 accepted after
			// 1508 games. Tested 1.1-017, a larger one at low depth (45 per ply + 175 - 20 improving): SPRT 13.5+0.07 H0 accepted
			// after 2161 games. Tested 1.1-024, never less than 100 above the null move margin: SPRT 13.5+0.07 H0 accepted after
			// 1974 games. Bounds -2/+3.
			constexpr ply_t STEEP_DEPTH = 4;
			const value_t margin = tunable<OPT, "rfpDepthFactor", 90, 0, 180>() * std::min<ply_t>(remainingDepth, STEEP_DEPTH)
				+ tunable<OPT, "rfpDeepFactor", 40, 0, 180>() * std::max<ply_t>(remainingDepth - STEEP_DEPTH, 0)
				+ tunable<OPT, "rfpBase", 84, 0, 168>()
				- tunable<OPT, "rfpImprovingBonus", 122, 0, 244>() * isImproving;
			const bool doFutility = adjustedEval - margin >= beta;
			if (doFutility) {
				// Tested 0.5.0-028-3: divisor 24 instead of 20: H1 accepted, bounds -3/+2, 12053 games, 50.51 %
				bestValue = beta + (adjustedEval - beta) * 10 /
					tunable<OPT, "rfpBestValueDivisor", 24, 1, 47>();
			}
			return doFutility;
		}

		
		/**
		 * Check if a quiet move can be pruned via futility pruning (in move loop)
		 * Futility pruning predicts that the reverse futility pruning will cut the child after this move
		 * 
		 * @param position The current position
		 * @param move The move to check (must be quiet, no capture/promotion/check)
		 * @param reduction The late move reduction of the move
		 * @return true if move should be pruned
		 */
		inline bool canPruneFutility(MoveGenerator& position, const Move& move, ply_t reduction) {
			// The depth the move would be searched with, not the depth of the node: what the move can still gain
			// depends on the search it gets.
			const ply_t moveDepth = std::max<ply_t>(remainingDepth - reduction, 0);
			// Only at low depths (more conservative than the reverse futility pruning)
			if (SearchConfig::FUTILITY_DEPTH <= moveDepth) return false;
			// Only after trying some moves first
			if (movesTried < SearchConfig::FUTILITY_PRUNING_MIN_MOVE_NUMBER) return false;
			
			// Predict the reverse futility pruning will cut: eval + moveValue + margin < alpha
			// More conservative margin because opponent will improve position. Coefficients of
			// its own throughout, nothing here is derived from the reverse futility pruning margin.
			constexpr bool OPT = SearchConfig::optimizeFutility;
			const value_t margin = tunable<OPT, "futDepthFactor", 43, 0, 86>() * moveDepth
				+ tunable<OPT, "futBase", 80, 0, 160>()
				+ tunable<OPT, "futImprovingMalus", 77, 0, 154>() * isImproving;
			const value_t capturedPieceValue = position.getPieceValueForMoveSorting(
				getPieceType(move.getCapture())
			);
			const value_t promotedPieceValue = position.getPieceValueForMoveSorting(
				getPieceType(move.getPromotion())
			);
			const bool canPrune = adjustedEval + capturedPieceValue + promotedPieceValue + margin < alpha;
			
			return canPrune;
		}

		/**
		 * The squares from which each piece type would check the opponent king. Only the move
		 * loop of negaMax reads them, through isCheckMove, so only it computes them - se(),
		 * the nullmove verification and the root loop generate moves without ever asking.
		 */
		void computeCheckGivingSquares(const MoveGenerator& position) {
			checkGivingSquares = position.computeCheckBitmapsForMovingColor();
		}

		bool isCheckMove(MoveGenerator& position, Move move) {
			return position.isCheckMove(move, checkGivingSquares);
		}

		/**
		 * The squares the opponent of the side to move attacks, kept before the move loop: the attack masks of the
		 * position are overwritten by the search of every move. Read by the SEE pruning, see Search::seePrune.
		 */
		void computeOpponentAttackMask(const MoveGenerator& position) {
			opponentAttackMask = position.attackMask[position.isWhiteToMove() ? BLACK : WHITE];
		}

		/**
		 * Search depth remaining
		 */
		void setRemainingDepthAtPlyStart(ply_t newDepth) {
			remainingDepthAtPlyStart = newDepth;
			remainingDepth = newDepth;
		}

		/**
		 * Search depth remaining
		 */
		void setRemainingDepth(ply_t newDepth) {
			remainingDepth = newDepth;
		}

		ply_t getRemainingDepth() const {
			return remainingDepth;
		}

		/**
		 * Sets the search to a null window search
		 */
		void setNullWindow() {
			beta = alpha + 1;
		}

		/**
		 * Sets the search to PV (open window) search
		 */
		void setPVWindow() {
			beta = betaAtPlyStart;
		}

		void setSE(value_t margin) {
			const auto seBeta = ttValue - margin;
			setWindowAtPlyStart(seBeta - 1, seBeta);
			// _searchState = SearchFinding::SE;
		}


		/**
		 * applies the search result to the status
		 */
		void setSearchResult(value_t searchResult, const SearchNode& nextPlySearchInfo, Move currentMove) {
			setSearchResult(searchResult, nextPlySearchInfo.pv, currentMove);
		}

		/**
		 * applies the search result to the status
		 * @param childLine line the child search found, starting at ply + 1
		 */
		void setSearchResult(value_t searchResult, const PV& childLine, Move currentMove) {
			// Mate values may lie anywhere in the mate band: the Nalimov tables report mates
			// several hundred plies deep.
			assert(abs(searchResult) <= MAX_VALUE);
			currentValue = searchResult;
			if (searchResult > bestValue) {
				bestValue = searchResult;
				if (searchResult > alpha) {
					bestMove = currentMove;
					if (isPVNode()) {
						// PV line may be extended, thus always copy from pv
						pv.copyFromPV(childLine, ply + 1);
						pv.setMove(ply, bestMove);
					}
					if (searchResult < beta) {
						// Never set alpha > beta, it will harm the PVS algorithm
						alpha = searchResult;
					}
				}
			}
		}

		/**
		 * Sets the hash entry
		 */
		void setTTEntry(hash_t hashKey, bool isPV) {
			ply_t depth = max(remainingDepthAtPlyStart, 0);
			ttPtr->setEntry(hashKey, isPV, depth, ply, bestMove, eval, bestValue, alphaAtPlyStart, betaAtPlyStart, false);
			// WhatIf::whatIf.setTT(ttPtr, hashKey, remainingDepthAtPlyStart, ply, bestMove, bestValue, alphaAtPlyStart, betaAtPlyStart, false);
		}
		void setTTEntry(hash_t hashKey, bool isPV, ply_t depth, Move move, value_t eval, value_t positionValue, value_t alpha, value_t beta) 
		{
			ttPtr->setEntry(hashKey, isPV, depth, ply, move, eval, positionValue, alpha, beta, false);
		}

		/**
		 * Indicates that the PV failed low
		 */
		bool isFailLow() {
			return bestValue <= alphaAtPlyStart;
		}

		Move getMoveFromPVMovesStore(ply_t ply) const { return pv.getMove(ply); }
		const KillerMove& getKillerMove() const { return killerMove; }

		Move getTTMove() const { return ttMove; }
		bool isLastMove() const { return moveProvider.isLastMove(); }
		void setTTMove(Move move) { ttMove = move; }

		/** The move from the previous iteration, if this node is on the former primary variant */
		bool hasPVMove() const { return !pvMove.isEmpty(); }

		/**
		 * Amount of captures, en passant captures and promotions in the generated
		 * move list. Zero means nothing resets the fifty move counter here, which is
		 * exactly the condition under which a tablebase entry is stored exactly.
		 */
		uint32_t getNonSilentMoveAmount() const { return moveProvider.getNonSilentMoveAmount(); }

		void setPly(ply_t curPly) { ply = curPly; }

		
		/**
		 * Sets the transposition tables
		 */
		void setTT(TT* tt) {
			ttPtr = tt;
		}

		/**
		 * Gets a pointer to the transposition tables
		 */
		TT* getTT() {
			return ttPtr;
		}

		/**
		 * Gets the hash fill rate in permill
		 */
		inline uint32_t getHashFillRateInPermill() {
			return ttPtr->getHashFillRateInPermill();
		}

		/**
		 * prints the information 
		 */
		void print() {
			std::cout << "[w:" << std::setw(6) << alphaAtPlyStart << "," << std::setw(6) << betaAtPlyStart << "]";
			std::cout << "[d:" << remainingDepth << "]";
			std::cout << "[v:" << std::setw(6) << bestValue << "]";
			std::cout << "[hm:" << std::setw(5) << getTTMove().getLAN() << "]";
			std::cout << "[bm:" << std::setw(5) << bestMove.getLAN() << "]";
			std::cout << "[nt:" << std::setw(4) << getNodeTypeName() << "]";
		
			if (isPVNode()) {
				std::cout << " [PV: ";
				pv.print(ply);
				std::cout << " ]";
			}
		
			std::cout << std::endl;
		}

		inline bool isTTValueBelowBeta(const Board& position, ply_t ply) {
			return ttValue < beta;
		}




		/**
		 * Returns true, if the current node is a cut node
		 */
		inline bool isCutNode() const { return _nodeType == NodeType::CUT; }

		NodeType getNodeType() const { return _nodeType; }

		/**
		 * The opposite type (Knuth/Moore): the child of a cut node is an all node, the child of an all node a cut
		 * node, the non PV child of a PV node a cut node - the later moves of a PV node are expected to be refuted.
		 * Up to 0.5.0-066 the non PV child of a PV node was typed as an all node, which swapped cut and all nodes in
		 * every subtree below (measured: the "cut" nodes failed high in 50 %, the "all" nodes in 72 %).
		 */
		NodeType oppositeNodeType() const {
			return isCutNode() ? NodeType::ALL : NodeType::CUT;
		}

		/**
		 * Gets the name of the node type
		 */
		string getNodeTypeName() const {
			return nodeTypeName[int(_nodeType)];
		}

		static constexpr array<const char*, int(NodeType::COUNT)> nodeTypeName = { "PV", "CUT", "ALL" };

		static constexpr array<const char*, int(SearchFinding::AMOUNT)> searchStateNames =
			{ "PV", "NullW", "PV_LMR", "Normal", "LMR", "NullM", "Verify", "IID", "SE"};

		value_t alpha;
		value_t alphaAtPlyStart;
		value_t beta;
		value_t betaAtPlyStart;
		value_t bestValue;
		value_t currentValue;
		value_t adjustedEval;
		value_t eval;
		Move bestMove;
		Move previousMove;
		int32_t movesTried;
		ply_t remainingDepth;
		ply_t remainingDepthAtPlyStart;
		ply_t ply;
		ply_t searchDepthExtension;
		// State taken before the move of this ply. Restoring it is cheaper than letting
		// undoMove recompute the incrementally maintained values.
		PositionSnapshot snapshotBeforeMove;
		hash_t positionHash;
		bool noNullmove;
		bool sideToMoveIsInCheck;
		bool ttValueIsGreaterOrEqualBeta;
		bool ttValueIsLessOrEqualAlpha;
		bool isImproving;
		value_t ttValue;
		ply_t ttDepth;
		Move ttMove;
		// Move ordering state, see MoveType and Search::selectNextMove
		MoveType selectStage = MoveType::WEIGHT_CAPTURES;
		// The move of the previous iteration's pv, tried first and then cleared
		Move pvMove;
		KillerMove killerMove;
		// The rows of the continuation history for the moves played after previousMove and the moves
		// before it, one per distance, set when the search enters the node
		ContinuationHistoryRows continuationRows{};

		Cutoff cutoff;
		// ---- Split point, see Search::moveLoop. The mutex guards move list, window and best
		// value while other threads work here; helpers counts the threads booked for or
		// working at the node, the owner waits until it is zero and is woken by the last one.
		std::mutex splitMutex;
		std::atomic<int32_t> helpers{ 0 };
		bool isSplitPoint = false;
		// The node is or ever was on the PV: a PV node, or the tt entry of the position carries the pv bit
		bool ttPv = false;
		SearchThread* owner = nullptr;
		SplitJob split;
		MoveProvider moveProvider;
		PV pv;
		// Bitmaps to identify checking moves faster
		std::array<bitBoard_t, Piece::PIECE_AMOUNT / 2> checkGivingSquares;
		// The squares the opponent attacks in the node's position, see computeOpponentAttackMask
		bitBoard_t opponentAttackMask = 0;

	private:
		NodeType _nodeType;
		TT* ttPtr;

		static constexpr array<NodeType, 3> _nodeTypeMap = { NodeType::PV, NodeType::ALL, NodeType::CUT };
#ifdef USE_STOCKFISH_EVAL
		Stockfish::StateInfo si;
#endif

	};

}

#endif // __SEARCH_NODE_H
