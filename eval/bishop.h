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
 * Implements a static class to evaluate bishops 
 */

#ifndef __BISHOP_H
#define __BISHOP_H

#include "evalresults.h"
#include "eval-helper.h"

#include "../basics/types.h"
#include "../movegenerator/movegenerator.h"
#include "../basics/evalvalue.h"
#include "../basics/pst.h"
#include "../movegenerator/magics.h"
#include "array-generator.h"
#include "../basics/uci-parameter-provider.h"

#include <cstdint>

#ifdef PARAM_OPTIMIZE
#define PARAM_OPTIMIZE_BISHOP
#endif

using namespace QaplaBasics;
using namespace QaplaMoveGenerator;

namespace ChessEval {

	class Bishop {
	public:
		friend class BishopUciAccess;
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
			indexLookup["bMobility"] = std::vector<EvalValue>{ BISHOP_MOBILITY_MAP.begin(), BISHOP_MOBILITY_MAP.end()};
			indexLookup["bProperty"] = std::vector<EvalValue>{ BISHOP_PROPERTY_MAP.begin(), BISHOP_PROPERTY_MAP.end()};
			indexLookup["bPST"] = PST::getPSTLookup(BISHOP);
			return indexLookup;
		}
	private:

		/**
		 * Evaluates Bishops
		 */
		template<Piece COLOR, bool STORE_DETAILS>
		static EvalValue evalColor(const MoveGenerator& position, EvalResults& results, std::vector<PieceInfo>* details) {
			EvalValue value;
			bitBoard_t bishops = position.getPieceBB(BISHOP + COLOR);
			results.bishopAttack[COLOR] = 0;
			if (bishops == 0) {
				return 0;
			}

			uint32_t allBishopsIndex = hasDoubleBishop(bishops) * DOUBLE_BISHOP_INDEX;

			bitBoard_t passThroughBB = results.queensBB | position.getPieceBB(ROOK + opponentColor<COLOR>());
			bitBoard_t occupiedBB = position.getAllPiecesBB();
			bitBoard_t removeMask = (~position.getPiecesOfOneColorBB<COLOR>() | passThroughBB)
				& ~position.pawnAttack[opponentColor<COLOR>()];
			occupiedBB &= ~passThroughBB;

			while (bishops)
			{
				const Square bishopSquare = popLSB(bishops);
				const auto mobilityIndex = calcMobilityIndex<COLOR>(results, bishopSquare, occupiedBB, removeMask);
				const auto mobilityValue = EvalValue(BISHOP_MOBILITY_MAP[mobilityIndex]);
				//const auto mobilityValue = position.getEvalVersion() == 0 ? EvalValue(BISHOP_MOBILITY_MAP[mobilityIndex]) : CandidateTrainer::getCurrentCandidate().getWeightVector(1)[mobilityIndex];

				const auto propertyIndex = allBishopsIndex | (EvalHelper::isPinned(position.pinnedMask[COLOR], bishopSquare) * PINNED_INDEX);
				const auto propertyValue = EvalValue(BISHOP_PROPERTY_MAP[propertyIndex]);
				//const auto propertyValue = position.getEvalVersion() == 0 ? EvalValue(BISHOP_PROPERTY_MAP[propertyIndex]) : CandidateTrainer::getCurrentCandidate().getWeightVector(0)[propertyIndex];

				const auto totalValue = mobilityValue + propertyValue;
				value += totalValue;

				if constexpr (STORE_DETAILS) {
					const auto materialValue = position.getPieceValue(BISHOP + COLOR);
					const auto pstValue = PST::getValue(bishopSquare, BISHOP + COLOR);
					const auto mobility = COLOR == WHITE ? mobilityValue : -mobilityValue;
					const auto property = COLOR == WHITE ? propertyValue : -propertyValue;
					IndexVector indexVector{ 
						{ "bMobility", mobilityIndex, COLOR }, 
						{ "bPST", uint32_t(switchSideToWhite<COLOR>(bishopSquare)), COLOR },
						{ "material", BISHOP, COLOR } };
					if (propertyIndex) {
						indexVector.push_back({ "bProperty", propertyIndex, COLOR });
					}
					const auto value = materialValue + pstValue + mobility + property;
					details->push_back({ BISHOP + COLOR, bishopSquare, indexVector, BISHOP_PROPERTY_INFO[propertyIndex], value });
				}
				
			}

			return value;
		}

