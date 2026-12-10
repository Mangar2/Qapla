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
 * @copyright Copyright (c) 2026 Volker Böhm
 * @Overview
 * The shape of the net and the numbers it is quantized with. Everything that has
 * to agree between the trainer and the engine is here and nowhere else.
 *
 *   features -> accumulator 256 per perspective -> 32 -> 32 -> 1
 *
 * or, in a net of the fourth format, 32 -> 2 x 32 (squared and clipped) -> 32 -> 1.
 *
 * Quantization. A real activation lies in [0,1] after the clipped relu and is
 * stored as an integer of scale QA, a real weight as one of scale QB, a real
 * bias as one of scale QA*QB. An affine layer therefore computes a sum of scale
 * QA*QB and shifts it right by log2(QB) to hand the next layer the scale QA it
 * expects.
 *
 * QA is 127 and not 255 on purpose: the activations stay inside a signed byte,
 * which is what the dot product instruction of the processor takes. The accuracy
 * that costs is a single step of the activation range.
 *
 * The accumulator cannot overflow its 16 bits: at most 32 pieces stand on the
 * board, and a weight of scale 127 that is twice the natural range is 254, so a
 * column sums to at most 32 * 254 = 8128.
 *
 * The value the last layer produces has the scale QA*QB. NET_VALUE_SCALE turns it
 * into the value unit of the engine, where a pawn is 80 to 95 - it is the number
 * the trainer scales its target with, and the one place where the two have to
 * mean the same thing.
 */

#pragma once

#include <algorithm>

#include <array>
#include <cstddef>
#include <cstdint>
#include <iosfwd>
#include <memory>
#include <string>

namespace QaplaNnue {

	/*
	 * The widths of the accumulator and of the first dense layer can be set at build time, for testing
	 * other shapes: EXTRA_DEFINES="-DQAPLA_USE_NNUE -DQAPLA_NNUE_ACCUMULATOR=512 -DQAPLA_NNUE_L1=16".
	 * The shape number of the net file follows from them, so a binary only accepts nets of its own
	 * shape. The accumulator has to be a multiple of 16 and the first layer of 4.
	 * The defaults are the shape of the embedded net: from 2.0.0-005 on a first layer of 16 (2.0.0-004
	 * and its nets had 32 - those nets need -DQAPLA_NNUE_L1=32).
	 */
#ifndef QAPLA_NNUE_ACCUMULATOR
#define QAPLA_NNUE_ACCUMULATOR 256
#endif
#ifndef QAPLA_NNUE_L1
#define QAPLA_NNUE_L1 16
#endif
	/*
	 * A build for nets of the mixture of experts (format QAPLANN5): EXTRA_DEFINES="-DQAPLA_USE_NNUE
	 * -DQAPLA_NNUE_MOE". Its accumulator is MOE_ROUTER values wider, so it reads those nets only - and
	 * a normal build refuses them; the shape number tells the two apart.
	 */
	/*
	 * A build for nets with experts in all three layers (format QAPLANN6): EXTRA_DEFINES="-DQAPLA_USE_NNUE
	 * -DQAPLA_NNUE_MOE_LAYERS" - the accumulator 3 x 16 values wider, the logits of the three choices.
	 */
#if defined(QAPLA_NNUE_MOE_LAYERS)
#define QAPLA_NNUE_ROUTER 48
#elif defined(QAPLA_NNUE_MOE)
#define QAPLA_NNUE_ROUTER 16
#else
#define QAPLA_NNUE_ROUTER 0
#endif

	enum architecture : uint32_t {
		SQUARE_COUNT = 64,
		/** Piece planes of a perspective: twelve pieces less the own king. */
		PIECE_PLANES = 11,
		/** Features of one perspective: own king square, plane, piece square. */
		FEATURE_COUNT = PIECE_PLANES * SQUARE_COUNT * SQUARE_COUNT,
		/** Pieces on a board, and with it the largest number of active features. */
		MAX_ACTIVE_FEATURES = 32,

