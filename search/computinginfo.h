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
 * Class containing a set of information taken from the Chess-Search algorithm
 * - The elapsed time in milliseconds for the current search
 * - The amount of nodes (calls to the move generator) searched
 * - The search depth - the horizont for the search
 * - The amount of moves left in the current search depth to consider
 * - The total amount of moves to consider in the current search depth
 * - The currently concidered move
 */

#ifndef __COMPUTINGINFO_H
#define __COMPUTINGINFO_H


#include "pv.h"
#include "search-diag.h"
#include "rootmoves.h"

#include "../basics/move.h"
#include "../interface/stdtimecontrol.h"
#include "../interface/isendsearchinfo.h"
#include "../interface/computinginfoexchange.h"



using namespace QaplaInterface;

namespace QaplaSearch {
	class ComputingInfo {
	public:
		ComputingInfo() : _sendSearchInfo(0), _multiPV(1), _debug(-1), _excludeFromWhatIf(false) {
			clear();
		}

		/**
		 * Sets the interface object to get the search - information
		 */
		void setSendSearchInfo(ISendSearchInfo* sendSearchInfo) {
			_sendSearchInfo = sendSearchInfo;
		}

		/**
		 * Sets the hash fill rate in percent
		 */
		void setHashFullInPermill(uint32_t hashFull) {
			_hashFullInPermill = hashFull;
		}

		uint32_t getMultiPV() const {
			return _multiPV;
		}

		void setMultiPV(uint32_t multiPV) {
			_multiPV = multiPV;
		}

		/**
		 * With Chess960 on, a castle is written as the king taking its own rook (UCI_Chess960)
		 */
		void setChess960(bool chess960) {
			_chess960 = chess960;
		}

		size_t getMovesAmount() const {
			return _rootMoves.getMoves().size();
		}

		uint32_t countPVSearchedMovesInWindow(ply_t depth) const {
			return _rootMoves.countPVSearchedMovesInWindow(depth);
		}


		/**
		 * Initializes the members
		 */
		void clear() {
			_searchDepth = 0;
			_nodesSearched = 0;
			_diag.clear();
			_helperNodes = 0;
			_extraNodes = 0;
			_tbHits = 0;
			_helperTbHits = 0;
			_extraTbHits = 0;
			_totalAmountOfMovesToConcider = 0;
			_currentMoveNoSearched = 0;
			_positionValueInCentiPawn = 0;
			_printRequest = false;
			_timeControl.storeStartTime();
			_lastMultiPVInfo = 0;
		}

		/**
		 * initializes data before starting to search
		 */
		void initNewSearch(MoveGenerator& position, const std::vector<Move>& searchMoves, ButterflyBoard& butterflyBoard) {
			_rootMoves.setMoves(position, searchMoves, butterflyBoard);
			_castleRookStartSquare = { position.getQueenRookStartSquare<WHITE>(), position.getKingRookStartSquare<WHITE>(),
				position.getQueenRookStartSquare<BLACK>(), position.getKingRookStartSquare<BLACK>() };
			_nodesSearched = 0;
			_diag.clear();
			_helperNodes = 0;
			_extraNodes = 0;
			_tbHits = 0;
			_helperTbHits = 0;
			_extraTbHits = 0;
			_timeControl.storeStartTime();
		}

		/**
		 * Starts searching the next iteration
		 */
		void nextIteration(const SearchNode& searchInfo) {
			_totalAmountOfMovesToConcider = searchInfo.moveProvider.getTotalMoveAmount();
			_currentConcideredMove.setEmpty();
			_currentMoveNoSearched = 0;
			_positionValueInCentiPawn = -MAX_VALUE;
			_searchDepth = searchInfo.remainingDepth;
		}

		void requestPrintSearchInfo() { _printRequest = true; }

		/**
		 * Prints the current serch information based on a setting, either, if
		 * the print was requested or if the parameter print is true
		 * @print true, if search info sould be printed 
		 */
		int64_t getTimeSpentInMilliseconds() const {
			return _timeControl.getTimeSpentInMilliseconds();
		}

