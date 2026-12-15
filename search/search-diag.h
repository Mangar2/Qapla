/**
 * @license
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * @author Volker Böhm
 * @copyright Copyright (c) 2026 Volker Böhm
 * @Overview
 * Diagnostic, see SearchConfig::SEARCH_DIAG: where the nodes of a search come from. Every kind of
 * search below counts how often it is started and how many nodes lie inside it - a node inside two
 * kinds counts for both. Quiescence nodes are counted on their own.
 */

#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <iostream>
#include <string_view>

namespace QaplaSearch {

	/**
	 * Where a search value was made: the leaf whose value travelled up unchanged (fail soft) to the node that
	 * returns it. Every return of negaMax and of the quiescence sets lastOrigin, a move loop keeps the origin of its
	 * best value. Diagnostic only, it never changes the search.
	 */
	enum class Origin : uint8_t {
		NONE, EVAL, MATE, DRAW_RULE, DRAW, TABLEBASE, TT, RFP, NULL_MOVE, MULTI_CUT, ABORT, NO_MOVES,
		QS_STANDPAT, QS_FUTILITY, QS_TT, QS_MATE, COUNT
	};
	static constexpr std::array<std::string_view, size_t(Origin::COUNT)> ORIGIN_NAMES = {
		"none", "eval", "mate", "drawRule", "draw", "tablebase", "tt", "rfp", "nullMove", "multiCut", "abort",
		"noMoves", "qsStandPat", "qsFutility", "qsTT", "qsMate" };
	inline thread_local Origin lastOrigin = Origin::NONE;

	/**
	 * Edges of the tree: every call of the main search counted by the kind of search that made it, the remaining
	 * depth + 1 of the node that made it and the drop in depth (parent depth - child depth, 0 = extended, 1 = full
	 * depth, more = reduced; capped at 7). Cumulative per thread over the whole process, never cleared.
	 * Diagnostic only, it never changes the search.
	 */
	struct SearchEdges {
		// LATER_FULL: a later move searched without reduction that is neither a check nor a capture
		enum Kind : uint32_t { FIRST, LMR, LMR_RESEARCH, LATER_FULL, PV_RESEARCH, NULL_MOVE, VERIFY, SE, ROOT, UNKNOWN,
			LATER_CHECK, LATER_CAPTURE, COUNT };
		static constexpr std::array<std::string_view, COUNT> NAMES = {
			"first", "lmr", "lmrResearch", "laterFull", "pvResearch", "nullMove", "verify", "se", "root", "unknown",
			"laterCheck", "laterCapture" };
		static constexpr int32_t DEPTHS = 32, DROPS = 8;
		inline static thread_local std::array<uint64_t, COUNT * DEPTHS * DROPS> counts{};
		inline static thread_local uint32_t kind = UNKNOWN;
		inline static thread_local int32_t from = 0;
		// Later moves (move number >= 2, every kind but first, root, null move, verify, se) by move number band
		// 2, 3, 4, 5, 6-8, 9-15, 16+
		static constexpr int32_t MOVE_BANDS = 7;
		// ... and by the expected type of the parent node: 0 PV, 1 cut, 2 all
		static constexpr int32_t NODE_TYPES = 3;
		inline static thread_local std::array<uint64_t, NODE_TYPES * MOVE_BANDS * DEPTHS * DROPS> moveCounts{};
		inline static thread_local int32_t moveNo = 0;
		inline static thread_local int32_t nodeType = 0;
		static int32_t moveBand(int32_t no) {
			return no <= 5 ? no - 2 : no <= 8 ? 4 : no <= 15 ? 5 : 6;
		}

		// Move count pruning: nodes entering the move loop by type and level, and the move number band of the first
		// move skipped by move count pruning in such a node
		inline static thread_local std::array<uint64_t, NODE_TYPES * DEPTHS> loopNodes{};
		inline static thread_local std::array<uint64_t, NODE_TYPES * MOVE_BANDS * DEPTHS> mcpStarts{};
		static void loopNode(int32_t type, int32_t depth) {
			loopNodes[size_t(type) * DEPTHS + size_t(std::clamp(depth + 1, 0, DEPTHS - 1))]++;
		}
		static void mcpStart(int32_t type, int32_t depth, int32_t moveNumber) {
			mcpStarts[(size_t(type) * MOVE_BANDS + size_t(moveBand(std::max(moveNumber, 2)))) * DEPTHS
				+ size_t(std::clamp(depth + 1, 0, DEPTHS - 1))]++;
		}

