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
 * Implements basic algorithms
 * doMove
 * undoMove
 */

#pragma once

#include "types.h"
#include "move.h"
#include "boardstate.h"
#include "piecesignature.h"
#include "materialbalance.h"
#include "hashconstants.h"
#include "pst.h"
#include "imbalance.h"

namespace QaplaBasics {

	/**
	 * The values the board keeps up to date move by move. They are derived from the
	 * position, they are not part of it. A snapshot taken before a move restores all of
	 * them afterwards, so undoing a move does not have to recompute a single one.
	 *
	 * Only the accumulators belong here. The piece value tables of the material balance
	 * are configuration, they do not change during a search and are not snapshotted.
	 */
	struct IncrementalState {
		EvalValue                   pstBonus;
		EvalValue                   materialValue;
		pieceSignature_t            pieceSignature;
		ChessEval::Imbalance::State imbalance;

		/**
		 * Only used by the assertions that check a snapshot against a recomputed state
		 */
		bool operator==(const IncrementalState& other) const = default;
	};

	/**
	 * Everything undoMove needs to restore beyond the piece placement: the position state
	 * and the incrementally maintained values. Both are always taken together, so they
	 * travel as one snapshot.
	 */
	struct PositionSnapshot {
		BoardState       board;
		IncrementalState incremental;
	};

	class Board {
	public:
		Board();
		/**
		 * Sets a move on the board
		 */
		void doMove(Move move);
		void updateStateOnDoMove(Square departure, Square destination);

		/**
		 * Updates the board state for a castle: side to move, ep, castling rights, halfmove clock. A castle is
		 * never a capture, even when the own rook stands on the king's target (Chess960).
		 */
		void updateStateOnCastle(Square kingStart);

		/*
		 * Undoes a previously made move on the move
		 *
		 * Only the piece placement is undone by moving pieces back. Everything the board
		 * maintains incrementally - the hash, the castling rights, the en passant square,
		 * the halfmove counters, the material balance, the piece signature, the imbalance
		 * and the PST bonus - is restored from the snapshot the caller took before the
		 * move. Recomputing them here would cost more than keeping the copy.
		 *
		 * @param move move previously made
		 * @param snapshot state from before the move, incl. EP-Position
		 */
		void undoMove(Move move, const PositionSnapshot& snapshot);
		void clear();
		inline auto operator[](Square square) const { return _board[square]; }
		inline auto isWhiteToMove() const { return _whiteToMove; }
		inline void setWhiteToMove(bool whiteToMove) { _whiteToMove = whiteToMove; }

		/**
		 * Checks, if two positions are identical
		 */
		bool isIdenticalPosition(const Board& boardToCompare) {
			return _whiteToMove == boardToCompare._whiteToMove && _board == boardToCompare._board;
		}

		/**
		 * Creates a symetric board exchanging black/white side
		 */
		void setToSymetricBoard(const Board& board);

		/**
		 * Sets a nullmove on the board. A nullmove is a non legal chess move where the 
		 * person to move does nothing and hand over the moving right to the opponent.
		 */
		inline void doNullmove() {
			clearEP();
			setWhiteToMove(!isWhiteToMove());
		}

		/*
		 * Undoes a previously made nullmove
		 * @param boardState a stored state from the board before doing the nullmove incl. EP-Position
		 */
		inline void undoNullmove(BoardState recentBoardState) {
			setWhiteToMove(!isWhiteToMove());
			_boardState = recentBoardState;
		}

		/**
		 * Sets a piece to the board adjusting all state variables
		 */
		void setPiece(Square square, Piece piece) {
			addPiece(square, piece);
			if (piece == WHITE_KING) {
				kingSquares[WHITE] = square;
			}
			if (piece == BLACK_KING) {
				kingSquares[BLACK] = square;
			}
		}

		/**
		 * Computes the hash value of the current board
		 * @returns board hash for the current position
		 */
		inline auto computeBoardHash() const {
			return _boardState.computeBoardHash() ^ HashConstants::COLOR_RANDOMS[(int32_t)_whiteToMove];
		}


		/**
		 * Gets the amount of half moves without pawn move or capture to implement the repetitive moves draw rule
		 * Note: the fen value is not included as there are no corresponding moves stored
		 */
		inline auto getHalfmovesWithoutPawnMoveOrCapture() const {
			return _boardState.halfmovesWithoutPawnMoveOrCapture;
		}