		/** The accumulator values of a perspective that the first dense layer reads. */
		TRANSFORMED_SIZE = QAPLA_NNUE_ACCUMULATOR,
		/** The values behind them that only the router of a mixture of experts reads; none otherwise. */
		MOE_ROUTER = QAPLA_NNUE_ROUTER,
		ACCUMULATOR_SIZE = TRANSFORMED_SIZE + MOE_ROUTER,
		/** The first dense layer sees both perspectives. */
		L1_INPUT_SIZE = 2 * TRANSFORMED_SIZE,
		L1_SIZE = QAPLA_NNUE_L1,
		L2_SIZE = 32,
		/**
		 * The dense layers exist once per phase of the game, chosen by the number of pieces on
		 * the board - Stockfish's layer stacks. The accumulator is shared: what is on the board is
		 * learned once, how to judge it is learned per phase. Only the chosen stack is computed, so
		 * eight cost memory for eight small heads and no time at all.
		 */
		LAYER_STACKS = 8,
		/**
		 * A net of the third format has a piece-square part: every feature carries, besides its
		 * accumulator column, one value per bucket, chosen like the layer stack. The two
		 * perspectives' sums go straight to the output, (own - opponent) / 2 - Stockfish's psqt.
		 */
		PSQT_BUCKETS = LAYER_STACKS,
		/**
		 * A net of the fourth format activates every output of the first dense layer twice, as
		 * Stockfish does: min(x^2, 1) * 127/128 and clamp(x, 0, 1), the squares first. The second
		 * layer then reads twice as many inputs. The square keeps the sign out, so an output below
		 * zero, which the clipped relu turns into nothing, still tells the next layer how far below
		 * zero it lies.
		 */
		L2_INPUT_SIZE_SQR = 2 * L1_SIZE,
		/**
		 * The mixture of experts: the router (2 x MOE_ROUTER -> MOE_EXPERTS) picks MOE_TOP experts, each
		 * MOE_EXPERT_SIZE neurons of the first layer with its own columns of the second, which sums the
		 * chosen ones - 2 x 16 neurons computed, as many as with the stacks. No stacks, no psqt.
		 */
		MOE_EXPERTS = 16,
		MOE_EXPERT_SIZE = 16,
		MOE_TOP = 2,
		/** The router's weights are int16 of this scale, its bias int32 of QA times it. */
		MOE_ROUTER_SCALE = 1024,
		/**
		 * Experts in all three layers (format QAPLANN6): 16 a layer, the 3 x 16 logits straight from the
		 * accumulator (own plus opponent value). The better chosen expert's weight comes from a table over the
		 * difference of the two logits (scale QA), MOE_GATE_STEPS entries a logit unit, of scale MOE_GATE_SCALE.
		 */
		MOE_LAYER_EXPERTS = 16,
		MOE_LAYER_LOGITS = 3 * MOE_LAYER_EXPERTS,
		MOE_GATE_STEPS = 32,
		MOE_GATE_TABLE = 256,
		MOE_GATE_SCALE = 128,
		MOE_GATE_SHIFT = 7
	};

	/**
	 * The stack a position is judged by: 32 pieces give the last, the two kings alone the first.
	 * An empty board - which nnueeval is asked about before a position is set - gets the first as
	 * well: (0 - 1) / 4 in unsigned arithmetic is an index a billion entries past the end.
	 */
	constexpr uint32_t layerStackOf(uint32_t pieceCount) {
		return pieceCount == 0 ? 0 : std::min<uint32_t>((pieceCount - 1) / 4, LAYER_STACKS - 1);
	}

	enum quantization : int32_t {
		/** Scale of an activation, and with it its largest value. */
		QA = 127,
		/** Scale of a weight of a dense layer. */
		QB = 64,
		/** log2(QB), the shift that takes a layer's sum back to the scale QA. */
		QB_SHIFT = 6,
		/**
		 * Turns the output of the last layer into the value unit of the engine.
		 * Has to be the same number the trainer scales with.
		 */
		NET_VALUE_SCALE = 400
	};

	/** Alignment the vector instructions want. */
	inline constexpr size_t NNUE_ALIGNMENT = 64;

	/**
	 * The weights of the net. 23 MB, so it lives on the heap and is loaded once.
	 *
	 * The feature weights are stored feature by feature, the 256 values of one
	 * feature next to each other: a refresh adds whole columns, and that is the
	 * order in which it wants to read them.
	 */
	/** The dense layers after the accumulator: one of these per layer stack. */
	struct alignas(NNUE_ALIGNMENT) Head {
		std::array<int32_t, L1_SIZE> l1Bias{};
		std::array<int8_t, size_t(L1_SIZE)* size_t(L1_INPUT_SIZE)> l1Weight{};

		std::array<int32_t, L2_SIZE> l2Bias{};
		/**
		 * Room for the second layer of the fourth format, L2_INPUT_SIZE_SQR inputs a row. A net
		 * of the other formats uses the first L2_SIZE * L1_SIZE values only, L1_SIZE a row.
		 */
		std::array<int8_t, size_t(L2_SIZE)* size_t(L2_INPUT_SIZE_SQR)> l2Weight{};