		static void set(Kind edgeKind, int32_t parentDepth, int32_t moveNumber = 0, int32_t parentType = 0) {
			kind = edgeKind; from = parentDepth; moveNo = moveNumber; nodeType = parentType;
		}
		// Called at the entry of every main search node with depth >= 0
		static void count(int32_t depth) {
			const int32_t parent = std::clamp(from + 1, 0, DEPTHS - 1);
			const int32_t drop = std::clamp(from - depth, 0, DROPS - 1);
			counts[(size_t(kind) * DEPTHS + size_t(parent)) * DROPS + size_t(drop)]++;
			if (moveNo >= 2) {
				moveCounts[((size_t(nodeType) * MOVE_BANDS + size_t(moveBand(moveNo))) * DEPTHS + size_t(parent)) * DROPS
					+ size_t(drop)]++;
			}
			kind = UNKNOWN;
			moveNo = 0;
		}
		static void print() {
			std::cout << "info string edge";
			for (size_t i = 0; i < counts.size(); ++i) {
				if (counts[i] == 0) continue;
				std::cout << " " << NAMES[i / (DEPTHS * DROPS)] << "," << (i / DROPS) % DEPTHS << "," << i % DROPS
					<< "=" << counts[i];
			}
			for (size_t i = 0; i < moveCounts.size(); ++i) {
				if (moveCounts[i] == 0) continue;
				std::cout << " m" << i / (DEPTHS * DROPS) % MOVE_BANDS << "t" << i / (MOVE_BANDS * DEPTHS * DROPS) << ","
					<< (i / DROPS) % DEPTHS << "," << i % DROPS
					<< "=" << moveCounts[i];
			}
			std::cout << std::endl;
			std::cout << "info string mcp";
			for (size_t i = 0; i < loopNodes.size(); ++i) {
				if (loopNodes[i]) std::cout << " n" << i / DEPTHS << "," << i % DEPTHS << "=" << loopNodes[i];
			}
			for (size_t i = 0; i < mcpStarts.size(); ++i) {
				if (mcpStarts[i]) std::cout << " c" << i / DEPTHS % MOVE_BANDS << "t" << i / (MOVE_BANDS * DEPTHS) << ","
					<< i % DEPTHS << "=" << mcpStarts[i];
			}
			std::cout << std::endl;
		}
	};

	struct SearchDiag {
		enum Kind : uint32_t {
			LMR,           // reduced null window search of a late move
			LMR_RESEARCH,  // full depth null window search after the reduced one reached alpha
			PV_RESEARCH,   // full window search of a move whose null window search reached alpha
			ASPIRATION,    // every root pass of an iteration after its first one
			NULL_MOVE,     // null move search
			VERIFY,        // verification search of a null move cutoff
			SE,            // singular extension search
			EXTENDED,      // search of a move with a singular extension
			FIRST_MOVE,    // first move of a node
			CHECK_FULL,    // later move giving check: never reduced
			CAPTURE_FULL,  // later capture, not a check, not reduced (not losing by SEE)
			QUIET_FULL,    // later quiet move, not a check, with a reduction of 0
			COUNT
		};
		static constexpr std::array<std::string_view, COUNT> NAMES = {
			"lmr", "lmrResearch", "pvResearch", "aspiration", "nullMove", "verify", "se", "extended",
			"firstMove", "checkFull", "captureFull", "quietFull" };

		std::array<uint32_t, COUNT> active{};
		std::array<uint64_t, COUNT> nodes{};
		std::array<uint64_t, COUNT> starts{};
		uint64_t qsNodes = 0;
		uint64_t totalNodes = 0;
		// Nodes of the PV search outside the quiescence: the denominator of the re-search rates
		uint64_t pvNodes = 0;
		// PV re-searches by outcome: confirmed = the value stays above alpha, the move becomes the
		// new best one; refuted = the full window search ends at or below alpha after all. Nodes of
		// the outermost re-searches only, starts of all.
		uint64_t pvConfirmedStarts = 0, pvRefutedStarts = 0, pvConfirmedNodes = 0, pvRefutedNodes = 0;
		// Shape of the tree: search nodes outside the quiescence by distance from the root and by remaining
		// depth + 1 (so that a node whose children are quiescence nodes has 1, as in the comparison engine),
		// and move loop outcomes by node type (PV, cut, all) times (fail high on the first move, fail high on
		// a later move, no fail high)
		std::array<uint64_t, 64> treePly{};
		std::array<uint64_t, 32> treeDepth{};
		std::array<uint64_t, 9> treeOut{};
		// The same outcomes split by remaining depth + 1 into the bands 1, 2, 3, 4-5, 6-8, 9-12, 13+
		std::array<uint64_t, 7 * 9> treeOutByDepth{};
		static constexpr uint32_t depthBand(int32_t depth) {
			return depth <= 3 ? uint32_t(std::max(depth, 1) - 1) : depth <= 5 ? 3 : depth <= 8 ? 4 : depth <= 12 ? 5 : 6;
		}

