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
 * Implements the IChessBoard interface to connect a frontend with the chess engine
 */

#ifndef __BOARDADAPTER_H
#define __BOARDADAPTER_H

#ifndef QAPLA_VERSION
#define QAPLA_VERSION "dev"
#endif

#include "whatIf.h"
#include "../interface/isendsearchinfo.h"
#include "../interface/ichessboard.h"
#include "../interface/movescanner.h"
#include "../basics/move.h"
#include "../basics/movelist.h"
#include "../search/perft.h"
#include "../eval/eval.h"
#include "../search/iterativedeepening.h"
#include "movehistory.h"
#include "../bitbase/bitbasegenerator.h"
#include "../bitbase/verify.h"
#include "../bitbase/bitbase-reader.h"
#include "../bitbase/bitbase-options.h"
#include "../src/syzygy/tablebase.h"
#include "../src/nalimov-cleanroom/nalimov-tablebase.h"
#include "../src/nnue/nnue-accumulator.h"
#include "../src/nnue/nnue-evaluator.h"

using namespace QaplaMoveGenerator;
using namespace QaplaInterface;
using namespace ChessEval;

namespace QaplaSearch {

	class BoardAdapter : public IChessBoard, public UciOptionProvider {
	public:
		BoardAdapter() : _workerCount(0) {}

		virtual IChessBoard* createNew() const {
			return new BoardAdapter();
		}

		/**
		 * Sets the class printing search information in the right format
		 */
		virtual void setSendSearchInfo(ISendSearchInfo* sendSearchInfo) {
			iterativeDeepening.setSendSearchInfoInterface(sendSearchInfo);
		};

		/**
		 * Retrieves the engine name
		 */
		virtual map<string, string> getEngineInfo() { 
			return map<string, string>{
#ifdef QAPLA_USE_NNUE
				{ "name", "Qapla NNUE " QAPLA_VERSION },
#else
				{ "name", "Qapla HCE " QAPLA_VERSION },
#endif
				{ "author", "Volker Boehm"},
				{ "engine-about", "Qapla by Volker Boehm, see github.com/Mangar2/Qapla"}
			};
		}

		std::string to_lowercase(const std::string& input) {
			std::string result = input;
			std::transform(result.begin(), result.end(), result.begin(),
				[](unsigned char c) { return std::tolower(c); });
			return result;
		}

		/**
		 * The components behind this board that own options. Every one of them
		 * declares its own, so neither this class nor the protocol interfaces have
		 * to know what they are.
		 */
		virtual std::vector<UciOptionProvider*> getUciOptionProviders() {
			return { this,
				&QaplaBitbase::BitbaseOptions::getUciAccess(),
				&QaplaSyzygy::Tablebase::getUciAccess(),
				&QaplaNalimov::Tablebase::getUciAccess() };
		}

		/** The options of the search itself. */
		virtual std::vector<UciOption> getUciOptions() const {
			return {
				UciOption::spin("Hash", 32, 1, 32000),
				UciOption::string("NnueFile", ""),
				UciOption::spin("MultiPV", 1, 1, 40),
				UciOption::spin("Threads", 1, 1, 64),
				UciOption::spin("SplitThreads", 8, 1, 64),
				UciOption::check("UCI_Chess960", false)
			};
		}

		virtual bool setUciOption(const std::string& name, const std::string& value) {

			if (name == "NnueFile") {
				// Loading a net is allowed in every build; only a build with
				// QAPLA_USE_NNUE plays with it, see Eval::eval.
				if (!value.empty()) QaplaNnue::loadNetwork(value);
				return true;
			}

			if (name == "Hash") {
				iterativeDeepening.setTTSizeInKilobytes(uciValueToInt(value, 32) * 1024);
				return true;
			}

			if (name == "MultiPV") {
				iterativeDeepening.setMultiPV(std::clamp(uciValueToInt(value, 1), 1, 40));
				return true;
			}

			if (name == "Threads") {
				iterativeDeepening.setThreads(std::clamp(uciValueToInt(value, 1), 1, 64));
				return true;
			}

			if (name == "SplitThreads") {
				iterativeDeepening.setSplitThreads(std::clamp(uciValueToInt(value, 8), 1, 64));
				return true;
			}

			if (name == "UCI_Chess960") {
				_chess960 = uciValueToBool(value);
				iterativeDeepening.setChess960(_chess960);
				return true;
			}

			return false;
		}