		/**
		 * Gets the amount of half moves without pawn move or capture including the start value from fen to implement
		 * the 50-moves-draw rule
		 */
		inline auto getTotalHalfmovesWithoutPawnMoveOrCapture() const {
			return _boardState.halfmovesWithoutPawnMoveOrCapture 
				+ _boardState.fenHalfmovesWithoutPawnMoveOrCapture;
		}

		/**
		 * Sets the number of half moves without pawn move or capture
		 */
		void setHalfmovesWithoutPawnMoveOrCapture(uint16_t number) {
			_boardState.halfmovesWithoutPawnMoveOrCapture = number;
		}

		/**
		 * Sets the number of half moves without pawn move or capture from initial fen
		 */
		void setFenHalfmovesWihtoutPawnMoveOrCapture(uint16_t number) {
			_boardState.fenHalfmovesWithoutPawnMoveOrCapture = number;
		}

		/**
		 * Is the position forced draw due to missing material (in any cases)?
		 * No side has any pawn, no side has more than either a Knight or a Bishop
		 */
		inline auto drawDueToMissingMaterial() const {
			return _pieceSignature.drawDueToMissingMaterial();
		}

		/**
		 * Checks if a side has enough material to mate
		 */
		template<Piece COLOR> auto hasEnoughMaterialToMate() const {
			return _pieceSignature.hasEnoughMaterialToMate<COLOR>();
		}

		/**
		 * Checks if a side has any material
		 */
		template<Piece COLOR> auto hasAnyMaterial() const {
			return _pieceSignature.hasAnyMaterial<COLOR>();
		}

		/**
		 * @return true, if side to move has more that pawns
		 */
		auto hasMoreThanPawns() const {
			return isWhiteToMove() ? _pieceSignature.hasMoreThanPawns<WHITE>() : _pieceSignature.hasMoreThanPawns<BLACK>();
		}

		/**
		 * Computes if futility pruning should be applied based on the captured piece
		 */
		inline auto doFutilityOnCapture(Piece opponenColor) const {
			return _pieceSignature.doFutilityOnCapture(opponenColor);
		}

		/**
		 * Gets the signature of all pieces
		 */
		inline auto getPiecesSignature() const {
			return _pieceSignature.getPiecesSignature();
		}

		template <Piece COLOR>
			constexpr pieceSignature_t getPiecesSignature() const {
			return _pieceSignature.getSignature<COLOR>();
		}

		/**
		 * Gets a static piece value (Queen = 9, Rook = 5, Bishop & Knight = 3, >= 3 Pawns = 1)
		 * The pawns are not really counted.
		 */
		template <Piece COLOR>
		inline auto getStaticPiecesValue() const { return _pieceSignature.getStaticPiecesValue<COLOR>(); }

		/**
		 * Gets the absolute value of a piece
		 */
		inline auto getAbsolutePieceValue(Piece piece) const {
			return _materialBalance.getAbsolutePieceValue(piece);
		}

		/**
		 * Gets the value of a piece
		 */
		inline auto getPieceValue(Piece piece) const {
			return _materialBalance.getPieceValue(piece);
		}

		/**
		 * Gets the value of a piece used for move ordering
		 */
		inline auto getPieceValueForMoveSorting(Piece piece) const {
			return _materialBalance.getPieceValueForMoveSorting(piece);
		}

		/**
		 * Gets the material balance value of the board
		 */
		inline auto getMaterialValue() const {
			return _materialBalance.getMaterialValue();
		}

		inline const auto& getPieceValues() const {
			return _materialBalance.getPieceValues();
		}

		/**
		 * Gets the material balance value of the board
		 */
		inline auto getMaterialAndPSTValue() const {
			return _materialBalance.getMaterialValue() + _pstBonus;
		}

		inline auto getImbalanceValue() const {
			return _imbalance.getValue();
		}

		/**
		 * Get the piece square table bonus
		 */
		inline auto getPstBonus() const {
			return _pstBonus;
		}

		/**
		 * Debugging, recompute the piece square table bonus
		 */
		auto computePstBonus() const {
			EvalValue bonus = 0;
			for (Square square = A1; square <= H8; ++square) {
				const auto piece = operator[](square);
				if (piece == NO_PIECE) continue;
				bonus += PST::getValue(square, piece);
				// std::cout << squareToString(square) << " " << pieceToChar(piece) << " " << PST::getValue(square, piece) << std::endl;
			}
			return bonus;
		}

		/**
		 * Gets the material balance value of the board
		 * Positive, if the player to move has a better position
		 */
		inline auto getMaterialValue(bool whiteToMove) const {
			return whiteToMove ? getMaterialValue() : - getMaterialValue();
		}

