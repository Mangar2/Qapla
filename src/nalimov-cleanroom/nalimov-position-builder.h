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
 * Builds the Nalimov handover structure from a board. Engine side, like
 * src/syzygy/tbposition-builder.h - nalimov.h knows nothing about the board.
 */

#pragma once

#include "nalimov.h"
#include "../syzygy/tbposition-builder.h"

namespace QaplaNalimov {

	/**
	 * Fills `tbPosition` from `position`. The piece codes are the Syzygy ones, so the
	 * Syzygy builder's mapping is reused.
	 *
	 * Unlike Syzygy, the Nalimov index covers the en passant right itself. Qapla keeps
	 * the square of the pawn that has just moved two squares, the format wants the
	 * square it passed over, as in a FEN. Whether a pawn can actually capture there is
	 * checked by the probe.
	 *
	 * @returns false if the position holds more pieces than the format supports
	 */
	inline bool buildTbPosition(const QaplaMoveGenerator::MoveGenerator& position,
		TbPosition& tbPosition) {

		using namespace QaplaBasics;

		static constexpr Piece walkOrder[] = {
			WHITE_PAWN, WHITE_KNIGHT, WHITE_BISHOP, WHITE_ROOK, WHITE_QUEEN, WHITE_KING,
			BLACK_PAWN, BLACK_KNIGHT, BLACK_BISHOP, BLACK_ROOK, BLACK_QUEEN, BLACK_KING
		};

		uint8_t amount = 0;
		for (const Piece piece : walkOrder) {
			bitBoard_t pieces = position.getPieceBB(piece);
			for (; pieces != 0; pieces &= pieces - 1) {
				if (amount >= TB_MAX_PIECES) return false;
				tbPosition.square[amount] = uint8_t(lsb(pieces));
				tbPosition.piece[amount] = QaplaSyzygy::toTbPieceCode(piece);
				++amount;
			}
		}

		tbPosition.pieceCount = amount;
		tbPosition.whiteToMove = position.isWhiteToMove();
		tbPosition.epSquare = NO_EP;
		const Square pawnSquare = position.getEP();
		if (pawnSquare != Square(0)) {
			tbPosition.epSquare = uint8_t(position.isWhiteToMove() ? pawnSquare + NORTH : pawnSquare + SOUTH);
		}
		return true;
	}

}
