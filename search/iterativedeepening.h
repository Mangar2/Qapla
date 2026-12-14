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
 * Iteratively deepens the search ply by ply
 */

#ifndef __ITERATIVEDEEPENING_H
#define __ITERATIVEDEEPENING_H


#include "movehistory.h"
#include "search.h"
#include "search-thread.h"
#include "extra-search.h"
#include "../interface/clocksetting.h"
#include "computinginfo.h"
#include "clockmanager.h"
#include "../interface/isendsearchinfo.h"
#include "tt.h"
#include "aspirationwindow.h"
#include "isearch-totals.h"
#include "search-state-recorder.h"

#include <algorithm>
#include <memory>
#include <sstream>

namespace QaplaSearch {

	/**
	 * Deepens the search ply by ply. It also answers for the extra searches it owns, see
	 * ISearchTotals: they count on their own threads and the master reports for the whole
	 * engine.
	 */
	class IterativeDeepening : public ISearchTotals {

	public:
		IterativeDeepening() { 
			_tt.setSizeInKilobytes(32736); 
			setUpThreads();
			clearMemories();
		}

		static const uint64_t ESTIMATED_TIME_FACTOR_FOR_NEXT_DEPTH = 4;

		static const uint32_t MAX_SEARCH_DEPTH = 128;

		/**
		 * Starts a new game or sets a new position e.g. by fen
		 */
		void startNewGame() {
			clearMemories();
			_recorder.newGame();
		}

		/**
		 * Settings of the search state recorder, see SearchStateRecorder
		 */
		void setStateDirectory(const std::string& directory) { _recorder.setDirectory(directory); }
		void setStateRecordAll(bool recordAll) { _recorder.setRecordAll(recordAll); }

		/**
		 * Clears single memories, for the analysis of a loaded state: a comma separated list of
		 * tt, butterfly, continuation, correction, pawn
		 */
		void clearStateParts(const std::string& parts) {
			std::istringstream list(parts);
			std::string part;
			while (std::getline(list, part, ',')) {
				if (part == "tt") _tt.clear();
				else if (part == "butterfly") _butterflyBoard->clear();
				else if (part == "continuation") _continuationHistory->clear();
				else if (part == "correction") _correctionHistory->clear();
				else if (part == "pawn") {
					for (uint32_t index = 0; index < _threads.size(); index++) {
						_threads[index].search.clearMemories();
					}
				}
				else {
					std::cout << "info string state unknown part " << part << std::endl;
					continue;
				}
				std::cout << "info string state cleared " << part << std::endl;
			}
		}

		/**
		 * Replaces the memories by the state of a file written by the recorder
		 */
		bool loadState(const std::string& fileName) {
			return _recorder.load(fileName, [this](QaplaBasics::ByteReader& reader) { return readState(reader); });
		}

		/**
		 * Clears the hash for example on a new game
		 */
		void clearTT() {
			_tt.clear();
		}

		/**
		 * Clears all memories like cache, butterflyboards, ...
		 */
		void clearMemories() {
			_tt.clear();
			_butterflyBoard->clear();
			_continuationHistory->clear();
			_correctionHistory->clear();
			for (uint32_t index = 0; index < _threads.size(); index++) {
				_threads[index].search.clearMemories();
			}
		}

		/**
		 * Sets the size of the transposition table in kilobytes
		 */
		void setTTSizeInKilobytes(int32_t size) {
			_tt.setSizeInKilobytes(size);
		}

		void setMultiPV(int32_t count) {
			_multiPV = count;
			_search->setMultiPV(count);
		}

		/**
		 * With Chess960 on, castles are written as the king taking its own rook (UCI_Chess960)
		 */
		void setChess960(bool chess960) {
			_chess960 = chess960;
			_search->setChess960(chess960);
		}

		/**
		 * Sets the number of threads in total. They are shared out over as few searches as
		 * the limit per search allows, see setSplitThreads.
		 */
		void setThreads(int32_t threads) {
			_threadCount = threads;
			shareOutThreads();
		}

		/**
		 * Sets the most threads one search - the master's or an extra one - may have. More
		 * threads than that go into extra searches, see ExtraSearch: the total is split into
		 * as few searches as possible, of sizes n and n - 1. 11 threads with a limit of 8 are
		 * 6 + 5, 17 are 6 + 6 + 5.
		 */
		void setSplitThreads(int32_t threads) {
			_splitThreads = threads;
			shareOutThreads();
		}

