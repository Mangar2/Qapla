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
 * Implements a move provider for search providing moves in the right order
 * Computes a "perfect SEE Value" for one position.
 * It tries all pieces from the smallest to the biggest piece and checks if any piece of this type
 * is able to take the piece of the given position. If so, it will subtract the value of the piece to the gain variable.
 *
 * gain
 * variable containing the material already gained
 *
 * alpha
 * variable containing the material value already won by white. It will be set to gain once white is at move
 * as white may stand pat, it will not capture further and loose material.
 *
 * beta
 * same as alpha, but for black
 *
 * allPiecesLeft
 * bitBoard with all pieces on the position. Every piece capturing is remove to ensure that it will not be tried again
 * and that it will not block any other piece behind (like a queen behind a rook).
 *
 * Hidden pieces
 * Sometimes pieces are hidden, lide a second rook behind the first rook. Rooks and bishops hidden by rooks and bishops
 * are solved by removing the rooks (or bishops) of own color from the all pieces mask when calculating the mask of attacking
 * fields.
 * Hiding behind the queen is solved by retrying bishops and rooks, once the queen(s) are tried.
 */

#ifndef __SEE_H
#define __SEE_H

#include "../movegenerator/bitboardmasks.h"
#include "../movegenerator/movegenerator.h"
#include "../movegenerator/magics.h"

using namespace QaplaMoveGenerator;

namespace QaplaSearch {

	class SEE {
	public:
		SEE() {
			valueOfNextPieceOnTargetField = 0;
			nodeCountStatistic = 0;
		}

		/**
		 * Clears the  sse
		 */
		void clear() {
			nextPiece[WHITE] = WHITE_PAWN;
			nextPiece[BLACK] = BLACK_PAWN;

			pieceToTryBitBoard[BLACK] = 0;
			pieceToTryBitBoard[WHITE] = 0;

		}

			
		/**
		 * @returns true, if moving piece is move valuable than the captured piece and the captured piece is defended by a pawn
		 */
		static bool isLoosingCaptureLight(const MoveGenerator & position, Move move) {
			bool result = false;
			value_t movingPieceValue = position.getPieceValueForMoveSorting(move.getMovingPiece());
			value_t capturedPieceValue = position.getPieceValueForMoveSorting(move.getCapture());
			if (position.isWhiteToMove()) {
				result = (movingPieceValue > -capturedPieceValue) && 
					isDefendedByPawn<BLACK>(position, move.getDestination());
			}
			else {
				result = (-movingPieceValue > capturedPieceValue) && 
					isDefendedByPawn<WHITE>(position, move.getDestination());
			}
			return result;
		}

		/**
		 * Returns true, if a capture looses material. For a loosing capture loosingCaptureValueSideToMoveView returns its exchange
		 * value afterwards: exact, or - when a pawn defends the square - the captured piece less the capturing one.
		 */
		bool isLoosingCapture(const MoveGenerator& position, Move move) {
			bool result = false;
			loosingCaptureValue = 0;
			if (!move.isCapture()) {
				return false;
			}
			Square square = move.getDestination();
			Piece movingPiece = move.getMovingPiece();
			gain = -position.getPieceValueForMoveSorting(move.getCapture());
			value_t movingPieceValue = position.getPieceValueForMoveSorting(movingPiece);
			value_t resultValue;
			bool movingPieceMoreValuable = position.isWhiteToMove() ? movingPieceValue > gain: movingPieceValue < gain;

			if (movingPieceMoreValuable) {
				allPiecesLeft = position.getAllPiecesBB();
				allPiecesLeft &= ~(1ULL << move.getDeparture());
				whiteToMove = !position.isWhiteToMove();
				clear();
				// The exchange value is computed with an open window, not tested against 0 only: the same sign
				// and thus the same decision, and the value is kept for the SEE pruning of the search.
				// From the view of white, the pawn defended case is the captured piece less the capturing one.
				if (position.isWhiteToMove()) {
					if (isDefendedByPawn<BLACK>(position, move.getDestination())) {
						result = true;
						resultValue = gain - movingPieceValue;
					}
					else {
						nextPiece[BLACK] = BLACK_KNIGHT;
						resultValue = exchangeWhiteView(position, square, position.getPieceValueForMoveSorting(movingPiece));
						result = resultValue < 0;
					}
					if (result) loosingCaptureValue = resultValue;
				}
				else {
					if (isDefendedByPawn<WHITE>(position, move.getDestination())) {
						result = true;
						resultValue = gain - movingPieceValue;
					}
					else {
						nextPiece[WHITE] = WHITE_KNIGHT;
						resultValue = exchangeWhiteView(position, square, position.getPieceValueForMoveSorting(movingPiece));
						result = resultValue > 0;
					}
					if (result) loosingCaptureValue = -resultValue;
				}
			}
			return result;
		}

