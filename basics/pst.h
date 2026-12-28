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
			{ {     0,   0 }, {  8,  2 }, {   3,  3 }, {   0,   0 }, {  -2,  3 }, {  13,  4 }, {   15,  2 }, {    0,  -4 } },
			{ {   -5,  -5 }, {  -6,  -3 }, {   0,  -5 }, {  3,  -3 }, {  0,  -1 }, {   3,   0 }, {  -1,  -4 }, {   -8,  -8 } },
			{ {  -6,  -1 }, {  -2,   0 }, {  11,  -3 }, { 21,   -9 }, { 22,  -6 }, {  13,  -3 }, {  -3,  2 }, {  -9,  -3 } },
			{ {   0,  2 }, {  9,  2 }, {  12,  -4 }, { 26,  -5 }, { 22,  -4 }, {  22,  -2 }, {   7,  2 }, {  -1,   0 } },
			{ {   3,  6 }, {  14,  7 }, {  12,  6 }, {  23,  4 }, {  19,  5 }, {  23,  6 }, {   12,  11 }, {   7,  -3 } },
			{ {   22,  -10 }, {  8,  17 }, {  2,  16 }, {  9,  16 }, {  6,  11 }, {  -3,  26 }, {   -14,  17 }, {   -3,  -7 } },
			{ {   0,  0 }, {  0,  0 }, {  0,  0 }, {  0,  0 }, {  0,  0 }, {  0,  0 }, {   0,  0 }, {   0,  0 } }
		};

		// 0 => 48,9%; 700EG=>49,7%; 700MG=>47,7%; 
		constexpr static value_t KNIGHT_PST[][int(File::COUNT) / 2][2] = {
			{ { -59, -53 }, { -25, -26 }, { -21, -21 }, { -15, -12 } },
			{ { -19, -42 }, { -13, -20 }, {  -6, -15 }, {   1,    -3 } },
			{ { -21, -24 }, {  -1,  -9 }, {   1,   -2 }, {   8,   10 } },
			{ {  -3,  -8 }, {   2,   4 }, {   12,   14 }, {  12,  22 } },
			{ {   8, -11 }, {   2,   7 }, {  15,   14 }, {  15,  21 } },
			{ {  -4, -19 }, {   22,  -7 }, {  14,   10 }, {  29,  17 } },
			{ { -23, -32 }, {  -10, -10 }, {   13, -12 }, {   11,   11 } },
			{ { -103, -65 }, { -27, -31 }, { -27, -15 }, {  -8,  -3 } }
		};

		// 0 => 47,6%; 700EG => 49,9%; 700MG => 49,8%
		constexpr static value_t BISHOP_PST[][int(File::COUNT) / 2][2] = {
			{ { -21, -16 }, {  -3, -28 }, { -11, -16 }, { -14, -14 } },
			{ {  -6, -21 }, {   8,  -17 }, {  2,  -11 }, {   -4,   -6 } },
			{ {   -4, -12 }, {  6,   -6 }, {  0,    0 }, {   3,   4 } },
			{ {  -5,  -8 }, {  -2,   -1 }, {  1,   5 }, {  17,   7 } },
			{ {  -10,  -3 }, {  -1,   7 }, {  9,   3 }, {  20,   10 } },
			{ {  -11,  -3 }, {   7,   3 }, {  6,   8 }, {   13,   5 } },
			{ { -26, -12 }, { -4,   5 }, {  -6,   5 }, {   -7,   6 } },
			{ { -23, -11 }, { -11,  -6 }, { -20,  -5 }, { -21,   0 } }
		};

		// 0 => 47,5%; REG700 =>50%
		constexpr static value_t ROOK_PST[][int(File::COUNT) / 2][2] = {
			{ {  -8, -12 }, {  -9, -11 }, {  -3, -16 }, { -1, -17 } },
			{ { -21, -14 }, {  -10, -12 }, {   -7,  -10 }, {   -4,   -9 } },
			{ { -13, -4 }, {   -7, -5 }, {     0,   0 }, {   -5,  -5 } },
			{ { -11,  9 }, {  -11,  11 }, {    -6,  9 }, {   -4,  5 } },
			{ {  -1, 16 }, {   1,  20 }, {   8,  17 }, {  7,  14 } },
			{ {   4,  20 }, {   18,  19 }, {   15,  18 }, {  20,  16 } },
			{ {   9,  7 }, {   -1,  13 }, {   18,  9 }, {  22,  7 } },
			{ {  23,  6 }, {   10,  19 }, {   8,  18 }, {  12,  20 } },
		};

		// Set to zero => 49,5% (MG, EG) MG700=>49,6%; EG700=>49,25%
		constexpr static value_t QUEEN_PST[][int(File::COUNT) / 2][2] = {
			{ { -3, -31 }, { -6, -33 }, { -4, -36 }, { 8, -37 } },
			{ { -3, -26 }, { 3, -28 }, { 12, -31 }, { 10,   -17 } },
			{ { 0, -13 }, { 9,  -9 }, { 8,  -4 }, { 6,    0 } },
			{ { 0,  -10 }, { 1,   10 }, { 3,   15 }, { 4,  20 } },
			{ { -2,   7 }, { -2,   14 }, { 2,   21 }, { -11,  33 } },
			{ { -1,  -2 }, { 14,   4 }, { 8,   9 }, {  8,   15 } },
			{ { 2,  -6 }, { 2,   0 }, { 8,   8 }, { 7,  13 } },
			{ { 1, -31 }, { 5, -24 }, { 6, -15 }, { 11, -10 } },
		};

		// 0 => 42,1%, EG 0: 46,7%, MG 300: 49,7%, EG 300: 48,0%; EG700 = 51,5%; MG700=>49,9%
		constexpr static value_t KING_PST[][int(File::COUNT) / 2][2] = {
            { {  36,   3 }, {  59,   5 }, {  38,   14 }, {  21,   14 } },
            { {  45,   15 }, {  46,  26 }, {  32,  35 }, {  17,  37 } },
            { {  27,  19 }, {  43,  34 }, {  32,  46 }, {  26,  48 } },
            { {  24,  26 }, {  38,  47 }, {  31,  56 }, {  21,  59 } },
            { {  19,  35 }, {  31,  55 }, {  20,  67 }, {   12,  67 } },
            { {  13,  28 }, {  18,  61 }, {  16,  72 }, {   6,  72 } },
            { {   3,    0 }, {   9,  41 }, {   6,  57 }, {   2,  49 } },
            { {   0,     0 }, {   -1,   -5 }, {   1,   14 }, {   0,   12 } }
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


