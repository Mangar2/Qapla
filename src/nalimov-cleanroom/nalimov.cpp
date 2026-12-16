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
 * @Overview
 * Public interface (include/nalimov/nalimov.h): table discovery, lazy opening of
 * the files, the shared block cache and the lookup of a position.
 */

#include "nalimov.h"
#include "nalimov-internal.h"

#include "block-cache.h"
#include "index.h"
#include "table-file.h"
#include "tables.h"

#include <algorithm>
#include <atomic>
#include <cctype>
#include <filesystem>
#include <iostream>
#include <memory>
#include <mutex>
#include <sstream>
#include <thread>

namespace QaplaNalimov {

	using namespace Detail;

	namespace {

		constexpr uint32_t EXTENT_CHUNK_SHIFT = 18;   // 2^18 chunks of 8192 bytes = 2^31 bytes

		/** One file on disk: a side file, or an extent of a split side file. Opened on first use. */
		struct Extent {
			std::string path;
			bool compressed = true;
			uint32_t fileId = 0;
			uint64_t expectedSize = 0;
			std::atomic<int> state{ 0 };       // 0 not opened, 1 open, 2 failed
			std::mutex openMutex;
			TableFile file;
		};

		struct SideFile {
			std::vector<std::unique_ptr<Extent>> extents;   // all present, or empty
		};

		struct TableState {
			SideFile side[2];
		};

		struct Global {
			std::vector<TableState> tables;
			std::vector<Extent*> extentById;
			BlockCache cache;
			std::size_t cacheBytes = 64u << 20;
			uint32_t maxCardinality = 0;
		};

		Global& global() {
			static Global instance;
			return instance;
		}

		// ------------------------------------------------------------------
		// Statistics: one padded counter set per thread slot, so that probing
		// threads do not share a cache line.
		// ------------------------------------------------------------------

		constexpr int STAT_SLOTS = 64;
		struct alignas(64) StatSlot {
			std::atomic<uint64_t> hits{ 0 };
			std::atomic<uint64_t> misses{ 0 };
			std::atomic<uint64_t> decoded{ 0 };
		};
		StatSlot g_stats[STAT_SLOTS];
		std::atomic<int> g_nextStatSlot{ 0 };

		StatSlot& statSlot() {
			thread_local int slot = g_nextStatSlot.fetch_add(1, std::memory_order_relaxed) % STAT_SLOTS;
			return g_stats[slot];
		}
		inline void count(std::atomic<uint64_t>& counter) {
			counter.store(counter.load(std::memory_order_relaxed) + 1, std::memory_order_relaxed);
		}

		void resetStats() {
			for (StatSlot& s : g_stats) {
				s.hits.store(0, std::memory_order_relaxed);
				s.misses.store(0, std::memory_order_relaxed);
				s.decoded.store(0, std::memory_order_relaxed);
			}
		}

		// ------------------------------------------------------------------
		// File discovery, spec 2.5, 2.6
		// ------------------------------------------------------------------

		struct ParsedName {
			int table = -1;
			int side = SIDE_W;
			int extent = -1;        // -1: not split
			bool compressed = true;
		};

		bool endsWith(const std::string& s, const std::string& suffix) {
			return s.size() >= suffix.size() && s.compare(s.size() - suffix.size(), suffix.size(), suffix) == 0;
		}

		/** Recognises the spellings of spec 2.5 (lower case). */
		bool parseFileName(std::string name, ParsedName& out) {
			std::transform(name.begin(), name.end(), name.begin(), [](unsigned char c) { return char(std::tolower(c)); });
			out = ParsedName{};
			bool eightThree = false;
			if (endsWith(name, ".emd") || endsWith(name, "_emd")) {
				name.resize(name.size() - 4);
			}
			else {
				out.compressed = false;
			}
			if (endsWith(name, ".nbw") || endsWith(name, "_nbw")) { out.side = SIDE_W; name.resize(name.size() - 4); }
			else if (endsWith(name, ".nbb") || endsWith(name, "_nbb")) { out.side = SIDE_B; name.resize(name.size() - 4); }
			else if (out.compressed && endsWith(name, "nbw")) { out.side = SIDE_W; name.resize(name.size() - 3); eightThree = true; }
			else if (out.compressed && endsWith(name, "nbb")) { out.side = SIDE_B; name.resize(name.size() - 3); eightThree = true; }
			else return false;

			if (!eightThree && name.size() >= 3 && name[name.size() - 2] == '.') {
				const char c = name.back();
				if (c >= '0' && c <= '9') out.extent = c - '0';
				else if (c >= 'a' && c <= 'h') out.extent = 10 + (c - 'a');
				else return false;
				name.resize(name.size() - 2);
			}
			out.table = tableByName(name);
			if (out.table < 0) return false;
			const TableInfo& info = tables()[size_t(out.table)];
			if (eightThree && info.pieces > 5) return false;
			if ((out.extent >= 0) != info.split) return false;
			if (out.extent >= int(info.extentCount(out.side))) return false;
			return true;
		}

