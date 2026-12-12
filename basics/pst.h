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
 * Implements piece square table for static evaluation for the piece placement
 */

#pragma once

#include <vector>
#include "../basics/types.h"
#include "../basics/evalvalue.h"
#include "uci-parameter-provider.h"

#ifdef PARAM_OPTIMIZE
//#define PARAM_OPTIMIZE_PST
#endif

namespace QaplaBasics {

	class PST
	{
	public:
		// Forward declaration of UCI parameter handler
		class UciAccess;

		/**
		 * Get UCI parameter access interface
		 * @return Reference to UCI parameter provider
		 */
		static QaplaBasics::UciParameterProvider& getUciAccess() noexcept;

#ifdef PARAM_OPTIMIZE_PST
		// Default values for UCI parameters (normalized: 500 keeps values unchanged)
		// Midgame scales
		static constexpr int32_t DEFAULT_PST_PAWN_MG   = 500;
		static constexpr int32_t DEFAULT_PST_KNIGHT_MG = 500;
		static constexpr int32_t DEFAULT_PST_BISHOP_MG = 500;
		static constexpr int32_t DEFAULT_PST_ROOK_MG   = 500;
		static constexpr int32_t DEFAULT_PST_QUEEN_MG  = 500;
		static constexpr int32_t DEFAULT_PST_KING_MG   = 500;
		// Endgame scales
		static constexpr int32_t DEFAULT_PST_PAWN_EG   = 500;
		static constexpr int32_t DEFAULT_PST_KNIGHT_EG = 500;
		static constexpr int32_t DEFAULT_PST_BISHOP_EG = 500;
		static constexpr int32_t DEFAULT_PST_ROOK_EG   = 500;
		static constexpr int32_t DEFAULT_PST_QUEEN_EG  = 500;
		static constexpr int32_t DEFAULT_PST_KING_EG   = 500;

		// Current scales (UCI-configurable) - Midgame
		inline static int32_t _pawnMg   = DEFAULT_PST_PAWN_MG;
		inline static int32_t _knightMg = DEFAULT_PST_KNIGHT_MG;
		inline static int32_t _bishopMg = DEFAULT_PST_BISHOP_MG;
		inline static int32_t _rookMg   = DEFAULT_PST_ROOK_MG;
		inline static int32_t _queenMg  = DEFAULT_PST_QUEEN_MG;
		inline static int32_t _kingMg   = DEFAULT_PST_KING_MG;
		// Current scales (UCI-configurable) - Endgame
		inline static int32_t _pawnEg   = DEFAULT_PST_PAWN_EG;
		inline static int32_t _knightEg = DEFAULT_PST_KNIGHT_EG;
		inline static int32_t _bishopEg = DEFAULT_PST_BISHOP_EG;
		inline static int32_t _rookEg   = DEFAULT_PST_ROOK_EG;
		inline static int32_t _queenEg  = DEFAULT_PST_QUEEN_EG;
		inline static int32_t _kingEg   = DEFAULT_PST_KING_EG;
#endif

		/**
		 * Gets a value from the piece square tables
		 */
		[[nodiscard]] static EvalValue getValue(Square square, Piece piece) noexcept { return _pst[piece][square]; }
		
		[[nodiscard]] static std::vector<EvalValue> getPSTLookup(Piece piece) noexcept { return std::vector<EvalValue>(_pst[piece], _pst[piece] + BOARD_SIZE); }



	private:

		// Type definition for PST array
		using PSTArray = EvalValue[PIECE_AMOUNT][BOARD_SIZE];

		/**
		 * Generate PST array
		 */
		static void generatePST() noexcept;

		/**
		 * Initializes the piece square table
		 */
		static struct InitStatics {
			InitStatics() noexcept;
		} _staticConstructor;

		static PSTArray _pst;



		// 0 => 48,9%; EG700=>49,74%; PMG700=>49,2%
		constexpr static value_t PAWN_PST[][int(File::COUNT)][2] = {
			{ {   0,  0 }, {  0,  0 }, {  0,  0 }, {  0,  0 }, {  0,  0 }, {  0,  0 }, {   0,  0 }, {   0,  0 } },
			{ {   -12,  -1 }, {  0,  1 }, {  -5,  2 }, {  -8,  -1 }, {  -9,  2 }, {  6,  4 }, {   8,  1 }, {   -7,  -5 } },
			{ {  -15,  -5 }, { -13,  -4 }, {  -7,  -6 }, { -4,  -4 }, { -7,  -2 }, {  -4,  -2 }, {  -8,  -5 }, {  -15,  -9 } },
			{ { -16,  -1 }, { -10,  -1 }, {  4,  -4 }, { 14,  -10 }, { 15,  -7 }, {  6,  -4 }, {  -9,  1 }, { -16,  -4 } },
			{ { -10,  1 }, {  1,  1 }, {  5,  -5 }, { 19,  -6 }, { 16,  -4 }, {  15,  -3 }, {   1,  1 }, {  -8,  -1 } },
			{ {  -4,  5 }, {  9,  6 }, {  7,  5 }, {  19,  2 }, {  15,  3 }, {  19,  5 }, {   9,  10 }, {   2,  -4 } },
			{ {   20,  -9 }, {  7,  17 }, {  1,  15 }, {  8,  16 }, {  6,  11 }, {  -3,  26 }, {   -14,  18 }, {   -4,  -5 } },
			{ {   0,  0 }, {  0,  0 }, {  0,  0 }, {  0,  0 }, {  0,  0 }, {  0,  0 }, {   0,  0 }, {   0,  0 } }
		};

