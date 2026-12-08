# Chess960 support — todo plan

Volker, 2026-11-30. Decisions:

1. **The internal castle stays as it is**: the king moves from its start square to g1/c1 (g8/c8), marked by the castle
   action of the move, capture field empty. "King takes its own rook" (UCI_Chess960) exists only at the UCI boundary,
   where moves are read and written. Reason: the destination keeps meaning "where the king lands", so nothing that
   reads the destination (history tables, follow-up move, SEE pruning, check detection) and nothing that recognises a
   capture has to change.
2. The change of castling rights keeps being found by the **square mask** `_clearCastleFlagMask` (one mask per square,
   ANDed for departure and destination in `Board::updateStateOnDoMove`). The king's departure is its start square and
   clears both rights of its side, so the mask needs no special case in 960 either.

For standard chess every step must be **node stable** (wmtest node count identical) and **speed stable** (single
threaded runtime on the M4, interleaved A/B/A/B/A/B, within the noise).

## What exists today

| Part | State |
|---|---|
| `Move` (basics/move.h) | castle = king from its start square to g1/c1, action `CASTLES_KING_SIDE` / `CASTLES_QUEEN_SIDE`, no capture - stays |
| `Board` (basics/board.h/.cpp) | `_kingStartSquare`, `_kingRookStartSquare`, `_queenRookStartSquare` exist but are fixed to e/h/a; `doMoveSpecialities` / `undoMoveSpecialities` move the rook from its start square to f/d and back |
| castling rights | `_clearCastleFlagMask[square]`, built from the start squares in `initClearCastleMask` - already 960 ready |
| move generation (movegenerator.cpp:613) | `castleAttackMask*` (king path not attacked) and `castlePieceMask*` (path empty except the rook) |
| check detection (`isCheckMove`, movegenerator.cpp:735) | castle cases test the rook on f1/d1 and a discovered check through the king's departure |
| FEN (interface/fenscanner.h) | `KQkq` only, no Shredder-FEN / X-FEN |
| UCI | no `UCI_Chess960` option; `getLAN` prints departure + destination |
| eval | reads no castling rights and no start squares - nothing to do |

## Phase 1 — the board copes with 960 castles, standard chess unchanged

- [x] **1.0 Baselines.** Perft of the standard test positions (counts per depth), wmtest node count, single threaded
      runtime A/B on the M4. Keep the baseline binary in `new-versions/`.
- [x] **1.1 Castle as one block in `Board::doMove` / `undoMove`.** In 960 the king may already stand on its target
      (departure = destination), and the own rook may stand on the king's target (king f1, rook g1) or the king on the
      rook's target. The ordinary `removePiece(destination)` / `movePiece(departure, destination)` cannot do that.
      A castle therefore removes king and rook from their start squares and puts both on their targets, undo the other
      way round; `kingSquares` follows. For e/h/a start squares this gives exactly today's board and incremental values
      (hash, PST, material).
      The test for the castle must cost the ordinary move nothing: keep it behind `getAction() != 0` where the other
      specialities are, or mark it `[[unlikely]]` - measured in 1.4.
- [x] **1.2 `updateStateOnDoMove`.** It counts a move onto an occupied square as a capture (halfmove clock). In 960 the
      king's target may hold the own rook, so a castle must not count as a capture there. The castling rights stay with
      `_clearCastleFlagMask[departure] & _clearCastleFlagMask[destination]` (decision 2).
- [x] **1.3 Move generation masks** (`computeCastlingMasksForMoveGeneration`), per side and wing, computed once from the
      start squares: king path = all squares from king start to king target, none attacked; empty squares = all squares
      between min and max of {king start, king target, rook start, rook target}, except king start and rook start.
      For e/h/a start squares these are exactly today's masks. In 960 also: the castle is illegal if the king on its
      target is attacked once the rook has left its start square (rook was blocking a slider on the back rank) - check
      that case with the occupancy after the move.
- [x] **1.4 Verification - nothing may change.** Perft of the standard positions identical; wmtest node count
      identical; runtime single threaded on the M4, interleaved A/B/A/B/A/B, within the noise; a debug (assert) build
      runs the EPD set. Only then commit.