		std::vector<std::string> splitPaths(const std::string& paths) {
#ifdef _WIN32
			constexpr char SEPARATOR = ';';
#else
			constexpr char SEPARATOR = ':';
#endif
			std::vector<std::string> result;
			std::stringstream ss(paths);
			std::string path;
			while (std::getline(ss, path, SEPARATOR)) {
				if (!path.empty()) result.push_back(path);
			}
			return result;
		}

		/** Decoded size of one extent of a side file. */
		uint64_t extentSize(const TableInfo& info, int side, uint32_t extent) {
			const uint64_t total = info.entries[size_t(side)] * info.entryBytes;
			if (!info.split) return total;
			const uint64_t start = uint64_t(extent) << 31;
			return std::min<uint64_t>(total - start, uint64_t(1) << 31);
		}

		TableFile* openExtent(Extent& e) {
			int state = e.state.load(std::memory_order_acquire);
			if (state == 0) {
				std::lock_guard<std::mutex> lock(e.openMutex);
				state = e.state.load(std::memory_order_relaxed);
				if (state == 0) {
					std::string error;
					const bool ok = e.file.open(e.path, e.compressed, e.expectedSize, error);
					if (!ok) std::cerr << "info string nalimov: " << error << std::endl;
					state = ok ? 1 : 2;
					e.state.store(state, std::memory_order_release);
				}
			}
			return state == 1 ? &e.file : nullptr;
		}

		// ------------------------------------------------------------------
		// Reading an entry, spec 3.7
		// ------------------------------------------------------------------

		thread_local uint8_t t_block[BLOCK_BUFFER_SIZE];

		/** Reads `width` bytes of entry data at byte position pos of a side file. */
		bool readBytes(Global& g, const TableInfo& info, int side, uint64_t pos, uint8_t* bytes) {
			const SideFile& sf = g.tables[size_t(&info - tables().data())].side[side];
			if (sf.extents.empty()) return false;
			uint64_t chunk = pos >> BLOCK_BITS;
			const uint32_t offset = uint32_t(pos & (BLOCK_SIZE - 1));
			uint32_t extent = 0;
			if (info.split) {
				extent = uint32_t(chunk >> EXTENT_CHUNK_SHIFT);
				chunk &= (uint64_t(1) << EXTENT_CHUNK_SHIFT) - 1;
			}
			if (extent >= sf.extents.size()) return false;
			Extent& e = *sf.extents[extent];
			TableFile* file = openExtent(e);
			if (!file) return false;
			const uint32_t width = info.entryBytes;

			if (!file->isCompressed()) {
				const uint64_t at = (chunk << BLOCK_BITS) + offset;
				if (at + width > file->decodedSize()) return false;
				for (uint32_t i = 0; i < width; ++i) bytes[i] = file->rawByte(at + i);
				return true;
			}
			const uint32_t block = uint32_t(chunk);
			if (block >= file->blockCount() || offset + width > file->decodedBlockSize(block)) return false;

			StatSlot& stats = statSlot();
			if (g.cache.enabled()) {
				const uint64_t key = BlockCache::makeKey(e.fileId, block);
				uint64_t word;
				if (g.cache.lookup(key, offset, word)) {
					count(stats.hits);
					uint8_t w[8];
					std::memcpy(w, &word, 8);
					for (uint32_t i = 0; i < width; ++i) bytes[i] = w[(offset & 7) + i];
					return true;
				}
				count(stats.misses);
				count(stats.decoded);
				if (!file->decodeBlock(block, t_block, BLOCK_SIZE)) return false;
				g.cache.insert(key, t_block);
			}
			else {
				count(stats.misses);
				count(stats.decoded);
				if (!file->decodeBlock(block, t_block, offset + width)) return false;
			}
			for (uint32_t i = 0; i < width; ++i) bytes[i] = t_block[offset + i];
			return true;
		}

