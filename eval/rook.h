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
 * Implements a static class to evaluate rooks 
 */

#ifndef __ROOK_H
#define __ROOK_H

#include <cstdint>
#include <vector>
#include "../basics/types.h"
#include "../movegenerator/bitboardmasks.h"
#include "../movegenerator/movegenerator.h"
#include "../movegenerator/magics.h"
#include "../basics/evalvalue.h"
#include "../basics/pst.h"
#include "evalresults.h"
#include "eval-helper.h"
#include "array-generator.h"
#include "../basics/uci-parameter-provider.h"

#ifdef PARAM_OPTIMIZE
#define PARAM_OPTIMIZE_ROOK
#endif

using namespace QaplaBasics;
using namespace QaplaMoveGenerator;

namespace ChessEval {
	class Rook {
	public:
		friend class RookUciAccess;

		/**
		 * Get UCI parameter access interface
		 * @return Reference to UCI parameter provider
		 */
		static UciParameterProvider& getUciAccess();

		static EvalValue eval(const MoveGenerator& position, EvalResults& results) {
			return evalColor<WHITE, false>(position, results, nullptr) - evalColor<BLACK, false>(position, results, nullptr);
		}

		static EvalValue evalWithDetails(const MoveGenerator& position, EvalResults& results, std::vector<PieceInfo>& details) {
			return evalColor<WHITE, true>(position, results, &details) - evalColor<BLACK, true>(position, results, &details);
		}

		static IndexLookupMap getIndexLookup() {
			IndexLookupMap indexLookup;
			indexLookup["rMobility"] = std::vector<EvalValue>{ ROOK_MOBILITY_MAP.begin(), ROOK_MOBILITY_MAP.end()};
			indexLookup["rProperty"] = std::vector<EvalValue>{ evalMap.begin(), evalMap.end() };
			indexLookup["rPST"] = PST::getPSTLookup(ROOK);
			return indexLookup;
		}
	private:

		/**
		 * Evaluates Rooks
		 */
		template<Piece COLOR, bool STORE_DETAILS>
		static EvalValue evalColor(const MoveGenerator& position, EvalResults& results, std::vector<PieceInfo>* details) {
			constexpr Piece OPPONENT = COLOR == WHITE ? BLACK : WHITE;
			EvalValue value;
			results.rookAttack[COLOR] = 0;
			bitBoard_t rooks = position.getPieceBB(ROOK + COLOR);
			if (rooks == 0) return EvalValue(0, 0);

			bitBoard_t passThrough = results.queensBB | rooks;
			bitBoard_t occupiedBB = position.getAllPiecesBB();
			bitBoard_t removeMask = (~position.getPiecesOfOneColorBB<COLOR>() | passThrough) &
				~position.pawnAttack[OPPONENT];
			occupiedBB &= ~passThrough;
			const uint32_t row7Index = rooksOnRow7Index<COLOR>(rooks, position.getPieceBB(QUEEN + COLOR));
			const uint32_t doubleRookIndex = ((rooks & rooks - 1) != 0) * DOUBLE_ROOK_INDEX;

			while (rooks)
			{
				const Square rookSquare = popLSB(rooks);
				const auto propertyIndex = doubleRookIndex | calcPropertyIndex<COLOR>(position, results, row7Index, rookSquare);
				const auto mobilityIndex = calcMobilityIndex<COLOR>(results, rookSquare, occupiedBB, removeMask);

				const auto mobilityValue = EvalValue(ROOK_MOBILITY_MAP[mobilityIndex]);
				// const auto mobilityValue = position.getEvalVersion() == 0 ? EvalValue(ROOK_MOBILITY_MAP[mobilityIndex]) : CandidateTrainer::getCurrentCandidate().getWeightVector(0)[mobilityIndex];

				const auto propertyValue = evalMap[propertyIndex];
				//const auto propertyValue = position.getEvalVersion() == 0 ? evalMap[propertyIndex] : CandidateTrainer::getCurrentCandidate().getWeightVector(0)[propertyIndex];
				value += mobilityValue + propertyValue;

				if constexpr (STORE_DETAILS) {
					const auto materialValue = position.getPieceValue(ROOK + COLOR);
					const auto pstValue = PST::getValue(rookSquare, ROOK + COLOR);
					const auto mobility = COLOR == WHITE ? mobilityValue : -mobilityValue;
					const auto property = COLOR == WHITE ? propertyValue : -propertyValue;
					IndexVector indexVector{ { "rMobility", mobilityIndex, COLOR }, 
						{ "rPST", uint32_t(switchSideToWhite<COLOR>(rookSquare)), COLOR },
						{ "material", ROOK, COLOR } };
					if (propertyIndex) {
						indexVector.push_back({ "rProperty", propertyIndex, COLOR });
					}
					const auto value = mobility + property + materialValue + pstValue;
					details->push_back({ ROOK + COLOR, rookSquare, indexVector, 
						propertyIndexToString(propertyIndex), value });
				}
			}
			return value;
		}