		/**
		 * true, if the search found a mate
		 */
		bool hasMateFound(const ComputingInfo& computingInfo) {
			const value_t SECURITY_BUFFER = 2;
			bool result = false;
			if (abs(computingInfo.getPVMoveValueInCentiPawn(0)) > MAX_VALUE - (value_t)computingInfo.getSearchDepht() + SECURITY_BUFFER) {
				result = true;
			}
			return result;
		}

		/**
		 * Searches the best move by iteratively deepening the search depth
		 */
		ComputingInfo searchByIterativeDeepening(
			const MoveGenerator& position, const std::vector<Move>& searchMoves, MoveHistory& moveHistory)
		{

			MoveGenerator searchBoard = position;
			if (_clockManager.isAnalyzeMode()) {
				clearMemories();
			}
			else {
				_recorder.beforeSearch([this](QaplaBasics::ByteWriter& writer) { writeState(writer); });
				_tt.newSearch();
			}
			for (auto& window : _window) {
				window.initSearch();
			}	
			setUpThreads();
			_search->startNewSearch(searchBoard, searchMoves,
				moveHistory.hasRepeatedPosition(searchBoard));
			setUpHelpers(searchBoard);
			_clockManager.setNewMove();
			if (_search->getComputingInfo().getMovesAmount() == 0) {
				return _search->getComputingInfo();
			}
			ply_t maxDepth = SearchConfig::MAX_SEARCH_DEPTH - 28;
			const ply_t depthLimit = _clockSetting.getSearchDepthLimit();
			if (depthLimit > 0 && depthLimit < maxDepth) {
				maxDepth = depthLimit;
			}

			SearchStack& stack = _threads.master().stack;
			
			moveHistory.setDrawPositionsToHash(position, _tt);

			// The extra searches start now and run until the master's search is done
			for (size_t index = 0; index < _extraSearches.size(); index++) {
				_extraSearches[index]->start(searchBoard, searchMoves, moveHistory.hasRepeatedPosition(searchBoard),
					_searchThreads[index + 1], &_tt, _butterflyBoard.get(), _continuationHistory.get(),
					_correctionHistory.get());
			}

			for (ply_t curDepth = 0; curDepth < maxDepth; curDepth++) {
				stack.clear();
				searchOneIteration(searchBoard, stack, curDepth);
				if constexpr (SearchConfig::SEARCH_DIAG) {
					_search->diag().print(curDepth, _search->getComputingInfo().getTotalNodes());
				}
				_recorder.iterationDone(curDepth, _search->getComputingInfo().getTotalNodes(),
					_search->getComputingInfo().getPVMoveValueInCentiPawn(0),
					_clockManager.computeTimeSpentInMilliseconds(), _clockManager.isSearchStopped());
				_clockManager.setSearchResult(curDepth, _search->getComputingInfo().getPVMoveValueInCentiPawn(0));
				if (!_clockManager.mayComputeNextDepth(curDepth)) {
					break;
				}
				if (hasMateFound(_search->getComputingInfo()) && _clockManager.stopSearchOnMateFound()) {
					break;
				}
			}

			// The next search hands the helpers new settings, so they must be idle before
			// this one returns
			_threads.waitUntilIdle();
			for (auto& extra : _extraSearches) {
				extra->stop();
			}
			if (!_extraSearches.empty() && _verbose) {
				std::cout << "info string extra searches " << _extraSearches.size()
					<< " nodes " << getTotalNodes() << std::endl;
			}

			// Ensures that all draw positions are removed and not used after undo or new game
			moveHistory.removeDrawPositionsFromHash(_tt);
			_recorder.afterSearch(moveHistory.toUciPosition(), popCount(position.getAllPiecesBB()), uint32_t(_threadCount));
			return _search->getComputingInfo();
		}

		/**
		 * Stops the serach
		 */
		void stopSearch() {
			_clockManager.stopSearch();
		}

		/**
		 * Signals a ponder hit
		 */
		void ponderHit() {
			_clockManager.setSearchMode();
		}

