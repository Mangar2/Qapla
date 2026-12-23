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
 * Implements a transposition table for chess
 * Each bucket holds two entries, see setEntry.
 */

#pragma once

#include <vector>
#include <fstream>
#include <iterator>
#include <type_traits>
#include <cassert>
#include "ttentry.h"
#include "search-config.h"
#include "tunable.h"
// #include "FileClass.h"

using namespace std;

namespace QaplaSearch {
	class TT
	{
	public:

		TT() { 
			clear(); 
		}

		/**
		 * Clears the transposition table
		 */
		void clear()
		{
			for (TTEntry& entry : _tt) {
				entry.clear();
			}
			_ageIndicator = 0;
			_numEntries = 0;
		}

		/**
		 * For assertions
		 */
		bool hasDrawEntry() const {
			for (uint32_t i = 0; i < _tt.size(); i++) {
				if (_tt[i].isMaxDephtEntry()) {
					return true;
				}
			}
			return false;
		}

		/**
		 * Gets the size of the transposition table in bytes
		 */
		size_t getSizeInBytes() const { 
			return _tt.size() * sizeof(TTEntry); 
		}

		/**
		 * Computes the hash index of a hash key 
		 */
		int32_t	computeEntryIndex(hash_t hashKey) const {
			return int32_t(hashKey % _tt.size()) & ~1;
		}

		/**
		 * Resizes the tt so that it has a certain amount of kilobytes
		 */
		void setSizeInKilobytes(int32_t sizeInKiloBytes)
		{
			uint64_t newSize = ( 1024ULL * sizeInKiloBytes) / sizeof(TTEntry);
			setSize(newSize);
		}

		/**
		 * Stores an entry in the bucket of the hash key. Both slots of a bucket are equal.
		 * The same position is overwritten if the new value is exact, the old entry is from an earlier search, or the
		 * new depth is at least the old depth minus ttSameKeyMargin; otherwise only a new move is kept.
		 * A new position: the heavier entry of the bucket is kept, the lighter one is always replaced. Logically identical
 * to the heavier entry in the first slot and an always replace second slot, only without moving entries.
		 * SPRT against the former rule (a primary slot by depth and move, the displaced entry into an always replaced
		 * secondary slot), 1.1-003: 3.2+0.01 H1 accepted after 7076 games, 13.5+0.07 H1 accepted after 8980 games,
		 * 3min+1.5 H1 accepted after 3781 games, bounds -2/+3 each.
		 * Tested 1.1-004, replacing the lighter entry only by an entry at least as heavy: 3.2+0.01 undecided after
		 * 20000 games, 13.5+0.07 stopped undecided after 13155 games. Kept on dead/tt-replace-only-heavier.
		 *
		 * Shared between the search threads without any lock and without the lockless
		 * xor scheme, by decision: both cost speed, and a torn entry costs nothing that is
		 * measurable. The move read from a torn entry is harmless - every tt move is looked
		 * up in the generated move list before it is played, see
		 * MoveProvider::selectProposedMove - so only value, bounds and depth are at risk,
		 * and those the search already has to survive for hash collisions. _numEntries is
		 * statistics for hashfull only.
		 */
		uint32_t setEntry(
			hash_t hashKey, bool isPV, int32_t computedDepth, ply_t ply, Move move,
			value_t eval, value_t positionValue, value_t alpha, value_t beta, int32_t nullmoveThreat)
		{
			const uint32_t index = computeEntryIndex(hashKey);
			TTEntry& first = getEntry(index);
			TTEntry& second = getEntry(index + 1);
			// Writes the new entry into the given slot; a slot that was empty or held an entry of an earlier search
			// counts as one more entry of the current search (_numEntries, used for hashfull)
			const auto store = [&](TTEntry& entry) {
				if (entry.isEmpty() || entry.isEntryFromFormerSearch(_ageIndicator)) _numEntries++;
				entry.initialize(_ageIndicator, isPV, hashKey, computedDepth, ply, move, eval, positionValue,
					alpha, beta, nullmoveThreat);
				return uint32_t(&entry - &_tt[0]);
			};

			TTEntry* same = first.hasHash(hashKey) ? &first : second.hasHash(hashKey) ? &second : nullptr;
			if (same != nullptr) {
				// An entry with the eval only never overwrites an entry with a value, it only adds the eval if missing
				if (positionValue == NO_VALUE && !same->isEvalOnly()) {
					if (same->getEval() == NO_VALUE) same->setEval(eval);
					return uint32_t(same - &_tt[0]);
				}
				// A quiescence entry (depth -1) never overwrites an entry of the main search, not even its move
				if (computedDepth < 0 && same->getComputedDepth() >= 0) {
					return uint32_t(same - &_tt[0]);
				}
				const bool newExact = positionValue > alpha && positionValue < beta;
				if (newExact || same->isEntryFromFormerSearch(_ageIndicator)
					|| computedDepth >= same->getComputedDepth() - tunable<SearchConfig::optimizeTT, "ttSameKeyMargin", 4, 0, 64>()) {
					return store(*same);
				}
				if (!move.isEmpty()) {
					same->setMove(move);
				}
				return uint32_t(same - &_tt[0]);
			}

			if (first.isEmpty()) {
				return store(first);
			}
			if (second.isEmpty()) {
				return store(second);
			}
			// An entry with the eval only displaces nothing still in use: without an empty slot it takes only an entry used
			// neither in this nor in the previous search, else it is not stored
			if (positionValue == NO_VALUE) {
				if (first.relativeAge(_ageIndicator) > 1) return store(first);
				if (second.relativeAge(_ageIndicator) > 1) return store(second);
				return INVALID_INDEX;
			}
			// If both slots are occupied, replace the one with the lower weight (less valuable)
			if (first.weight(_ageIndicator) <= second.weight(_ageIndicator)) {
				return store(first); 
			}
			return store(second);
		}