**Phase 1 done 2026-12-08** (branch chess960, on release0.5 0.5.0-126). A move with an action goes to
`doMoveWithAction`, a castle there to `doCastleMove` (king and rook leave the board, then both are put on their targets)
with `updateStateOnCastle` (castling rights from the king's start square only, never counted as a capture). The masks
are computed from the start squares; a per side flag `castleRookMayShield...` (false for e/h/a) makes the castle test
the king's target once more with the occupancy after the castle. Result against the baseline binary of 126:
perft of the seven standard positions identical to the published counts (start d6, Kiwipete d5, position 3 d7,
4 and 4 mirrored d5, 5 d5, 6 d5); wmtest node count identical, 113104288; single threaded wmtest A/B/A/B/A/B on the
M4 26.29/26.26/26.51 s (base) against 26.38/26.28/26.32 s, within the noise; Kiwipete perft d5 time equal; the debug
(assert) build runs perft and the EPD set without an assert, node count identical. Scripts tmp/chess960/perft.py,
tmp/chess960/ab.sh. The 960 specific paths (king or rook already on a target, rook shielding the target) are only
reached once the FEN can set other start squares - tested in 2.5.

## Phase 2 — Chess960

- [x] **2.1 FEN.** Castling field as Shredder-FEN (`HAha`, rook files) and X-FEN (`KQkq`, outermost rook; a file letter
      for an inner rook). Sets `_kingStartSquare`, `_kingRookStartSquare`, `_queenRookStartSquare` per side, then
      `initClearCastleMask()` and the move generation masks. Standard FEN keeps working unchanged.
- [x] **2.2 `isCheckMove`.** The castle cases test the rook on f1/d1 and a discovered check through the king start; in
      960 a check can also be discovered through the vacated rook start square. Stays as it is for standard chess.
- [x] **2.3 UCI boundary.** Option `UCI_Chess960` (check, default false). With it on, a castle is written as king to
      rook square (`getLAN` or the UCI writer: e1h1 instead of e1g1) and a king move onto the own rook is read as the
      castle (interface/movescanner.h, `position ... moves`). With it off, everything stays as today. O-O / O-O-O read in
      both modes.
- [x] **2.4 Hash.** Zobrist keys of the castling rights stay per right (four bits); the start squares are fixed for a
      game, so no key change.
- [x] **2.5 Perft 960.** The published Chess960 perft positions (start positions at depth 4-6 and the known tricky
      ones: king already on its target, rook already on its target, rook on the king's target, a castle that is illegal
      only because the rook leaves a pin line).
- [x] **2.6 Engine test.** qet games in 960 against a 960 capable opponent with a file of 960 start positions; no
      illegal move, no crash, no time loss. A strength comparison is not needed for support.

**Phase 2 (2.1-2.5) done 2026-12-08.** FEN: castling field in any order, `KQkq` (X-FEN: outermost rook), `A-H`/`a-h`
(Shredder-FEN, inner rook of X-FEN); the board adapter resolves the start squares in `finishBoardSetup` and only calls
`setCastlingStartSquares` when they differ from e/h/a, which also sets `isChess960Castling()`. `isCheckMove` computes a
castle's check from the occupancy after it when that flag is set, unchanged otherwise. UCI: option `UCI_Chess960`;
ComputingInfo writes castles as king to rook square when it is on; `findMove` reads king-takes-own-rook in both modes,
O-O/O-O-O without departure file, and with 960 on a king move to g/c is an ordinary king move. Two old faults fixed on
the way: "O-O" (3 characters) got no destination in the move scanner, and a castling field missing after the blank
set the black king side right twice instead of king and queen side.
Tests: perft against python-chess 2.0.0 (venv tmp/chess960/venv) - the ten published 960 positions at depth 4, nine
hand made castling cases (king or rook already on a target, king and rook swapping, rook shielding the target from a
queen or rook on a1, a castle giving check through the vacated king square, black castles) at depth 4 and 400
positions of random games from random start positions (Shredder-FEN and X-FEN mixed) at depth 3: 419/419 identical;
the three first published positions at depth 6 identical to the published counts (227689589, 590751109, 177654692);
the debug build runs the 119 positions without an assert. UCI: with 960 on the queen side castle of K b1/R a1 is
written b1a1, without b1c1; "f1g1" with K f1/R g1 castles in both modes. Standard chess: perft identical, wmtest node
count 113104288, single threaded A/B 26.35/26.43/26.46 s (base) against 26.61/26.36/26.44 s.
Script tmp/chess960/perft960.py. 2.6 needs qet (3.1).

## Phase 3 — qet (Volker 2026-12-08)

- [x] **3.1 qet plays Chess960.** qet (qapla-engine-tester) does not support Chess960 yet. It needs: start positions
      from a 960 opening file (Shredder-FEN / X-FEN), `setoption name UCI_Chess960 value true` for engines that offer
      it, castles read and written as king takes own rook in that mode, and its own move legality and game end
      (repetition, adjudication) on 960 positions. Needed for 2.6.

**2.6 and 3.1 done 2026-12-08** (qet by the qet session, not yet committed there). qet's first 960 games found a fault
in Qapla: `Board::clear()` reset the start squares but not the castling rights mask, so after a 960 game a position
with king e and rooks a/h kept the old mask - a castle was refused (illegal move) or generated from a wrong square
(hang). Fixed in ad756fd (clear() rebuilds the mask; isCheckMove leaves a 960 castle to the exact test).
Reproduced by tmp/chess960/selfplay960.py (one process, e/h/a start positions mixed in): old binary 2 hangs in 60
games, fixed 0 in 200 (345 castles). qet with the fixed build, 960 start positions in Shredder-FEN, 1+0.02, 8 parallel:
Spike 1.4 against Qapla 80 games and Qapla against Qapla 200 games - no illegal move, no time loss, no disconnect;
python-chess replays every PGN as Chess960.

## Open points

- `search.cpp:179` returns false whenever any castling right is left (probably the tablebase probe) - unaffected.
- A castle with departure = destination (king already on g1/c1) is a legal internal move: check that nothing treats
  departure = destination as an empty or null move (`Move::isEmpty` tests the whole word, fine; asserts and the move
  scanner need a look).