		/**
		 * Sets an option the option providers do not own. Only the undocumented
		 * qaplaBitbasePathNL is left here - it sets the path without loading and
		 * exists for the offline tooling, not for a GUI.
		 */
		virtual void setOption(string name, string value) {
			name = to_lowercase(name);
			if (name == "qaplabitbasepathnl") {
				QaplaBitbase::BitbaseReader::setBitbasePath(value);
			}
		}

		/**
		 * Generates bitbases for a signature and all bitbases needed
		 * to compute this bitabase (if they cannot be loaded)
		 */
		
		virtual void generateBitbases(string signature, uint32_t cores, std::string compression, bool generateCpp = false,
			uint32_t traceLevel = 0, uint32_t debugLevel = 0, uint64_t debugIndex = 64)
		{
			QaplaBitbase::BitbaseGenerator generator;
			QaplaCompress::CompressionType compressionType = QaplaCompress::CompressionType::Miniz;
			if (compression == "lz4") {
				compressionType = QaplaCompress::CompressionType::LZ4;
			}
			else if (compression == "none") {
				compressionType = QaplaCompress::CompressionType::None;
			}
			generator.computeBitbaseRec(signature, cores, compressionType, generateCpp, traceLevel, debugLevel, debugIndex);
		}

		virtual void verifyBitbases(string signature, uint32_t cores = 1, uint32_t traceLevel = 0, uint32_t debugLevel = 0)
		{
			QaplaBitbase::Verify verify;
			verify.verifyBitbaseRec(signature, cores, traceLevel, debugLevel);
		}

		virtual void initialize() {
		}

		/**
	     * Returns the current position in FEN format
		 */
		virtual std::string getFen() { return position.getFen(moveHistory.getHalfMoveCount() / 2); }

		/**
		 * Evaluates the current position with the nnue net. The net is kept, so a
		 * second call needs no path.
		 */
		virtual std::string nnueEvalInfo(const std::string& netFile) {
			if (!netFile.empty() && !QaplaNnue::loadNetwork(netFile)) return "no net loaded";
			if (QaplaNnue::network() == nullptr) {
				return "no net loaded, give one with 'net <file>' or the option NnueFile";
			}
			// Always the full computation here: the accumulators of a search are not
			// kept up to date outside one.
			const QaplaNnue::Evaluator evaluator(*QaplaNnue::network());
			const value_t value = evaluator.evaluate(position);
			const value_t reference = evaluator.evaluateReference(position);
			// The value the search really uses: the net plus the corrections of the
			// endgame knowledge, see Eval::correctValue. In a build without the net it
			// is the hand written evaluation and the two are not comparable.
			const value_t used = Eval::eval(position);
			return "nnue " + std::to_string(value) + " reference " + std::to_string(reference)
				+ (value == reference ? " (equal)" : " (DIFFERENT)")
				+ " " + QaplaNnue::Evaluator::vectorPath()
				+ ", used by the search " + std::to_string(used);
		}

		/**
		 * Retrieves the what if object
		 */
		virtual IWhatIf* getWhatIf() {
			WhatIf::whatIf.setBoard(position);
			return &WhatIf::whatIf;
		}

		/**
		 * Sets the 
		 */
		virtual void newGame() {
			iterativeDeepening.startNewGame();
			QaplaSyzygy::Tablebase::newGame();
		}

