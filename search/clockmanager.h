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
 * Implements a manager for computing time of a chess search
 */

#ifndef _CLOCKMANAGER_H
#define _CLOCKMANAGER_H

#include <atomic>
#include <algorithm>
#include <cmath>
#include <limits>
#include <sys/timeb.h>
#include "../interface/clocksetting.h"
#include "searchstate.h"
#include "search-config.h"
#include "tunable.h"

using namespace std;
using namespace QaplaInterface;

namespace QaplaSearch {

	class ClockManager {
	public:
		ClockManager() {
			_verbose = false;
			_startTime = 0;
		}

		/**
		 * Computes the time spent so far
		 */
		int64_t computeTimeSpentInMilliseconds() const {
			int64_t systemTime = getSystemTimeInMilliseconds();
			return systemTime - _startTime;
		}

		/**
		 * Sets the current time as start time
		 */
		void setStartTime() {
			_startTime = getSystemTimeInMilliseconds();
		}

		/**
		 * Starts calculation of next move
		 * @param movesToGo amount of moves to play in the time provided by clockSetting
		 * @param clockSetting the time available to play the chess game
		 */
		void startCalculatingMove([[maybe_unused]]int32_t movesToGo, const ClockSetting& clockSetting)
		{
			setStartTime();
			_clockSetting = clockSetting;
			_nextInfoTime = getSystemTimeInMilliseconds() + clockSetting.getTimeBetweenInfoInMilliseconds();
			_maxTimePerMove = computeMaxTime();
			_nodeTarget = clockSetting.getNodeTarget();
			_mode = clockSetting.getMode();
			// must be last!
			setNewMove();
		}

		/**
		 * How the position to search relates to what the last search expected, see IterativeDeepening
		 */
		enum class Expectation {
			NEW_GAME,		// nothing stored yet: a new game has started
			EXPECTED,		// the root, the position after the own move or the one after the expected reply
			KNOWN,			// none of them, but the tt holds it as a pv position searched deep enough
			UNEXPECTED		// anything else
		};

		/**
		 * Sets the expectation of the coming search: the time computed for the move is multiplied by a factor
		 * per expectation, in 1/128, whose distance to 128 is stretched by the time per move, see
		 * computeStretchedExpectationFactor. Must be called before setNewMove.
		 */
		// CLOP (Linux, 3250 of 4000 samples at 20+0.1, 15 parallel, base 072, start values new game 160, expected 96,
		// known 112, unexpected 160 in the middle of their ranges): 172.9 / 115.7 / 128.7 / 164.5, rounded (Volker stopped
		// it, the remaining change no longer mattered). Plausible: less time for an expected position, about the same for
		// a known one, more for an unexpected one and the first move of a game. Settable by UCI for tournaments.
		void setExpectation(Expectation expectation) {
			constexpr bool OPT = SearchConfig::optimizeTimeExpectation;
			switch (expectation) {
			case Expectation::NEW_GAME: _expectationFactor = tunable<OPT, "timeFactorNewGame", 173, 16, 512>(); break;
			case Expectation::EXPECTED: _expectationFactor = tunable<OPT, "timeFactorExpected", 116, 16, 512>(); break;
			case Expectation::KNOWN: _expectationFactor = tunable<OPT, "timeFactorKnown", 129, 16, 512>(); break;
			case Expectation::UNEXPECTED: _expectationFactor = tunable<OPT, "timeFactorUnexpected", 164, 16, 512>(); break;
			}
			if (_verbose && _mode == ClockMode::search) {
				static constexpr const char* NAMES[] = { "new game", "expected", "known", "unexpected" };
				cout << "info string position " << NAMES[int(expectation)] << ", time factor " << _expectationFactor
					<< "/" << EXPECTATION_FACTOR_SCALE << endl;
			}
		}

		void setCalculationDepth(ply_t depth) {
			_depth = depth;
		}

				/**
		 * Call to stop the search immediately
		 */
		void stopSearch() { 
			_mode = ClockMode::stopped; 
		}

