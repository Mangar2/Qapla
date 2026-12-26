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
 */

#ifndef __BUTTERFLY_BOARDS_H
#define __BUTTERFLY_BOARDS_H

#include <array>
#include <cassert>
#include <cstdlib>
#include "searchdef.h"
#include "search-config.h"
#include "tunable.h"
#include "../basics/move.h"

#include <iomanip>

using namespace QaplaBasics;

namespace QaplaSearch {

	using statistic_t = int32_t;

	/**
	 * One entry of type T per moving piece and destination square of a move, in one flat array.
	 * Index = (moving piece - WHITE_PAWN) * 64 + destination: the pieces run from WHITE_PAWN (2) to
	 * BLACK_KING (13), so 12 x 64 = 768 entries without gaps. The constant -128 folds into the
	 * address offset.
	 */
	template<typename T>
	class MoveKeyedTable {
	public:
		static constexpr uint32_t SIZE =
			(uint32_t(QaplaBasics::BLACK_KING) - uint32_t(QaplaBasics::WHITE_PAWN) + 1) * uint32_t(QaplaBasics::BOARD_SIZE);

		T& operator[](QaplaBasics::Move move) { return _table[index(move)]; }
		const T& operator[](QaplaBasics::Move move) const { return _table[index(move)]; }

		void fill(const T& value) { _table.fill(value); }

		/**
		 * @returns true, if the move can key the table. An empty move (root, start of the search)
		 * and the null move carry no piece. Checked by assert only: the caller knows these cases
		 * and does not access the table for them.
		 */
		static constexpr bool isKey(QaplaBasics::Move move) {
			return !move.isEmpty() && !move.isNullMove();
		}

	private:
		static constexpr uint32_t index(QaplaBasics::Move move) {
			assert(isKey(move));
			return (uint32_t(move.getMovingPiece()) - QaplaBasics::WHITE_PAWN) * QaplaBasics::BOARD_SIZE
				+ uint32_t(move.getDestination());
		}

		std::array<T, SIZE> _table;
	};

	class ButterflyBoard {
	public:

		void clear() {
			_board.fill(0);
		}
		
		void newBestMove(QaplaBasics::Move move, ply_t depth, const Move* moves, uint32_t triedMoves) {
			if (move.isCapture() || move.isEmpty()) {
				return;
			}
			const auto change = computeChange(depth + 1);
			if (change <= 0) {
				return;
			}
			addToValue(move, change);
			// Every quiet move tried before the best one gets the malus (0.5.0-034). At tournament depth
			// (13.5+0.07 on the Studio) on 0.5.0-036 + contHist + lmrHistoryFactor 52, the malus for the first
			// 7 tried moves only against all: H0 accepted, bounds -2/+3, 3074 games.
			for (uint32_t i = 0; i < triedMoves; i++) {
				const auto subMove = moves[i];
				if (subMove == move) {
					break;
				}
				if (!subMove.isCapture()) {
					subFromValue(subMove, change);
				}
			}
		}
	
		statistic_t getValue(QaplaBasics::Move move) const {
			return _board[move];
		}

		void print() {
			constexpr int valueWidth = 5; // Breite f�r die rechtsb�ndige Werteanzeige

			std::cout << "       A         B         C         D         E         F         G         H\n";
			std::cout << "  +---------+---------+---------+---------+---------+---------+---------+---------+\n";

			for (Rank r = Rank::R8; r >= Rank::R1; --r) {
				for (Piece p = WHITE_PAWN; p <= BLACK_KING; ++p) {
					if (p == WHITE_ROOK) {
						std::cout << uint32_t(r) + 1 << " |";
					}
					else {
						std::cout << "  |";
					}

					for (File f = File::A; f <= File::H; ++f) {
						const auto pch = QaplaBasics::pieceToChar(p);
						const auto move = Move(NO_SQUARE, computeSquare(f, r), p);
						const auto value = getValue(move);

						std::cout << " " << pch << ":" << std::setw(valueWidth) << value << " |";
					}
					std::cout << "\n";
				}

				std::cout << "  +---------+---------+---------+---------+---------+---------+---------+---------+\n";
			}
		}


	private:

		// A change against the sign of the entry first halves it; then gravity pulls the entry towards
		// zero by |change| / gravity of its value, so the entries saturate at +-gravity.
		void addToValue(QaplaBasics::Move move, statistic_t value) {
			statistic_t& entry = _board[move];
			if (entry < 0) {
				entry /= 2;
			}
			entry += value - entry * std::abs(value) / gravity();
		}