		/**
		 * Playes a move. Only the destination square must be provided, other information must be provided
		 * only to solve anbiguity. 
		 * @param movingPiece piece to move, may be EMPTY_PIECE (= 0) if the piece is unknown
		 * @param departureFile file of the departure square (0-7) or -1 for unknown
		 * @param departureRank rank of the departure square (0-7) or -1 for unknown
		 * @param destinationFile file of the destination square (0-7) 
		 * @param destinationRank rank of the destination square (0-7)
		 * @param char promotePiece (mandatory only for a promotion move else EMPTY_PIECE)
		 */
		virtual bool doMove(char movingPiece,
			uint32_t departureFile, uint32_t departureRank,
			uint32_t destinationFile, uint32_t destinationRank,
			char promotePiece)
		{
			Move move = findMove(position, movingPiece, departureFile, departureRank,
				destinationFile, destinationRank, promotePiece, _chess960);

			if (!move.isEmpty()) {
				position.doMove(move);
				moveHistory.addMove(move);
				playedMovesInGame++;
			}

			return !move.isEmpty();
		};

		virtual bool isCapture(char movingPiece,
			uint32_t departureFile, uint32_t departureRank,
			uint32_t destinationFile, uint32_t destinationRank,
			char promotePiece)
		{
			Move move = findMove(position, movingPiece, departureFile, departureRank,
				destinationFile, destinationRank, promotePiece, _chess960);
			return move.isCapture();
		}

		/**
		 * Undoes the last move
		 */
		virtual void undoMove() {
			position = moveHistory.undoMove();
			if (playedMovesInGame > 0) {
				playedMovesInGame--;
			}
		}

		/**
		 * Clears the position, setting everything to empty.
		 */
		virtual void clearBoard() {
			position.clear();
			_castlingRookFiles[WHITE].clear();
			_castlingRookFiles[BLACK].clear();
			playedMovesInGame = 0;
			moveHistory.clearMoves();
		}

		/**
		 * Set side to move
		 */
		virtual void setWhiteToMove(bool whiteToMove) {
			position.setWhiteToMove(whiteToMove);
		}

		/**
		 * Gets side to move
		 */
		virtual bool isWhiteToMove() {
			return position.isWhiteToMove();
		}

		/**
		 * Returns true, if the side to move is in check
		 */
		virtual bool isInCheck() {
			return position.isInCheck();
		}

		/**
		 * Sets a piece to a square
		 */
		virtual void setPiece(uint32_t file, uint32_t rank, char piece) {
			const File castFile = static_cast<File>(file);
			const Rank castRank = static_cast<Rank>(rank);
			if (isFileInBoard(castFile) && isRankInBoard(castRank)) {
				const Square square = computeSquare(castFile, castRank);
				position.setPiece(square, charToPiece(piece));
			}
		}

		/**
		 * Allow or deny white queen side castling
		 */
		virtual void setWhiteQueenSideCastlingRight(bool allow) {
			position.setCastlingRight(WHITE, false, allow);
		}

		/**
		 * Allow or deny white king side castling
		 */
		virtual void setWhiteKingSideCastlingRight(bool allow) {
			position.setCastlingRight(WHITE, true, allow);
		}

		/**
		 * Allow or deny black queen side castling
		 */
		virtual void setBlackQueenSideCastlingRight(bool allow) {
			position.setCastlingRight(BLACK, false, allow);
		}

		/**
		 * Allow or deny black king side castling
		 */
		virtual void setBlackKingSideCastlingRight(bool allow) {
			position.setCastlingRight(BLACK, true, allow);
		}

		virtual void setCastlingRookFile(bool white, uint32_t rookFile) {
			_castlingRookFiles[white ? WHITE : BLACK].push_back(File(rookFile));
		}

		/**
		 * Sets the EP destination square
		 */
		virtual void setEPSquare(uint32_t epFile, uint32_t epRank) {
			// Adjust ep, beause it is stored as postion of the pawn to capture
			epRank = epRank == static_cast<uint32_t>(QaplaBasics::Rank::R3) ? 
				static_cast<uint32_t>(QaplaBasics::Rank::R4) : 
				static_cast<uint32_t>(QaplaBasics::Rank::R5);
			position.setEP(computeSquare(File(epFile), Rank(epRank)));
		}

