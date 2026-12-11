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
 */


#include <iostream>
#include <cstdlib>
#include <ctime>
#include <cstdint>  // Added for uint64_t definition
#include <filesystem>
#include "interface/selectinterface.h"

#ifdef USE_STOCKFISH_EVAL
#include "nnue/engine.h"
#ifdef _WIN32
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#elif defined(__APPLE__)
#include <mach-o/dyld.h>
#endif

/**
 * The directory the program file lies in, empty if the system does not tell
 */
static std::filesystem::path executableDirectory() {
#ifdef _WIN32
	char buffer[MAX_PATH];
	const DWORD length = GetModuleFileNameA(nullptr, buffer, MAX_PATH);
	if (length == 0 || length >= MAX_PATH) return {};
	return std::filesystem::path(std::string(buffer, length)).parent_path();
#elif defined(__APPLE__)
	char buffer[4096];
	uint32_t size = sizeof(buffer);
	if (_NSGetExecutablePath(buffer, &size) != 0) return {};
	return std::filesystem::path(buffer).parent_path();
#else
	std::error_code error;
	const auto path = std::filesystem::read_symlink("/proc/self/exe", error);
	return error ? std::filesystem::path() : path.parent_path();
#endif
}
#endif

#ifndef QAPLA_VERSION
#define QAPLA_VERSION "dev"
#endif

using namespace QaplaInterface;

namespace QaplaSearch {

	class ChessEnvironment {
	public:
	
		void run() {
			selectAndStartInterface(&adapter, &ioHandler);
		}

		BoardAdapter adapter;
	private:
		ConsoleIO ioHandler;
		
	};
}

/*
struct FenTest {
	string fen;
	vector<uint64_t> nodes;
};

typedef vector<FenTest> FenTests;

FenTests fenTests = {
	{
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
		{ 20, 400, 8902, 197281, 4865609, 119060324, 3195901860, 
		  84998978956, 2439530234167, 69352859712417, 2097651003696806,
		  62854969236701747, 1981066775000396239 
		}
	},
	{
		"r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq -",
		{ 48, 2039, 97862, 4085603, 193690690, 8031647685 }
	},
	{
		"8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - -",
		{ 14, 191, 2812, 43238, 674624, 11030083, 178633661, 3009794393 }
	},
	{
		"r4rk1/1pp1qppp/p1np1n2/2b1p1B1/2B1P1b1/P1NP1N2/1PP1QPPP/R4RK1 w - - 0 10",
		{ 46, 2079, 89890, 3894594, 164075551, 6923051137,  287188994746, 11923589843526, 490154852788714 }
	},
	{
		"rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8",
		{ 44, 1486, 62379, 2103487, 89941194 }
	},
	{
		"r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1",
		{ 6, 264, 9467, 422333, 15833292, 706045033 }
	},
	{
		"r2q1rk1/pP1p2pp/Q4n2/bbp1p3/Np6/1B3NBn/pPPP1PPP/R3K2R b KQ - 0 1",
		{ 6, 264, 9467, 422333, 15833292, 706045033 }
	}
};


*/

int main()
{

	/*
	 * This engine can be run testing itself with stockfish evaluation by the nnue network.
	 * The nnue branch contains the neccesary files. Still the required stockfish integration is part of
	 * the main branch and requires to define USE_STOCKFISH_EVAL to use it.
	 */
#ifdef USE_STOCKFISH_EVAL
	Stockfish::Engine::initialize();
	// Files on every system, in nnue/ of the working directory or, if not there, in nnue/ next to the program: a
	// GUI starts the engine in a working directory of its own choice. Windows once took them as resources linked
	// into the program, but the build does not link nnue-files.rc any more, and an absent resource left both nets
	// empty: every evaluation was 0, without an error that stopped it. So without both nets the engine stops.
	// nnue/big.nnue, where there is one, replaces the big net: a net of our own training is played by
	// giving the engine a directory that holds it, without a build of its own.
	{
		std::filesystem::path netDirectory;
		for (const auto& base : { std::filesystem::current_path(), executableDirectory() }) {
			if (!base.empty() && std::filesystem::exists(base / "nnue" / "nn-37f18f62d772.nnue")) {
				netDirectory = base / "nnue";
				break;
			}
		}
		const auto bigNet = netDirectory / (std::filesystem::exists(netDirectory / "big.nnue")
			? "big.nnue" : "nn-1111cefa1111.nnue");
		if (netDirectory.empty() || !std::filesystem::exists(bigNet)) {
			std::cout << "info string error: stockfish nets not found in nnue/ of the working directory "
				"or next to the program" << std::endl;
			return 1;
		}
		Stockfish::Engine::load_network(bigNet.string(), (netDirectory / "nn-37f18f62d772.nnue").string());
	}
#endif

	std::cout << "Qapla HCE " QAPLA_VERSION " (C) 2025 Volker Boehm" << std::endl;
	QaplaSearch::ChessEnvironment environment;
	// The environment collates the interface with the chess engine. Both are separated by an adapter interface to be
	// reusable for other engines. 
	// Qapla supports winboard, uci and a "statistic" interface providing additional functionality. The interface
	// is selected by the first command - e.g. "uci" for the uci interface. Winboard is default as it is best for debugging.
	environment.run();
}