		/**
		 * The exchange value of the capture isLoosingCapture rated as loosing last, from the view of the side to move
		 * (negative), 0 if it was not loosing
		 */
		value_t loosingCaptureValueSideToMoveView() const { return loosingCaptureValue; }

		/**
		 * The static exchange value of a move from the view of the side to move. For a non capturing move: 0 or the
		 * loss of the moving piece (or more) when the opponent can win it on its destination.
		 */
		value_t valueOfMoveSideToMoveView(const MoveGenerator& position, Move move) {
			const value_t whiteView = valueOfMoveWhiteView(position, move);
			return position.isWhiteToMove() ? whiteView : -whiteView;
		}

		/**
		 * Returns the exchange value of a capture, seen from the side to move. The exchange
		 * runs with a window around the threshold and stops as soon as the result is safely on
		 * one side of it, so the value is exact near the threshold and a bound further away.
		 */
		value_t valueOfMoveSideToMoveViewNearThreshold(const MoveGenerator& position, Move move, value_t threshold) {
			const bool wtm = position.isWhiteToMove();
			// gain and the exchange value are computed from the view of white
			const value_t whiteThreshold = wtm ? threshold : -threshold;
			// Gain is the current value of the position gain, changing with each capture
			gain = -position.getPieceValueForMoveSorting(move.getCapture());
			// 1. Pre-check max. possible gain is the piece captured
			// If gain does not reach the threshold, we can return immediately
			if (wtm ? gain < whiteThreshold : gain > whiteThreshold) {
				return wtm ? gain : -gain;
			}
			// 2. Pre-check does the opponent has any piece taking back the captured piece
			// We ignore the possible covered attack freed by the capture because it is rare and
			// it will only return more gain and thus lead to less cuts in quiescence search,
			// my might search more but we will not miss a move.
			// H0 after 9000 games [-3, 2]
			//
			// Known bug, kept on purpose: undoMove does not restore attackMask. In the quiescence move loop
			// the mask is correct for the first capture only; from the second capture on it is the mask of
			// the child position searched before. It then reports attacks that do not exist (costs only
			// the exchange computation below) and misses real ones (the capture keeps the full victim value
			// and is pruned less). Every fix played weaker than the bug, all SPRTs bounds -2/+3:
			// 0.5.0-084 undoMove restores the masks, against 082: stopped undecided after 14302 games
			// 0.5.0-093 correct mask + margin per captured piece type: H1 for the buggy 092 after 29704 games
			// 0.5.0-098 093 + pawn captures without exchange: stopped after 1434 games, buggy 092 ahead
			// 0.5.0-099 093 + defenders used twice (overload) keep the full value: H1 for the buggy 092 after 11234 games
			const auto opponent = wtm ? BLACK : WHITE;
			auto opponentAttackMask = position.attackMask[opponent];
			auto exchangePositionMask = 1ULL << move.getDestination();
			if ((opponentAttackMask & exchangePositionMask) == 0) {
				return wtm ? gain : -gain;
			}


			allPiecesLeft = position.getAllPiecesBB();
			allPiecesLeft &= ~(1ULL << move.getDeparture());
			whiteToMove = !wtm;
			clear();
			// Must be after clear, it resets the window
			const value_t exchangeValue = exchangeWhiteViewNearThreshold(position, move.getDestination(),
				position.getPieceValueForMoveSorting(move.getMovingPiece()),
				whiteThreshold);
			return wtm ? exchangeValue : -exchangeValue;
		}