		/**
		 * Sets the number of half moves without pawn move or capture
		 */
		virtual void setHalfmovesWithoutPawnMoveOrCapture(uint16_t number) {
			position.setFenHalfmovesWihtoutPawnMoveOrCapture(number);
		}

		/**
		 * Sets the amount of moves already played in the game
		 */
		virtual void setPlayedMovesInGame(uint16_t moves) {
			playedMovesInGame = moves;
		}

		virtual void finishBoardSetup() {
			setUpCastlingStartSquares<WHITE>();
			setUpCastlingStartSquares<BLACK>();
			moveHistory.setStartPosition(position);
		}

		/**
		 * Starts perft
		 */
		virtual uint64_t perft(uint16_t depth, bool verbose = true, uint32_t maxTheadCount = 1) {
			uint32_t additionalWorkerCount = maxTheadCount == 0 ? 0 : maxTheadCount - 1;
			uint64_t res = QaplaSearch::doPerftRec(position, depth, additionalWorkerCount, true, verbose);
			return res;
		}

		/**
		 * Provides the result of the game
		 */
		virtual GameResult getGameResult() {
			GameResult result = isMateOrStalemate(position);
			if (result == GameResult::NOT_ENDED) {
				if (moveHistory.isDrawByRepetition(position)) {
					result = GameResult::DRAW_BY_REPETITION;
				}
				else if (position.getTotalHalfmovesWithoutPawnMoveOrCapture() > 100) {
					result = GameResult::DRAW_BY_50_MOVES_RULE;
				}
			}

			return result;
		}

		/**
		 * Force the engine to play the move now
		 */
		virtual void moveNow() {
			iterativeDeepening.stopSearch();
		}

		/**
		 * Sets the clock for the next move.
		 * It must be set by the managing thread and not the computing thread to avoid races!
		 */
		virtual void setClock(const ClockSetting& clockSetting) {
			curClock = clockSetting;
			curClock.setPlayedMovesInGame(playedMovesInGame);
			iterativeDeepening.setClockForNextSearch(curClock);
		}

		/**
		 * Compute a move
		 */
		virtual void computeMove(std::string searchMoves = "", bool verbose = true) {
			std::vector<Move> searchMovesVector;
			std::string currentMove;

			for (size_t i = 0; i <= searchMoves.length(); ++i) {
				if (i == searchMoves.length() || searchMoves[i] == ' ') {
					if (!currentMove.empty()) {
						MoveScanner scanner(currentMove);
						if (scanner.isLegal()) {
							Move move = findMove(position,
								scanner.piece,
								scanner.departureFile, scanner.departureRank,
								scanner.destinationFile, scanner.destinationRank,
								scanner.promote, _chess960);
							if (!move.isEmpty()) {
								searchMovesVector.push_back(move);
							}
						}
						currentMove.clear();
					}
				}
				else {
					currentMove += searchMoves[i];
				}
			}
			_computingInfo = iterativeDeepening.searchByIterativeDeepening(position, searchMovesVector, moveHistory);
		}

		/**
		 * Signals a ponder hit
		 */
		virtual void ponderHit() {
			iterativeDeepening.ponderHit();
		}


		/**
		 * Creates an exchange version of the computing info structure to send to winposition
		 */
		virtual ComputingInfoExchange getComputingInfo() {
			return _computingInfo.getExchangeStructure();
		}

		/**
		 * Prints the actual Search status information
		 */
		virtual void requestPrintSearchInfo() {
			iterativeDeepening.requestPrintSearchInfo();
		}

		/**
		 * Not standard - request to print the details of eval for the current position to stdout
		 */
		virtual void printEvalInfo() {
			Eval eval;
			eval.printEval(position);
		}

		virtual value_t eval() {
			Eval eval;
			return position.isWhiteToMove() ? eval.eval(position) : -eval.eval(position);
		}