		int32_t outputBias = 0;
		std::array<int8_t, L2_SIZE> outputWeight{};
	};

	/** The layers of a mixture-of-experts net, in the order of its file. */
	struct alignas(NNUE_ALIGNMENT) MoeLayers {
		std::array<int32_t, MOE_EXPERTS> routerBias{};
		/** Expert after expert, the 2 x 16 router values of both perspectives each (sized for a build with them). */
		std::array<int16_t, size_t(MOE_EXPERTS) * 32> routerWeight{};
		std::array<int32_t, size_t(MOE_EXPERTS)* MOE_EXPERT_SIZE> l1Bias{};
		/** Expert after expert, MOE_EXPERT_SIZE rows of L1_INPUT_SIZE each. */
		std::array<int8_t, size_t(MOE_EXPERTS)* MOE_EXPERT_SIZE* size_t(L1_INPUT_SIZE)> l1Weight{};
		std::array<int32_t, L2_SIZE> l2Bias{};
		/** Expert after expert, L2_SIZE rows of MOE_EXPERT_SIZE each. */
		std::array<int8_t, size_t(MOE_EXPERTS)* L2_SIZE* MOE_EXPERT_SIZE> l2Weight{};
		int32_t outputBias = 0;
		std::array<int8_t, L2_SIZE> outputWeight{};
	};

	/** The layers of a net with experts in all three layers, in the order of its file. */
	struct alignas(NNUE_ALIGNMENT) MoeLayerSet {
		std::array<int32_t, size_t(MOE_LAYER_EXPERTS)* MOE_EXPERT_SIZE> l1Bias{};
		/** Expert after expert, MOE_EXPERT_SIZE rows of L1_INPUT_SIZE each. */
		std::array<int8_t, size_t(MOE_LAYER_EXPERTS)* MOE_EXPERT_SIZE* size_t(L1_INPUT_SIZE)> l1Weight{};
		std::array<int32_t, size_t(MOE_LAYER_EXPERTS)* L2_SIZE> l2Bias{};
		/** Expert after expert, L2_SIZE rows of MOE_EXPERT_SIZE each. */
		std::array<int8_t, size_t(MOE_LAYER_EXPERTS)* L2_SIZE* MOE_EXPERT_SIZE> l2Weight{};
		std::array<int32_t, MOE_LAYER_EXPERTS> outputBias{};
		/** Expert after expert, one row of L2_SIZE. */
		std::array<int8_t, size_t(MOE_LAYER_EXPERTS)* L2_SIZE> outputWeight{};
	};

	struct alignas(NNUE_ALIGNMENT) Network {
		std::array<int16_t, ACCUMULATOR_SIZE> featureBias{};
		std::array<int16_t, size_t(FEATURE_COUNT)* size_t(ACCUMULATOR_SIZE)> featureWeight{};
		/**
		 * The piece-square values, PSQT_BUCKETS per feature, of the scale QA*QB of the output.
		 * Zero and unused in a net of the first two formats, which then evaluates exactly as before.
		 */
		std::array<int32_t, size_t(FEATURE_COUNT)* size_t(PSQT_BUCKETS)> psqtWeight{};
		bool hasPsqt = false;
		/** A net of the fourth format: the first layer's outputs activated twice, see L2_INPUT_SIZE_SQR. */
		bool hasSqr = false;
		/** A net of the fifth format, a mixture of experts: moe holds its layers, heads stay unused. */
		bool isMoe = false;
		MoeLayers moe{};
		/** A net of the sixth format, experts in all three layers: moeLayers holds them. */
		bool isMoeLayers = false;
		MoeLayerSet moeLayers{};

		std::array<Head, LAYER_STACKS> heads{};
	};

	/**
	 * The file a net is stored in: a magic, a number that describes the shape, and
	 * the arrays above in their order, little endian.
	 *
	 * The shape number is checked on loading. A net of a different shape is
	 * refused instead of read as noise, which is the one mistake that costs days.
	 */
	inline constexpr char NNUE_MAGIC[8] = { 'Q', 'A', 'P', 'L', 'A', 'N', 'N', '2' };

