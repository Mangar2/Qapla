# Qapla

Qapla chess engine

The current version is **Qapla HCE 1.0**.

Why 1.0: with the parallel search and, next to Syzygy, the Nalimov tablebases, Qapla is now a
complete chess engine. Why HCE: it stands for hand crafted evaluation and shows at a glance that
this version contains no NNUE network (yet).

## What is a chess engine?

A chess engine is a console application playing chess. It has no graphical user interface. Use a
popular chess GUI and add Qapla to it as a UCI engine.

## Downloads and hardware

Each release on GitHub comes with these binaries, all 64 bit:

| file | for |
| --- | --- |
| `Qapla<version>-win-x64.exe` | Windows |
| `Qapla<version>-win-x64-NO_POPCOUNT.exe` | Windows on x86 CPUs older than roughly SSE4.2 |
| `Qapla<version>-linux-x64` | Linux, statically linked, no runtime dependencies |
| `Qapla<version>-linux-x64-NO_POPCOUNT` | Linux on x86 CPUs older than roughly SSE4.2 |
| `Qapla<version>-macos-arm64` | macOS on Apple Silicon |

Qapla uses the processor's popcount instruction, which every x86 processor of the last decade
has. Only if the normal binary does not start on an old machine, take the `NO_POPCOUNT` one; it
is slower. On Apple Silicon popcount is part of the architecture, so there is no such variant.

The release binaries are profile guided (PGO) builds and are checked on all three platforms with
the compliance suite of qapla-engine-tester before they are published.

## UCI options

| option | default | meaning |
| --- | --- | --- |
| `Hash` | 32 | transposition table size in MB (1 to 32000) |
| `Threads` | 1 | number of search threads (1 to 64) |
| `SplitThreads` | 8 | how many threads work together on one search; further threads run additional searches that share the transposition table |
| `MultiPV` | 1 | number of best lines shown (1 to 40) |
| `Ponder` | | thinking on the opponent's time |
| `UCI_Chess960` | false | Chess960 (Fischer random chess), X-FEN and Shredder-FEN castling rights |
| `SyzygyPath` | | directory of the Syzygy tablebase files (`.rtbw`, `.rtbz`) |
| `SyzygyProbeDepth` | 1 | minimum remaining depth for a Syzygy probe in the search |
| `SyzygyProbeLimit` | 7 | maximum number of pieces probed in the Syzygy tables |
| `NalimovPath` | | directory of the Nalimov tablebase files (`.emd`, 3 to 6 pieces) |
| `NalimovCache` | 64 | cache for the Nalimov tables in MB |

Besides the options, UCI supports playing and analysing, pondering, time per move, time per game,
moves to go, fixed depth, node limits (`go nodes`, reached approximately) and `searchmoves`.

## Winboard

Qapla also speaks Winboard (xboard), mainly for debugging in text mode; UCI is the preferred
protocol and supports more. Some features exist only in Winboard:

- `perft` and `divide`, using several threads with `cores N`
- `whatif`, a debugging aid that prints the variables of selected nodes of the search tree
  (switched off in release builds)

Pondering in Winboard is rudimentary: on a ponder hit Qapla starts a new search that profits from
the transposition table.

## Playing strength

Qapla HCE 1.0 is about 150 Elo stronger than 0.4.0, from a tournament against other engines:
Tcheran 7.0, Nalwald 17.1, Willow 3.0, Carp 2.0.0, Viridithas 5.1.0, Vajolet2 2.8, Princhess 0.17.0,
Minic 2.46, Lynx 1.7.0, Avalanche 1.3.0, Amoeba 3.4, Counter 3.8, Simbelmyne 1.9.0 and Drofa 3.1.0.

Earlier versions are on the CCRL Blitz rating list, 0.4.0 with 3016 Elo (list of 2026-12-12).

## Search

Qapla has a recursive principal variation search with

- iterative deepening with aspiration windows
- a transposition table shared by all threads, with prefetching
- parallel search, see below
- move ordering: transposition table move, good captures by static exchange evaluation, two killer
  moves, a follow-up move, quiet moves by history and by a continuation history over two plies,
  losing captures last
