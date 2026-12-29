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
 * Capture history: learns which captures turn out best, per moving piece, destination and captured piece type.
 */

#pragma once

#include <array>
#include <cassert>
#include "butterfly-boards.h"
#include "history-update.h"
#include "../basics/move.h"
#include "../basics/types.h"

namespace QaplaSearch {

	class CaptureHistory {
	public:

		void clear() {
			for (auto& table : _tables) {
				table.fill(0);
			}
		}

		/**
		 * Enters the best move of a node: a capture is raised, every capture tried before the best move is lowered, also
		 * if the best move is a quiet one.
		 */
		void newBestMove(QaplaBasics::Move bestMove, ply_t depth, const QaplaBasics::Move* triedMoves, uint32_t triedMovesAmount) {
			HistoryUpdate::learn(bestMove, depth, triedMoves, triedMovesAmount,
				[](QaplaBasics::Move move) { return bool(move.isCapture()); },
				[this](QaplaBasics::Move move) -> statistic_t& { return _tables[tableIndex(move)][move]; });
		}

		/**
		 * @param move a capture
		 */
		statistic_t getValue(QaplaBasics::Move move) const {
			return _tables[tableIndex(move)][move];
		}

	private:
		// Pawn to queen, a king is never captured
		static constexpr uint32_t CAPTURED_TYPES = 5;

		static constexpr uint32_t tableIndex(QaplaBasics::Move move) {
			assert(move.isCapture());
			return (uint32_t(QaplaBasics::getPieceType(move.getCapture())) - QaplaBasics::PAWN) / 2;
		}

		std::array<MoveKeyedTable<statistic_t>, CAPTURED_TYPES> _tables;
	};
}