		// 0 => 48,9%; 700EG=>49,7%; 700MG=>47,7%; 
		constexpr static value_t KNIGHT_PST[][int(File::COUNT) / 2][2] = {
			{ { -59, -54 }, { -27, -31 }, { -23, -25 }, { -17, -16 } },
			{ { -20, -45 }, { -15, -24 }, {  -7, -20 }, {   1,   -10 } },
			{ { -22, -29 }, {  -2, -15 }, {   1,  -14 }, {   7,   4 } },
			{ {  -4, -12 }, {   2,   0 }, {   12,   9 }, {  12,  17 } },
			{ {   8, -15 }, {   3,   2 }, {  15,   10 }, {  16,  18 } },
			{ {  -4, -23 }, {   23, -11 }, {  15,   6 }, {  30,  13 } },
			{ { -23, -35 }, {  -11, -14 }, {   14, -17 }, {   12,   7 } },
			{ { -104, -66 }, { -28, -33 }, { -27, -18 }, {  -8,  -6 } }
		};

		// 0 => 47,6%; 700EG => 49,9%; 700MG => 49,8%
		constexpr static value_t BISHOP_PST[][int(File::COUNT) / 2][2] = {
			{ { -18, -16 }, {  0, -28 }, { -8, -17 }, { -11, -14 } },
			{ {  -4, -21 }, {  11,  -18 }, {  6,  -12 }, {   0,   -7 } },
			{ {   0, -13 }, { 10,   -6 }, {  7,   -2 }, {   6,   3 } },
			{ {  -1,  -8 }, {  1,   -2 }, {  5,   5 }, {  21,   7 } },
			{ {  -6,  -4 }, {  3,   6 }, { 14,   3 }, {  25,   10 } },
			{ {  -7,  -4 }, {  11,   3 }, {  9,   8 }, {   17,   5 } },
			{ { -23, -12 }, { -2,   5 }, {  -3,   5 }, {   -5,   6 } },
			{ { -21, -11 }, { -11,  -6 }, { -19,  -5 }, { -20,   0 } }
		};

		// 0 => 47,5%; REG700 =>50%
		constexpr static value_t ROOK_PST[][int(File::COUNT) / 2][2] = {
			{ { -14, -16 }, { -16, -14 }, {  -9, -18 }, { -7, -20 } },
			{ { -28, -17 }, {  -16, -14 }, {  -13,  -13 }, {  -10,  -12 } },
			{ { -19, -7 }, {  -13, -8 }, {   -15,  -5 }, {  -11,  -8 } },
			{ { -18,  7 }, {  -16,  8 }, {   -11,  7 }, {  -10,  3 } },
			{ {  -6, 14 }, {  -4,  17 }, {   4,  15 }, {  2,  11 } },
			{ {  -1,  17 }, {   14,  16 }, {   12,  15 }, {  17,  14 } },
			{ {   8,  6 }, {   -3,  11 }, {   17,  8 }, {  21,  6 } },
			{ {  19,  3 }, {   7,  16 }, {   6,  16 }, {  10,  18 } },
		};

		// Set to zero => 49,5% (MG, EG) MG700=>49,6%; EG700=>49,25%
		constexpr static value_t QUEEN_PST[][int(File::COUNT) / 2][2] = {
			{ { -3, -32 }, { -6, -34 }, { -4, -37 }, { 8, -38 } },
			{ { -4, -27 }, { 3, -28 }, { 12, -32 }, { 10,   -19 } },
			{ { 0, -14 }, { 9, -10 }, { 8,  -5 }, { 6,   -2 } },
			{ { 1,  -2 }, { 2,   9 }, { 3,   14 }, { 4,  19 } },
			{ { -1,   6 }, { -1,   13 }, { 4,   20 }, { -9,  31 } },
			{ { 1,  -3 }, { 16,   3 }, { 9,   9 }, { 10,   14 } },
			{ { 3,  -8 }, { 2,  -1 }, { 9,   7 }, { 8,  12 } },
			{ { 0, -33 }, { 5, -25 }, { 7, -16 }, { 11, -11 } },
		};

		// 0 => 42,1%, EG 0: 46,7%, MG 300: 49,7%, EG 300: 48,0%; EG700 = 51,5%; MG700=>49,9%
		constexpr static value_t KING_PST[][int(File::COUNT) / 2][2] = {
            { {  39,   2 }, {  62,   4 }, {  41,   12 }, {  24,   12 } },
            { {  46,   13 }, {  47,  24 }, {  31,  33 }, {  16,  35 } },
            { {  26,  17 }, {  42,  32 }, {  29,  43 }, {  23,  46 } },
            { {  23,  24 }, {  37,  45 }, {  29,  54 }, {  19,  57 } },
            { {  19,  33 }, {  31,  53 }, {  20,  65 }, {   12,  65 } },
            { {  13,  26 }, {  18,  59 }, {  15,  70 }, {   6,  70 } },
            { {   3,   -1 }, {  10,  39 }, {   6,  55 }, {   2,  47 } },
            { {   0,   -51 }, {   -1,   -6 }, {   1,   13 }, {   0,   11 } }
		};

	};

	/**
	 * UCI parameter access implementation for PST scales
	 */
	class PST::UciAccess : public QaplaBasics::UciParameterProvider {
	public:
		std::vector<QaplaBasics::UciParam> getUciParameters() const override;
		bool setUciParameter(const std::string& name, int32_t value) override;
	};
}


