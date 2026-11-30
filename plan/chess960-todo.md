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

- [ ] **1.0 Baselines.** Perft of the standard test positions (counts per depth), wmtest node count, single threaded
      runtime A/B on the M4. Keep the baseline binary in `new-versions/`.
- [ ] **1.1 Castle as one block in `Board::doMove` / `undoMove`.** In 960 the king may already stand on its target
      (departure = destination), and the own rook may stand on the king's target (king f1, rook g1) or the king on the
      rook's target. The ordinary `removePiece(destination)` / `movePiece(departure, destination)` cannot do that.
      A castle therefore removes king and rook from their start squares and puts both on their targets, undo the other
      way round; `kingSquares` follows. For e/h/a start squares this gives exactly today's board and incremental values
      (hash, PST, material).
      The test for the castle must cost the ordinary move nothing: keep it behind `getAction() != 0` where the other
      specialities are, or mark it `[[unlikely]]` - measured in 1.4.
- [ ] **1.2 `updateStateOnDoMove`.** It counts a move onto an occupied square as a capture (halfmove clock). In 960 the
      king's target may hold the own rook, so a castle must not count as a capture there. The castling rights stay with
      `_clearCastleFlagMask[departure] & _clearCastleFlagMask[destination]` (decision 2).
- [ ] **1.3 Move generation masks** (`computeCastlingMasksForMoveGeneration`), per side and wing, computed once from the
      start squares: king path = all squares from king start to king target, none attacked; empty squares = all squares
      between min and max of {king start, king target, rook start, rook target}, except king start and rook start.
      For e/h/a start squares these are exactly today's masks. In 960 also: the castle is illegal if the king on its
      target is attacked once the rook has left its start square (rook was blocking a slider on the back rank) - check
      that case with the occupancy after the move.
- [ ] **1.4 Verification - nothing may change.** Perft of the standard positions identical; wmtest node count
      identical; runtime single threaded on the M4, interleaved A/B/A/B/A/B, within the noise; a debug (assert) build
      runs the EPD set. Only then commit.

## Phase 2 — Chess960

- [ ] **2.1 FEN.** Castling field as Shredder-FEN (`HAha`, rook files) and X-FEN (`KQkq`, outermost rook; a file letter
      for an inner rook). Sets `_kingStartSquare`, `_kingRookStartSquare`, `_queenRookStartSquare` per side, then
      `initClearCastleMask()` and the move generation masks. Standard FEN keeps working unchanged.
- [ ] **2.2 `isCheckMove`.** The castle cases test the rook on f1/d1 and a discovered check through the king start; in
      960 a check can also be discovered through the vacated rook start square. Stays as it is for standard chess.
- [ ] **2.3 UCI boundary.** Option `UCI_Chess960` (check, default false). With it on, a castle is written as king to
      rook square (`getLAN` or the UCI writer: e1h1 instead of e1g1) and a king move onto the own rook is read as the
      castle (interface/movescanner.h, `position ... moves`). With it off, everything stays as today. O-O / O-O-O read in
      both modes.
- [ ] **2.4 Hash.** Zobrist keys of the castling rights stay per right (four bits); the start squares are fixed for a
      game, so no key change.
- [ ] **2.5 Perft 960.** The published Chess960 perft positions (start positions at depth 4-6 and the known tricky
      ones: king already on its target, rook already on its target, rook on the king's target, a castle that is illegal
      only because the rook leaves a pin line).
- [ ] **2.6 Engine test.** qet games in 960 against a 960 capable opponent with a file of 960 start positions; no
      illegal move, no crash, no time loss. A strength comparison is not needed for support.

## Open points

- `search.cpp:179` returns false whenever any castling right is left (probably the tablebase probe) - unaffected.
- A castle with departure = destination (king already on g1/c1) is a legal internal move: check that nothing treats
  departure = destination as an empty or null move (`Move::isEmpty` tests the whole word, fine; asserts and the move
  scanner need a look).
