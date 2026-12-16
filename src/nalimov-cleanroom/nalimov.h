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
 * Nalimov tablebase format layer: turns a position into its distance to mate.
 *
 * This is the complete public interface. Nothing here knows about an engine -
 * no board, no move generator, no search. The caller fills a TbPosition and
 * gets the value of the position for the side to move back.
 *
 * Written from spec/nalimov-format.md alone (clean room); see README.md.
 *
 * Threads: probe() may be called from any number of threads at the same time.
 * setPath(), release() and setCacheSize() must not run while a probe is running.
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

namespace QaplaNalimov {

	/** Maximum number of pieces (kings included) the Nalimov format supports. */
	constexpr int TB_MAX_PIECES = 6;

	/** En passant square "none". */
	constexpr uint8_t NO_EP = 64;

	/**
	 * Piece encoding of the handover structure, identical to the one of Qapla's
	 * Syzygy layer (QaplaSyzygy::TbPieceCode), so one builder serves both.
	 */
	enum TbPieceCode : uint8_t {
		WhitePawn = 0, WhiteKnight, WhiteBishop, WhiteRook, WhiteQueen, WhiteKing,
		BlackPawn, BlackKnight, BlackBishop, BlackRook, BlackQueen, BlackKing,
		TbPieceCodeAmount
	};

	/**
	 * Everything the lookup needs. The pieces may come in any order.
	 * epSquare is the square passed over by the last double pawn step (the FEN
	 * field) or NO_EP. It is used only if a pawn of the side to move can actually
	 * capture there; otherwise it is ignored, as the format demands.
	 */
	struct TbPosition {
		uint8_t square[TB_MAX_PIECES];   // A1 = 0 ... H8 = 63
		uint8_t piece[TB_MAX_PIECES];    // TbPieceCode
		uint8_t pieceCount;              // 2 ... TB_MAX_PIECES
		bool    whiteToMove;
		uint8_t epSquare = NO_EP;
	};

	enum class Status : uint8_t {
		Ok = 0,      // value is valid
		NoTable,     // no table for this material, or its file is not available
		Broken,      // the table holds no value for this position (illegal position)
		Invalid,     // the position cannot be indexed (adjacent kings, pawn on rank 1/8,
		             // side not to move in check by contact, two pieces on one square ...)
		ReadError    // the file could not be read or decoded
	};

	enum class Outcome : int8_t { Loss = -1, Draw = 0, Win = 1 };

	/**
	 * Value of the position for the side to move.
	 * plies: Win  - the side to move mates after this many plies (odd, 1 = mate in 1),
	 *        Loss - the side to move is mated after this many plies (even, 0 = checkmated),
	 *        Draw - 0.
	 * Mate in N moves: N = (plies + 1) / 2.
	 */
	struct ProbeResult {
		Status   status = Status::NoTable;
		Outcome  outcome = Outcome::Draw;
		uint32_t plies = 0;
	};

	/** Looks up a position. Thread safe. Castling rights are not part of the format. */
	ProbeResult probe(const TbPosition& pos);

	struct LoadResult {
		uint32_t tables = 0;          // materials with at least one usable side file
		uint32_t files = 0;           // files found (extents counted one by one)
		uint32_t maxCardinality = 0;  // highest piece count of a usable table
	};

	/**
	 * Scans the given directories for table files. Multiple directories are separated
	 * by ';' on Windows and by ':' elsewhere. An empty path releases everything.
	 * Files are opened lazily on their first probe.
	 */
	LoadResult setPath(const std::string& paths);

	/** Releases all mapped files and forgets the path. */
	void release();

	/** Highest number of pieces any usable table covers, 0 if none. */
	uint32_t maxCardinality();

	/**
	 * Sets the size of the shared cache of decoded blocks in bytes (default 64 MB).
	 * 0 disables the cache: every probe then decodes the block up to the entry.
	 */
	void setCacheSize(std::size_t bytes);

	/** Statistics of the block cache since the last setCacheSize / setPath. */
	struct CacheStats {
		uint64_t hits = 0;
		uint64_t misses = 0;
		uint64_t blocksDecoded = 0;
	};
	CacheStats cacheStats();

}
