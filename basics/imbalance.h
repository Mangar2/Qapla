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
 * Incremental Stockfish-like imbalance term (without bishop pair), with one coefficient table for the midgame and
 * one for the endgame, mixed by the game phase like every other term
 */

#pragma once

#include <array>

#include "../basics/types.h"
#include "../basics/evalvalue.h"
#include "../basics/piecesignature.h"
#include "uci-parameter-provider.h"

#ifdef PARAM_OPTIMIZE
#define PARAM_OPTIMIZE_IMBALANCE
#endif

using namespace QaplaBasics;

namespace ChessEval {

	class Imbalance {
	public:
		friend class ImbalanceUciAccess;

		static UciParameterProvider& getUciAccess();

		Imbalance() {
			clear();
		}

		inline void clear() {
			_imbalance = 0;
			_imbalanceEg = 0;
			_whiteSignature = 0;
			_blackSignature = 0;
		}

		inline void addPiece(Piece piece, const PieceSignature& pieceSignature) {
			updateByDelta<true>(piece, pieceSignature);
		}

		inline void removePiece(Piece piece, const PieceSignature& pieceSignature) {
			updateByDelta<false>(piece, pieceSignature);
		}

		inline EvalValue getValue() const {
			return EvalValue(_imbalance / 16, _imbalanceEg / 16);
		}

		/**
		 * Everything this class maintains move by move. It is not only the accumulator:
		 * the two signatures are a cached copy of the piece signature of the last update
		 * and both the delta and the early exit of updateByDelta depend on them. Restoring
		 * the accumulator alone leaves the next update computing from a stale signature.
		 *
		 * The members mirror clear(), which is the definition of what is incremental here.
		 */
		struct State {
			value_t          imbalance;
			value_t          imbalanceEg;
			pieceSignature_t whiteSignature;
			pieceSignature_t blackSignature;

			bool operator==(const State& other) const = default;
		};

		inline State getState() const {
			return { _imbalance, _imbalanceEg, _whiteSignature, _blackSignature };
		}

		inline void setState(const State& state) {
			_imbalance = state.imbalance;
			_imbalanceEg = state.imbalanceEg;
			_whiteSignature = state.whiteSignature;
			_blackSignature = state.blackSignature;
		}

	private:
		static constexpr uint32_t PIECE_KIND_COUNT = 5;

		using SignatureLookup = std::array<value_t, PieceSignature::SIG_SIZE_PER_SIDE>;
		using LookupPerSource = std::array<SignatureLookup, PIECE_KIND_COUNT>;
		using LookupMatrix = std::array<LookupPerSource, PIECE_KIND_COUNT>;

		using CoeffRow = std::array<value_t, PIECE_KIND_COUNT>;
		using CoeffMatrix = std::array<CoeffRow, PIECE_KIND_COUNT>;
		using DeltaLookup = std::array<SignatureLookup, PIECE_KIND_COUNT>;

		template<bool ADD>
		inline void updateByDelta(Piece piece, const PieceSignature& pieceSignature) {
			const Piece pieceType = getPieceType(piece);
			if (pieceType == KING || pieceType == NO_PIECE) {
				_whiteSignature = pieceSignature.getSignature<WHITE>();
				_blackSignature = pieceSignature.getSignature<BLACK>();
				return;
			}

			const uint32_t pieceIndex = pieceToIndex(pieceType);
			const pieceSignature_t whiteSignature = pieceSignature.getSignature<WHITE>();
			const pieceSignature_t blackSignature = pieceSignature.getSignature<BLACK>();

			if (whiteSignature == _whiteSignature && blackSignature == _blackSignature) {
				return;
			}

			const Piece color = getPieceColor(piece);
			const pieceSignature_t ownSignature = color == WHITE
				? (ADD ? _whiteSignature : whiteSignature)
				: (ADD ? _blackSignature : blackSignature);
			const pieceSignature_t oppSignature = color == WHITE
				? (ADD ? _blackSignature : blackSignature)
				: (ADD ? _whiteSignature : whiteSignature);

			value_t delta = OWN_ADD_LOOKUP[pieceIndex][ownSignature]
				+ OPP_ADD_LOOKUP[pieceIndex][oppSignature];
			value_t deltaEg = OWN_ADD_LOOKUP_EG[pieceIndex][ownSignature]
				+ OPP_ADD_LOOKUP_EG[pieceIndex][oppSignature];

			if constexpr (!ADD) {
				delta = -delta;
				deltaEg = -deltaEg;
			}
			if (color == BLACK) {
				delta = -delta;
				deltaEg = -deltaEg;
			}

			_imbalance += delta;
			_imbalanceEg += deltaEg;

			_whiteSignature = whiteSignature;
			_blackSignature = blackSignature;
		}