		/**
		 * Marks an entry found by a probe as used in the current search, so that its age counts from its last use.
		 * Tested, 1.1-003 against 1.1-003 without this refresh on a read hit: SPRT 13.5+0.07 undecided after 20000
		 * games, LLR 1.10, bounds -2/+3, 50.2 %. Kept, as it is part of 1.1-003; it could probably be removed.
		 */
		void touch(uint32_t index) {
			_tt[index].updateEntryAgeIndicator(_ageIndicator);
		}

		/**
		 * Prefetches the cache line holding the entry pair of a hash key. The key is
		 * known long before the probe reads the entry - issuing the prefetch at that
		 * point hides part of the memory latency of the probe.
		 */
		void prefetch(hash_t hashKey) const {
			__builtin_prefetch(&_tt[computeEntryIndex(hashKey)]);
		}

		/**
		 * Gets a valid tt entry index
		 * @returns tt entry index with the correct hash signature or INVALID_INDEX
		 */
		uint32_t getEntryIndex(hash_t hashKey) const
		{
			uint32_t index = computeEntryIndex(hashKey);
			uint32_t result = INVALID_INDEX;
			if (_tt[index].hasHash(hashKey)) {
				result = index;
			}
			else if (_tt[index + 1].hasHash(hashKey)) {
				result = index + 1;
			}
			return result;
		}

		/**
		 * Gets a element by index
		 */
		inline const TTEntry& getEntry(uint32_t index) const {
			return _tt[index];
		}

		/**
	     * Gets a element by index
		 */
		inline TTEntry& getEntry(uint32_t index) {
			return _tt[index];
		}

		/**
		 * Checks, if the hash indicates a beta-cutoff situation
		 */
		bool isTTValueBelowBeta(hash_t hashKey, value_t beta, ply_t ply) const {
			hash_t index = getEntryIndex(hashKey);
			bool result = false;
			if (index != INVALID_INDEX) {
				result = _tt[index].isTTCutoffValueBelowBeta(beta, ply);
			}
			return result;
		}