		virtual void setEvalVersion(uint32_t version) {
			position.setEvalVersion(version);
			iterativeDeepening.clearMemories();
		};

		virtual void setEvalFeature(std::string feature, value_t value) {
			if (feature == "random") {
				position.setRandomBonus(value);
			}
			iterativeDeepening.clearMemories();
		};

		virtual IndexVector computeEvalIndexVector() {
			Eval eval;
			return eval.computeIndexVector(position);
		}

		virtual IndexLookupMap computeEvalIndexLookupMap() {
			Eval eval;
			return eval.computeIndexLookupMap(position);
		}

		/**
		 * Sets the amount of worker threads working in parallel to the main thread
		 */
		void setWorkerAmount(uint32_t workerCount) {
			_workerCount = workerCount;
		}

		/**
		 * Provides the position object with the current position
		 */
		MoveGenerator& getBoard() {
			return position;
		}

		/**
		 * Find the correct move providing a partial move information.
		 * A castle is found by the king taking its own rook (UCI_Chess960, accepted in both modes), by "O-O"/"O-O-O"
		 * (king without departure and destination rank) and, with Chess960 off only, by the king's target g/c.
		 * With Chess960 on, a king move to g/c is an ordinary king move, the king may stand next to that square.
		 */
		static Move findMove(MoveGenerator& position, char movingPieceChar,
			uint32_t departureFile, uint32_t departureRank,
			uint32_t destinationFile, uint32_t destinationRank, char promotePieceChar, bool chess960 = false)
		{
			MoveList moveList;
			Move foundMove;

			position.genMovesOfMovingColor(moveList);
			const bool whiteToMove = position.isWhiteToMove();
			Piece promotePiece = charToPiece(whiteToMove ? toupper(promotePieceChar) : tolower(promotePieceChar));
			Piece movingPiece = charToPiece(whiteToMove ? toupper(movingPieceChar) : tolower(movingPieceChar));

			const bool isCastleNotation = isKing(movingPiece) && departureFile == -1 && departureRank == -1 &&
				destinationRank == -1;
			for (uint16_t moveNo = 0; moveNo < moveList.getTotalMoveAmount(); moveNo++) {
				const Move move = moveList[moveNo];

				if (move.isCastleMove()) {
					if (isCastleNotation) {
						if (getFile(move.getDestination()) != File(destinationFile)) continue;
					}
					else if (isCastleByRookSquare(position, move, departureFile, departureRank, destinationFile, destinationRank)) {
						return move;
					}
					else if (chess960) {
						continue;
					}
				}
				else if (isCastleNotation) {
					continue;
				}

				if ((movingPiece == NO_PIECE || move.getMovingPiece() == movingPiece) &&
					(departureFile == -1 || getFile(move.getDeparture()) == File(departureFile)) &&
					(departureRank == -1 || getRank(move.getDeparture()) == Rank(departureRank)) &&
					(getFile(move.getDestination()) == File(destinationFile)) &&
					(destinationRank == -1 || getRank(move.getDestination()) == Rank(destinationRank)) &&
					(move.getPromotion() == promotePiece))
				{
					if (!foundMove.isEmpty()) {
						// Error: more than one possible move found
						foundMove = Move();
						break;
					}
					foundMove = move;
				}
			}
			return foundMove;
		}

		void print() {
			moveHistory.print();
		}

	private:

		/**
		 * True, if the given departure and destination describe the castle as the king taking its own rook
		 */
		static bool isCastleByRookSquare(const MoveGenerator& position, Move castle,
			uint32_t departureFile, uint32_t departureRank, uint32_t destinationFile, uint32_t destinationRank)
		{
			if (departureFile == -1 || departureRank == -1 || destinationRank == -1) return false;
			const bool isWhite = getPieceColor(castle.getMovingPiece()) == WHITE;
			const bool isKingSide = castle.getAction() == Move::CASTLES_KING_SIDE;
			const Square rookSquare = isWhite
				? (isKingSide ? position.getKingRookStartSquare<WHITE>() : position.getQueenRookStartSquare<WHITE>())
				: (isKingSide ? position.getKingRookStartSquare<BLACK>() : position.getQueenRookStartSquare<BLACK>());
			return castle.getDeparture() == computeSquare(File(departureFile), Rank(departureRank)) &&
				rookSquare == computeSquare(File(destinationFile), Rank(destinationRank));
		}

