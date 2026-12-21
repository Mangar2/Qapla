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
 * Implements a transposition table entry class storing position information
 * - the current best move of the position
 * - the position value
 * - an information about the value precision (exact, lower-bound, upper-bound)
 * - the calculated depth
 * - a flag indicating a nullmove thread
 * - an age information
 * Depth, Nullmove thread, presions flags and age are packed in a 16 bit integer:
 * msb AAAAPPNDDDDDDDDD lsb
 * Where
 * - D is the calculated depth + 1: the quiescence stores depth -1, the main search 0 and up
 * - N is the nullmove thread flags
 * - P are the precision flags
 * - A is the age indicator
 */

#pragma once

#include <assert.h>
#include "../basics/hashconstants.h"
#include "../basics/move.h"
#include "../basics/evalvalue.h"
#include "search-config.h"
#include "tunable.h"
#include "searchdef.h"

using namespace QaplaBasics;

namespace QaplaSearch {

	class TTEntry {
	public:
		TTEntry() { clear();  };

		/**
		 * Sets the values of a single entry
		 */
		void initialize(
			int32_t ageIndicator, bool isPV, hash_t hashKey, 
			int32_t computedDepth, ply_t ply, Move move, 
			value_t eval, value_t positionValue, value_t alpha, value_t beta, uint32_t nullmoveThreat)
		{
			setInfo(computedDepth, ageIndicator, nullmoveThreat);
			setEval(eval);
			setValue(positionValue, alpha, beta, ply);
			// The pv flag is sticky: once a pv node stored the position, the flag stays as long as the entry holds
			// the same position. Must be read before setTT replaces the hash.
			setPV(isPV || (hasHash(hashKey) && this->isPV()));
			// Keep the hash move, if the hash keys are identical and the new entry does not provide a move
			if (!move.isEmpty() || !hasHash(hashKey)) {
				setMove(move);
			}
			setTT(hashKey);
		}

		inline void setTT(hash_t hash) { _hash = uint32_t(hash >> 32); }
		constexpr hash_t getHash() const { return _hash; }

		constexpr bool isEmpty() const { return _hash == 0; }
		void clear() { 
			_hash = 0;
			_info = 0;
			_pv = 0;
			setEntryAgeIndicator(ENTRY_AGE_INDICATOR_MASK - 1);
		}

		constexpr bool hasHash(hash_t hash) const {
			return _hash == (hash >> 32);
		}

		/**
		 * Position evaluation
		 */
		inline void setEval(value_t eval) { _eval = int16_t(eval); }
		constexpr value_t getEval() const { return _eval;  }

		/**
		 * Sets the computed Depth, the entry age and the nullmove thread flag
		 */
		void setInfo(int32_t computedDepth, uint32_t entryAge, uint32_t nullmoveThreat) {
			_info &= PRECISION_MASK;
			// Stored with an offset of one, so that the quiescence depth -1 fits into the unsigned field
			int32_t storedDepth = computedDepth + 1;
			if (storedDepth > MAX_DEPTH) storedDepth = MAX_DEPTH;
			if (storedDepth < 0) storedDepth = 0;
			_info += uint16_t(storedDepth);
			_info += nullmoveThreat << NULLMOVE_THREAT_SHIFT;
			setEntryAgeIndicator(entryAge);
		}

		/**
		 * Sets the calculated position value including the precision based
		 * on the alpha/beta window
		 */
		void setValue(value_t positionValue, value_t alpha, value_t beta, ply_t ply) {
			_info &= ~PRECISION_MASK;
			if (positionValue <= alpha) {
				_info |= LESSER_OR_EQUAL << PRECISION_SHIFT;
			}
			else if (positionValue >= beta) {
				_info |= GREATER_OR_EQUAL << PRECISION_SHIFT;
			}
			else {
				_info |= EXACT << PRECISION_SHIFT;
			}

			setPositionValue(positionValue, ply);
		}

		/**
		 * Gets the value of the hash entry and adjusts the alpha/beta window.
		 * @param positionValue returned position value
		 * @param alpha returned alpha bound
		 * @param beta returned beta bound
		 * @param remainingDepth remaining calculation depth
		 * @param ply current calculation ply
		 * @returns true, if the value of the hash causes a Hash cutoff
		 */
		value_t getTTCutoffValue(value_t alpha, value_t beta, ply_t remainingDepth, ply_t ply) const
		{
			value_t positionValue = NO_VALUE;

			if ((_info != 0) && (getComputedDepth() >= remainingDepth)) {
				const value_t storedValue = getPositionValue(ply);
				switch (getComputedPrecision())
				{
				case EXACT: positionValue = storedValue; break;
				case LESSER_OR_EQUAL: if (storedValue < beta) beta = storedValue; break;
				case GREATER_OR_EQUAL: if (storedValue > alpha) alpha = storedValue; break;
				default:assert(false);
				}

				if (alpha >= beta)
				{
					positionValue = storedValue;
				}
			}

			return positionValue;
		}