		/** The seven kppkp.nbb entries of spec 5.4. */
		bool isKppkpOverride(uint64_t index) {
			static constexpr uint64_t INDICES[] = { 56802428, 56811076, 56849992, 56858640, 59592489, 67775659, 71071628 };
			for (uint64_t i : INDICES) if (i == index) return true;
			return false;
		}

		ProbeResult resultOf(int32_t v) {
			ProbeResult r;
			r.status = Status::Ok;
			if (v == 0) { r.outcome = Outcome::Draw; r.plies = 0; }
			else if (v == 32767) { r.status = Status::Broken; }
			else if (v == -32767) { r.outcome = Outcome::Loss; r.plies = 65532; }
			else if (v == -32768) { r.outcome = Outcome::Win; r.plies = 65533; }
			else if (v > 0) { r.outcome = Outcome::Win; r.plies = uint32_t(2 * (32767 - v) - 1); }
			else { r.outcome = Outcome::Loss; r.plies = uint32_t(2 * (32766 + v)); }
			return r;
		}

		inline int fileOf(int s) { return s & 7; }
		inline int rankOf(int s) { return s >> 3; }
	}

	// ----------------------------------------------------------------------
	// Internal interface (nalimov-internal.h)
	// ----------------------------------------------------------------------

	namespace Detail {