		/**
		 * Checks, if search has been stopped
		 */
		bool isSearchStopped() const {
			if (_depth <= MIN_DEPTH_EXTERNAL_STOP) {
				return false;
			}
			return _mode == ClockMode::stopped;
		}

		bool stopOnNodeTarget(uint64_t nodeCount) {
			if (isSearchStopped()) return true;
			if (_nodeTarget == 0) return false;
			if (nodeCount > _nodeTarget) {
				stopSearch();
				return true;
			}
			return false;
		}

		/**
		 * Checks, if calculation must be aborded due to time constrains
		 */
		bool emergencyAbort() {
			if (isSearchStopped()) {
				return true;
			}
			if (_depth <= MIN_DEPTH) {
				return false;
			}
			if (_mode != ClockMode::search) {
				return false;
			}
			if (computeTimeSpentInMilliseconds() > _maxTimePerMove) {
				stopSearch();
				return true;
			}
			return false;
		}

		/**
		 * Checks, if calculation must be aborded due to time constrains
		 */
		bool shouldAbort() {
			if (isSearchStopped()) {
				return true;
			}
			if (_depth <= MIN_DEPTH) {
				return false;
			}
			if (_mode != ClockMode::search) {
				return false;
			}
			if (computeTimeSpentInMilliseconds() > (_averageTimePerMove / 10) * 8) {
				stopSearch();
				return true;
			}
			return false;
		}


		/**
		 * Checks if there is suitable to start the calculation of the next depth
		 * @returns true, if calculation of next depth is ok
		 */
		bool mayComputeNextDepth(ply_t depth) const {
			if (isSearchStopped()) {
				return false;
			}
			if (depth <= MIN_DEPTH) {
				return true;
			}
			if (_mode != ClockMode::search) {
				return true;
			}

			int64_t time = min(_maxTimePerMove, (_averageTimePerMove / 10) * 7);
			return computeTimeSpentInMilliseconds() < time;
		}

		/**
		 * Checks, if it is time to send the next information to the gui
		 */
		bool isTimeToSendNextInfo() {
			if (isSearchStopped()) return false;
			int64_t timeBetweenInfoInMilliseconds = _clockSetting.getTimeBetweenInfoInMilliseconds();

			bool sendInfo = timeBetweenInfoInMilliseconds > 0 && 
				getSystemTimeInMilliseconds() > _nextInfoTime;

			if (sendInfo) {
				_nextInfoTime = getSystemTimeInMilliseconds() + timeBetweenInfoInMilliseconds;
			}
			return sendInfo;
		}

		/**
		 * Sets the mode to normal search
		 */
		void setSearchMode() {
			_mode = ClockMode::search;
		}

		/**
		 * Check, if search must be stopped on mate found
		 */
		bool stopSearchOnMateFound() const {
			return _mode == ClockMode::search;
		}

		/**
		 * @returns true, if search is in analyze (never stopping) mode
		 */
		bool isAnalyzeMode() const { 
			return _mode == ClockMode::analyze; 
		}

		/**
		 * Sets the search related finding about the position value change
		 */
		void setNewMove() {
			_searchState.setNewMove();
			_averageTimePerMove = computeAverageTime();
			if (_verbose && _mode == ClockMode::search) {
				cout << "info string, average time after new Move " << _averageTimePerMove << endl;
			}
		}

		/**
		 * Stores a new search result that is inside the aspiration window
		 */
		void setSearchResult(ply_t depth, value_t positionValue)
		{
			_searchState.setSearchResult(depth, positionValue);
			_averageTimePerMove = computeAverageTime();
			if (_verbose && _mode == ClockMode::search) {
				cout << "info string, average time after search result; [d: "
					<< depth << "][v:" << positionValue << "] " << _averageTimePerMove << endl;
			}
		}