		/**
		 * Resolves the castling rights of the fen into start squares of king and rooks (Chess960): "K"/"Q" (X-FEN)
		 * take the outermost rook on that side of the king, a rook file (Shredder-FEN, inner rook of X-FEN) that rook.
		 * Without castling rights, or with the king and rooks on e/h/a, the standard start squares stay.
		 */
		template <Piece COLOR>
		void setUpCastlingStartSquares() {
			const Rank backRank = COLOR == WHITE ? Rank::R1 : Rank::R8;
			const Piece rook = Piece(ROOK + COLOR);
			const Square kingSquare = position.getKingSquare<COLOR>();
			if (kingSquare == NO_SQUARE || getRank(kingSquare) != backRank) return;
			const File kingFile = getFile(kingSquare);
			Square kingRookStart = computeSquare(File::H, backRank);
			Square queenRookStart = computeSquare(File::A, backRank);

			if (position.getBoardState().isKingSideCastleAllowed<COLOR>()) {
				for (File file = File::H; file > kingFile; --file) {
					if (position[computeSquare(file, backRank)] == rook) {
						kingRookStart = computeSquare(file, backRank);
						break;
					}
				}
			}
			if (position.getBoardState().isQueenSideCastleAllowed<COLOR>()) {
				for (File file = File::A; file < kingFile; ++file) {
					if (position[computeSquare(file, backRank)] == rook) {
						queenRookStart = computeSquare(file, backRank);
						break;
					}
				}
			}
			for (const File rookFile : _castlingRookFiles[COLOR]) {
				const bool isKingSide = rookFile > kingFile;
				if (isKingSide) kingRookStart = computeSquare(rookFile, backRank);
				else queenRookStart = computeSquare(rookFile, backRank);
				position.setCastlingRight(COLOR, isKingSide, true);
			}

			const bool hasRight = position.getBoardState().isKingSideCastleAllowed<COLOR>() ||
				position.getBoardState().isQueenSideCastleAllowed<COLOR>();
			const bool isStandard = kingFile == File::E && getFile(kingRookStart) == File::H &&
				getFile(queenRookStart) == File::A;
			if (hasRight && !isStandard) {
				position.setCastlingStartSquares(COLOR, kingSquare, kingRookStart, queenRookStart);
			}
		}

		// Rook files of castling rights given by file in the fen (Shredder-FEN, inner rooks of X-FEN), per color
		std::array<std::vector<File>, 2> _castlingRookFiles;
		bool _chess960 = false;


		/**
		 * Checks, if we have a mate situation
		 */
		GameResult isMateOrStalemate(MoveGenerator& position) {
			GameResult result = GameResult::NOT_ENDED;
			MoveList moveList;
			position.genMovesOfMovingColor(moveList);

			if (moveList.getTotalMoveAmount() == 0) {
				if (position.isWhiteToMove()) {
					if (position.isInCheck()) {
						result = GameResult::BLACK_WINS_BY_MATE;
					}
					else {
						result = GameResult::DRAW_BY_STALEMATE;
					}
				}
				else {
					if (position.isInCheck()) {
						result = GameResult::WHITE_WINS_BY_MATE;
					}
					else {
						result = GameResult::DRAW_BY_STALEMATE;
					}
				}
			}

			return result;
		}

		MoveGenerator position;
		MoveHistory moveHistory;
		uint32_t playedMovesInGame;
		ComputingInfo _computingInfo;
		ClockSetting curClock;
		IterativeDeepening iterativeDeepening;
		// WhatIf whatIf;
		uint32_t _workerCount;

	};
}


#endif //__BOARDADAPTER_H
