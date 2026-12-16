# Qapla Change Log

Qapla chess engine

## [1.0] - 2026-12-16

Release 1.0, the engine now named **Qapla HCE** (hand crafted evaluation).

- **Playing strength:** about 150 Elo stronger than 0.4.0.

### Features

- **Engine name "Qapla HCE".** The engine reports itself as `Qapla HCE 1.0`, to keep it apart from
  the coming neural network version.
- **Parallel search.** `Threads` (1-64) sets the number of search threads. They share the
  transposition table, the history tables and the correction history; `SplitThreads` (default 8)
  limits how many of them work together on one search, further threads run additional searches
  that share the transposition table and the history tables.
- **Nalimov tablebases.** `NalimovPath` points to the `.emd` files (3 to 6 pieces), `NalimovCache`
  sets the cache in MB. The access code is an own clean-room implementation.
- **Chess960.** `UCI_Chess960`, with X-FEN and Shredder-FEN castling rights.

### Search

- **Correction history.** The static evaluation is corrected by what earlier searches found for the
  same pawn structure, the same material and the same previous move.
- **History tables reworked.** Bonus with gravity, a malus for every quiet move tried before the
  best one, no halving between searches, a continuation history over two plies and a follow-up
  move after the first killer; the best move of a node in check no longer enters the tables.
- **Late move reductions reworked.** The base reduction comes from two monotone curves over move
  number and depth, with own divisors for PV, former PV, cut and all nodes and a history term;
  losing captures are reduced by one ply.
- **SEE pruning.** Losing captures, quiet moves and non-capturing checks whose exchange value lies
  below a depth dependent margin are pruned.
- **Null move reworked.** The reduction grows with depth and with the evaluation margin, the null
  move is tried only when the evaluation reaches beta minus a depth dependent margin, and the
  verification search works as intended.
- **Internal iterative reduction in cut and all nodes**, cut and all nodes now typed correctly.
- **Quiescence search.** The static exchange evaluation stops early when the opponent cannot
  recapture.
- **Reverse futility pruning** with re-tuned margins and depth limit.
- **Draw values.** A draw found by the search cuts off from the transposition table like any other
  value.

### Evaluation

- **All evaluation weights re-tuned** with an own tuner on games of the engine.
- **Material imbalance** with a table of its own for the middlegame and for the endgame.
- **Endgame mobility.** Bishops, rooks and queens with only 0 to 3 squares to go are penalised more
  in the endgame.
- **Drawish endgames.** More material patterns are capped at a draw value; rook against rook
  and queen against queen without other material now evaluate as a draw.

### Fixes

- **Node count and tablebase hits** are reported as the sum over all threads.
- **Chess960 castling rights** are rebuilt on every new position.
- **Move generation** produces bishop moves before rook moves, so the cheaper attacker comes first.
- **Correction history** applies no pawn correction in positions without pawns and does not learn
  from known wins, so a drawn pawnless endgame like rook against rook keeps its draw value.

## [0.4.0] - 2026-08-28

- **Playing strength:** a good 100 Elo stronger than 0.3.2.
- **Syzygy tablebases.** `SyzygyPath` points to the `.rtbw`/`.rtbz` files, `SyzygyProbeDepth` and
  `SyzygyProbeLimit` set from which depth and up to how many pieces the search probes. At the root
  the DTZ tables pick the move; a mate the search has found is kept.
- **macOS on Apple Silicon** is a supported platform; all binaries are profile guided (PGO) builds.
- **Own bitbases no longer loaded from files.** `qaplaBitbasePath` is gone; only the KPK bitbase
  linked into the binary is used. Bitbase generation (`bitgenerate`) now stores win/draw/loss.
- **Time management rewritten.** The normal time per move is a saturating share of the remaining
  time, the maximum time ramps smoothly, and the engine no longer drops to a few milliseconds per
  move close to its time reserve.
- **Move ordering.** Quiet moves are sorted by their history value again, including those with a
  negative history.
- **Late move reductions** re-tuned, with own reductions for PV nodes and less reduction for passed
  pawn pushes.
- **Internal iterative reduction** replaces the internal iterative deepening, in PV and cut nodes.
- **Singular extension** reworked for PV nodes.
- **Quiescence search** prunes captures by their exchange value.
- **Futility margins** and the king attack weights re-tuned; the king attack counts the attacker's
  queen.