		/**
		 * Calculates several properties for a rook and return their value
		 * Is on open file
		 * Is on half open file
		 * Is protecting a passed pawn from behind
		 * Is trapped by king
		 */
		template<Piece COLOR>
		static inline uint32_t calcPropertyIndex(const MoveGenerator& position, EvalResults& results,
			uint32_t rookOnRow7Index, Square rookSquare)
		{
			uint32_t rookIndex = 0;
			const bitBoard_t ourPawnBB = position.getPieceBB(PAWN + COLOR);
			const bitBoard_t moveRay = BitBoardMasks::fileBB[int(getFile(rookSquare))];
			rookIndex += isOnOpenFile(results.pawnsBB, moveRay) * OPEN_FILE;
			rookIndex += isOnHalfOpenFile(ourPawnBB, moveRay) * HALF_OPEN_FILE;
			rookIndex += trappedByKing<COLOR>(rookSquare, position.getKingSquare<COLOR>()) * TRAPPED;
			rookIndex +=
				protectsPassedPawnFromBehind<COLOR>(results.passedPawns[COLOR], rookSquare, moveRay) * PROTECTS_PP;
			rookIndex += EvalHelper::isPinned(position.pinnedMask[COLOR], rookSquare) * PINNED;
			if (squareToBB(rookSquare) & ROW_7[COLOR]) {
				rookIndex += rookOnRow7Index;
			}
			return rookIndex;
		}

		/**
		 * Calculates the results of a rook
		 */
		template<Piece COLOR>
		static uint32_t calcMobilityIndex(
			EvalResults& results, Square square, bitBoard_t occupiedBB, bitBoard_t removeBB)
		{
			const bitBoard_t attackBB = Magics::genRookAttackMask(square, occupiedBB);
			return results.addPieceAttack<COLOR>(results.rookAttack, attackBB, removeBB);
		}

		/**
		 * Prints a rook index
		 */
		static string propertyIndexToString(uint16_t rookIndex) {
			string result = "";
			if (rookIndex & OPEN_FILE) { result += "of,"; }
			if (rookIndex & HALF_OPEN_FILE) { result += "hof,"; }
			if (rookIndex & TRAPPED) { result += "tbk,"; }
			if (rookIndex & PROTECTS_PP) { result += "ppp,"; }
			if (rookIndex & PINNED) { result += "pin,"; }
			if (rookIndex & DOUBLE_ROOK_INDEX) { result += "dup,"; }
			if (((rookIndex / ROW_7_INDEX) & 7) == 1) { result += "r7,"; }
			if (((rookIndex / ROW_7_INDEX) & 7) == 2) { result += "rr7,"; }
			if (((rookIndex / ROW_7_INDEX) & 7) == 5) { result += "rq7,"; }
			if (((rookIndex / ROW_7_INDEX) & 7) == 6) { result += "rrq7,"; }
			if (!result.empty() && result.back() == ',') result.pop_back();
			return result;
		}

		/**
		 * Returns true, if the rook is on an open file
		 */
		static constexpr bool isOnOpenFile(bitBoard_t pawnsBB, bitBoard_t moveRay) {
			return (moveRay & pawnsBB) == 0;
		}

		/**
		 * Returns true, if the rook is on an half open file
		 */
		static constexpr bool isOnHalfOpenFile(bitBoard_t ourPawnBB, bitBoard_t moveRay) {
			return (moveRay & ourPawnBB) == 0;
		}

		/**
		 * Returns true, if the rook protects a passed pawn from behind
		 */
		template <Piece COLOR>
		static constexpr bool protectsPassedPawnFromBehind(bitBoard_t passedPawns, Square rookSquare, bitBoard_t moveRay) {
			bitBoard_t protectBB = (moveRay & passedPawns);
			if constexpr (COLOR == WHITE) {
				return (squareToBB(rookSquare) < protectBB);
			}
			else {
				return (protectBB != 0 && squareToBB(rookSquare) > protectBB);
			}
		}

		/**
		 * Returns true, if the rook is trapped by a king
		 */
		template <Piece COLOR>
		static inline bool trappedByKing(Square rookSquare, Square kingSquare) {
			static constexpr bitBoard_t kingSide[2] = { 0x00000000000000E0, 0xE000000000000000 };
			static constexpr bitBoard_t queenSide[2] = { 0x000000000000000F, 0x0F00000000000000 };
			const bitBoard_t rookAndKingBB = squareToBB(rookSquare) | squareToBB(kingSquare);
			const bitBoard_t kingSideBB = kingSide[COLOR] & rookAndKingBB;
			const bitBoard_t queenSideBB = queenSide[COLOR] & rookAndKingBB;
			bool trappedKingSide = (kingSquare < rookSquare) && (kingSideBB == rookAndKingBB);
			bool trappedQueenSide = (kingSquare > rookSquare) && (queenSideBB == rookAndKingBB);
			return trappedKingSide || trappedQueenSide;
		}

		template <Piece COLOR>
		static inline uint32_t rooksOnRow7Index(bitBoard_t rookBB, bitBoard_t queenBB) {
			const auto rooksRow7BB = rookBB & ROW_7[COLOR];
			uint32_t index = ((queenBB & ROW_7[COLOR]) != 0) * 4;
			if (rooksRow7BB > 0) {
				index++;
				if (rooksRow7BB & (rooksRow7BB - 1)) index++;
			}
			return index * ROW_7_INDEX;
		}