		/**
		 * Returns true, if the side to move has any range piece
		 */
		inline auto sideToMoveHasQueenRookBishop(bool whiteToMove) const {
			return _pieceSignature.sideToMoveHasQueenRookBishop(whiteToMove);
		}

		/**
		 * Gets the bitboard of a piece type
		 */
		inline auto getPieceBB(Piece piece) const {
			return bitBoardsPiece[piece];
		}
		
		/**
		 * Gets the bitboard of a color
		 */
		template <Piece COLOR>
		inline auto getPiecesOfOneColorBB() const { return bitBoardAllPiecesOfOneColor[COLOR]; }

		/**
		 * Gets the joint bitboard for all pieces
		 */
		inline auto getAllPiecesBB() const { return bitBoardAllPieces; }

		/**
		 * Gets the square of the king
		 */
		template <Piece COLOR>
		inline auto getKingSquare() const { return kingSquares[COLOR]; }

		/**
		 * Gets the start square of the king (the square castling starts from)
		 */
		template <Piece COLOR>
		inline auto getKingStartSquare() const { return _kingStartSquare[COLOR]; }

		/**
		 * Gets the start square of the king rook
		 */
		template <Piece COLOR>
		inline auto getKingRookStartSquare() const { return _kingRookStartSquare[COLOR]; }

		/**
		 * Gets the start square of the king rook
		 */
		template <Piece COLOR>
		inline auto getQueenRookStartSquare() const { return _queenRookStartSquare[COLOR]; }

		BoardState getBoardState() const { return _boardState; }

		/**
		 * Reads everything undoMove needs, to be kept until the move is undone
		 */
		PositionSnapshot getSnapshot() const { return { _boardState, getIncrementalState() }; }

		/**
		 * Reads the incrementally maintained values, to be kept until the move is undone
		 */
		IncrementalState getIncrementalState() const {
			return {
				_pstBonus,
				_materialBalance.getMaterialValue(),
				_pieceSignature.getPiecesSignature(),
				_imbalance.getState()
			};
		}

		/**
		 * Restores the incrementally maintained values from a snapshot
		 */
		void setIncrementalState(const IncrementalState& state) {
			_pstBonus = state.pstBonus;
			_materialBalance.setMaterialValue(state.materialValue);
			_pieceSignature.setPiecesSignature(state.pieceSignature);
			_imbalance.setState(state.imbalance);
		}

		/**
		 * Gets the board in Fen representation
		 */
		string getFen(int fullMoveNumber) const;

		/**
		 * Prints the board as fen to std-out
		 */
		void printFen() const;

		/**
		 * Prints the board to std-out
		 */
		void print() const;

		/**
		 * Prints the pst values of the current board
		 */
		void printPst() const;

		uint32_t getEvalVersion() const {
			return evalVersion;
		}
		void setEvalVersion(uint32_t version) { 
			evalVersion = version; 
		}

		value_t getRandomBonus() const {
			return randomBonus;
		}
		void setRandomBonus(value_t bonus) {
			randomBonus = bonus;
		}

		/**
	 * Sets the capture square for an en passant move
	 */
		inline void setEP(Square destination) { _boardState.setEP(destination); }

		/**
		 * Clears the capture square for an en passant move
		 */
		inline void clearEP() { _boardState.clearEP(); }

		/**
		 * Gets the EP square
		 */
		inline auto getEP() const {
			return _boardState.getEP();
		}

		/**
		 * Checks, if king side castling is allowed
		 */
		template <Piece COLOR>
		inline bool isKingSideCastleAllowed() {
			return _boardState.isKingSideCastleAllowed<COLOR>();
		}

		/**
		 * Checks, if queen side castling is allowed
		 */
		template <Piece COLOR>
		inline bool isQueenSideCastleAllowed() {
			return _boardState.isQueenSideCastleAllowed<COLOR>();
		}

		/**
		 * Enable/Disable castling right
		 */
		inline void setCastlingRight(Piece color, bool kingSide, bool allow) {
			_boardState.setCastlingRight(color, kingSide, allow);
		}

		/**
		 * Sets the start squares of king and rooks of one color, from which castling starts (Chess960), and rebuilds
		 * the castling rights mask. clear() sets them back to e1/h1/a1 and e8/h8/a8.
		 */
		void setCastlingStartSquares(Piece color, Square kingStart, Square kingRookStart, Square queenRookStart);