		/**
		 * The static exchange value of a move from the view of white (positive is good for white)
		 */
		value_t valueOfMoveWhiteView(const MoveGenerator& position, Move move) {
			Square square = move.getDestination();
			allPiecesLeft = position.getAllPiecesBB();
			allPiecesLeft &= ~(1ULL << move.getDeparture());
			value_t result = -position.getPieceValueForMoveSorting(position[square]);
			whiteToMove = !position.isWhiteToMove();
			clear();
			gain = 0;
			result += exchangeWhiteView(position, square, position.getPieceValueForMoveSorting(move.getMovingPiece()));
			return result;
		}

		/**
		 * The static exchange value of the piece on a square from the view of white, the side to move starting
		 */
		value_t valueOfPositionWhiteView(const MoveGenerator& position, Square square) {
			allPiecesLeft = position.getAllPiecesBB();
			whiteToMove = position.isWhiteToMove();
			clear();
			gain = 0;
			return exchangeWhiteView(position, square, position.getPieceValueForMoveSorting(position[square]));
		}

		/**
		 * Computes a statistic
		 */
		uint64_t getNodeCountStatistic() { return nodeCountStatistic; }

	private:

		/**
		 * Returns true, if a piece is defended by a pawn
		 */
		template <Piece COLOR>
		inline static bool isDefendedByPawn(const MoveGenerator& position, Square square) {
			return
				(BitBoardMasks::pawnCaptures[switchColor(COLOR)][square] &
					position.getPieceBB(PAWN + COLOR)) != 0;
		}

		/**
		 * Computes an static exchange value for a piece of the position
		 * @param position the position to compute the exchange value for
		 * @param square the square of the piece to compute the exchange value for
		 * @param valueOfCurrentPieceOnSquare the value of the piece on the square
		 * @returns the static exchange value of the piece on the square, from the view of white
		 * gain is the see result so far from white view
		 * allPiecesLeft is a bitboard with all remaining pieces on the position.
		 * whiteToMove is true, if white is at move, false otherwise
		 * nextPiece is the next piece to try for each color
		 * currentValue is the value of the next piece to try for each color
		 * valueOfNextPieceOnTargetField is the value of the next piece to try for the other color
		 * nodeCountStatistic is a statistic of the number of nodes computed
		 */
		value_t exchangeWhiteView(const MoveGenerator& position, Square square, value_t valueOfCurrentPieceOnSquare) {
			value_t alpha = -MAX_VALUE;
			value_t beta = MAX_VALUE;
			while (valueOfCurrentPieceOnSquare != 0) {
				if (whiteToMove) {
					// Compute stand pat value and store it to alpha
					alpha = std::max(alpha, gain);
					// We add the (negative) value of the black piece to white´s gain.
					gain -= valueOfCurrentPieceOnSquare;
					// Break, if gain cannot surpass alpha anymore.
					if (gain <= alpha) {
						gain = alpha;
						break;
					}
					valueOfNextPieceOnTargetField = getValueOfNextAttackerAndRemoveIt<WHITE>(position, square);
					// Break, if no more opponent attackers are left.
					if (valueOfNextPieceOnTargetField == 0) {
						gain = alpha;
						break;
					}
				}
				else {
					beta = std::min(beta, gain);
					gain -= valueOfCurrentPieceOnSquare;
					if (gain >= beta) {
						gain = beta;
						break;
					}
					valueOfNextPieceOnTargetField = getValueOfNextAttackerAndRemoveIt<BLACK>(position, square);
					if (valueOfNextPieceOnTargetField == 0) {
						gain = beta;
						break;
					}
				}
				whiteToMove = !whiteToMove;
				valueOfCurrentPieceOnSquare = valueOfNextPieceOnTargetField;
			}
			return gain;
		}