		/**
		 * Adjust the state accoring an iteration result that might be in or outside the
		 * aspiration window
		 */
		void setIterationResult(value_t alpha, value_t beta, value_t positionValue)
		{
			_searchState.setIterationResult(alpha, beta, positionValue);
			_averageTimePerMove = computeAverageTime();
			if (_verbose && _mode == ClockMode::search) {
				cout << "info string, average time after iteration result; [w: "
					<< alpha << ", " << beta << "][v:" << positionValue << "] " << _averageTimePerMove << endl;
			}
		}

		/**
		 * Adjust the state according having a new move in the root search
		 */
		void setSearchedRootMove(bool failLow, value_t positionValue) {
			_searchState.setSearchedRootMove(failLow, positionValue);
			_averageTimePerMove = computeAverageTime();
			if (_verbose && _mode == ClockMode::search) {
				cout << "info string, average time after root move ; "
					<< (failLow ? "[fail low]" : "") << "[v:" << positionValue << "] " << _averageTimePerMove << endl;
			}
		}

	private:


		/**
		 * Gets a predicted amount of moves to play until next time control
		 */
		int32_t computeMovesToGo()
		{
			int32_t movesToGo = _clockSetting.getMoveAmountForClock();
			if (movesToGo == 0) {
				constexpr bool OPT = SearchConfig::optimizeTime;
				// The forecast falls from movesToGoStart at the first move towards movesToGoKeep,
				// the amount of moves the engine always keeps time for. The old form was
				// max(start - played, keep), which has a kink where the two meet - the slope
				// jumps from -1 to 0. A soft maximum is identical away from that corner and
				// continuous in every derivative at it.
				//
				// movesToGoSmoothing is in tenths of a move. At 5 the corner is as sharp as the
				// old maximum, which is where this reformulation starts.
				const double start = tunable<OPT, "movesToGoStart", 60, 20, 100>();
				const double keep = tunable<OPT, "movesToGoKeep", 35, 0, 70>();
				const double smoothing = tunable<OPT, "movesToGoSmoothing", 5, 1, 100>() / 10.0;
				const double played = _clockSetting.getPlayedMovesInGame() / 2;
				const double above = (start - keep - played) / smoothing;
				const double soft = above > 30.0 ? above : std::log1p(std::exp(above));
				movesToGo = static_cast<int32_t>(keep + smoothing * soft + 0.5);
			}
			return std::max(1, movesToGo);
		}

		/**
		 * Returns true, if the search is infinite
		 * Note: ponder is not infinite. It will set search time but not use it as long as no ponder hit has been sent.
		 */
		bool isInfiniteSearch() {
			return _clockSetting.isAnalyseMode() || 
				_clockSetting.getSearchDepthLimit() > 0 || 
				_clockSetting.getNodeTarget() > 0;
		}

		/**
		 * Computes the avarage move time
		 */
		int64_t computeAverageTime()
		{
			int64_t averageTime = 0;

			if (isInfiniteSearch())
			{
				averageTime = numeric_limits<int64_t>::max();
			} else 	if (_clockSetting.getExactTimePerMoveInMilliseconds() > 0) {
				averageTime = _clockSetting.getExactTimePerMoveInMilliseconds();
			} else {
				const int64_t timeLeft = _clockSetting.getTimeToThinkForAllMovesInMilliseconds();
				const int32_t movesToGo = computeMovesToGo();
				const int64_t increment = _clockSetting.getTimeIncrementPerMoveInMilliseconds();
				
				// use movesToGo + 2 to not loose on time
				averageTime = timeLeft / (movesToGo + 2);
				// The time per move before any factor, the measure of how much time the search has
				const int64_t baseTime = averageTime + increment;

				// Infinite amount of moves: the share of the fair time slice this move may take
				// grows with the time still on the clock, so a short game is played relatively
				// faster than a long one. The share saturates towards timeShareMax and is
				// continuous in every derivative — no clamp, no step.
				//
				// timeShareMin governs the short time controls, timeShareMax the long ones and
				// timeShareHalfTime says where the transition sits: at timeLeft == halfTime the
				// share is exactly halfway between the two. That separation is what lets three
				// tuning runs at three time controls be combined.
				if (_clockSetting.getMoveAmountForClock() == 0)
				{
					constexpr bool OPT = SearchConfig::optimizeTime;
					const int64_t shareMin = tunable<OPT, "timeShareMin", 155, 50, 260>();
					const int64_t shareMax = tunable<OPT, "timeShareMax", 168, 96, 240>();
					const int64_t halfTime = tunable<OPT, "timeShareHalfTime", 20000, 0, 40000>();
					const int64_t share = shareMin + (shareMax - shareMin) * timeLeft / (timeLeft + halfTime);
					averageTime = averageTime * share / 100;
				}
				averageTime = _searchState.modifyTimeBySearchFinding(averageTime);
				averageTime += increment;
				// How expected the position is, see setExpectation; the maximum time stays untouched
				averageTime = averageTime * computeStretchedExpectationFactor(baseTime, increment) / EXPECTATION_FACTOR_SCALE;
			}
			return averageTime;
		}

