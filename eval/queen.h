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
 * Implements evaluation for queens
 */

#ifndef __QUEEN_H
#define __QUEEN_H

#include <cstdint>
#include <vector>
#include "evalresults.h"
#include "eval-helper.h"

#include "../movegenerator/movegenerator.h"
#include "../basics/types.h"
#include "../basics/pst.h"
#include "../movegenerator/magics.h"
#include "../basics/evalvalue.h"
#include "array-generator.h"
#include "../basics/uci-parameter-provider.h"

#include <map>

#ifdef PARAM_OPTIMIZE
#define PARAM_OPTIMIZE_QUEEN
#endif

using namespace QaplaMoveGenerator;

namespace ChessEval {

	class Queen {
	public:
		friend class QueenUciAccess;

		/**
		 * Get UCI parameter access interface
		 * @return Reference to UCI parameter provider
		 */
		static UciParameterProvider& getUciAccess();

		/**
		 * Evaluates the evaluation value for queens
		 */
		static EvalValue eval(const MoveGenerator& position, EvalResults& results) {
			return evalColor<WHITE, false>(position, results, nullptr) - evalColor<BLACK, false>(position, results, nullptr);
		}

		static EvalValue evalWithDetails(const MoveGenerator& position, EvalResults& results, std::vector<PieceInfo>& details) {
			return evalColor<WHITE, true>(position, results, &details) - evalColor<BLACK, true>(position, results, &details);
		}

		static IndexLookupMap getIndexLookup() {
			IndexLookupMap indexLookup;
			indexLookup["qMobility"] = std::vector<EvalValue>{ QUEEN_MOBILITY_MAP.begin(), QUEEN_MOBILITY_MAP.end()};
			indexLookup["qProperty"] = std::vector<EvalValue>{ QUEEN_PROPERTY_MAP.begin(), QUEEN_PROPERTY_MAP.end()};
			indexLookup["qPST"] = PST::getPSTLookup(QUEEN);
			return indexLookup;
		}

	private:

		/**
		 * Calculates the evaluation value for Queens
		 */
		template<Piece COLOR, bool STORE_DETAILS>
		static EvalValue evalColor(const MoveGenerator& position, EvalResults& results, std::vector<PieceInfo>* details) {
			bitBoard_t queens = position.getPieceBB(QUEEN + COLOR);
			results.queenAttack[COLOR] = 0;
			if (queens == 0) {
				return 0;
			}

			bitBoard_t occupied = position.getAllPiecesBB();
			bitBoard_t removeMask = ~position.pawnAttack[opponentColor<COLOR>()] & ~position.getPiecesOfOneColorBB<COLOR>();

			EvalValue value = 0;
			while (queens)
			{
				const Square square = popLSB(queens);
				const auto mobilityIndex = calcMobilityIndex<COLOR>(position, results, square, occupied, removeMask);
				const auto mobilityValue = EvalValue(QUEEN_MOBILITY_MAP[mobilityIndex]);
				//const auto mobilityValue = position.getEvalVersion() == 0 ? EvalValue(QUEEN_MOBILITY_MAP[mobilityIndex]) : CandidateTrainer::getCurrentCandidate().getWeightVector(0)[mobilityIndex];

				const auto propertyIndex = EvalHelper::isPinned(position.pinnedMask[COLOR], square);
				const auto propertyValue = QUEEN_PROPERTY_MAP[propertyIndex];
				// const auto propertyValue = position.getEvalVersion() == 0 ? QUEEN_PROPERTY_MAP[propertyIndex] : CandidateTrainer::getCurrentCandidate().getWeightVector(0)[propertyIndex];

				value += mobilityValue + propertyValue;

				if constexpr (STORE_DETAILS) {
					const auto materialValue = position.getPieceValue(QUEEN + COLOR);
					const auto pstValue = PST::getValue(square, QUEEN + COLOR);
					const auto mobility = COLOR == WHITE ? mobilityValue : -mobilityValue;
					const auto property = COLOR == WHITE ? propertyValue : -propertyValue;
					IndexVector indexVector{ 
						  { "qMobility", mobilityIndex, COLOR },
						  { "qPST", uint32_t(switchSideToWhite<COLOR>(square)), COLOR },
						  { "material", QUEEN, COLOR } };
					if (propertyIndex) {
						indexVector.push_back({ "qProperty", propertyIndex, COLOR });
					}

					const auto value = materialValue + pstValue + mobility + property;
					details->push_back({ QUEEN + COLOR, square, indexVector, QUEEN_PROPERTY_INFO[propertyIndex], value });
				}
			}
			return value;
		}