		/**
		 * Computes an static exchange value for a piece of the position
		 * @param position the position to compute the exchange value for
		 * @param square the square of the piece to compute the exchange value for
		 * @param valueOfCurrentPieceOnSquare the value of the piece on the square
		 * @param treshold the threshold to stop the exchange early, if the result is already above or below it
		 * @returns the static exchange value of the piece on the square, from the view of white
		 * gain is the see result so far from white view
		 * allPiecesLeft is a bitboard with all remaining pieces on the position.
		 * whiteToMove is true, if white is at move, false otherwise
		 * nextPiece is the next piece to try for each color
		 * currentValue is the value of the next piece to try for each color
		 * valueOfNextPieceOnTargetField is the value of the next piece to try for the other color
		 * nodeCountStatistic is a statistic of the number of nodes computed
		 */
		value_t exchangeWhiteViewNearThreshold(const MoveGenerator& position, Square square, value_t valueOfCurrentPieceOnSquare, 
			value_t treshold) {

			value_t alpha = treshold - 1;
			value_t beta = treshold + 1;

			while (valueOfCurrentPieceOnSquare != 0) {
				if (whiteToMove) {
					// Compute stand pat value and store it to alpha
					alpha = std::max(alpha, gain);
					gain -= valueOfCurrentPieceOnSquare;
					// Return, if gain cannot surpass alpha anymore.
					if (gain <= alpha) {
						return alpha; 
					}
					valueOfNextPieceOnTargetField = getValueOfNextAttackerAndRemoveIt<WHITE>(position, square);
					// Break, if no more opponent attackers are left.
					if (valueOfNextPieceOnTargetField == 0) {
						return alpha; 
					}
				}
				else {
					beta = std::min(beta, gain);
					gain -= valueOfCurrentPieceOnSquare;
					if (gain >= beta) {
						return beta; 
					}
					valueOfNextPieceOnTargetField = getValueOfNextAttackerAndRemoveIt<BLACK>(position, square);
					if (valueOfNextPieceOnTargetField == 0) {
						return beta; 
					}
				}
				whiteToMove = !whiteToMove;
				valueOfCurrentPieceOnSquare = valueOfNextPieceOnTargetField;
			}
			return gain;
		}

		/**
		 * Computes the attacking of different pieces
		 */
		template <Piece COLOR>
		bitBoard_t computePawnsAttacking(Square square, bitBoard_t pawns) {
			bitBoard_t attackingPawns = BitBoardMasks::pawnCaptures[COLOR == WHITE ? BLACK : WHITE][square] & pawns;
			attackingPawns = removeAlreadyUsedPieces(attackingPawns);
			return attackingPawns;
		}

		bitBoard_t computeKnightsAttacking(Square square, bitBoard_t knights) {
			bitBoard_t attackingKnights = BitBoardMasks::knightMoves[square] & knights;
			attackingKnights = removeAlreadyUsedPieces(attackingKnights);
			return attackingKnights;
		}

		bitBoard_t computeBishopAttacking(Square square, bitBoard_t bishops) {
			bitBoard_t allPiecesButOwnBishops = allPiecesLeft & ~bishops;
			bitBoard_t attackingBishops = Magics::genBishopAttackMask(square, allPiecesButOwnBishops) & bishops;
			attackingBishops = removeAlreadyUsedPieces(attackingBishops);
			return attackingBishops;
		}

		bitBoard_t computeRookAttacking(Square square, bitBoard_t rooks) {
			bitBoard_t allPiecesButOwnRooks = allPiecesLeft & ~rooks;
			bitBoard_t attackingRooks = Magics::genRookAttackMask(square, allPiecesButOwnRooks) & rooks;
			attackingRooks = removeAlreadyUsedPieces(attackingRooks);
			return attackingRooks;
		}

		bitBoard_t computeQueenAttacking(Square square, bitBoard_t queens) {
			bitBoard_t attackingQueens = Magics::genQueenAttackMask(square, allPiecesLeft) & queens;
			attackingQueens = removeAlreadyUsedPieces(attackingQueens);
			return attackingQueens;
		}

		bitBoard_t computeKingAttacking(Square square, bitBoard_t king) {
			bitBoard_t attackingKing = BitBoardMasks::kingMoves[square] & king;
			return attackingKing;
		}

		inline bitBoard_t removeAlreadyUsedPieces(bitBoard_t pieces) {

			return pieces & allPiecesLeft;
		}

