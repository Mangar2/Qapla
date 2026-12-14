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
 * Records the memory the search carries from move to move - transposition table, history tables,
 * pawn hash - so that a search of a real game can be repeated node for node outside the game.
 *
 * Before every search of a game the state is copied into memory. After the search the copy is
 * written to a file if the search is to be kept; the file holds the game as a UCI position, the
 * iterations of the search and the state as it was before the search started. Loading that file
 * into a fresh engine, setting the position and searching to the same depth repeats the search:
 * the iterations report the same node counts. Only with one thread - helper threads make every
 * search different.
 *
 * A search is kept when it is a depth dip: it reached DIP_PLIES less than the median of the last
 * REFERENCE_SEARCHES searches of the game, although it had at least half of their median time, and
 * the next search of the game is back to at most RECOVER_PLIES below that median. Only then is it a
 * dip and not a position that is simply harder from now on - so the copy of a candidate is held
 * until the next search has decided. Derived from the games of Qapla HCE 1.0 at 10 min + 5 s on the
 * Studio: 257 such dips in 1676 games.
 *
 * Off by default: without a directory no copy is taken and the search runs as without recorder.
 */

#pragma once

#include <algorithm>
#include <cstdint>
#include <fstream>
#include <functional>
#include <iostream>
#include <random>
#include <sstream>
#include <string>
#include <vector>
#include "../basics/byte-buffer.h"
#include "../basics/evalvalue.h"
#include "searchdef.h"

namespace QaplaSearch {

	using QaplaBasics::value_t;

	class SearchStateRecorder {
	public:
		using WriteState = std::function<void(QaplaBasics::ByteWriter&)>;
		using ReadState = std::function<bool(QaplaBasics::ByteReader&)>;

		// Diagnostic: prints every iteration even without a directory, to measure node growth in games without
		// writing state files (off by default)
		static constexpr bool PRINT_ITERATIONS = false;

		SearchStateRecorder() {
			std::random_device device;
			_sessionId = std::to_string(device() % 1000000);
		}

		/**
		 * Directory the files are written to. Empty switches the recorder off.
		 */
		void setDirectory(const std::string& directory) { _directory = directory; }

		/**
		 * true: every search is written, for testing the recorder itself
		 */
		void setRecordAll(bool recordAll) { _recordAll = recordAll; }

		bool isActive() const { return !_directory.empty(); }

		/**
		 * A new game: numbers the files of the game and forgets the depths of the last one
		 */
		void newGame() {
			_game++;
			_history.clear();
			_pending.clear();
		}

		/**
		 * Copies the state before a search of a game; the search starts right after it
		 */
		void beforeSearch(const WriteState& writeState) {
			_current.clear();
			if (!isActive()) return;
			writeState(_current.snapshot);
		}

		/**
		 * Notes one finished or stopped iteration. With a directory set, or after a state was loaded,
		 * it is printed as well: a repeated search is compared by these lines.
		 */
		void iterationDone(ply_t iteration, uint64_t nodes, value_t value, int64_t milliseconds, bool stopped) {
			_current.iterations.push_back(Iteration{ .iteration = iteration, .nodes = nodes, .value = value,
				.milliseconds = milliseconds, .stopped = stopped });
			if (isActive() || _loaded || PRINT_ITERATIONS) {
				std::cout << "info string state iteration " << iteration << " nodes " << nodes
					<< " value " << value << " time " << milliseconds << (stopped ? " stopped" : "") << std::endl;
			}
		}

		/**
		 * Decides on the search just finished and on the dip candidate before it, and writes what is kept
		 * @param position the game as UCI position, see MoveHistory::toUciPosition
		 * @param pieces pieces on the board at the root
		 * @param threads search threads; a search with helpers cannot be repeated node for node
		 */
		void afterSearch(const std::string& position, uint32_t pieces, uint32_t threads) {
			if (!isActive() || _current.snapshot.data().empty()) return;
			_current.position = position;
			_current.threads = threads;
			const SearchResult result = _current.result();
			if (_pending.isCandidate && result.depth >= _pending.referenceDepth - RECOVER_PLIES) {
				write(_pending, "dip", " next-depth " + std::to_string(result.depth));
			}
			_pending.clear();
			if (_recordAll) {
				write(_current, "all", "");
			}
			markIfCandidate(_current, result, pieces);
			if (_current.isCandidate) {
				std::swap(_current, _pending);
			}
			_history.push_back(result);
		}