		/**
		 * Checks, if the stored hash value is below a beta value
		 */
		bool isTTCutoffValueBelowBeta(value_t probeBeta, ply_t ply) const {
			value_t ttValue = getTTCutoffValue(probeBeta-1, probeBeta, 0, ply);
			bool result = ttValue != NO_VALUE && (ttValue < probeBeta);
			return result;
		}

		/**
		 * Checks, if the tt value is an upper bound value (thus the value was <= alpha)
		 */
		constexpr bool isLessOrEqualAlpha() const {
			return getComputedPrecision() == LESSER_OR_EQUAL;
		}

		/**
		 * Checks, if the tt value is a a lower bound value (thus the value was >= beta)
		 */
		constexpr bool isGreaterOrEqualBeta() const {
			return getComputedPrecision() == GREATER_OR_EQUAL;
		}

		/**
		 * Checks, if the tt value is an exact value (thus the value was > alpha and < beta)
		 */
		constexpr bool isExact() const {
			return getComputedPrecision() == EXACT;
		}

		/**
		 * Marks the entry as used in the search with the given age indicator (read, not only written)
		 */
		void updateEntryAgeIndicator(int32_t ageIndicator)
		{
			_info &= ~ENTRY_AGE_INDICATOR_MASK;
			_info |= (ageIndicator << ENTRY_AGE_INDICATOR_SHIFT) & ENTRY_AGE_INDICATOR_MASK;
		}

		constexpr Move getMove() const { return _move;  }
		void setMove(Move move) { _move = move; }

		constexpr uint32_t getAgeIndicator() const {
			return ((_info & ENTRY_AGE_INDICATOR_MASK) >> ENTRY_AGE_INDICATOR_SHIFT);
		}

		constexpr ply_t getComputedDepth() const {
			return ply_t((_info & DEPTH_MASK) >> DEPTH_SHIFT) - 1;
		}

		constexpr bool isNullmoveThreadPosition() const { 
			return (_info & NULLMOVE_THREAT_MASK) != 0; 
		}

		constexpr uint32_t getComputedPrecision() const { 
			return (_info & PRECISION_MASK) >> PRECISION_SHIFT; 
		}

		constexpr bool isPV() const { return _pv != 0; }
		void setPV(bool isPV) { _pv = isPV; }

		/**
		 * Check, if the value stored MUST be used always
		 */
		constexpr bool isMaxDephtEntry() const {
			return ((_info & DEPTH_MASK) >> DEPTH_SHIFT) == MAX_DEPTH;
		}

		/**
		 * Number of searches since the entry was written, 0 for the current search
		 */
		int32_t relativeAge(int32_t ageIndicator) const {
			return (ageIndicator - int32_t(getAgeIndicator())) & getAgeIndicatorRangeMask();
		}

		/**
		 * Value of keeping an entry, used by the weight based replacement
		 * (TT::setEntry, every TT::ReplaceMode but primaryAndAlwaysReplace).
		 * In 1/16 plies: the depth counts 16 per ply, every other influence has its own coefficient.
		 */
		static int32_t weight(int32_t depth, bool hasMove, bool isPV, uint32_t precision, int32_t relativeAge) {
			int32_t result = 16 * depth;
			if (hasMove) result += tunable<SearchConfig::optimizeTT, "ttWMove", 0, -256, 512>();
			if (isPV) result += tunable<SearchConfig::optimizeTT, "ttWPv", 32, -256, 512>();
			if (precision == EXACT) result += tunable<SearchConfig::optimizeTT, "ttWExact", 0, -256, 512>();
			else if (precision == GREATER_OR_EQUAL) result += tunable<SearchConfig::optimizeTT, "ttWLower", 0, -256, 512>();
			else if (precision == LESSER_OR_EQUAL) result += tunable<SearchConfig::optimizeTT, "ttWUpper", 0, -256, 512>();
			result -= relativeAge * tunable<SearchConfig::optimizeTT, "ttWAge", 0, -256, 512>();
			return result;
		}

		/**
		 * Weight of this entry seen from the search with the given age indicator
		 */
		int32_t weight(int32_t ageIndicator) const {
			// An entry neither used in the current nor in the previous search is worthless (Volker 18.12.): a position
			// not visited in the search of the previous move will hardly be of use now. A draw entry of the game history
			// (MAX_DEPTH, see MoveHistory) from an earlier search is worthless too: the position may no longer be part
			// of the history. The age has 4 bits and wraps after 16 searches.
			const int32_t age = relativeAge(ageIndicator);
			if (age >= 2 || (age > 0 && isMaxDephtEntry())) return -0x7FFFFF;
			return weight(getComputedDepth(), !getMove().isEmpty(), isPV(), getComputedPrecision(), age);
		}

		/** 
		 * returns true, if the entry is not from the current search
		 */ 
		bool isEntryFromFormerSearch(int32_t ageIndicator) const {
			return ageIndicator != getAgeIndicator();
		}