- correction history: the static evaluation is corrected by what earlier searches found for the
  same pawn structure, the same material and the same previous move
- null move pruning with verification
- reverse futility pruning and futility pruning
- late move reductions from two monotone curves over move number and depth, per node type and with
  a history term
- late move pruning and SEE pruning of losing captures, quiet moves and checks
- singular extension and check extension
- internal iterative reduction
- quiescence search with static exchange evaluation and check evasions
- Syzygy and Nalimov tablebases, see below

## Parallel search

Qapla searches with several threads. Two options control it: `Threads` is the number of threads in
total, `SplitThreads` the largest number of threads that work together on one search. Qapla has
two ways to use more than one thread, and the two options decide how the threads are shared
between them.

- **Threads working on one search.** The threads of one search work on the same search tree. A
  thread that searches a node with enough depth left (at least 3) and more moves to search opens
  the node as a split point when another thread is waiting for work. The waiting thread joins and
  takes moves from the same move list. The first move of a node is always searched alone, because
  its result sets the window the other moves are searched with.
- **Additional searches.** Threads beyond `SplitThreads` do not join the first search. They run
  searches of their own on the same position, which share only the transposition table and the
  history tables with the first search and report nothing themselves. What they find reaches the
  first search through the transposition table.

The threads are shared out over as few searches as `SplitThreads` allows, as evenly as possible.
With the default of 8 every count up to 8 threads is one search on one tree. 11 threads become two
searches of 6 and 5 threads, 17 threads three searches of 6, 6 and 5 threads.

Both ways can be chosen by hand:

- `SplitThreads` at least `Threads`, for example `Threads` 4 and `SplitThreads` 4: one search, all
  threads on one tree.
- `SplitThreads` 1: every thread is a search of its own, they only share the transposition table.
- anything in between mixes the two: `Threads` 4 and `SplitThreads` 2 are two searches of two
  threads each.

## Tablebases

Qapla reads Syzygy and Nalimov tablebases. Each is switched on by its path option (`SyzygyPath`,
`NalimovPath`), and both can be used at the same time. Neither is asked in the quiescence search
or in a position where castling is still possible.

The Nalimov access was written as a clean-room implementation by an AI (Claude Opus 5.5 in Claude
Code), only from a description of the file format and without access to the original code.

### Syzygy

The Syzygy tables (up to 7 pieces) know whether a position is won, drawn or lost, and they take
the fifty move rule into account. They do not know the distance to mate.

- At the root: if a move wins according to the tables, only the moves that keep the win under the
  fifty move rule are searched, and the search chooses among them. If the root position is drawn
  or lost, the tables do not choose the move: Qapla searches it quite normally.
- In the search: the tables are asked right after a capture or a pawn move, when the side to move
  has no capture or promotion of its own. A draw ends the search of that position; a win or a loss
  ends it when it decides the search window. `SyzygyProbeLimit` sets the largest number of pieces
  asked, `SyzygyProbeDepth` the minimum remaining depth for positions with exactly that many.

### Nalimov

The Nalimov tables (3 to 5 pieces, some with 6) store the distance to mate, so Qapla reports the
exact mate. They are asked in every position of the search. They do not know the fifty move rule:
a mate is used as exact only when it is reached before the rule could draw the game. A longer mate
only tells Qapla that the winning side gets at least a draw.

### Both at the same time

In every position of the search the tables are asked in this order:

1. Nalimov, when it has an exact answer: a draw, or a mate that fits within the fifty move rule.
   Nothing can improve on that.
2. Syzygy: it knows whether a win still stands under the fifty move rule.
3. Nalimov, with what is left: at least a draw for the winning side.

So next to Nalimov the Syzygy tables matter in three cases:

- positions with more pieces than the loaded Nalimov tables, usually 6 and 7 pieces;
- a Nalimov mate that is too long for the fifty move rule. Say Nalimov reports a mate in 60 moves:
  then it is not known whether the game is won or drawn, because the shortest mate may break the
  fifty move rule while another, longer way to mate keeps it - every capture and every pawn move
  restarts the count. The Syzygy tables know it: "won" means the win holds under the fifty move
  rule. Qapla then does not return "mate in 60" but the Syzygy value for a won position, which
  carries no distance to mate and ends the search of that position only when it decides the search
  window. If Syzygy reports a draw, Qapla returns the draw value, which is exact. In the search the
  Syzygy tables are only asked right after a capture or a pawn move; where they are not asked,
  Nalimov only tells Qapla that the winning side gets at least a draw;
- a won position at the root: Syzygy selects the moves that keep the win under the fifty move rule,
  and among them the Nalimov mates in the search find the fastest mate.

## Time management

The time per move is a share of the remaining time plus the increment, with a smoothly ramped
maximum. Critical situations, such as a fail low, get more time.

## Evaluation

- material, piece square tables and material imbalance, each for middlegame and endgame
- mobility of every piece, with extra penalties for cramped bishops, rooks and queens in the endgame
- pawn structure: doubled, isolated and weak pawns, passed pawns (connected, protected, threatened)
- king safety: king attack, pawn shield
- threats against pieces, pinned pieces
- knight outposts, bishop pair, rooks on open and half open files and on the 7th rank, trapped rooks
- opposite coloured bishops scaled towards a draw, damping after many moves without capture or pawn
  move (fifty move rule)
- endgame knowledge, see below

### Endgame knowledge

Qapla knows how to play a number of clear endgames even without tablebases. To read the list:
KQR\*B\*N\*P\*KB means a king with one queen plus any number of rooks, bishops, knights and pawns
against king and bishop. The same algorithm that wins with king and queen against king and bishop
is used when the queen side has more material.

- KQKR
- KQR\*B\*N\*P\*KB (queen against bishop)
- KQR\*B\*N\*P\*KN (queen against knight)
- KQ+R\*B\*N\*K (queen mates the king)
- KQP+KRP+ (queen with pawns against rook with pawns)
- KR+B\*N\*K (rook mates the king)
- KBBK (two bishops mate the king, or a draw value with bishops of the same colour)
- KB+P+K
- KBNK
- KNP+K
- KP+KP+

Combinations that get a winning bonus, so that the engine exchanges into them:

- KQ+R\*B\*N\*P+K
- KR+B\*N\*P+K
- KNNPK

Combinations that get a draw value, plus several more drawish patterns:

- KBK
- KN+K
- KK

The KPK bitbase is linked into the binary.

## Qapla bitbases

Qapla has its own bitbase generator. Since 0.4.0 the engine no longer loads bitbase files while
playing; only the KPK bitbase built into the binary is used. The generator stays available:

**`bitgenerate pieces [cores n] [path p] [compression miniz || lz4 || none] [cpp]`**

⚠️ **Important:** This must be the very first command after starting the engine. Any other command
(e.g. `uci` or `xboard`) activates one of the standard protocols, which do not support bitbase
generation. Once in bitbase generation mode, the engine stays there and only accepts further
`bitgenerate` commands.

#### Parameters

- `pieces`: the piece signature to generate, e.g. `KPK` for king and pawn against king.
- `cores n`: (optional) number of CPU cores to use.
- `path p`: (optional) directory for the generated files.
- `compression miniz || lz4 || none`: (optional) compression of the generated files. `miniz` is
  the default, `lz4` is faster but compresses less, `none` does not compress.
- `cpp`: (optional) also write a C++ header with the bitbase data, to link it into the program.

Each bitbase is saved as a file of its own (e.g. `KPK.btb`) in the current working directory. The
requested bitbase (e.g. KPPK) is additionally saved as `KPPK.h` if `cpp` is given.

#### `P` in signatures

`P` acts as a wildcard for promotable pieces: generating `KPPPK` needs `KQK`, `KRK`, `KBK`, `KNK`
and others to judge the promotions, and generates them if they do not exist yet.