		/**
		 * @brief Gets a bitboard of all pieces of one type and color attacking a square
		 * 
		 * @tparam COLOR 
		 * @param position board position and move generator to compute the attacking pieces
		 * @param square the square to check for attacking pieces
		 * @return a bitboard of all pieces of one type and color attacking a square
		 */
		template <Piece COLOR>
		bitBoard_t getAttackingPieces(const MoveGenerator& position, Square square) {
			bitBoard_t result;
			switch (nextPiece[COLOR]) {
			case PAWN + COLOR:
				result = computePawnsAttacking<COLOR>(square, position.getPieceBB(PAWN + COLOR));
				if (result != 0) {
					nextPiece[COLOR] = KNIGHT + COLOR;
					currentValue[COLOR] = position.getPieceValueForMoveSorting(PAWN + COLOR);
					break;
				}
			case KNIGHT + COLOR:
				result = computeKnightsAttacking(square, position.getPieceBB(KNIGHT + COLOR));
				if (result != 0) {
					nextPiece[COLOR] = BISHOP + COLOR;
					currentValue[COLOR] = position.getPieceValueForMoveSorting(KNIGHT + COLOR);
					break;
				}
			case BISHOP + COLOR:
				result = computeBishopAttacking(square, position.getPieceBB(BISHOP + COLOR));
				if (result != 0) {
					nextPiece[COLOR] = ROOK + COLOR;
					currentValue[COLOR] = position.getPieceValueForMoveSorting(BISHOP + COLOR);
					break;
				}
			case ROOK + COLOR:
				result = computeRookAttacking(square, position.getPieceBB(ROOK + COLOR));
				if (result != 0) {
					// A rook never hides a bishop, so we can safely set queen as next peice to try.
					nextPiece[COLOR] = QUEEN + COLOR;
					currentValue[COLOR] = position.getPieceValueForMoveSorting(ROOK + COLOR);
					break;
				}
			case QUEEN + COLOR:
				result = computeQueenAttacking(square, position.getPieceBB(QUEEN + COLOR));
				if (result != 0) {
					// The queen may hide bishops and rooks but never pawn and knights so the next piece to try after a 
					// queen move is a bishop.
					nextPiece[COLOR] = BISHOP + COLOR;
					currentValue[COLOR] = position.getPieceValueForMoveSorting(QUEEN + COLOR);
					break;
				}
			case KING + COLOR:
				result = computeKingAttacking(square, position.getPieceBB(KING + COLOR));
				currentValue[COLOR] = position.getPieceValueForMoveSorting(KING + COLOR);
				nextPiece[COLOR] = PIECE_AMOUNT;
				break;
			default: result = 0; break;
			}
			return result;
		}

		/**
		 * Returns the value of the next attacker and removes it from the allPiecesLeft mask.
		 * It uses the current state to determine the next piece type to try.
		 */
		template <Piece COLOR>
		value_t getValueOfNextAttackerAndRemoveIt(const MoveGenerator& position, Square square) {
			value_t result = 0;
			nodeCountStatistic++;
			if (pieceToTryBitBoard[COLOR] == 0) {
				pieceToTryBitBoard[COLOR] = getAttackingPieces<COLOR>(position, square);
			}
			if (pieceToTryBitBoard[COLOR] != 0) {
				result = currentValue[COLOR];
				auto capturingPiece = pieceToTryBitBoard[COLOR] & (0LL - pieceToTryBitBoard[COLOR]);
				// Remove the attacking piece from the allPiecesLeft bitboard.
				allPiecesLeft &= ~capturingPiece;
				pieceToTryBitBoard[COLOR] &= ~capturingPiece;
			}
			return result;
		}

		value_t currentValue[2];
		Piece nextPiece[2];
		bitBoard_t pieceToTryBitBoard[2];

		bitBoard_t allPiecesLeft;
		value_t valueOfNextPieceOnTargetField;
		bool whiteToMove;
		value_t gain;
		// Exchange value of the last capture isLoosingCapture rated as loosing, view of the side to move
		value_t loosingCaptureValue = 0;

		uint64_t nodeCountStatistic;

	};

}

#endif // __SEE_H