		/**
		 * checks if the new entry is more valuable to store than the current entry
		 * Tested, but not good: overwrite less, if no hash move is provided
		 */
		bool isNewBetterForPrimary(int32_t ageIndicator, bool sameHash, ply_t computedDepth, Move move, bool isNewPV) const {
			// We always store entries calculated by pv nodes
			if (isNewPV) {
				if (!isExact()) return true;
				if (!sameHash) return true;
				if (computedDepth >= getComputedDepth()) return true;
				// Try to not replace a pv entry for a position if it is computed shallower
				return false;
			} 			
			// A new search for the same position will always overwrite the old search result
			if (sameHash) return true;
			// We never overwrite pv entries without fail high/fail low with a new non-pv entry
			if (isExact()) return false;
			// Former search entries are always overwritten
			if (isEntryFromFormerSearch(ageIndicator)) return true;
			// We always keep positions with a best move - having best moves gives a big advantage
			if (!move.isEmpty()) return true;
			int16_t newWeight = computedDepth; 
			int16_t oldWeight = getComputedDepth() + !getMove().isEmpty() * 2;
			return newWeight >= oldWeight;
		}

		/**
		 * Checks if the new entry is valuable enough to replace the current always-replace entry.
		 * Note: This is not a pure always-replace policy—some weak entries are preserved.
		 */
		constexpr bool isNewBetterForSecondary(
			[[maybe_unused]] int32_t ageIndicator, 
			[[maybe_unused]] bool sameHash, 
			[[maybe_unused]] ply_t computedDepth, 
			[[maybe_unused]] Move move, 
			[[maybe_unused]] bool isNewPV) const {
			return true; // Always replace secondary entries
		}


		/**
		 * Gets the position value and adjusts mate values according
		 * the current calculation ply
		 */
		constexpr int16_t getPositionValue(int32_t ply) const
		{
			int16_t positionValue = _value;
			if (positionValue > MIN_MATE_VALUE) {
				positionValue -= ply;
			}
			else if (positionValue < -MIN_MATE_VALUE) {
				positionValue += ply;
			}
			assert(positionValue <= MAX_VALUE);
			assert(positionValue >= -MAX_VALUE);
			return positionValue;
		}

		/**
		 * Returns a bitmask to constrain the age indicator to its valid range.
		 * Used to cycle the age indicator via bitwise AND.
		 */
		static int32_t getAgeIndicatorRangeMask() {
			return ENTRY_AGE_INDICATOR_MASK >> ENTRY_AGE_INDICATOR_SHIFT;
		}

	private:

		/**
		 * True, if the stored value is greater or equal to the computed value
		 */
		constexpr bool isGreaterOrEqualAlpha() const 
		{
			auto precision = getComputedPrecision();
			return (precision == GREATER_OR_EQUAL) || (precision == EXACT);
		}

		/**
		 * True, if the stored value is less or equal to the computed value
		 */
		constexpr bool isLessOrEqualBeta() const
		{
			auto precision = getComputedPrecision();
			return (precision == LESSER_OR_EQUAL) || (precision == EXACT);
		}

		// Sets the current hash entry to the current move no
		void setEntryAgeIndicator(int32_t entryAge)
		{
			_info |= (entryAge << ENTRY_AGE_INDICATOR_SHIFT) & ENTRY_AGE_INDICATOR_MASK;
		}

		/**
		 * Sets the value of the hashed position.
		 * Values indicating a mate have the value "mate - ply"
		 * This is corrected to "mate" before storing the value
		 */
		void setPositionValue(value_t positionValue, ply_t ply)
		{
			if (positionValue > MIN_MATE_VALUE)
			{
				positionValue += ply;
			}
			if (positionValue < -MIN_MATE_VALUE)
			{
				positionValue -= ply;
			}

			assert(positionValue >= -MAX_VALUE);
			assert(positionValue <= MAX_VALUE);
			_value = int16_t(positionValue);
		}

	public:
		static constexpr uint16_t MAX_DEPTH = 0x01FF;

	private:
		static constexpr uint16_t DEPTH_SHIFT = 0U;
		static constexpr uint16_t DEPTH_MASK = MAX_DEPTH << DEPTH_SHIFT;
		static constexpr uint16_t NULLMOVE_THREAT_MASK = 0x00000001U;
		static constexpr uint16_t NULLMOVE_THREAT_SHIFT = 9U;
		static constexpr uint16_t PRECISION_SHIFT = 10U;
		static constexpr uint16_t PRECISION_MASK = 0x00000003U << PRECISION_SHIFT;
		static constexpr uint16_t ENTRY_AGE_INDICATOR_SHIFT = 12U;
		static constexpr uint16_t ENTRY_AGE_INDICATOR_MASK = 0x0000000FU << ENTRY_AGE_INDICATOR_SHIFT;
	public:
		static constexpr uint16_t INVALID = 0;
		static constexpr uint16_t EXACT = 1;
		static constexpr uint16_t LESSER_OR_EQUAL = 2;
		static constexpr uint16_t GREATER_OR_EQUAL = 3;

	private:
		Move _move;
		int16_t _value;
		int16_t _eval;
		uint16_t _info;
		uint16_t _pv;
		uint32_t _hash;
	};

}