		/**
		 * Calculates the mobility of a queen
		 */
		template<Piece COLOR>
		static inline uint32_t calcMobilityIndex(const MoveGenerator& position,
			EvalResults& results, Square square, bitBoard_t occupiedBB, bitBoard_t removeBB)
		{
			bitBoard_t attackBB = Magics::genRookAttackMask(square, occupiedBB & ~position.getPieceBB(ROOK + COLOR));
			attackBB |= Magics::genBishopAttackMask(square, occupiedBB & ~position.getPieceBB(BISHOP + COLOR));
			return results.addPieceAttack<COLOR>(results.queenAttack, attackBB, removeBB);
		}

		static constexpr value_t _pinned[2] = { 0, 0 };

		static constexpr std::array<EvalValue, 2> QUEEN_PROPERTY_MAP_DEFAULT = { { {  0,  0 }, { -38, -27 } } };
		static inline std::string QUEEN_PROPERTY_INFO[2] = {
			"", "<pin>"
		};

		static constexpr std::array<EvalValue, 30> QUEEN_MOBILITY_MAP_DEFAULT = { {
			// endgame of 0..3 squares: Spike's cramped penalty plus linear mobility (plan/eval-to-try.md)
			// SPRT 0.5.0-039 against 038 at 2+0.004 (M4): H1 accepted, bounds -2/+3, 17915 games
			// 0.5.0-043: half of Spike's values (rounded away from zero), tested against the full values of 039
			// SPRT 0.5.0-043 against 039 at 2+0.004 (M4): H1 accepted, bounds -2/+3, 25943 games
			// closing run 0.5.0-043 against 038 at 2+0.004 (M4): undecided, bounds 0/+5, 20000 games
			// 0.5.0-052: three quarters of Spike's values (rounded to the nearest), tested against 038
			// SPRT 0.5.0-052 against 038 at 2+0.004 (M4): H1 accepted, bounds -2/+3, 24652 games
			{   -3, -72 }, {  -3, -35 }, {   1, -17 }, {  0, -7 }, { 0,  0 }, { 3, 0 }, { 3, 1 }, { 5, 3 }, { 6, 5 }, {  6,  10 },
			{  6, 13 }, {  6, 16 }, {  6, 19 }, {  6, 23 }, {  6, 23 }, {  6, 27 }, {  6, 27 }, {  6, 25 }, {  9, 22 }, { 11, 18 },
			{ 15,  10 }, { 15, 13 }, { 12, 14 }, { 12,  8 }, { 11,  11 }, { 11,  9 }, { 10,  9 }, { 10,  8 }, { 10, 10 }, { 10, 10 }
		} };

#ifndef PARAM_OPTIMIZE_QUEEN
		static constexpr std::array<EvalValue, 2> QUEEN_PROPERTY_MAP = QUEEN_PROPERTY_MAP_DEFAULT;
		static constexpr std::array<EvalValue, 30> QUEEN_MOBILITY_MAP = QUEEN_MOBILITY_MAP_DEFAULT;
#else
		inline static std::array<EvalValue, 2> QUEEN_PROPERTY_MAP = QUEEN_PROPERTY_MAP_DEFAULT;
		inline static std::array<EvalValue, 30> QUEEN_MOBILITY_MAP = QUEEN_MOBILITY_MAP_DEFAULT;
#endif

	};
}

#endif // __QUEEN_H