		/**
		 * Sets the clock for the next search
		 */
		void setClockForNextSearch(const ClockSetting& clockSetting) {
			_clockSetting = clockSetting;
			_clockManager.startCalculatingMove(60, clockSetting);
		}
		
		/**
		 * Sets the interface printing search information
		 */
		void setSendSearchInfoInterface(ISendSearchInfo* sendSearchInfo) {
			_sendSearchInfo = sendSearchInfo;
			_search->setSendSearchInfoInterface(sendSearchInfo);
		}

		/**
		 * Stores the requests to print search information.
		 * Next time the search calls print search info, it will be printed and the
		 * request flag will be set to false again
		 */
		void requestPrintSearchInfo() {
			_search->requestPrintSearchInfo();
		}

		/**
		 * Nodes of the extra searches, see ExtraSearch. The master's own threads are not in
		 * here - it counts them itself.
		 */
		uint64_t getTotalNodes() const override {
			uint64_t nodes = 0;
			for (const auto& extra : _extraSearches) nodes += extra->getNodesSearched();
			return nodes;
		}

		/**
		 * Positions the extra searches answered from the tablebases
		 */
		uint64_t getTotalTbHits() const override {
			uint64_t tbHits = 0;
			for (const auto& extra : _extraSearches) tbHits += extra->getTbHits();
			return tbHits;
		}


	private:

		/**
		 * Every memory the search carries from one move to the next - the ones clearMemories clears
		 */
		void writeState(QaplaBasics::ByteWriter& writer) {
			_tt.writeState(writer);
			writer.write(*_butterflyBoard);
			_continuationHistory->writeState(writer);
			writer.write(*_correctionHistory);
			writer.write(uint32_t(_threads.size()));
			for (uint32_t index = 0; index < _threads.size(); index++) {
				_threads[index].search.writeState(writer);
			}
		}

		/**
		 * @returns false, if the state was written by an engine with other tables or threads
		 */
		bool readState(QaplaBasics::ByteReader& reader) {
			_tt.readState(reader);
			reader.read(*_butterflyBoard);
			_continuationHistory->readState(reader);
			reader.read(*_correctionHistory);
			uint32_t threads = 0;
			reader.read(threads);
			if (threads != _threads.size()) return false;
			for (uint32_t index = 0; index < _threads.size(); index++) {
				_threads[index].search.readState(reader);
			}
			return reader.ok();
		}

		/**
		 * Creates the threads the option asks for. Helper threads are started once and kept;
		 * the master is the first one and runs on the calling thread.
		 */
		/**
		 * Shares the threads out over the searches: as few searches as the limit per search
		 * allows, the first ones one thread larger where the division leaves a remainder.
		 * _searchThreads[0] is the master's search.
		 */
		void shareOutThreads() {
			const int32_t searches = (_threadCount + _splitThreads - 1) / _splitThreads;
			_searchThreads.clear();
			for (int32_t index = 0; index < searches; index++) {
				_searchThreads.push_back(_threadCount / searches + (index < _threadCount % searches ? 1 : 0));
			}
			const size_t extra = size_t(searches - 1);
			while (_extraSearches.size() > extra) _extraSearches.pop_back();
			while (_extraSearches.size() < extra) _extraSearches.push_back(std::make_unique<ExtraSearch>());
			if (_search) _search->setExtraSearchTotals(_extraSearches.empty() ? nullptr : this);
		}

		void setUpThreads() {
			if (_threads.size() == uint32_t(_searchThreads[0])) return;
			_threads.resize(_searchThreads[0], &_tt);
			_search = &_threads.master().search;
			_search->setHistory(_butterflyBoard.get(), _continuationHistory.get(), _correctionHistory.get());
			_search->setSendSearchInfoInterface(_sendSearchInfo, _verbose);
			_search->setMultiPV(_multiPV);
			_search->setChess960(_chess960);
			_search->setExtraSearchTotals(_extraSearches.empty() ? nullptr : this);
		}

		/**
		 * Hands every helper the settings of the new search. A helper's board stands at the
		 * root between jobs, it replays the line to every node it helps at from there.
		 */
		void setUpHelpers(const MoveGenerator& root) {
			for (uint32_t index = 1; index < _threads.size(); index++) {
				SearchThread& helper = _threads[index];
				helper.search.initAsHelper(*_search, &_clockManager, &_tt);
				helper.position = root;
			}
		}