		/**
		 * True, if a start square of king or rooks differs from standard chess
		 */
		inline bool isChess960Castling() const { return _isChess960Castling; }

		/**
		 * Gets the hash key for the pawn structure
		 */
		inline hash_t getPawnHash() const {
			return _boardState.pawnHash;
		}


	protected:
		array<Square, COLOR_COUNT> kingSquares;

		array<bitBoard_t, PIECE_AMOUNT> bitBoardsPiece;
		array<bitBoard_t, COLOR_COUNT> bitBoardAllPiecesOfOneColor;
		bitBoard_t bitBoardAllPieces;

	private:


		
		void initClearCastleMask();

		/**
		 * Clears the bitboards
		 */
		void clearBB() {
			bitBoardsPiece.fill(0);
			bitBoardAllPiecesOfOneColor.fill(0);
			bitBoardAllPieces = 0;
		}

		/**
		 * Moves a piece as part of a move
		 */
		void movePiece(Square departure, Square destination);

		/**
		 * Remove current piece as part of a move
	  	 */
		void removePiece(Square squareOfPiece);

		/**
		 * Adds a piece as part of a move (for example for promotions)
		 */
		void addPiece(Square squareOfPiece, Piece pieceToAdd);

		// Placement-only variants, used on the undo path. They touch the board array, the
		// bitboards and the king squares, nothing else. The hash and the incrementally
		// maintained values are restored from the caller's snapshots afterwards, so doing
		// that work here would only be thrown away.
		void movePieceInPosition(Square departure, Square destination);
		void removePieceFromPosition(Square squareOfPiece);
		void addPieceToPosition(Square squareOfPiece, Piece pieceToAdd);


		/**
		 * Removes a piece from the bitboards
		 */
		void removePieceBB(Square squareOfPiece, Piece pieceToRemove) {
			bitBoard_t clearMask = ~(1ULL << squareOfPiece);
			bitBoardsPiece[pieceToRemove] &= clearMask;
			bitBoardAllPiecesOfOneColor[getPieceColor(pieceToRemove)] &= clearMask;
			bitBoardAllPieces &= clearMask;
		}

		/**
		 * Adds a piece to the bitboards
		 */
		void addPieceBB(Square squareOfPiece, Piece pieceToAdd) {
			bitBoard_t setMask = (1ULL << squareOfPiece);
			bitBoardsPiece[pieceToAdd] |= setMask;
			bitBoardAllPiecesOfOneColor[getPieceColor(pieceToAdd)] |= setMask;
			bitBoardAllPieces |= setMask;
		}

		/**
		 * Moves a piece on the bitboards
		 */
		void movePieceBB(Square departure, Square destination, Piece pieceToMove) {
			bitBoard_t moveMask = (1ULL << destination) + (1ULL << departure);
			bitBoardsPiece[pieceToMove] ^= moveMask;
			bitBoardAllPiecesOfOneColor[getPieceColor(pieceToMove)] ^= moveMask;
			bitBoardAllPieces ^= moveMask;
		}

		/**
		 * Checks that moving piece and captured piece of the move matches the board
		 */
		bool assertMove(Move move) const;

		/**
		 * handles EP and Promotion
		 */
		void doMoveSpecialities(Move move);

		/**
		 * Executes a move with an action (castle, promotion, ep, pawn moving two ranks)
		 */
		void doMoveWithAction(Move move);

		/**
		 * Executes a castle as one block: king and rook leave their start squares, then both are put on their targets.
		 * In Chess960 a start square can be a target, or the target of the other piece, so the ordinary move of the
		 * king onto its target cannot be used.
		 */
		void doCastleMove(Move move);
		void undoMoveSpecialities(Move move);

		void printPst(Piece piece) const;


		value_t randomBonus = 0;
		uint32_t evalVersion = 0;
		EvalValue _pstBonus;
		PieceSignature _pieceSignature;
		MaterialBalance _materialBalance;
		ChessEval::Imbalance _imbalance;

		// Amount of half moves played befor fen
		int32_t _startHalfmoves;
		// Current color to move
		bool _whiteToMove;	
		// Board properties put on the search stack
		BoardState _boardState;
		array<Piece, BOARD_SIZE> _board;

		// Chess 960 variables
		array<Square, 2> _kingStartSquare;
		array<Square, 2> _queenRookStartSquare;
		array<Square, 2> _kingRookStartSquare;
		array<uint16_t, static_cast<uint32_t>(BOARD_SIZE)> _clearCastleFlagMask;
		bool _isChess960Castling;
	};
}