	/**
	 * The format before layer stacks: the same arrays with a single head. It is still read, and its
	 * one head is copied into every stack - a net of that kind then evaluates exactly as it did,
	 * which is what proves the stacks did not change the engine.
	 */
	inline constexpr char NNUE_MAGIC_SINGLE_HEAD[8] = { 'Q', 'A', 'P', 'L', 'A', 'N', 'N', '1' };

	/**
	 * The format with the piece-square part: as the stacked one, and the psqt weights between the
	 * feature weights and the heads.
	 */
	inline constexpr char NNUE_MAGIC_PSQT[8] = { 'Q', 'A', 'P', 'L', 'A', 'N', 'N', '3' };

	/**
	 * The format with the doubled activation of the first layer: as the stacked one, with a second
	 * layer of L2_INPUT_SIZE_SQR inputs a row. No piece-square part.
	 */
	inline constexpr char NNUE_MAGIC_SQR[8] = { 'Q', 'A', 'P', 'L', 'A', 'N', 'N', '4' };

	/** The mixture of experts, read by a build with QAPLA_NNUE_MOE only. */
	inline constexpr char NNUE_MAGIC_MOE[8] = { 'Q', 'A', 'P', 'L', 'A', 'N', 'N', '5' };

	/** Experts in all three layers, read by a build with QAPLA_NNUE_MOE_LAYERS only. */
	inline constexpr char NNUE_MAGIC_MOE_LAYERS[8] = { 'Q', 'A', 'P', 'L', 'A', 'N', 'N', '6' };

	constexpr uint32_t singleHeadArchitectureId() {
		return uint32_t(FEATURE_COUNT) * 31u + uint32_t(ACCUMULATOR_SIZE) * 7u
			+ uint32_t(L1_SIZE) * 3u + uint32_t(L2_SIZE) + uint32_t(QA) * 131u
			+ uint32_t(QB) * 17u;
	}

	constexpr uint32_t architectureId() {
		return singleHeadArchitectureId() + uint32_t(LAYER_STACKS) * 1009u;
	}

	constexpr uint32_t psqtArchitectureId() {
		return architectureId() + uint32_t(PSQT_BUCKETS) * 7919u;
	}

	/** As netfile.moe_architecture_id(): the single head number of the transformed size, plus the experts. */
	constexpr uint32_t moeArchitectureId() {
		return uint32_t(FEATURE_COUNT) * 31u + uint32_t(TRANSFORMED_SIZE) * 7u
			+ uint32_t(L1_SIZE) * 3u + uint32_t(L2_SIZE) + uint32_t(QA) * 131u
			+ uint32_t(QB) * 17u + uint32_t(MOE_ROUTER) * 7u + uint32_t(MOE_EXPERTS) * 7901u
			+ uint32_t(MOE_EXPERT_SIZE) * 3u + uint32_t(MOE_TOP) * 911u + uint32_t(MOE_ROUTER_SCALE);
	}

	/** As netfile.moe_layers_architecture_id(). */
	constexpr uint32_t moeLayersArchitectureId() {
		return uint32_t(FEATURE_COUNT) * 31u + uint32_t(TRANSFORMED_SIZE) * 7u
			+ uint32_t(L1_SIZE) * 3u + uint32_t(L2_SIZE) + uint32_t(QA) * 131u + uint32_t(QB) * 17u
			+ uint32_t(MOE_LAYER_LOGITS) * 7u + uint32_t(MOE_LAYER_EXPERTS) * 7901u
			+ uint32_t(MOE_GATE_STEPS) * 13u + uint32_t(MOE_GATE_SCALE) * 17u + 6u;
	}

	constexpr uint32_t sqrArchitectureId() {
		return architectureId() + uint32_t(L2_INPUT_SIZE_SQR) * 7907u;
	}

	/**
	 * Reads a net. Returns nothing if the file is missing, too short or of
	 * another shape, and says why on the console.
	 */
	std::unique_ptr<Network> readNetwork(const std::string& path);

	/** The same from a net held in memory - the one compiled into the engine; name is what errors call it. */
	std::unique_ptr<Network> readNetwork(const uint8_t* data, size_t size, const std::string& name);

	/** The same from an open stream. */
	std::unique_ptr<Network> readNetwork(std::istream& stream, const std::string& name);

	/**
	 * Writes a net, which is what the exporter of the trainer has to produce.
	 * Used by the tests to write one with known weights.
	 */
	bool writeNetwork(const std::string& path, const Network& network);

	/**
	 * Fills a net with pseudo random weights, so that the inference can be tested
	 * before a net has been trained.
	 */
	std::unique_ptr<Network> randomNetwork(uint64_t seed);
}