- **Evaluation.** Pawn shield active and tuned, opposite coloured bishops scaled towards a draw, all
  piece, pawn, material and imbalance values re-tuned.
- **Fixes.** Transposition table aging, en passant field in FEN, `quit` as the first command.

## [0.3.2] - 2025-05-07

- **UCI fixes for the bitbase path.** `setoption` with an empty value no longer swallows the next
  command, paths may contain spaces, and loading bitbases reports what was loaded. Play is
  unchanged.

## [0.3.0] - 2025-05-06

- **Playing strength:** estimated at 2850-2900 CCRL Elo, about 100 Elo above 0.2.57.
- **GitHub repository** renamed to "Qapla".
- **UCI.** `go nodes` (reached approximately, combinable with the other limits) and `searchmoves`.
- **Qapla bitbases** (trial). Win/draw only, the fifty move rule is ignored.
- **Evaluation.** Pinned pieces, overloaded attacks, separate pawn evaluation for middlegame and
  endgame, king attracted to pawns in the endgame, more endgame patterns, KPK bitbase linked into
  the binary, evaluation damped after 20 halfmoves without capture or pawn move.
- **Search.** Fifty move rule cutoff; forward futility returns a value closer to the evaluation.
- **Fixes.** Memory is released when the hash shrinks, no illegal last move in the PV, a fail low
  always gets more time, pawn hash and transposition table cleared only on a new game.
- **Developer features.** Training data generation, evaluation of FEN files, parameter statistics.

## [0.2.57] - 2025-02-09

- **Playing strength:** estimated at about 2700 Elo.
- **Search.** Late move reductions, history tables (piece/target square), singular and check
  extension, internal iterative deepening, null move verification, aspiration windows, excluded
  moves, exact node count.
- **Evaluation.** Rooks and queen on the 7th rank.
- **UCI.** MultiPV; pondering fixed. **XBoard.** Simple pondering through the transposition table.
- **Other.** The search thread is reused between moves; fewer losses on time at very short time
  controls; a Linux build (clang++), about 10 % faster than the Windows build.

## [0.1.1] - 2021-02-27

- **Playing strength:** estimated at about 2400 Elo, no significant change to 0.0.52.
- **Build for older CPUs** without popcount.
- **UCI.** Pondering; lower bound and upper bound in the info lines.
- **Search.** More time after a fail low; pawn hash.

## [0.0.52] - 2021-02-18

- **Playing strength:** estimated at about 2400 Elo, above Spike 0.8.
- **Evaluation.** Separate middlegame and endgame values for every term, trapped rook, rook on open
  and half open files, rook behind passed pawns, bishop pair, knight outposts, threats, piece
  square tables, drawish endgames like KRBKR, KPsK, KPK bitbase.
- **Search.** Hash entries used in the PV for mate values, root moves ordered by earlier PVs,
  conservative futility pruning.
- **Fixes.** Draw values from earlier games kept in the transposition table, black increment
  ignored in UCI, crash above 128 plies.

## [0.0.14] - 2021-01-23

- **Evaluation.** King safety and passed pawn parameters re-tuned.

## [0.0.12] - 2021-01-21

- **UCI.** Thinking updates every second. **Evaluation.** King safety balanced.

## [0.0.6] - 2021-01-18

- **King safety.** Undefended and double attacks around the king, reduced with less material.

## [0.0.5] - 2021-01-17

- **UCI** support (not yet feature complete).
- **Evaluation.** Attacked opponent pieces not protected by pawns count as mobility.
- **Perft and divide** correct, with up to 32 threads (`cores N`).
- **Clock.** Half the time per move below 10 seconds left.

## [0.0.3] - 2021-01-12

- **Null move** with R = 3 (2 near the leaves), not in endgames without sliding pieces.
- **Winboard.** `pong` with number, `setboard`/`new` in analyze mode; move format for Arena.
- **Fixes.** Positions already played in the game score as (near) draw; no hang on `new` or
  `setboard` in analyze mode.

## [0.0.2] - 2021-01-10

- **Winboard.** `remove` command.
- **Fixes.** More transposition table hits, nps corrected, no crash on an illegal FEN.

## [0.0.1] - 2021-01-09

- **Initial version.** Winboard; alpha-beta with transposition table, move ordering (PV, SEE,
  killer, captures, recaptures) and quiescence search; pawn structure and mobility; endgame
  knowledge for KQKR, KQPsKRPs, KPsKPs, KBNK, KBBK, KBsPsK, KNPsK and mating patterns.