		/**
		 * Loads the state of a file written by afterSearch. The position and the search command come
		 * from the file's header and are sent by the caller.
		 * @returns false, with the reason printed, if the file cannot be read
		 */
		bool load(const std::string& fileName, const ReadState& readState) {
			std::ifstream file(fileName, std::ios::binary);
			if (!file) {
				std::cout << "info string state cannot open " << fileName << std::endl;
				return false;
			}
			std::string line;
			while (std::getline(file, line) && line != "data") {}
			if (line != "data") {
				std::cout << "info string state no data in " << fileName << std::endl;
				return false;
			}
			std::vector<char> data((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
			QaplaBasics::ByteReader reader(data.data(), data.size());
			if (!readState(reader) || !reader.ok() || !reader.atEnd()) {
				std::cout << "info string state does not match this engine " << fileName << std::endl;
				return false;
			}
			_loaded = true;
			std::cout << "info string state loaded " << fileName << std::endl;
			return true;
		}

	private:
		static constexpr ply_t DIP_PLIES = 5;
		static constexpr ply_t RECOVER_PLIES = 2;
		static constexpr size_t REFERENCE_SEARCHES = 4;
		static constexpr uint32_t MIN_PIECES = 14;
		// Deeper reference searches have found a mate or reached the tablebases - no dip to look for
		static constexpr ply_t MAX_REFERENCE_DEPTH = 40;

		struct Iteration {
			ply_t iteration;
			uint64_t nodes;
			value_t value;
			int64_t milliseconds;
			bool stopped;
		};

		/**
		 * What the dip criterion looks at: the last finished iteration and the time of the whole search
		 */
		struct SearchResult {
			ply_t depth;
			int64_t milliseconds;
		};

		/**
		 * One search: the state before it and what it did
		 */
		struct Record {
			QaplaBasics::ByteWriter snapshot;
			std::string position;
			uint32_t threads = 1;
			std::vector<Iteration> iterations;
			bool isCandidate = false;
			ply_t referenceDepth = 0;
			std::string reference;

			void clear() {
				snapshot.clear();
				iterations.clear();
				isCandidate = false;
			}

			SearchResult result() const {
				SearchResult result{ .depth = -1, .milliseconds = 0 };
				for (const auto& iteration : iterations) {
					if (!iteration.stopped) result.depth = iteration.iteration;
					result.milliseconds = iteration.milliseconds;
				}
				return result;
			}
		};

		template <typename T>
		static T median(std::vector<T> values) {
			std::sort(values.begin(), values.end());
			const size_t middle = values.size() / 2;
			return values.size() % 2 == 1 ? values[middle] : (values[middle - 1] + values[middle]) / 2;
		}

		/**
		 * Marks record as dip candidate, if its depth lies far below the last searches of the game
		 */
		void markIfCandidate(Record& record, const SearchResult& result, uint32_t pieces) const {
			if (_history.size() < REFERENCE_SEARCHES || pieces < MIN_PIECES) return;
			std::vector<ply_t> depths;
			std::vector<int64_t> times;
			std::string reference;
			for (size_t index = _history.size() - REFERENCE_SEARCHES; index < _history.size(); index++) {
				if (_history[index].depth > MAX_REFERENCE_DEPTH) return;
				depths.push_back(_history[index].depth);
				times.push_back(_history[index].milliseconds);
				reference += " " + std::to_string(_history[index].depth) + "/" + std::to_string(_history[index].milliseconds);
			}
			const ply_t referenceDepth = median(depths);
			if (result.depth > referenceDepth - DIP_PLIES || 2 * result.milliseconds < median(times)) return;
			record.isCandidate = true;
			record.referenceDepth = referenceDepth;
			record.reference = reference;
		}

		static uint32_t countMoves(const std::string& position) {
			const auto movesAt = position.find(" moves ");
			if (movesAt == std::string::npos) return 0;
			std::istringstream moves(position.substr(movesAt + 7));
			std::string move;
			uint32_t count = 0;
			while (moves >> move) count++;
			return count;
		}

		void write(const Record& record, const std::string& reason, const std::string& detail) {
			const std::string fileName = _directory + "/qss-" + _sessionId + "-g" + std::to_string(_game)
				+ "-h" + std::to_string(countMoves(record.position)) + "-" + reason + ".qss";
			std::ofstream file(fileName, std::ios::binary);
			if (!file) {
				std::cout << "info string state cannot write " << fileName << std::endl;
				return;
			}
			file << "qapla-search-state 1\n";
			file << "reason " << reason << detail << "\n";
			if (record.isCandidate) {
				file << "reference-depth " << record.referenceDepth << " previous depth/ms" << record.reference << "\n";
			}
			file << "threads " << record.threads << "\n";
			file << "position " << record.position << "\n";
			for (const auto& iteration : record.iterations) {
				file << "iteration " << iteration.iteration << " nodes " << iteration.nodes
					<< " value " << iteration.value << " time " << iteration.milliseconds
					<< (iteration.stopped ? " stopped" : "") << "\n";
			}
			file << "data\n";
			file.write(record.snapshot.data().data(), std::streamsize(record.snapshot.data().size()));
			std::cout << "info string state written " << fileName << std::endl;
		}

		std::string _directory;
		bool _recordAll = false;
		bool _loaded = false;
		std::string _sessionId;
		uint32_t _game = 0;
		// The search running or just finished, and the dip candidate waiting for the next search
		Record _current;
		Record _pending;
		std::vector<SearchResult> _history;
	};

}