		void treeNode(int32_t ply, int32_t depth) {
			treePly[std::min(ply, 63)]++;
			treeDepth[std::clamp(depth + 1, 0, 31)]++;
		}
		void treeOutcome(uint32_t nodeType, bool failHigh, bool firstMove, int32_t depth) {
			const uint32_t index = nodeType * 3 + (failHigh ? (firstMove ? 0 : 1) : 2);
			treeOut[index]++;
			treeOutByDepth[depthBand(depth + 1) * 9 + index]++;
		}

		/**
		 * Called around a PV re-search: returns the node counter at its start
		 */
		uint64_t pvResearchStart() const { return totalNodes; }
		void pvResearchDone(uint64_t start, bool confirmed) {
			const bool outermost = active[PV_RESEARCH] == 0;
			if (confirmed) {
				pvConfirmedStarts++;
				if (outermost) pvConfirmedNodes += totalNodes - start;
			} else {
				pvRefutedStarts++;
				if (outermost) pvRefutedNodes += totalNodes - start;
			}
		}

		void clear() { *this = SearchDiag{}; }

		/**
		 * One PV re-search: the null window value that reached alpha, the full window value after it,
		 * the window, and the nodes of the re-search; "outer" when no other PV re-search encloses it
		 */
		void printResearch(int32_t ply, int32_t depth, int32_t nullWindowValue, int32_t pvValue, int32_t alpha,
			int32_t beta, uint64_t start, Origin nwOrigin, Origin pvOrigin) const {
			std::cout << "info string research ply " << ply << " depth " << depth << " nw " << nullWindowValue
				<< " pv " << pvValue << " alpha " << alpha << " beta " << beta << " nodes " << totalNodes - start
				<< (active[PV_RESEARCH] == 0 ? " outer" : "")
				<< " nwOrigin " << ORIGIN_NAMES[size_t(nwOrigin)] << " pvOrigin " << ORIGIN_NAMES[size_t(pvOrigin)]
				<< std::endl;
		}

		void node(bool quiescence, bool pv = false) {
			totalNodes++;
			if (quiescence) qsNodes++;
			if (pv) pvNodes++;
			for (uint32_t kind = 0; kind < COUNT; ++kind) {
				if (active[kind] > 0) nodes[kind]++;
			}
		}

		void print(uint32_t iteration, uint64_t totalNodes) const {
			std::cout << "info string searchdiag iteration " << iteration << " total " << totalNodes
				<< " qs " << qsNodes;
			for (uint32_t kind = 0; kind < COUNT; ++kind) {
				std::cout << " " << NAMES[kind] << " " << nodes[kind] << "/" << starts[kind];
			}
			std::cout << " pvConfirmed " << pvConfirmedNodes << "/" << pvConfirmedStarts
				<< " pvRefuted " << pvRefutedNodes << "/" << pvRefutedStarts << " pvNodes " << pvNodes;
			std::cout << std::endl;
			std::cout << "info string tree depth " << iteration << " ply ";
			for (size_t i = 0; i < treePly.size(); ++i) std::cout << (i ? "," : "") << treePly[i];
			std::cout << " rdepth ";
			for (size_t i = 0; i < treeDepth.size(); ++i) std::cout << (i ? "," : "") << treeDepth[i];
			std::cout << " qs " << qsNodes << " out ";
			for (size_t i = 0; i < treeOut.size(); ++i) std::cout << (i ? "," : "") << treeOut[i];
			std::cout << " outd ";
			for (size_t i = 0; i < treeOutByDepth.size(); ++i) std::cout << (i ? "," : "") << treeOutByDepth[i];
			std::cout << std::endl;
			if (iteration % 4 == 0) SearchEdges::print();
		}
	};

	/**
	 * Marks a search of one kind for as long as it lives
	 */
	template<bool ON>
	class SearchDiagScope {
	public:
		SearchDiagScope(SearchDiag& diag, SearchDiag::Kind kind, bool condition = true)
			: _diag(diag), _kind(kind), _on(ON && condition) {
			if (_on) {
				_diag.active[_kind]++;
				_diag.starts[_kind]++;
			}
		}
		~SearchDiagScope() {
			if (_on) _diag.active[_kind]--;
		}
	private:
		SearchDiag& _diag;
		SearchDiag::Kind _kind;
		bool _on;
	};

}