		/**
		 * The expectation factor with its distance to 1 stretched by the time the search has (Volker 2026-12-08):
		 * factor = 1 + stretch * (expectation factor - 1), kept between a third and three times the move time.
		 * stretch = 1 + log2(baseTime / reference) + weight * (increment share - reference increment share), between
		 * 0 and timeStretchMax: every doubling of the time per move adds 1, half the tournament time gives 0, the
		 * tournament time 1; a larger part of increment in it allows more, as the clock refills.
		 * The reference is the tournament on Linux, 20+0.1 with 15 games in parallel: the geometric mean of the base time
		 * of the first 60 moves of a game there, 275 ms, and the mean increment share, 0.39 (computed from the clock
		 * formulas). Thus the tournament averages a stretch of 1, the time control the factors were tuned at. Measured
		 * in time, not in nodes: faster machines would get more depth for the same stretch.
		 * 1.0-time2 (Volker 2026-12-09): stretch at most 1.5 instead of 5 - 1.0-time with 5 lost clearly in the first
		 * games at 10 min + 5 s on the Studio, where the stretch sits at its cap.
		 */
		int64_t computeStretchedExpectationFactor(int64_t baseTime, int64_t increment) const {
			if (baseTime <= 0) return EXPECTATION_FACTOR_SCALE;
			constexpr bool OPT = SearchConfig::optimizeTimeStretch;
			const double referenceTime = tunable<OPT, "timeStretchReference", 275, 50, 2000>();
			const double referenceIncrementShare = tunable<OPT, "timeStretchIncrementShare", 39, 0, 100>() / 100.0;
			const double incrementWeight = tunable<OPT, "timeStretchIncrementWeight", 200, 0, 800>() / 100.0;
			const double maxStretch = tunable<OPT, "timeStretchMax", 150, 100, 800>() / 100.0;
			const double incrementShare = double(increment) / double(baseTime);
			const double stretch = std::clamp(1.0 + std::log2(double(baseTime) / referenceTime)
				+ incrementWeight * (incrementShare - referenceIncrementShare), 0.0, maxStretch);
			const double factor = EXPECTATION_FACTOR_SCALE + stretch * double(_expectationFactor - EXPECTATION_FACTOR_SCALE);
			return std::clamp(int64_t(factor + 0.5), MIN_EXPECTATION_FACTOR, MAX_EXPECTATION_FACTOR);
		}

