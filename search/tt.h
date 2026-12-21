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
 * Each entry consists of two elements:
 * The first element stores the "best search" usually with the largest search depth.
 * The second element stores the most actual element and overwrites always.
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
			return int32_t(hashKey % _tt.size()) & ~(bucketSize() - 1);
		}

		/**
		 * Number of entries in a bucket: 2, or 4 with ttBucket 4 (measurement switch, weight based replacement only)
		 */
		static constexpr int32_t bucketSize() {
			return tunable<SearchConfig::optimizeTT, "ttBucket", 2, 2, 4>() >= 4 ? 4 : 2;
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
		 * Sets a hash entry either to the primary entry (if better) or to 
		 * the secondary always replace entry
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
			uint32_t index = computeEntryIndex(hashKey);
			TTEntry& primary = getEntry(index);
			TTEntry& secondary = getEntry(index + 1);

			// 0: the rule below; 1 to 3: replacement by the weight of the entries, see setEntryByWeight.
			// 2 (1.1-003) against 0: SPRT 3.2+0.01 H1 accepted after 7076 games, SPRT 13.5+0.07 H1 accepted after
			// 8980 games, SPRT 3min+1.5 H1 accepted after 3781 games, bounds -2/+3 each.
			// 3 (1.1-004) against 2: SPRT 3.2+0.01 undecided after 20000 games (LLR -1.66); 13.5+0.07 stopped
			// undecided after 13155 games (LLR -0.34), with Hash 1 for both after 8012 games (LLR -2.29); no gain despite
			// fewer nodes per depth when overloaded. Kept on dead/tt-replace-only-heavier.
			const auto mode = tunable<SearchConfig::optimizeTT, "ttMode", 2, 0, 3>();
			if (bucketSize() == 4) {
				return setEntryBucket4(mode == 3, index, hashKey, isPV, computedDepth, ply, move, eval, positionValue,
					alpha, beta, nullmoveThreat);
			}
			if (mode != 0) {
				return setEntryByWeight(mode, index, hashKey, isPV, computedDepth, ply, move, eval, positionValue,
					alpha, beta, nullmoveThreat);
			}

			if (primary.isEmpty())
			{
				_numEntries++;
				primary.initialize(_ageIndicator, isPV, hashKey, computedDepth, ply, move, eval, positionValue, alpha, beta, nullmoveThreat);
				return index;
			}

			bool samePrimaryHash = primary.hasHash(hashKey);

			if (primary.isNewBetterForPrimary(_ageIndicator, samePrimaryHash, computedDepth, move, isPV))
			{
				if (!samePrimaryHash && secondary.isNewBetterForSecondary(_ageIndicator, samePrimaryHash, computedDepth, move, isPV)) 
				{
					// Logically equivalent to: secondary = new; swap(primary, secondary);
					// This allows checking if secondary was from a previous search before overwriting.
					// If so, we can safely increment _numEntries only once for secondary.
					if (secondary.isEntryFromFormerSearch(_ageIndicator)) _numEntries++;
					secondary = primary; 
				}
				primary.initialize(_ageIndicator, isPV, hashKey, computedDepth, ply, move, eval, positionValue, alpha, beta, nullmoveThreat);
			}
			else if (!samePrimaryHash &&
				secondary.isNewBetterForSecondary(_ageIndicator, secondary.hasHash(hashKey), computedDepth, move, isPV))
			{
				if (secondary.isEntryFromFormerSearch(_ageIndicator)) _numEntries++;
				secondary.initialize(_ageIndicator, isPV, hashKey, computedDepth, ply, move, eval, positionValue, alpha, beta, nullmoveThreat);
			}
			return index;
		}


		/**
		 * Bucket of four entries (ttBucket 4): the same rules as ttMode 2 and 3 over all four slots - the same position
		 * as in setEntryByWeight, a new one into an empty slot, else it replaces the lightest slot (onlyIfHeavier:
		 * only if it weighs at least as much).
		 */
		uint32_t setEntryBucket4(bool onlyIfHeavier, uint32_t index,
			hash_t hashKey, bool isPV, int32_t computedDepth, ply_t ply, Move move,
			value_t eval, value_t positionValue, value_t alpha, value_t beta, int32_t nullmoveThreat)
		{
			const auto store = [&](uint32_t i) {
				TTEntry& entry = getEntry(i);
				if (entry.isEmpty() || entry.isEntryFromFormerSearch(_ageIndicator)) _numEntries++;
				entry.initialize(_ageIndicator, isPV, hashKey, computedDepth, ply, move, eval, positionValue,
					alpha, beta, nullmoveThreat);
				return i;
			};
			for (uint32_t i = index; i < index + 4; i++) {
				TTEntry& same = getEntry(i);
				if (!same.hasHash(hashKey)) continue;
				const bool newExact = positionValue > alpha && positionValue < beta;
				if (newExact || same.isEntryFromFormerSearch(_ageIndicator)
					|| computedDepth >= same.getComputedDepth() - tunable<SearchConfig::optimizeTT, "ttSameKeyMargin", 4, 0, 64>()) {
					return store(i);
				}
				if (!move.isEmpty()) same.setMove(move);
				return i;
			}
			for (uint32_t i = index; i < index + 4; i++) {
				if (getEntry(i).isEmpty()) return store(i);
			}
			uint32_t lightest = index;
			int32_t lightestWeight = getEntry(index).weight(_ageIndicator);
			for (uint32_t i = index + 1; i < index + 4; i++) {
				const int32_t w = getEntry(i).weight(_ageIndicator);
				if (w < lightestWeight) { lightest = i; lightestWeight = w; }
			}
			const uint32_t precision = positionValue <= alpha ? TTEntry::LESSER_OR_EQUAL
				: positionValue >= beta ? TTEntry::GREATER_OR_EQUAL : TTEntry::EXACT;
			const int32_t newWeight = TTEntry::weight(computedDepth, !move.isEmpty(), isPV, precision, 0);
			if (!onlyIfHeavier || newWeight >= lightestWeight) return store(lightest);
			return INVALID_INDEX;
		}

		/**
		 * Replacement by the weight of the entries (TTEntry::weight).
		 * The same position in the bucket is overwritten if the new value is exact, the old entry is from an earlier
		 * search, or the new depth is at least the old depth minus ttSameKeyMargin; otherwise only a new move is kept.
		 * A new position:
		 * 1: two-tier - the new entry takes the first slot if it weighs at least as much as the entry there, which
		 *    then moves to the second slot; otherwise the new entry goes to the second slot.
		 * 2: both slots equal - the new entry always replaces the lighter one.
		 * 3: both slots equal - the new entry replaces the lighter one only if it weighs at least as much.
		 */
		uint32_t setEntryByWeight(int32_t mode, uint32_t index,
			hash_t hashKey, bool isPV, int32_t computedDepth, ply_t ply, Move move,
			value_t eval, value_t positionValue, value_t alpha, value_t beta, int32_t nullmoveThreat)
		{
			TTEntry& primary = getEntry(index);
			TTEntry& secondary = getEntry(index + 1);
			const auto store = [&](TTEntry& entry) {
				if (entry.isEmpty() || entry.isEntryFromFormerSearch(_ageIndicator)) _numEntries++;
				entry.initialize(_ageIndicator, isPV, hashKey, computedDepth, ply, move, eval, positionValue,
					alpha, beta, nullmoveThreat);
			};

			// The same position
			TTEntry* same = primary.hasHash(hashKey) ? &primary : secondary.hasHash(hashKey) ? &secondary : nullptr;
			if (same != nullptr) {
				const bool newExact = positionValue > alpha && positionValue < beta;
				if (newExact || same->isEntryFromFormerSearch(_ageIndicator)
					|| computedDepth >= same->getComputedDepth() - tunable<SearchConfig::optimizeTT, "ttSameKeyMargin", 4, 0, 64>()) {
					store(*same);
				}
				else if (!move.isEmpty()) {
					same->setMove(move);
				}
				return uint32_t(same - &_tt[0]);
			}

			// A new position
			if (primary.isEmpty()) { store(primary); return index; }
			if (secondary.isEmpty() && mode != 1) { store(secondary); return index + 1; }

			// ttQsStore 2: a quiescence entry (depth -1) takes only a slot that holds no entry of the main search
			// worth keeping - another quiescence entry or one not used in this or the previous search
			if (computedDepth < 0 && tunable<SearchConfig::optimizeTT, "ttQsStore", 0, 0, 2>() == 2) {
				const auto free = [&](const TTEntry& entry) {
					return entry.getComputedDepth() < 0 || entry.relativeAge(_ageIndicator) >= 2;
				};
				TTEntry* target = free(secondary) ? &secondary : free(primary) ? &primary : nullptr;
				if (target == nullptr) return INVALID_INDEX;
				store(*target);
				return uint32_t(target - &_tt[0]);
			}

			const uint32_t precision = positionValue <= alpha ? TTEntry::LESSER_OR_EQUAL
				: positionValue >= beta ? TTEntry::GREATER_OR_EQUAL : TTEntry::EXACT;
			const int32_t newWeight = TTEntry::weight(computedDepth, !move.isEmpty(), isPV, precision, 0);
			const int32_t primaryWeight = primary.weight(_ageIndicator);

			if (mode == 1) {
				if (newWeight >= primaryWeight) {
					secondary = primary;
					store(primary);
					return index;
				}
				store(secondary);
				return index + 1;
			}

			const int32_t secondaryWeight = secondary.weight(_ageIndicator);
			TTEntry& lighter = secondaryWeight < primaryWeight ? secondary : primary;
			if (mode == 2 || newWeight >= std::min(primaryWeight, secondaryWeight)) {
				store(lighter);
				return uint32_t(&lighter - &_tt[0]);
			}
			return INVALID_INDEX;
		}

		/**
		 * Marks an entry found by a probe as used in the current search, so that its age counts from its last use.
		 * Only with the weight based replacement (ttMode 1 to 3); the rule of ttMode 0 knows only the writing.
		 */
		void touch(uint32_t index) {
			if (tunable<SearchConfig::optimizeTT, "ttMode", 2, 0, 3>() != 0) {
				_tt[index].updateEntryAgeIndicator(_ageIndicator);
			}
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
			else if (bucketSize() == 4) {
				if (_tt[index + 2].hasHash(hashKey)) result = index + 2;
				else if (_tt[index + 3].hasHash(hashKey)) result = index + 3;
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