		/**
		 * Computes the available time to search the next move
		 */
		uint64_t computeSearchTime(const ClockSetting& clockSetting) {
			uint32_t movesToSearchInTime = clockSetting.getMoveAmountForClock();
			if (movesToSearchInTime == 0) {
				movesToSearchInTime = 80;
			}

			uint64_t timeToSearchForNextMove =
				clockSetting.getTimeToThinkForAllMovesInMilliseconds() / movesToSearchInTime +
				clockSetting.getTimeIncrementPerMoveInMilliseconds();

			return timeToSearchForNextMove;
		}

		/**
		 * Searches one iteration - at constant search depth using an aspiration window
		 */
		void searchOneIteration(MoveGenerator& position, SearchStack& stack, uint32_t searchDepth)
		{
			const auto multiPV = _search->getMultiPV();
			for (uint32_t i = 0; i < multiPV; ++i) {
				_window[i].newDepth(searchDepth);
			}
			uint32_t numberOfPVSearchedMoves = 0;
			[[maybe_unused]] uint32_t rootPasses = 0;
			//uint32_t iterations = 0;
			do {
				const auto alphaRed = std::max(0, int32_t(multiPV) - int32_t(numberOfPVSearchedMoves) - 1) * 5;
				stack.initSearchAtRoot(position, _window[numberOfPVSearchedMoves].getAlpha() - alphaRed, _window[numberOfPVSearchedMoves].getBeta(), searchDepth, _search->getPawnTT());
				_clockManager.setCalculationDepth(searchDepth);
				{
					SearchDiagScope<SearchConfig::SEARCH_DIAG> diagScope(_search->diag(), SearchDiag::ASPIRATION,
						rootPasses++ > 0);
					_search->negaMaxRoot(position, stack, multiPV - 1, _clockManager);
				}
				const auto& computingInfo = _search->getComputingInfo();
				numberOfPVSearchedMoves = computingInfo.countPVSearchedMovesInWindow(searchDepth);
				const auto multiPVPos = std::min(numberOfPVSearchedMoves, multiPV - 1);
				const value_t positionValue = computingInfo.getPVMoveValueInCentiPawn(multiPVPos);
				_clockManager.setIterationResult(_window[multiPVPos].getAlpha(), _window[multiPVPos].getBeta(), positionValue);
				_window[multiPVPos].setSearchResult(positionValue);
				/*
				iterations++;
				if (iterations > 10) {
					cout << numberOfPVSearchedMoves << " " << multiPVPos << " " << positionValue << endl;
					_window[multiPVPos].print();
					position.print();
				}
				*/
			} while (!_clockManager.shouldAbort() && numberOfPVSearchedMoves < multiPV);

		}

		static const uint32_t MAX_PV = 40;
		ClockSetting _clockSetting;
		ClockManager _clockManager;
		TT _tt;
		// The history tables of the engine: exactly one butterfly board and one continuation history,
		// shared by the master, its helpers and the extra searches. On the heap, the continuation
		// history is large.
		std::unique_ptr<ButterflyBoard> _butterflyBoard = std::make_unique<ButterflyBoard>();
		std::unique_ptr<ContinuationHistory> _continuationHistory = std::make_unique<ContinuationHistory>();
		std::unique_ptr<CorrectionHistory> _correctionHistory = std::make_unique<CorrectionHistory>();
		// The master's search, owned by the first of the threads
		Search* _search = nullptr;
		int32_t _threadCount = 1;
		int32_t _splitThreads = 8;
		// Threads of every search, the master's first, see shareOutThreads
		std::vector<int32_t> _searchThreads{ 1 };
		int32_t _multiPV = 1;
		bool _chess960 = false;
		SearchThreads _threads;
		// Searches beside the master's, contributing through the transposition table only
		std::vector<std::unique_ptr<ExtraSearch>> _extraSearches;
		ISendSearchInfo* _sendSearchInfo = nullptr;
		bool _verbose = true;
		array<AspirationWindow, MAX_PV> _window;
		SearchStateRecorder _recorder;
	};

}


#endif // __ITERATIVEDEEPENING_H