		static value_t getPieceCount(pieceSignature_t signature, uint32_t kind);
		static value_t computeValueFromBoard(const std::array<Piece, BOARD_SIZE>& board);
		static uint32_t pieceToIndex(Piece pieceType);
		static DeltaLookup generateOwnAddLookup(const CoeffMatrix& coeff);
		static DeltaLookup generateOppAddLookup(const CoeffMatrix& coeff);

	#ifdef PARAM_OPTIMIZE_IMBALANCE
		static void rebuildLookups();
	#endif

		// PP, PN, PB, PR, PQ, NP, NN, NB, NR, NQ, BP, BN, BB, BR, BQ, RP, RN, RB, RR, RQ, QP, QN, QB, QR, QQ
		static constexpr CoeffMatrix OWN_COEFF_DEFAULT = {{
			{{ 15, 0, 0, 0, 0 }},
			{{ 86, -13, 0, 0, 0 }},
			{{ 9, 40, 14, 0, 0 }},
			{{ 60, 42, 83, 16, 0 }},
			{{ 2, -36, -23, -46, 80 }}
		}};

		// Opponent diagonal entries (PP, NN, BB, RR, QQ) are set to 0 intentionally.
		// In the white-minus-black formulation their contributions cancel out,
		// so exposing/tuning them has no effect.
		static constexpr CoeffMatrix OPP_COEFF_DEFAULT = {{
			{{ 0, 0, 0, 0, 0 }},
			{{ 23, 0, 0, 0, 0 }},
			{{ 51, 5, 0, 0, 0 }},
			{{ -18, -18, -47, 0, 0 }},
			{{ 106, 27, -4, 21, 0 }}
		}};

		// The endgame tables differ from the midgame ones in the pawn coefficients of knight, bishop and rook
		// (Volker 2026-12-02: in the endgame the side with pawns for a minor piece was rated too high, see
		// test/eval-weakness/piece-vs-pawns.py)
		// SPRT 0.5.0-097 against 096 at 13.5+0.07 (Studio, tournament depth): H1 accepted, bounds -2/+3, 5776 games
		// Knight, bishop and rook against each other in the endgame (own BN/RN/RB, opponent BN/RN/RB) retuned in 0.5.0-102
		// SPRT 0.5.0-102 against release0.5 89cd626 at 5+0.01 (Studio): no H1 - ended at 19187 of 20000 games, LLR -1.29, bounds -2/+3
		static constexpr CoeffMatrix OWN_COEFF_EG_DEFAULT = {{
			{{ 15, 0, 0, 0, 0 }},
			{{ 125, -13, 0, 0, 0 }},
			{{ 53, -229, 14, 0, 0 }},
			{{ 28, -113, 270, 16, 0 }},
			{{ 2, -36, -23, -46, 80 }}
		}};
		static constexpr CoeffMatrix OPP_COEFF_EG_DEFAULT = {{
			{{ 0, 0, 0, 0, 0 }},
			{{ 82, 0, 0, 0, 0 }},
			{{ 126, -114, 0, 0, 0 }},
			{{ 176, -339, -181, 0, 0 }},
			{{ 106, 27, -4, 21, 0 }}
		}};

	#ifdef PARAM_OPTIMIZE_IMBALANCE
		inline static CoeffMatrix OWN_COEFF = OWN_COEFF_DEFAULT;
		inline static CoeffMatrix OPP_COEFF = OPP_COEFF_DEFAULT;
		inline static CoeffMatrix OWN_COEFF_EG = OWN_COEFF_EG_DEFAULT;
		inline static CoeffMatrix OPP_COEFF_EG = OPP_COEFF_EG_DEFAULT;
		inline static DeltaLookup OWN_ADD_LOOKUP = generateOwnAddLookup(OWN_COEFF);
		inline static DeltaLookup OPP_ADD_LOOKUP = generateOppAddLookup(OPP_COEFF);
		inline static DeltaLookup OWN_ADD_LOOKUP_EG = generateOwnAddLookup(OWN_COEFF_EG);
		inline static DeltaLookup OPP_ADD_LOOKUP_EG = generateOppAddLookup(OPP_COEFF_EG);
	#else
		inline static const CoeffMatrix OWN_COEFF = OWN_COEFF_DEFAULT;
		inline static const CoeffMatrix OPP_COEFF = OPP_COEFF_DEFAULT;
		inline static const DeltaLookup OWN_ADD_LOOKUP = generateOwnAddLookup(OWN_COEFF_DEFAULT);
		inline static const DeltaLookup OPP_ADD_LOOKUP = generateOppAddLookup(OPP_COEFF_DEFAULT);
		inline static const DeltaLookup OWN_ADD_LOOKUP_EG = generateOwnAddLookup(OWN_COEFF_EG_DEFAULT);
		inline static const DeltaLookup OPP_ADD_LOOKUP_EG = generateOppAddLookup(OPP_COEFF_EG_DEFAULT);
	#endif

		value_t _imbalance;
		value_t _imbalanceEg;
		pieceSignature_t _whiteSignature;
		pieceSignature_t _blackSignature;
	};
}