		/**
		 * Checks, if we have at least two bishops on different colored fields
		 */
		static bool hasDoubleBishop(bitBoard_t bishops) {
			return ((bishops & WHITE_FIELDS) != 0 && (bishops & (~WHITE_FIELDS)) != 0);
		}

		/**
		 * Calculates the mobility of a bishop
		 */
		template<Piece COLOR>
		static inline uint32_t calcMobilityIndex(EvalResults& results, Square square, bitBoard_t occupiedBB, bitBoard_t removeBB)
		{
			const bitBoard_t attackBB = Magics::genBishopAttackMask(square, occupiedBB);
			return results.addPieceAttack<COLOR>(results.bishopAttack, attackBB, removeBB);
		}

		/**
		 * Bitmap to white fields, to check if bishops are on opposit colors
		 */
		static const bitBoard_t WHITE_FIELDS = 0x55AA55AA55AA55AA;

		static const uint32_t BISHOP_PROPERTY_SIZE = 4;
		static const uint32_t DOUBLE_BISHOP_INDEX = 1;
		static const uint32_t PINNED_INDEX = 2;

		/**
		 * Additional value for two bishops on different colors
		 */
		static constexpr value_t _doubleBishop[2] = { 26, 14 };
		static constexpr value_t _pinned[2] = { -10,  -0 };

		static inline std::string BISHOP_PROPERTY_INFO[BISHOP_PROPERTY_SIZE] = {
			"", "<par>", "<pin>", "<pin><par>"
		};

		static constexpr std::array<EvalValue, BISHOP_PROPERTY_SIZE> BISHOP_PROPERTY_MAP_DEFAULT = { {
			{   0,    0}, { 24,  20}, {-32,   -26}, {  -2,   -2}
		} };
		
		static constexpr std::array<EvalValue, 15> BISHOP_MOBILITY_MAP_DEFAULT = { {
			// endgame of 0..3 squares: Spike's cramped penalty plus linear mobility (plan/eval-to-try.md)
			// SPRT 0.5.0-039 against 038 at 2+0.004 (M4): H1 accepted, bounds -2/+3, 17915 games
			// 0.5.0-043: half of Spike's values (rounded away from zero), tested against the full values of 039
			// SPRT 0.5.0-043 against 039 at 2+0.004 (M4): H1 accepted, bounds -2/+3, 25943 games
			// closing run 0.5.0-043 against 038 at 2+0.004 (M4): undecided, bounds 0/+5, 20000 games
			// 0.5.0-052: three quarters of Spike's values (rounded to the nearest), tested against 038
			// SPRT 0.5.0-052 against 038 at 2+0.004 (M4): H1 accepted, bounds -2/+3, 24652 games
			// 0.5.0-137: the tuner run D had weakened the endgame values of 0..3 squares; restored to those of 052
			// without an SPRT (Volker 2026-12-12): rare positions, too small an effect to measure, important where they occur
			{ -28, -72 }, { -14, -36 }, { -4, -17 }, { 2, -8 }, {  8, 8 }, { 12, 12 }, { 14, 16 }, { 16, 20 },
			{ 19, 22 }, { 21, 22 }, { 24, 22 }, { 24, 24 }, { 24, 26 }, { 24, 27 }, { 25, 25 }
		} };

#ifndef PARAM_OPTIMIZE_BISHOP
		static constexpr std::array<EvalValue, BISHOP_PROPERTY_SIZE> BISHOP_PROPERTY_MAP = BISHOP_PROPERTY_MAP_DEFAULT;
		static constexpr std::array<EvalValue, 15> BISHOP_MOBILITY_MAP = BISHOP_MOBILITY_MAP_DEFAULT;
#else
		inline static std::array<EvalValue, BISHOP_PROPERTY_SIZE> BISHOP_PROPERTY_MAP = BISHOP_PROPERTY_MAP_DEFAULT;
		inline static std::array<EvalValue, 15> BISHOP_MOBILITY_MAP = BISHOP_MOBILITY_MAP_DEFAULT;
#endif

	};

}


#endif

