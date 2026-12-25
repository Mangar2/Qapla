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
 * Margin of the reverse futility pruning: how far the eval has to lie above beta for a node to be cut without a search.
 */

#pragma once

#include "searchdef.h"
#include "search-config.h"
#include "tunable.h"
#include "../basics/monotone-spline.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <vector>

namespace QaplaSearch {

	/**
	 * The margin over the remaining depth, a monotone spline through three points
	 */
	class ReverseFutilityCurve {
	public:
		// The pruning works below this depth. Not tuned: it bounds how deep a mate can be missed.
		static constexpr int32_t DEPTH_LIMIT = 18;
		static constexpr int32_t POINTS = 3;
		static constexpr std::array<int32_t, POINTS> DEPTH_POINTS = { 0, 4, DEPTH_LIMIT - 1 };

		explicit ReverseFutilityCurve(const std::array<int32_t, POINTS>& values) : _values(values) {
			std::vector<std::pair<int, double>> points;
			for (int32_t i = 0; i < POINTS; ++i) {
				points.push_back({ DEPTH_POINTS[i], static_cast<double>(values[i]) });
			}
			std::array<double, DEPTH_LIMIT> curve{};
			QaplaBasics::fillArrayMonotoneSpline(curve.data(), DEPTH_LIMIT, points);
			for (int32_t depth = 0; depth < DEPTH_LIMIT; ++depth) {
				_margin[depth] = static_cast<value_t>(std::lround(curve[depth]));
			}
		}

		value_t get(ply_t depth) const { return _margin[std::clamp<int32_t>(depth, 0, DEPTH_LIMIT - 1)]; }
		const std::array<int32_t, POINTS>& values() const { return _values; }

	private:
		std::array<int32_t, POINTS> _values;
		std::array<value_t, DEPTH_LIMIT> _margin{};
	};

	template <bool OPT>
	std::array<int32_t, ReverseFutilityCurve::POINTS> reverseFutilityValues() {
		return { tunable<OPT, "rfpDepth0", 64, 0, 400>(), tunable<OPT, "rfpDepth4", 474, 100, 900>(),
			tunable<OPT, "rfpDepth17", 923, 300, 1800>() };
	}

	inline const ReverseFutilityCurve REVERSE_FUTILITY_CURVE(reverseFutilityValues<false>());

	template <bool OPT>
	const ReverseFutilityCurve& reverseFutilityCurve() {
		if constexpr (!OPT) {
			return REVERSE_FUTILITY_CURVE;
		}
		else {
			// The values can be changed by UCI between searches. Every thread keeps its own curve and rebuilds it
			// when they changed.
			thread_local ReverseFutilityCurve curve(reverseFutilityValues<true>());
			const auto values = reverseFutilityValues<true>();
			if (values != curve.values()) curve = ReverseFutilityCurve(values);
			return curve;
		}
	}

	/**
	 * The margin for a node
	 * @param correction What the correction history changed at the static eval. The more it changed, the less the eval is
	 * to be trusted, whatever the direction.
	 */
	inline value_t reverseFutilityMargin(ply_t depth, bool isImproving, bool ttHit, value_t correction) {
		constexpr bool OPT = SearchConfig::optimizeReverseFutility;
		value_t margin = reverseFutilityCurve<OPT>().get(depth);
		if (isImproving) {
			margin -= tunable<OPT, "rfpImproving", 133, 0, 400>() + tunable<OPT, "rfpImprovingDepth", 15, -30, 60>() * depth;
		}
		if (!ttHit) {
			margin -= tunable<OPT, "rfpNoTTHitDepth", -1, -40, 60>() * (depth + 1);
		}
		margin += std::abs(correction) * tunable<OPT, "rfpCorrection", 349, -1024, 3072>() / 1024;
		return margin;
	}

}
