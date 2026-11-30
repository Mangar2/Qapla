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
 * Monotone cubic interpolation (Fritsch-Carlson) of a curve through points, one value per index. Used by the
 * search for its tables (LmrBaseTable); it belongs to no evaluation.
 */

#pragma once

#include <cstddef>
#include <utility>
#include <vector>

namespace QaplaBasics {

	/**
	 * Fills an array by monotone cubic interpolation (Fritsch-Carlson) through the given points. Unlike
	 * fillArrayBSpline it never overshoots: between two points the curve stays between their values, so monotone
	 * points give a monotone curve. Before the first point the first value, after the last point the last value.
	 * @param points index/value pairs, at least one, sorted by index, no index twice
	 */
	void fillArrayMonotoneSpline(
		double* result,
		size_t size,
		const std::vector<std::pair<int, double>>& points);

}