		Location locate(const TbPosition& pos) {
			Location loc;
			if (pos.pieceCount < 2 || pos.pieceCount > TB_MAX_PIECES) { loc.status = Status::Invalid; return loc; }

			uint64_t occupied = 0;
			int whiteKing = -1, blackKing = -1;
			uint32_t key = 0;
			// non-king pieces per colour: square and type
			int wSq[4], bSq[4];
			PieceType wType[4], bType[4];
			int wN = 0, bN = 0;
			int pawnSq[8]; bool pawnWhite[8]; int pawnN = 0;

			for (int i = 0; i < pos.pieceCount; ++i) {
				const int sq = pos.square[i];
				const int code = pos.piece[i];
				if (sq > 63 || code >= TbPieceCodeAmount) { loc.status = Status::Invalid; return loc; }
				if (occupied & (uint64_t(1) << sq)) { loc.status = Status::Invalid; return loc; }
				occupied |= uint64_t(1) << sq;
				const bool white = code < BlackPawn;
				const int kind = white ? code : code - BlackPawn;   // 0 pawn ... 5 king
				if (kind == 5) {
					int& k = white ? whiteKing : blackKing;
					if (k >= 0) { loc.status = Status::Invalid; return loc; }
					k = sq;
					continue;
				}
				const PieceType type = PieceType(kind + 1);
				if (type == PAWN) {
					if (rankOf(sq) == 0 || rankOf(sq) == 7) { loc.status = Status::Invalid; return loc; }
					pawnSq[pawnN] = sq; pawnWhite[pawnN] = white; ++pawnN;
				}
				if (white) {
					if (wN == 4) { loc.status = Status::NoTable; return loc; }
					wSq[wN] = sq; wType[wN] = type; ++wN;
				}
				else {
					if (bN == 4) { loc.status = Status::NoTable; return loc; }
					bSq[bN] = sq; bType[bN] = type; ++bN;
				}
				key = materialKeyAdd(key, white, type);
			}
			if (whiteKing < 0 || blackKing < 0) { loc.status = Status::Invalid; return loc; }
			if (std::abs(fileOf(whiteKing) - fileOf(blackKing)) <= 1 && std::abs(rankOf(whiteKing) - rankOf(blackKing)) <= 1) {
				loc.status = Status::Invalid;
				return loc;
			}
			if (pos.pieceCount == 2) { loc.status = Status::Ok; loc.bareKings = true; return loc; }

			bool whiteIsTableWhite = true;
			const int t = tableByMaterial(key, whiteIsTableWhite);
			if (t < 0) { loc.status = Status::NoTable; return loc; }
			const TableInfo& info = tables()[size_t(t)];

			// orientation, spec 2.3 / 2.4
			bool swapped;
			if ((key & 0x7FFF) == (key >> 15)) {
				swapped = info.symmetric ? !pos.whiteToMove : true;   // symmetric, or kpkp
			}
			else {
				swapped = !whiteIsTableWhite;
			}
			const bool wToMove = pos.whiteToMove != swapped;

			// en passant square: only if a pawn of the side to move can capture (spec 4.1, 4.10)
			int ep = NO_SQUARE;
			if (pos.epSquare < 64 && pawnN >= 2) {
				const int e = pos.epSquare;
				const bool stmWhite = pos.whiteToMove;
				const int expectedRank = stmWhite ? 5 : 2;
				const int moved = stmWhite ? e - 8 : e + 8;       // the pawn that made the double step
				const int origin = stmWhite ? e + 8 : e - 8;
				bool ok = rankOf(e) == expectedRank
					&& !(occupied & (uint64_t(1) << e)) && !(occupied & (uint64_t(1) << origin));
				bool movedFound = false, capturer = false;
				for (int i = 0; ok && i < pawnN; ++i) {
					if (pawnSq[i] == moved && pawnWhite[i] != stmWhite) movedFound = true;
					if (pawnWhite[i] == stmWhite && rankOf(pawnSq[i]) == rankOf(moved)
						&& std::abs(fileOf(pawnSq[i]) - fileOf(moved)) == 1) capturer = true;
				}
				if (ok && movedFound && capturer) ep = e;
			}

			IndexInput in;
			in.invert = swapped;
			in.wToMove = wToMove;
			in.ep = uint8_t(ep);
			in.wk = uint8_t(swapped ? blackKing : whiteKing);
			in.bk = uint8_t(swapped ? whiteKing : blackKing);
			{
				int* sq = swapped ? bSq : wSq;
				PieceType* ty = swapped ? bType : wType;
				const int n = swapped ? bN : wN;
				int order[4] = { 0, 1, 2, 3 };
				std::sort(order, order + n, [&](int a, int b) { return ty[a] > ty[b]; });
				for (int i = 0; i < n; ++i) in.w[i] = uint8_t(sq[order[i]]);
			}
			{
				int* sq = swapped ? wSq : bSq;
				PieceType* ty = swapped ? wType : bType;
				const int n = swapped ? wN : bN;
				int order[4] = { 0, 1, 2, 3 };
				std::sort(order, order + n, [&](int a, int b) { return ty[a] > ty[b]; });
				for (int i = 0; i < n; ++i) in.b[i] = uint8_t(sq[order[i]]);
			}

			loc.table = t;
			loc.swapped = swapped;
			loc.side = wToMove ? SIDE_W : SIDE_B;
			uint64_t index;
			if (!computeIndex(info, in, index) || index >= info.entries[size_t(loc.side)]) {
				loc.status = Status::Invalid;
				return loc;
			}
			loc.index = index;
			loc.status = Status::Ok;
			return loc;
		}

		bool readStored(int table, int side, uint64_t index, int32_t& stored) {
			Global& g = global();
			if (g.tables.empty()) return false;
			const TableInfo& info = tables()[size_t(table)];
			uint8_t bytes[2];
			if (!readBytes(g, info, side, index * info.entryBytes, bytes)) return false;
			stored = info.entryBytes == 1 ? int32_t(int8_t(bytes[0])) : int32_t(int16_t(uint16_t(bytes[0]) | (uint16_t(bytes[1]) << 8)));
			return true;
		}

		int32_t toValue16(const TableInfo& info, int side, uint64_t index, int32_t stored) {
			if (info.entryBytes == 2) return stored;
			if (stored == 127 && info.isKppkp && side == SIDE_B && isKppkpOverride(index)) return -32639;
			if (stored == 0) return 0;
			if (stored == 127) return 32767;
			if (stored == -127) return -32640;
			if (stored == -128) return 32640;
			return stored > 0 ? stored + 32640 : stored - 32640;
		}