		/**
		 * Prints a full hash entry of two elements
		 */
		void printHash(hash_t hashKey) const
		{
			uint32_t index = computeEntryIndex(hashKey);
			printf("1. ");
			printHashEntry(index);
			printf("2. ");
			printHashEntry(index + 1);
		}

		/**
		 * Sets needed values to indicate a next search
		 */
		void newSearch()
		{
			_ageIndicator++;
			_ageIndicator &= TTEntry::getAgeIndicatorRangeMask();
			_numEntries = 0;
		}

		/**
		 * Calculates an optimized amount of entries
		 */
		int32_t optimizeHashEntryAmount(int32_t sizeInKiloBytes) const
		{
			int32_t newEntryAmount = sizeInKiloBytes * (1024 / sizeof(TTEntry));
			if (newEntryAmount % 2 == 1) newEntryAmount--;
			if (newEntryAmount < 16) {
				newEntryAmount = 16;
			}
			return newEntryAmount;
		}
	
		/**
		 * Gets the age indicator of the current search
		 */
		int32_t getEntryAgeIndicator() const { 
			return _ageIndicator; 
		}

		/**
		 * Prints a hash entry for debugging
		 */
		void printHashEntry(uint32_t index) const {
			auto& entry = _tt[index];
		
			if (entry.isEmpty()) {
				std::cout << "<Empty>\n";
			} else {
				std::cout << "[key:" << std::hex << entry.getHash() << std::dec << "]"
						  << "[idx:" << index << "]"
						  << "[dpt:" << entry.getComputedDepth() << "]"
						  << "[val:" << entry.getPositionValue(0) << "]"
						  << "[eval:" << entry.getEval() << "]"
						  << "[pre:" << entry.getComputedPrecision() << "]"
						  << "[mov:" << entry.getMove().getLAN() << "]\n";
			}
		}

		/**
		 * Gets the fill rate in percent only counting entries of current search
		 */
		uint32_t getHashFillRateInPermill() const {
			return uint32_t(uint64_t(_numEntries) * 1000ULL / _tt.size());
		}

		/**
		 * Writes the current transposition table to the provided file.
		 * @param filename Name of the file to write the transposition table to.
		 */
		bool write(const std::string& filename) const {
			std::ofstream ofs(filename, std::ios::binary);
			if (!ofs) {
				return false;
			}

			int64_t size = static_cast<int64_t>(_tt.size());
			ofs.write(reinterpret_cast<const char*>(&size), sizeof(size));
			ofs.write(reinterpret_cast<const char*>(&_ageIndicator), sizeof(_ageIndicator));
			ofs.write(reinterpret_cast<const char*>(&_numEntries), sizeof(_numEntries));

			if (!_tt.empty()) {
				ofs.write(reinterpret_cast<const char*>(_tt.data()), sizeof(TTEntry) * _tt.size());
			}
			return true;
		}

		/**
 		 * Reads a transposition table from the provided file.
		 * @param filename Name of the file to read the transposition table from.
		 */
		bool read(const std::string& filename) {
			std::ifstream ifs(filename, std::ios::binary);
			if (!ifs) {
				return false;
			}

			int64_t size = 0;
			ifs.read(reinterpret_cast<char*>(&size), sizeof(size));
			ifs.read(reinterpret_cast<char*>(&_ageIndicator), sizeof(_ageIndicator));
			ifs.read(reinterpret_cast<char*>(&_numEntries), sizeof(_numEntries));

			_tt.resize(size);

			if (!_tt.empty()) {
				ifs.read(reinterpret_cast<char*>(_tt.data()), sizeof(TTEntry) * _tt.size());
			}
			return true;
		}

		static const uint32_t INVALID_INDEX = UINT32_MAX;

	private:

		/**
		 * Sets the transposition table size
		 */
		void setSize(uint64_t newSize) {
			_tt = std::vector<TTEntry>(newSize);
			clear();
		}

		// Transposition table
		vector<TTEntry> _tt;
		int32_t _ageIndicator;
		int32_t _numEntries;


		// Pawn hash

	};

}