#### KPPKP is not KPKPP

KPPKP stores the result for the side with the two pawns, KPKPP for the side with one pawn. A
signature whose strong side has only a king (e.g. KKPP) generates nothing.

- All 3 pieces: KPK (or just `3`, e.g. `bitgenerate 3 cores 4`)
- All 4 pieces: KPPK, KPKP (or `4`)
- All 5 pieces: KPPKP, KPKPP, KPPPK (or `5`, or `5s` without KPPPK; both also generate all 4 and 3
  piece bitbases)

Files not needed afterwards can be deleted; only the generation needs all of them.

#### Output

    KQQKQ using 16 threads .................................................c
    Time spent: 0:0:14.976 Won: 44433482 (42%) 44433482 Not Won: 11561529 (11%) Mated: 9051 Illegal: 48897469 (46%)

Each dot is one more move to mate computed; the final `c` marks the start of the compression. The
summary counts won, not won, mate and illegal positions.

## Compiling it yourself

Qapla is built with the `Makefile` and clang (on Windows clang-cl with lld; the Makefile calls
`find` and `sed` from msys2):

- `make Release -j` builds `build/Release/Qapla`
- `make ReleasePGO -j` builds the profile guided release binary `build/ReleasePGO/Qapla`
  (needs `llvm-profdata`)
- `make OldHW -j` builds the variant without popcount, `build/Release_NO_POPCOUNT/Qapla`

## How Qapla is tested

Every change that is meant to make the engine stronger is decided by an SPRT in engine-against-engine
games with qapla-engine-tester. Parameters are tuned with CLOP and then confirmed by an SPRT. Changes
that must not change the play are checked by an identical node count on a fixed set of positions.
Release candidates also play tournaments against other engines of similar strength, at short and at
long time controls. The engines Qapla HCE 1.0 was tested against:

- Amoeba 3.4
- Avalanche 1.3.0
- Carp 2.0.0
- Counter 3.8
- Drofa 3.1.0
- Lynx 1.7.0
- Marvin 5.0.0
- Minic 2.46
- Nalwald 17.1
- Princhess 0.17.0
- Simbelmyne 1.9.0
- Tcheran 7.0
- Vajolet2 2.8
- Viridithas 5.1.0
- Willow 3.0

A big thank you to their authors for making them freely available.

## Version numbering

Every release has its own number (0.4.0, 1.0, ...). The release binaries report exactly that
number; development builds report a longer git description instead.

## What comes next

A version with a neural network evaluation (NNUE), trained on data Qapla generates itself.

## Third party code

Qapla is mostly written from scratch, but three parts are not. All of them keep their original
copyright headers.

| where | what | origin | licence |
| --- | --- | --- | --- |
| `src/syzygy/` | Syzygy tablebase format layer: file mapping, index computation, decompression | `src/syzygy/tbprobe.cpp` of Stockfish 17, itself an adaptation of Ronald de Man's probing code | GPL-3.0 |
| `bitbase/lz4.c`, `bitbase/lz4.h` | compression of the own bitbase files | LZ4 by Yann Collet | BSD 2-Clause |
| `bitbase/miniz.c`, `bitbase/miniz.h` | compression of the own bitbase files | miniz by Rich Geldreich et al. | MIT |

Qapla itself is AGPL-3.0. GPLv3 §13 explicitly permits combining GPLv3 code with an AGPLv3 work,
so the Stockfish-derived part is compatible.

The Syzygy port was reduced to the file format alone - everything that needs a board or a move was
left out and is written in Qapla. `src/syzygy/README.md` lists what was taken, what was left and
every deliberate change against the upstream source, so an upstream fix can be re-applied by hand.

The Nalimov tablebase access in `src/nalimov-cleanroom/` contains no code of the original
implementation by Eugene Nalimov and Andrew Kadatch. It was written as a clean-room implementation
by an AI (Claude Opus 5.5 in Claude Code), only from a description of the file format and without
access to the original code; `src/nalimov-cleanroom/README.md` describes how.