		static constexpr bitBoard_t ROW_7[COLOR_COUNT] = { 0x00FF000000000000, 0x000000000000FF00 };

		// Row 7 map per rook. Seems to be pretty useless in playingstrength but also does not hurt
		static constexpr std::array<EvalValue, 8> ROOK_ROW_7_MAP = { {
				// no rook, one rook, two rooks or more, not defined, queen(s), one rook and queen(s), two rooks or more and queen(s), not defined
				{ 0, 0 }, { 14, 9 }, { 23, 12 }, { 0, 0 }, { 0, 0 }, { 30, 3 }, { 21, 0 }, { 0, 0 }
			} };

		// Mobility Map
		static constexpr std::array<EvalValue, 15> ROOK_MOBILITY_MAP_DEFAULT = { {
			// endgame of 0..3 squares: Spike's cramped penalty plus linear mobility (plan/eval-to-try.md)
			// SPRT 0.5.0-039 against 038 at 2+0.004 (M4): H1 accepted, bounds -2/+3, 17915 games
			// 0.5.0-043: half of Spike's values (rounded away from zero), tested against the full values of 039
			// SPRT 0.5.0-043 against 039 at 2+0.004 (M4): H1 accepted, bounds -2/+3, 25943 games
			// closing run 0.5.0-043 against 038 at 2+0.004 (M4): undecided, bounds 0/+5, 20000 games
			// 0.5.0-052: three quarters of Spike's values (rounded to the nearest), tested against 038
			// SPRT 0.5.0-052 against 038 at 2+0.004 (M4): H1 accepted, bounds -2/+3, 24652 games
			// 0.5.0-137: the tuner run D had weakened the endgame values of 0..3 squares; restored to those of 052
			// without an SPRT (Volker 2026-12-12): rare positions, too small an effect to measure, important where they occur
			{ -16, -72 }, { -9, -36 }, { -3, -17 }, { -3, -8 }, { 0, 0 }, { 2, 5 }, {  6,  8 }, { 10,  8 },
			{ 13, 17 }, { 17, 22 }, { 18, 26 }, { 18, 30 }, { 18, 31 }, { 18, 33 }, { 18, 35 }
		} };

		static const uint32_t INDEX_SIZE = 0x40 * 8;
		static const uint32_t TRAPPED = 1;
		static const uint32_t OPEN_FILE = 2;
		static const uint32_t HALF_OPEN_FILE = 4;
		static const uint32_t PROTECTS_PP = 8;
		static const uint32_t PINNED = 0x10;
		static const uint32_t DOUBLE_ROOK_INDEX = 0x20;
		static const uint32_t ROW_7_INDEX = 0x40;

		static constexpr value_t _trapped[2] = { -53,  -8 };
		static constexpr value_t _openFile[2] = { 13,  0 };
		static constexpr value_t _halfOpenFile[2] = { 17, 6 };
		static constexpr value_t _protectsPP[2] = { 14, 17 };
		static constexpr value_t _pinned[2] = { -57, -22 };
		static constexpr value_t _doubleRook[2] = {   7, -10 };

		static constexpr array<EvalValue, INDEX_SIZE> EVAL_MAP_DEFAULT = [] {
			array<EvalValue, INDEX_SIZE> map;
			for (uint32_t bitmask = 0; bitmask < INDEX_SIZE; ++bitmask) {
				EvalValue value;
				if (bitmask & TRAPPED) { value += _trapped; }
				if (bitmask & OPEN_FILE) { value += _openFile; }
				if (bitmask & HALF_OPEN_FILE) { value += _halfOpenFile; }
				if (bitmask & PROTECTS_PP) { value += _protectsPP; }
				if (bitmask & PINNED) { value += _pinned; }
				if (bitmask & DOUBLE_ROOK_INDEX) { value += _doubleRook; }
				if (bitmask / ROW_7_INDEX) { value += ROOK_ROW_7_MAP[bitmask / ROW_7_INDEX]; }
				map[bitmask] = value;
			}
			return map;
		}();

#ifndef PARAM_OPTIMIZE_ROOK
		static constexpr std::array<EvalValue, 15> ROOK_MOBILITY_MAP = ROOK_MOBILITY_MAP_DEFAULT;
		static constexpr array<EvalValue, INDEX_SIZE> evalMap = EVAL_MAP_DEFAULT;
#else
		inline static std::array<EvalValue, 15> ROOK_MOBILITY_MAP = ROOK_MOBILITY_MAP_DEFAULT;
		inline static array<EvalValue, INDEX_SIZE> evalMap = EVAL_MAP_DEFAULT;
#endif
	};
}

// Rook Test positions
// A8, of, hof; E8, hof; 
// 4r1kr/rpqQ1ppR/2pP1n2/1PNn4/3N2b1/4b1P1/rRrRPR2/2R3KB b - - 0 1


#endif