		void printSearchInfo(bool print) {
			bool doPrint = _printRequest || print;
			if (doPrint && _verbose && _sendSearchInfo != 0) {
				_sendSearchInfo->informAboutAdvancementsInSearch(
					_searchDepth,
					_positionValueInCentiPawn,
					_timeControl.getTimeSpentInMilliseconds(),
					getTotalNodes(),
					getTotalTbHits(),
					_totalAmountOfMovesToConcider - _currentMoveNoSearched - 1,
					_totalAmountOfMovesToConcider,
					toUci(_currentConcideredMove),
					_hashFullInPermill
				);
				_printRequest = false;
			}
		}

		/**
		 * Prints the information about the result of a search
		 */
		void printSearchResult(const PV& pv, value_t bestValue, value_t alpha, value_t beta, ply_t depth, uint32_t pvNo = 1) const
		{
			MoveStringList primaryVariant;
			for (uint8_t ply = 0; ply < pv.MAX_PV_LENGTH; ply++) {
				Move move = pv.getMove(ply);
				if (move == Move::EMPTY_MOVE) {
					break;
				}
				primaryVariant.push_back(toUci(move));
			}
			if (_verbose && _sendSearchInfo != 0) {
				_sendSearchInfo->informAboutFinishedSearchAtCurrentDepth(
					depth,
					bestValue,
					bestValue >= beta,
					bestValue <= alpha,
					_timeControl.getTimeSpentInMilliseconds(),
					getTotalNodes(),
					getTotalTbHits(),
					primaryVariant,
					pvNo);
			}
		}
		void printSearchResult(uint32_t moveNo, uint32_t multiPVNo = 1) const {
			const auto& rootMove = _rootMoves.getMove(moveNo);
			const value_t reported = rootMove.getReportedValue();
			if (reported != rootMove.getValue()) {
				// A tablebase answer is knowledge, not a search result - it has no window it
				// could be a bound of, so it is reported exact.
				printSearchResult(rootMove.getPV(), reported, -MAX_VALUE, MAX_VALUE,
					rootMove.getDepth(), multiPVNo);
				return;
			}
			printSearchResult(rootMove.getPV(), rootMove.getValue(), rootMove.getAlpha(), rootMove.getBeta(), rootMove.getDepth(), multiPVNo);
		}

		/**
		 * Prints all variants in multi-pv
		 */
		void printSearchResult() {
			if (_multiPV == 1) {
				printSearchResult(0);
			} else {
				const auto& pvCount = _rootMoves.countPVSearchedMovesInWindow(_searchDepth);
				if (pvCount >= _multiPV) {
					_lastMultiPVInfo = _timeControl.getTimeSpentInMilliseconds();
					for (uint32_t moveNo = 0; moveNo < _multiPV; moveNo++) {
						printSearchResult(moveNo, moveNo + 1);
					}
				}
			}
		}

		/**
		 * Set verbose mode (prints more info)
		 */
		void setVerbose(bool isVerbose) {
			_verbose = isVerbose;
		}

		/**
		 * Depth of the current search
		 */
		void setSearchDepth(uint32_t searchDepth) {
			_searchDepth = searchDepth;
		}

		uint32_t getSearchDepht() const {
			return _searchDepth;
		}


		/**
		 * Sets the current concidered move
		 */
		void setCurrentMove(uint32_t moveNo, Move move) {
			_currentMoveNoSearched = moveNo;
			_currentConcideredMove = move;
		}

		/**
		 * Update status information on ply 0
		 */
		void printNewPV(uint32_t moveNo) {
			const auto& rootMove = _rootMoves.getMove(moveNo);
			if (rootMove.isPVSearched() && rootMove.getValue() > _positionValueInCentiPawn) {
				_positionValueInCentiPawn = rootMove.getValue();
				if (_multiPV == 1 && getTotalNodes() > 2000000) {
					printSearchResult(moveNo);
				}
			}
		}

		const PV& getPV() const {
			return _rootMoves.getMove(0).getPV();
		}