		void subFromValue(QaplaBasics::Move move, statistic_t value) {
			statistic_t& entry = _board[move];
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
		statistic_t computeChange(ply_t depth) {
			constexpr bool OPT = SearchConfig::optimizeHistory;
			return std::min<statistic_t>(128 * depth - tunable<OPT, "historyBonusOffset", 131, 0, 262>(),
				128 * 10);
		}

		// Gravity: every update pulls the entry towards zero by |change| / gravity of its value, the
		// entries saturate at +-gravity.
		statistic_t gravity() {
			constexpr bool OPT = SearchConfig::optimizeHistory;
			return tunable<OPT, "historyGravity", 14000, 7000, 21000>();
		}

		MoveKeyedTable<statistic_t> _board;

	};

	/**
	 * One row of the continuation history: the history of every move played after one earlier move
	 * of the search line - a butterfly board of its own, filled the same way. A node holds a pointer
	 * to the row of the move that led into it, chosen once when the move is made.
	 */
	using ContinuationHistoryRow = ButterflyBoard;

	/**
	 * The rows of a node, one per distance: entry d - 1 is the row of the move d plies back.
	 */
	using ContinuationHistoryRows = std::array<ContinuationHistoryRow*, SearchConfig::CONTINUATION_HISTORY_PLIES>;

	/**
	 * The history of a quiet move in a node: its butterfly value plus its values in the continuation history rows
	 * of the node. The move ordering and the late move reduction read the same history.
	 */
	class QuietHistory {
	public:
		/**
		 * @returns the butterfly value plus the row values, each weighted by the weight of its distance / 1024
		 */
		static statistic_t weightedSum(
			QaplaBasics::Move move, const ButterflyBoard& butterflyBoard, const ContinuationHistoryRows& rows)
		{
			statistic_t sum = butterflyBoard.getValue(move);
			for (uint32_t distance = 1; distance <= rows.size(); distance++) {
				sum += rows[distance - 1]->getValue(move) * continuationWeight(distance) / 1024;
			}
			return sum;
		}

		/**
		 * @returns the weighted mean of the values, in the range of a single table (+-historyGravity)
		 */
		static statistic_t weightedMean(
			QaplaBasics::Move move, const ButterflyBoard& butterflyBoard, const ContinuationHistoryRows& rows)
		{
			statistic_t weights = 1024;
			for (uint32_t distance = 1; distance <= rows.size(); distance++) {
				weights += continuationWeight(distance);
			}
			return weightedSum(move, butterflyBoard, rows) * 1024 / weights;
		}

	private:
		/**
		 * @returns the weight (/ 1024) of the continuation history row of the move distance plies back
		 * in the history of a quiet move; every distance has its own
		 */
		static statistic_t continuationWeight(uint32_t distance) {
			static_assert(SearchConfig::CONTINUATION_HISTORY_PLIES <= 2, "every distance needs a weight here");
			constexpr bool OPT = SearchConfig::optimizeHistory;
			switch (distance) {
			case 1:
				// Tested on ffe6be3 (0.5.0-036 plus this term at weight 0): 1087 against 0: H1 accepted, bounds -2/+3, 3090 games
				// At tournament depth (19.5+0.1 on the M4) on 7bc4736 (0.5.0-036 + this term + lmrHistoryFactor 52):
				// 1087 against 0: H1 accepted, bounds -2/+3, 2386 games.
				// 1258 against 1087 at 13.5+0.07 on 7bc4736: H1 accepted, bounds -2/+3, 10590 games.
				// Tested 0.5.0-038 (both distances at 1459 / 1223) against 0.5.0-037 (distance 1 at 1258) at 13.5+0.07:
				// H1 accepted, bounds -2/+3, 6201 games.
				return tunable<OPT, "contHistWeight", 1459, 0, 2918>();
			case 2:
				// Tested together with distance 1, see there
				return tunable<OPT, "contHistWeight2", 1223, 0, 2446>();
			default:
				assert(false);
				return 0;
			}
		}
	};

	/**
	 * Continuation history: one butterfly board per earlier move, keyed by its moving piece and
	 * destination - 768 rows of 768 values. All distances (the move one ply back, two plies back,
	 * ...) share this one table; they differ only in which ply's row pointer a node uses, the
	 * caller's choice. Moves that cannot key a row (the empty move at the root, the null move) get
	 * the dummy row: it is read like any other and never updated.
	 */
	class ContinuationButterflyBoard {
	public:
		void clear() {
			_dummy.clear();
			_rows.fill(_dummy);
		}

		/**
		 * @returns the row of the moves played after previousMove, the dummy row for an empty or
		 * null move
		 */
		ContinuationHistoryRow* getRow(QaplaBasics::Move previousMove) {
			return MoveKeyedTable<ContinuationHistoryRow>::isKey(previousMove) ? &_rows[previousMove] : &_dummy;
		}

		/**
		 * @returns true, if row is the dummy row, which is never updated
		 */
		bool isDummy(const ContinuationHistoryRow* row) const {
			return row == &_dummy;
		}

	private:
		MoveKeyedTable<ContinuationHistoryRow> _rows;
		ContinuationHistoryRow _dummy;
	};
};



#endif // __BUTTERFLY_BOARDS_H