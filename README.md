# Qapla

Qapla chess engine

The current version is **Qapla NNUE 2.0**.

NNUE says how it evaluates: with a small neural network, trained on games and evaluations of Qapla itself and of Spike, an
earlier engine co-written by the same author. Its predecessor with the hand crafted evaluation is Qapla HCE 1.0.

## What is a chess engine?

A chess engine is a console application playing chess. It has no graphical user interface. Use a
popular chess GUI and add Qapla to it as a UCI engine.

## Downloads and hardware

Each release on GitHub comes with these binaries, all 64 bit:

| file | for |
| --- | --- |
| `Qapla<version>-win-x64.exe` | Windows, processors with AVX2: nearly all since about 2015 |
| `Qapla<version>-win-x64-NO_AVX2.exe` | Windows, older processors with SSE4.2 and popcount |
| `Qapla<version>-win-x64-NO_POPCOUNT.exe` | Windows, still older ones |
| `Qapla<version>-linux-x64` | Linux, processors with AVX2, statically linked, no runtime dependencies |
| `Qapla<version>-linux-x64-NO_AVX2` | Linux, older processors with SSE4.2 and popcount |
| `Qapla<version>-linux-x64-NO_POPCOUNT` | Linux, still older ones |
| `Qapla<version>-macos-arm64` | macOS on Apple Silicon |

Take the first one that starts. They all play the same moves at the same depth, but the neural network needs a processor's
vector instructions to be fast: without AVX2 the engine is about a tenth slower, without popcount as well it takes more than twice the time.

The release binaries - those for older processors excepted - are profile guided (PGO) builds and are checked on all three platforms with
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

Qapla NNUE 2.0 is **about 200 Elo stronger than Qapla HCE 1.0**, somewhat more on the scale of the CCRL Blitz list, somewhat less on
the one of CCRL 40/15:

| | CCRL Blitz | CCRL 40/15 |
| --- | --- | --- |
| Qapla NNUE 2.0, our estimate | 3440 | 3380 |
| Qapla HCE 1.0, in the list | 3204 | 3190 |

The values of 2.0 come from our own tournament, they are no official ratings; expect them to be off by 20 to 30 Elo.

How it was measured: 15,000 games against 15 other engines, 1000 against each, at 30 seconds plus 0.15 seconds
per move, one thread and 32 MB hash per engine, no pondering, random openings of 8 plies, each played with both colours. Qapla
scored 49 %. The net is the one of release 2.0, the search was slightly older. The estimate is the rating that fits this score
best, given the ratings of the opponents in the list (single CPU; Blitz of 2026-12-25, 40/15 of 2027-01-01). Checked on Qapla HCE 1.0 against other
opponents, the same method gives 3188 for Blitz and 3148 for 40/15.

| opponent | CCRL Blitz | Qapla scored |
| --- | --- | --- |
| Tcheran 10.0 | 3564 | 24 % |
| Carp 3.0.0 | 3525 (as 3.0.1) | 40 % |
| Leorik 3.2.1 | 3489 (as 3.2) | 44 % |
| Koivisto 6.0 | 3488 | 42 % |
| akimbo 0.7.0 | 3471 | 40 % |
| Marvin 6.3.0 | 3459 | 45 % |
| Renegade 1.0.0 | 3457 | 45 % |
| Weiawaga 6.0 | 3439 | 54 % |
| Velvet 5.1.0 | 3436 | 51 % |
| Halogen 11 | 3426 | 53 % |
| Viridithas 8.1.0 | 3422 | 57 % |
| Avalanche 2.1.0 | 3391 | 68 % |
| Counter 5.5 | 3361 | 69 % |
| Minic 3.24 | not listed, left out of the Blitz estimate | 51 % |
| Stockfish 8 | not listed, left out of the Blitz estimate | 55 % |

## Search

Qapla has a recursive principal variation search with

- iterative deepening with aspiration windows
- a transposition table shared by all threads, with prefetching
- parallel search: split points within one search, plus additional searches sharing the
  transposition table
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
- Syzygy tablebases in the search (win/draw/loss) and at the root (distance to zero), Nalimov
  tablebases (distance to mate)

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
from a format specification; `src/nalimov-cleanroom/README.md` describes how.
