# Chess960 support — todo plan

Volker, 2026-11-30. Two requirements:

1. Castling is represented as **the king moving onto its own castling rook** (departure = king start square,
   destination = rook start square), as UCI_Chess960 does.
2. The change of castling rights keeps being found by the **square mask** `_clearCastleFlagMask` (one mask per square,
   ANDed for departure and destination in `Board::updateStateOnDoMove`), not by special code per move.

For standard chess the rebuild must be **node stable** (wmtest node count identical) and **speed stable** (single
threaded runtime on the M4, interleaved A/B/A/B/A/B, within the noise).

## What exists today

| Part | State |
|---|---|
| `Move` (basics/move.h) | castle = king from e1 to g1/c1, action `CASTLES_KING_SIDE` / `CASTLES_QUEEN_SIDE`, no capture |
| `Board` (basics/board.h/.cpp) | `_kingStartSquare`, `_kingRookStartSquare`, `_queenRookStartSquare` already exist but are fixed to e/h/a; `doMoveSpecialities` / `undoMoveSpecialities` move the rook from its start square to f/d and back |
| castling rights | `_clearCastleFlagMask[square]`, built from the start squares in `initClearCastleMask` - already 960 ready |
| move generation (movegenerator.cpp:613) | `castleAttackMask*` (king path not attacked) and `castlePieceMask*` (path empty except the rook), destination g1/c1 |
| check detection (`isCheckMove`, movegenerator.cpp:735) | castle cases test the rook on f1/d1 and a discovered check through the king's departure - but only after the generic destination tests |
| FEN (interface/fenscanner.h) | `KQkq` only, no Shredder-FEN / X-FEN |
| UCI | no `UCI_Chess960` option; `getLAN` prints departure + destination |
| eval | reads no castling rights and no start squares - nothing to do |

## Phase 1 — castling as "king takes own rook", standard chess unchanged

- [ ] **1.0 Baselines.** Perft of the standard test positions (counts per depth), wmtest node count (158573037 or the
      current one), single threaded runtime A/B on the M4. Keep the baseline binary in `new-versions/`.
- [ ] **1.1 Move encoding.** A castle carries departure = king start, destination = rook start, action unchanged, capture
      field empty (so `isCapture()` stays false). Add constexpr helpers that need no board:
      `getKingTarget()` (g1/c1/g8/c8 from action and colour) and `getRookTarget()` (f1/d1/f8/d8). One more helper,
      `getLandingSquare()`: the king target for a castle, the destination otherwise - see 1.5.
- [ ] **1.2 `Board::doMove` / `undoMove`.** A castle is done as one block: remove king and rook from their start squares,
      put them on their targets (this also covers 960 cases where a target equals a start square). It must not go
      through `removePiece(destination)` / `movePiece(departure, destination)` - the rook stands on the destination.
      Branch layout: the castle test must not cost the ordinary move anything (keep it behind `getAction() != 0` or mark
      it `[[unlikely]]`), measured in 1.7.
- [ ] **1.3 Castling rights stay mask based (requirement 2).** `updateStateOnDoMove` keeps
      `disableCastlingRightsByMask(_clearCastleFlagMask[departure] & _clearCastleFlagMask[destination])`. With the new
      encoding departure = king start (clears both rights of the side) and destination = rook start (clears that side's
      right) - the same result as today, no special case. The same function must not count the own rook on the
      destination as a capture (halfmove clock): castle branch or test on the colour of the piece on the destination.
- [ ] **1.4 Move generation.** Generate the castle with the rook start square as destination. Masks per side and wing,
      computed once from the start squares (`computeCastlingMasksForMoveGeneration`):
      king path = all squares from king start to king target, none attacked;
      empty squares = all squares between min and max of {king start, king target, rook start, rook target}, except
      king start and rook start. For e/h/a start squares these are exactly today's masks.
- [ ] **1.5 Every reader of "where the piece lands".** These use `getDestination()` and must use `getLandingSquare()`
      for a castle, otherwise move ordering changes and the node count moves:
      butterfly history and continuation history (`index(move)` = piece · 64 + destination), follow-up move,
      SEE pruning of quiet moves and its attack precheck (`seePrune`), `isCheckMove` (castle cases first, before the
      generic destination tests; check by the rook on its target, discovered check through the king start - in 960
      also through the vacated rook start), `canPruneFutility`, `PassedPawn::isPassedPawnPush`, WhatIf / debug
      output. Killer, TT and PV store the move as a whole and need nothing.
      Find them all: `grep -rn "getDestination\|getPiceAndDestination"` in search/ eval/ movegenerator/.
- [ ] **1.6 Move I/O.** `getLAN()`: standard mode prints the king target (e1g1, as today), UCI_Chess960 mode prints the
      rook square (e1h1). Move input (interface/movescanner.h, UCI `position ... moves`): accept e1g1 in standard mode,
      king-takes-rook in 960 mode, O-O / O-O-O in both. PGN / SAN writers if any print from `Move`.
- [ ] **1.7 Verification - nothing may change.** Perft of the standard positions identical; wmtest node count
      identical; runtime single threaded on the M4, interleaved A/B/A/B/A/B, within the noise; a debug (assert) build
      runs the EPD set. Only then commit.

## Phase 2 — Chess960

- [ ] **2.1 FEN.** Castling field as Shredder-FEN (`HAha`, rook files) and X-FEN (`KQkq`, outermost rook; a file letter
      for an inner rook). Sets `_kingStartSquare`, `_kingRookStartSquare`, `_queenRookStartSquare` per side, then
      `initClearCastleMask()` and the move generation masks. Standard FEN keeps working unchanged.
- [ ] **2.2 UCI.** Option `UCI_Chess960` (check, default false); switches the move output of 1.6. `ucinewgame` /
      `position` take the start squares from the FEN.
- [ ] **2.3 Hash.** Zobrist keys of the castling rights stay per right (four bits); the start squares are fixed for a
      game, so no key change. Check that nothing hashes the castle move by its destination.
- [ ] **2.4 Perft 960.** The published Chess960 perft positions (all 960 start positions at depth 4-6 and the known
      tricky ones: king already on its target, rook already on its target, rook between king and target, a castle that
      is illegal only because the rook leaves a pin line).
- [ ] **2.5 Engine test.** qet games in 960 against a 960 capable opponent with a file of 960 start positions; no
      illegal move, no crash, no time loss. A strength comparison is not needed for support.

## Open points

- `search.cpp:179` returns false whenever any castling right is left (probably the tablebase probe) - unaffected, but
  check once the 960 start squares are in.
- The castle as king-takes-rook must never be read as a capture anywhere: `isCapture()`, `isCaptureMoveButNotEP()`,
  SEE of captures, MVV-LVA weights. The capture field stays empty, so this holds by construction - keep an assert.