		/**
		 * Creates an exchange version of the computing info structure
	     */
		ComputingInfoExchange getExchangeStructure() const {
			ComputingInfoExchange exchange;
			if (getMovesAmount() == 0) {
				exchange.error = "stalemate or mate";
				return exchange;
			}
			const PV& pv = getPV();
			exchange.currentConsideredMove = toUci(pv.getMove(0));
			Move ponderMove = pv.getMove(1);
			exchange.ponderMove = ponderMove.isEmpty() ? "" : toUci(ponderMove);
			exchange.nodesSearched = getTotalNodes();
			exchange.searchDepth = _searchDepth;
			exchange.elapsedTimeInMilliseconds = _timeControl.getTimeSpentInMilliseconds();
			exchange.totalAmountOfMovesToConcider = _totalAmountOfMovesToConcider;
			exchange.movesLeftToConcider = _totalAmountOfMovesToConcider - _currentMoveNoSearched - 1;
			exchange.valueInCentiPawn = _positionValueInCentiPawn;
			return exchange;
		}

		/**
		 * Gets the current position value
		 */
		value_t getPVMoveValueInCentiPawn(uint32_t moveNo) const {
			const auto value = _rootMoves.getMove(moveNo).getValue();
			// assert(moveNo > 0 || value == _positionValueInCentiPawn);
			return value;
		}

		RootMoves& getRootMoves() {
			return _rootMoves;
		}

		const RootMoves& getRootMoves() const {
			return _rootMoves;
		}

		// Nodes and tablebase hits of this thread. Every other thread counts its own; the
		// master sets their sums here before it reports - the helpers' by setHelperNodes and
		// setHelperTbHits, the extra searches' by setExtraTotals. Only the sums are reported,
		// and only they are the figure the node limit is measured against.
		uint64_t _nodesSearched;
		// Diagnostic, see SearchConfig::SEARCH_DIAG
		SearchDiag _diag;
		uint64_t _helperNodes = 0;
		uint64_t _extraNodes = 0;
		uint64_t _tbHits;
		uint64_t _helperTbHits = 0;
		uint64_t _extraTbHits = 0;

		void setHelperNodes(uint64_t nodes) { _helperNodes = nodes; }
		void setHelperTbHits(uint64_t tbHits) { _helperTbHits = tbHits; }
		void setExtraTotals(uint64_t nodes, uint64_t tbHits) {
			_extraNodes = nodes;
			_extraTbHits = tbHits;
		}
		uint64_t getTotalNodes() const { return _nodesSearched + _helperNodes + _extraNodes; }
		uint64_t getTotalTbHits() const { return _tbHits + _helperTbHits + _extraTbHits; }

		void print() {
			cout << "Nodes searched: " << getTotalNodes() << " TB hits: " << getTotalTbHits() << endl;
			_rootMoves.print();
		}

		void setDebug(int32_t debug) {
			_debug = debug;
		}

		int32_t getDebug() const {
			return _debug;
		}

		void setExcludeFromWhatIf(bool exclude) {
			_excludeFromWhatIf = exclude;
		}
		bool isExcludedFromWhatIf() const {
			return _excludeFromWhatIf;
		}

	private:
		/**
		 * The move as the GUI expects it: long algebraic notation; with Chess960 on, a castle as king to the square
		 * of its own rook
		 */
		std::string toUci(Move move) const {
			if (!_chess960 || !move.isCastleMove()) return move.getLAN();
			const uint32_t index = (getPieceColor(move.getMovingPiece()) == WHITE ? 0 : 2)
				+ (move.getAction() == Move::CASTLES_KING_SIDE ? 1 : 0);
			return squareToString(move.getDeparture()) + squareToString(_castleRookStartSquare[index]);
		}

		RootMoves _rootMoves;
		// Chess960 notation of castles: the rook start squares, white queen side, white king side, black queen
		// side, black king side
		bool _chess960 = false;
		std::array<Square, 4> _castleRookStartSquare = { A1, H1, A8, H8 };
		static const uint32_t MAX_PV = 40;
		ISendSearchInfo* _sendSearchInfo;
		StdTimeControl _timeControl;
		int64_t _lastMultiPVInfo;
		value_t _positionValueInCentiPawn;
		uint32_t _totalAmountOfMovesToConcider;
		uint32_t _hashFullInPermill;
		Move _currentConcideredMove;
		uint32_t _currentMoveNoSearched;
		uint32_t _searchDepth;
		volatile bool _printRequest;
		uint32_t _multiPV;
		int32_t _debug;
		bool _excludeFromWhatIf;
		bool _verbose = true;
	};

}

#endif // __COMPUTINGINFO_H