		/**
		 * Computes the maximum move time
		 */
		int64_t computeMaxTime()
		{
			int64_t maxTime = 0;

			if (isInfiniteSearch())
			{
				maxTime = numeric_limits<int64_t>::max();
			}
			else 	if (_clockSetting.getExactTimePerMoveInMilliseconds() > 0) {
				maxTime = _clockSetting.getExactTimePerMoveInMilliseconds();
			}
			else {
				// The share of the remaining time this move may spend runs on a ramp. While the
				// clock is low the move gets a fifth, once there is room it gets a third, and in
				// between the share grows steadily with no step anywhere. The ramp is expressed
				// through the divisor of the share, kept in milliseconds so that the clamp is
				// plain integer arithmetic; SHARE_DIVISOR_SCALE turns it into the real divisor.
				//
				// Until 0.4.0-042 this was max((timeLeft - 2000) / 3, timeLeft / 5) instead,
				// which held the share at a flat fifth all the way up to 10 seconds left.
				const int64_t SHARE_DIVISOR_SCALE = 1000;
				const int64_t RAMP_BEGIN_TIME = 2000;			// below this the share stays at a fifth
				const int64_t LOW_TIME_SHARE_DIVISOR = 5000;	// 5.0, a fifth, while the clock is low
				const int64_t FULL_SHARE_DIVISOR = 3000;		// 3.0, a third, once the clock allows it
				// Arena tends to loose more than 20 ms handling a move, do not spend that part
				const int64_t MOVE_HANDLING_MARGIN = 20;
				// Never hand out the last of the clock
				const int64_t CLOCK_SAFETY_MARGIN = 10;

				const int64_t timeLeft = _clockSetting.getTimeToThinkForAllMovesInMilliseconds();
				const int64_t timeIncrement = _clockSetting.getTimeIncrementPerMoveInMilliseconds();
				const int32_t movesToGo = computeMovesToGo();

				const int64_t scaledDivisor = std::clamp(
					LOW_TIME_SHARE_DIVISOR - (timeLeft - RAMP_BEGIN_TIME),
					FULL_SHARE_DIVISOR, LOW_TIME_SHARE_DIVISOR);
				const double shareDivisor =
					static_cast<double>(scaledDivisor) / static_cast<double>(SHARE_DIVISOR_SCALE);
				maxTime = static_cast<int64_t>(static_cast<double>(timeLeft) / shareDivisor);
				// Not less than the fair share of the moves still to play
				maxTime = max(maxTime, timeLeft / (movesToGo + 1));
				// Even near zero you may use the time increment.
				maxTime = std::max(maxTime, timeIncrement - MOVE_HANDLING_MARGIN);
				// Hard cut.
				// Note: maxtime is including time increment, because it is added after moving.
				maxTime = std::min(maxTime, timeLeft - CLOCK_SAFETY_MARGIN);
				// But never zero, never negative.
				maxTime = std::max(maxTime, static_cast<int64_t>(1));
			}

			return maxTime;
		}


		/**
		 * 
		 * Returns the system time in milliseconds
		 */
		int64_t getSystemTimeInMilliseconds() const
		{
			return StdTimeControl::getSystemTimeInMilliseconds();
		}

		ply_t _depth;
		int64_t _startTime;
		int64_t _averageTimePerMove;
		int64_t _maxTimePerMove;
		int64_t _nextInfoTime;
		uint64_t _nodeTarget;

		// Written by the input thread (stopSearch) and read by every search thread
		std::atomic<ClockMode> _mode;
		
		ClockSetting _clockSetting;
		SearchState _searchState;
		bool _verbose;

		static constexpr int32_t KEEP_TIME_FOR_MOVES = 35;
		static constexpr int64_t EXPECTATION_FACTOR_SCALE = 128;
		// The stretched expectation factor stays between a third and three times the move time
		static constexpr int64_t MIN_EXPECTATION_FACTOR = EXPECTATION_FACTOR_SCALE / 3;
		static constexpr int64_t MAX_EXPECTATION_FACTOR = EXPECTATION_FACTOR_SCALE * 3;
		int64_t _expectationFactor = EXPECTATION_FACTOR_SCALE;
		static const int32_t AVERAGE_MOVE_COUNT_PER_GAME = 60;
		static const ply_t MIN_DEPTH = 5;
		static const ply_t MIN_DEPTH_EXTERNAL_STOP = 2;
	};
}

#endif // _CLOCKMANAGER_H