		bool sideAvailable(int table, int side) {
			Global& g = global();
			if (g.tables.empty()) return false;
			return !g.tables[size_t(table)].side[side].extents.empty();
		}
	}

	// ----------------------------------------------------------------------
	// Public interface
	// ----------------------------------------------------------------------

	ProbeResult probe(const TbPosition& pos) {
		const Location loc = Detail::locate(pos);
		ProbeResult r;
		if (loc.status != Status::Ok) { r.status = loc.status; return r; }
		if (loc.bareKings) { r.status = Status::Ok; return r; }
		if (!Detail::sideAvailable(loc.table, loc.side)) { r.status = Status::NoTable; return r; }
		int32_t stored;
		if (!Detail::readStored(loc.table, loc.side, loc.index, stored)) { r.status = Status::ReadError; return r; }
		const TableInfo& info = tables()[size_t(loc.table)];
		return resultOf(Detail::toValue16(info, loc.side, loc.index, stored));
	}

	void release() {
		Global& g = global();
		g.tables.clear();
		g.extentById.clear();
		g.maxCardinality = 0;
	}

	LoadResult setPath(const std::string& paths) {
		release();
		Global& g = global();
		LoadResult result;
		if (paths.empty()) return result;

		const auto& list = tables();
		// found[table][side][extent] = path
		std::vector<std::array<std::vector<std::pair<std::string, bool>>, 2>> found(list.size());
		for (size_t t = 0; t < list.size(); ++t) {
			for (int side = 0; side < 2; ++side) found[t][side].resize(list[t].extentCount(side));
		}

		for (const std::string& dir : splitPaths(paths)) {
			std::error_code ec;
			for (const auto& entry : std::filesystem::directory_iterator(dir, ec)) {
				if (!entry.is_regular_file(ec)) continue;
				ParsedName parsed;
				if (!parseFileName(entry.path().filename().string(), parsed)) continue;
				auto& slot = found[size_t(parsed.table)][parsed.side][size_t(parsed.extent < 0 ? 0 : parsed.extent)];
				if (!slot.first.empty()) continue;   // first directory wins
				slot = { entry.path().string(), parsed.compressed };
				++result.files;
			}
		}

		g.tables.resize(list.size());
		for (size_t t = 0; t < list.size(); ++t) {
			const TableInfo& info = list[t];
			bool any = false;
			for (int side = 0; side < 2; ++side) {
				if (!info.hasSideFile(side)) continue;
				const auto& paths = found[t][side];
				const bool complete = std::all_of(paths.begin(), paths.end(), [](const auto& p) { return !p.first.empty(); });
				if (!complete) continue;
				SideFile& sf = g.tables[t].side[side];
				for (uint32_t x = 0; x < paths.size(); ++x) {
					auto e = std::make_unique<Extent>();
					e->path = paths[x].first;
					e->compressed = paths[x].second;
					e->fileId = uint32_t(g.extentById.size());
					e->expectedSize = extentSize(info, side, x);
					g.extentById.push_back(e.get());
					sf.extents.push_back(std::move(e));
				}
				any = true;
			}
			if (any) {
				++result.tables;
				g.maxCardinality = std::max<uint32_t>(g.maxCardinality, info.pieces);
			}
		}
		result.maxCardinality = g.maxCardinality;

		// file ids are reused by the next setPath: start with an empty cache
		g.cache.resize(g.cacheBytes);
		resetStats();
		return result;
	}

	uint32_t maxCardinality() {
		return global().maxCardinality;
	}

	void setCacheSize(std::size_t bytes) {
		Global& g = global();
		g.cacheBytes = bytes;
		g.cache.resize(bytes);
		resetStats();
	}

	CacheStats cacheStats() {
		CacheStats s;
		for (const StatSlot& slot : g_stats) {
			s.hits += slot.hits.load(std::memory_order_relaxed);
			s.misses += slot.misses.load(std::memory_order_relaxed);
			s.blocksDecoded += slot.decoded.load(std::memory_order_relaxed);
		}
		return s;
	}

}
