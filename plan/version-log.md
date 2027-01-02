# Version log

One entry per tagged version. Node counts come from the fixed depth EPD run
(`test/epd/epd-wmtest-depth.ini`), Elo from the SPRT winrate. A behaviour neutral change
keeps the node count and gets no SPRT; every other change gets its own tag and its own run.

qet exit codes: 14 = H1 accepted, 15 = H0 accepted, 16 = undecided within maxgames.

## 0.4.0-035 — ClockManager: maxTime near the reserve

`b9088be`. The old code capped `maxTime` at `timeLeft - MIN_REMAINING_TIME` and collapsed to
50-200 ms per move once the clock approached the 2000 ms reserve. The new lower bound of
`timeLeft / 5` stops that; above the reserve the new code is in fact more frugal than the old
one (1000 vs 1666 ms at 5000 ms left).

- EPD nodes: 111958440
- SPRT vs 0.4.0-034, run at two time controls:

| TC | Result | Winrate | Elo | Games |
|---|---|---|---|---|
| 5+0.01 | H1 accepted | 65.69 % | ≈ +113 | 548 |
| 20+0.01 | H1 accepted | 51.06 % | ≈ +7.4 | 6809 |

The gap between the two time controls is the point of this entry: the flaw only bites below
the 3000 ms mark, and at 20 s base that is a much smaller share of the game. Kept.

## 0.4.0-036 — History sorting of the silent moves

`03bb135`, preceded by the behaviour neutral rename `9d8beb9`.

`sortFirstSilentMoves` never updated its running best weight, so the comparison ran against
the constant 0 for every candidate. The result was the *last* move with a positive history
instead of the best one — the history values had no influence on the order at all. Fixed by
tracking the best weight, plus an early exit once nothing above the floor is left.

- EPD nodes: 111958440 → **109978598** (−1.8 %)
- SPRT vs 0.4.0-035 at 10+0.01: **H1 accepted**, 53.01 %, ≈ +21 Elo, 2396 games

Kept.

## 0.4.0-037 — Sort 14 instead of 7 silent moves

`AMOUNT_OF_SORTED_NON_CAPTURE_MOVES` 7 → 14. The old value predates the fix above, so it was
never chosen against a sorting that actually orders by history value.

- EPD nodes: 109978598 → **106629546** (−3.0 %)
- SPRT vs 0.4.0-036 at 10+0.01: **inconclusive**, 49.96 %, LLR −0.73 after the full 20000 games

Reverted (`6d6332f`), kept as branch `dead/sort14`. Three percent fewer nodes at exactly equal
strength means the extra sorting work eats the search gain it produces. The LLR is nowhere near
either bound, so continuing with a raised game limit is not indicated — the result is flat, not
undecided for lack of games.

This also cancels the two experiments that depended on it: sorting *all* silent moves was to be
tried only if 14 beat 7, and the CLOP on the amount only if the amount mattered at all. It does
not.

## 0.4.0-038 — Sort silent moves with a negative history too

`SORT_WEIGHT_FLOOR` from 0 to `-MAX_VALUE`. Only moves with a positive history were sorted so
far; the split at 0 had no reason beyond the constant the old broken loop compared against.

Caveat worth remembering: the butterfly values are not bounded by `MAX_VALUE` — `MAX_HIST` is
0x70000000 — so a move whose history has dropped below −30000 still keeps its generated
position. The floor is a category mix of a search value and a history value; it covers the
overwhelming majority of moves but not all of them.

- EPD nodes: 109978598 → **105543179** (−4.0 %)
- SPRT vs 0.4.0-036 at 10+0.01: **H1 accepted**, 51.55 %, ≈ +11 Elo, 4674 games

Kept.

## 0.4.0-039 — Recapture ordering with real piece values

With a queen worth 9 the bonus of 10 put every recapture ahead of every other capture. When
the simple piece values were replaced by real ones the constant stayed, and the bonus degraded
to a tie break between captures of equal value. Now the queen value plus one is subtracted from
the non recaptures, read from the piece values rather than hard coded, so taking back a pawn
outweighs winning a queen elsewhere again.

- EPD nodes: 105543179 → **120686976 (+14.3 %)**, success rate 19 % → 27 %
- SPRT vs 0.4.0-038 at 10+0.01: **H0 accepted**, 49.35 %, ≈ −4.5 Elo, 10018 games

Reverted (`f0f3739`), kept as branch `dead/recapture-priority`.

The node count called this one before the SPRT did: +14.3 % at fixed depth means the ordering
got worse, and putting every recapture ahead of a higher valued capture is exactly the kind of
rule that fights MVV/LVA. The success rate jumped from 19 % to 27 % at the same time and pointed
the other way — 8 positions out of 100, and wrong. Worth remembering the next time the EPD
success rate looks tempting as a shortcut.

The magic 10 is back in the tree with the revert, still a tie break between captures of equal
value. Renaming it into a documented constant is a behaviour neutral change and still open.

## 0.4.0-040 — Queen promotion in front of the captures

A promotion that captures nothing weighed 0, so it ranked behind every capture including pawn
takes pawn. It now gets one more than the most valuable piece that can be taken, on top of what
it captures itself.

Only the promotion to queen is affected. `addPromote` puts it into the non silent list while the
under promotions are generated as *silent* moves — they never reach `computeCaptureWeight` and
never appear in the quiescence capture list at all.

- EPD nodes: 105543179 → **111245334** (+5.4 %)
- SPRT vs 0.4.0-038 at 10+0.01: **stopped and recorded as not successful** at 11867 games,
  49.84 %, LLR −1.04

Reverted, kept as branch `dead/queenpromo-front`. The run was cut short by hand rather than
carried to a bound; at −1.04 after nearly 12000 games it was drifting towards H0, not towards a
gain. Sorting the promotion ahead of *everything* repeats the pattern that already failed in
0.4.0-039. The follow up is to place it at the end of the winning captures instead.

## 0.4.0-041 — Sort 14 silent moves, second attempt

`AMOUNT_OF_SORTED_NON_CAPTURE_MOVES` 7 → 14 again. The first attempt (0.4.0-037) was flat, but
back then only moves with a positive history took part in the sorting at all. Since 0.4.0-038
the negative ones are sorted too, so the additional slots have more to work with.

- EPD nodes: 105543179 → **106648627** (+1.0 %)
- SPRT vs 0.4.0-038 at 10+0.01: **inconclusive**, 49.99 %, LLR −0.50 after the full 20000 games

Reverted, kept as branch `dead/sort14b`. Identical to the first attempt, so the amount of sorted
moves does not matter — not with a positive history filter and not without one. Worth noting
where the node counts landed: 0.4.0-037 saved 3.0 % against its base with the extra slots, this
one costs 1.0 % against its base. Sorting the negative histories in 0.4.0-038 had already
collected what the extra slots used to bring. The parameter is settled at 7.

## Promotions — closed without a change

Both parts of the promotion plan turned out to need no code:

- **Under promotions** are already ordinary silent moves. `addPromote` adds them through
  `addSilentMove`, `sortNonCaptures` weights them by history like any quiet move, and they never
  appear in the quiescence list at all.
- **The queen promotion already sits at the end of the winning captures.** Without a capture its
  weight is 0, below every capture, and the loosing captures leave the stage through the deferral
  malus. It is the last move `GOOD_CAPTURES` hands out.
- A suspected SEE defect on capturing promotions **does not exist**. `isLoosingCapture` only runs
  the exchange when the moving piece is more valuable than the captured one, which for a pawn is
  never true — the cheapest capturable piece is a pawn and the test is strict. No pawn capture is
  ever rated loosing, so no capturing promotion is ever deferred.

## 0.4.0-042 — Full exchange value as capture weight

The weight was the value of the captured piece, so the capturing piece never took part and a
queen taking a defended pawn ranked by the pawn. It is now the net result of the whole exchange,
from a new `computeExactExchangeValue` with a fully open window — `computeExchangeValue` cannot
serve, its result is a bound outside the threshold window and a bound carries no order.

A loosing capture is now simply one with a negative weight, so the separate `isLoosingCapture`
call in the selection loop is gone.

- EPD nodes: 105543179 → **114313553 (+8.3 %)**, EPD runtime 6.2 s → 7.9 s
- SPRT vs 0.4.0-038 at 10+0.01: **H0 accepted**, 49.03 %, ≈ −6.7 Elo, 6939 games

Reverted (`b7253e9`), kept as branch `dead/see-weight`. Node count and runtime both pointed the
wrong way before the SPRT confirmed it, and the reason holds up: exchange values collapse every
equal trade to 0 and throw away the discrimination the value of the captured piece provided —
rook takes rook and pawn takes pawn become indistinguishable. On top of that the SEE runs for
every capture in the preparation stage instead of only for the captures the selection reaches.

The untried variant is to keep the exchange value for the good/bad split only and order the
winning captures by the captured piece as before, which is what most engines do: MVV/LVA for the
order, SEE for the split.

## Where this left the engine

Two of seven changes survived. The head carries 0.4.0-038 behaviour.

| Tag | Change | Verdict |
|---|---|---|
| 036 | History sorting repaired | **kept**, ≈ +21 Elo |
| 037 | 14 instead of 7 sorted moves | flat, `dead/sort14` |
| 038 | Negative histories sorted too | **kept**, ≈ +11 Elo |
| 039 | Recapture ahead of every capture | −4.5 Elo, `dead/recapture-priority` |
| 040 | Queen promotion ahead of everything | stopped at 49.84 %, `dead/queenpromo-front` |
| 041 | 14 sorted moves, second attempt | flat, `dead/sort14b` |
| 042 | Exchange value as capture weight | −6.7 Elo, `dead/see-weight` |

The head EPD node count is back at 105543179, identical to 0.4.0-038, which confirms the reverts
are complete.

Every change that pushed a rule ahead of the material order lost — the recapture priority, the
promotion priority, and the exchange value replacing the captured piece value. The two that won
did not reorder anything by decree, they made an existing mechanism work as it was meant to.

## Still open

- [ ] Rename the recapture bonus of 10 into a documented constant. Behaviour neutral, verifiable
      by node count. It is a tie break between captures of equal value today, not the priority it
      was when a queen was worth 9.
- [ ] The comment on `GOOD_CAPTURES` still names `SILENT_MOVES`, renamed to `REMAINING_MOVES` in
      `9d8beb9`.
- [ ] A closing SPRT of the head against 0.4.0-035, see below.

## 0.4.0-043 — Smooth ramp for the maximum move time

The share of the remaining time a move may spend was `max((timeLeft - 2000) / 3, timeLeft / 5)`.
The second term dominated everywhere below 10 seconds left, so the share sat at a flat fifth and
only started growing above that. Replaced by a ramp: a fifth below one second left, a third from
three seconds on, a steady climb in between. Sampling every millisecond from 0 to 10000 the curve
has no step larger than a millisecond and stays monotone, where an intermediate stepped variant
jumped by 251 ms at 3000.

- EPD nodes: unchanged at 105543179 — and meaningless here. A depth limit makes
  `isInfiniteSearch()` true, so `computeMaxTime` is never reached in that test. The number only
  confirms the search itself was not touched.
- SPRT vs 0.4.0-038 at 10+0.01: **stopped undecided** at 18359 games, 49.78 %, LLR −2.11

Not reverted. The ramp stays in the tree and 0.4.0-044 varies its foot point instead; the run was
close to the H0 bound and drifting there, so the ramp starting at 1000 ms is not the version to
keep.

## 0.4.0-044 — Ramp starting at 2000 ms

`RAMP_BEGIN_TIME` 1000 → 2000. The ramp keeps its 2000 ms length, so it moves up as a whole: the
share stays at a fifth below 2000 ms and reaches the full third at 4000 instead of 3000. The more
cautious of the two.

- SPRT vs 0.4.0-038 at 10+0.01: **inconclusive**, 49.99 %, LLR −0.46 after the full 20000 games

Measured against 038, not against 043, so the run decided the whole ramp change rather than the
parameter alone — and the answer is that at 10+0.01 the ramp is worth nothing measurable. 043 was
at 49.78 % and drifting to H0, 044 is flat at 49.99 %, so the higher ramp foot is the better of
the two without being a gain.

Worth putting next to the 0.4.0-035 result: the same kind of change was worth ≈ +113 Elo at
5+0.01 and ≈ +7.4 at 20+0.01. Time management pays where the clock actually gets tight. A ramp
that only alters the share between 2000 and 4000 ms left may simply never bind often enough at
10 seconds base to show up.

**Kept anyway**, by decision, not by measurement: the ramp costs nothing, and the time management
it produces is the preferred behaviour. This is the baseline from here on.

## Time control change

From here on both `test/sprt/sprt-standard.ini` and `test/clop/clop-standard.ini` run at
**5+0.01** instead of 10+0.01. Results before this point were measured at the old control and are
not directly comparable — see 0.4.0-035, where the same change was worth ≈ +113 Elo at 5+0.01 and
≈ +7.4 at 20+0.01.

## 0.4.0-045 — King attack: queen term on the attacking side

`computeAttackValue` raised the attack index when the side *whose king is examined* had a queen.
It has to be the attacker.

- EPD nodes: 105543179 → 104822381, success rate 19 % → 25 %
- SPRT vs 0.4.0-044 at 5+0.01: **stopped at 18450 games**, 50.11 %, LLR 0.46, heading nowhere

Not reverted. The `attackWeight` curve was fitted with the error in place, so the fix alone was
always going to be measured against weights that compensate for it. 0.4.0-046 is the same change
with the weights re-tuned, and that is what the SPRT decided.

## 0.4.0-046 — King attack weights re-tuned for the corrected queen term

CLOP over all eight king attack parameters, ranges centred on the current values and deliberately
narrow — a re-optimization, not a first fit. The seven support points of the curve move from
0, −5, −15, −35, −105, −230, −710 to 0, −3, −13, −32, −85, −234, −658: the middle softens, the
region around index 20 hardens, the far end eases by about 7 %.

Index 0 means no attack at all. CLOP proposed 0.51 there; it is kept at 0 by hand, a standing
bonus for nothing makes no sense.

`queenFactor` came out at 2.65 and rounds back to the 3 it already had. Worth recording: an
earlier CLOP on this parameter had produced 2, and 2 lost in play, which is why 3 had been
restored. That run tuned the term while it still counted the defender's queen. With the term on
the correct side the optimum agrees with the value that had proven itself.

- EPD nodes: 104822381 → **107064904**, success rate 25 % → 29 %
- SPRT vs 0.4.0-044 at 5+0.01: **H1 accepted**, 50.82 %, ≈ +5.7 Elo, 9613 games

Kept, new baseline. The fix alone was flat, the fix plus the re-tuning is worth ≈ +5.7 Elo —
which is the whole argument for tying a re-tuning to a change that shifts what the weights were
fitted to.

## 0.4.0-047 — LMR reshaped, divisors tuned

`computeLMR` is now one ramp product with tunable coefficients instead of a hand written ladder.
The move number ramp and the depth ramp are shared by all node types; PV nodes differ only in the
divisor. Captures are no longer exempt: a capture that wins material is never reduced, a loosing
one keeps the late move term and only gets a larger divisor. `lmrNotImprovingAdd` raises the
numerator when the position is not improving, but only where a reduction already happens.

Values that can only take a handful of integers — the minimum ply, the ramp offsets and slopes,
the divisor of the flat branch — are compile time constants. A CLOP run gets no signal out of a
range of three or five values, and a UCI option it cannot move only clutters the list.

The first attempt put all 17 values into one run. Two things were wrong with that: CLOP cannot
separate that many parameters, and numerator and denominator of the same division were in the same
run, where countless pairs give the same quotient and neither side can be estimated. Split into a
denominator run (this version) and a numerator run.

CLOP over `lmrMoveBreak`, `lmrPvDivisor`, `lmrDivisor`, `lmrCaptureDivisorAdd`, 4000 samples,
91 min: 7 → 6, 448 → 512, 192 → 261, 256 → 245. The divisors go back to exactly where they stood
before `lmrNotImprovingAdd` existed. Lowering them by half of that term, as they were seeded, was
wrong — the extra reduction for a non improving position is wanted on top, not compensated away.

- EPD nodes: 107064904 → **92945122**, success rate 29 % → 25 %
- SPRT vs 0.4.0-046 at 5+0.01: **H1 accepted**, 50.82 %, ≈ +5.7 Elo, 9591 games

Kept, new baseline. The success rate falling while the engine plays measurably better is the
familiar picture — the EPD set rewards depth on tactical positions, and this version searches
13 % fewer nodes for the same time.

## 0.4.0-048 — LMR numerator coefficients tuned

Second CLOP over the same function, this time the numerator side: `lmrMoveBase` 16 → 11,
`lmrMoveHighBase` 32 → 51, `lmrDepthBase` 16 → 11, `lmrRampMin` 16 → 15, `lmrRampMax` 48 → 55,
`lmrNotImprovingAdd` 128 → 133. 5000 samples, 114 min.

The move number ramp becomes far steeper. Below the break point it is flatter than before, above
it the base jumps to 51 — at the break the ramp steps from 23 to 51. Almost all of the reduction
now hangs on crossing move number 6. `lmrNotImprovingAdd` lands on its seed value, which is a
second, independent confirmation of the term.

- EPD nodes: 92945122 → **90963468**, success rate 25 % → 29 %
- SPRT vs 0.4.0-047 at 5+0.01: **H1 accepted**, 52.06 %, ≈ +14.3 Elo, 3690 games

Kept, new baseline. By far the largest single step of this series, and it came from splitting one
unusable 17 parameter run into two clean ones.

## 0.4.0-049 — counter check: captures are not reduced at all

`computeLMR` returns 0 for every capture again, the exemption it had before 0.4.0-047. The
question was whether reducing loosing captures, with a divisor tuned for exactly that, buys
anything.

- EPD nodes: 90963468 → **91160837**
- SPRT vs 0.4.0-048 at 5+0.01: **undecided after 20000 games**, 50.21 %, LLR 1.30

Kept. Undecided counts against the capture term here, and the small positive LLR is if anything a
hint the other way. `lmrCaptureDivisorAdd` and the `isLoosingCaptureLight` call are out of the
code, not merely bypassed — node count after the removal identical at 91160837.

The term was not badly tuned, it simply has almost nothing to work on: only loosing captures were
affected and the whole difference is 0.2 % of the nodes.

## 0.4.0-050 — move count pruning with divisors of its own

The pruning had been derived from the reduction: skip the move once `depth - lmr` fell below zero,
so it carried no value that a run could move. It now reads the same ramp weight and compares it
against `(depth + 1) * mcpDivisor`, with `mcpDivisor` / `mcpPvDivisor` independent of the reduction
divisors. Defaults equal to the reduction divisors reproduce the derived form exactly — the
restructuring itself came out at 91160837 nodes, unchanged.

CLOP over the two, 2500 samples, wide ranges: 512 → 592 and 261 → 354, both clearly larger, so the
run wanted less pruning.

- EPD nodes: 91160837 → 102983953, success rate 26 % → 23 %
- SPRT vs 0.4.0-049 at 5+0.01: **H0 accepted**, 48.57 %, ≈ −10 Elo, 4946 games

Reverted, `dead/mcp-divisors`. Only the two values went back, the restructuring stays — the
pruning keeps its own coefficients.

A CLOP optimum losing 10 Elo is worth recording as a warning: 2500 samples over a two dimensional,
flat landscape produce an argmax that is mostly noise. Where CLOP and SPRT disagree this clearly,
the SPRT is the answer. The direction below the default is untested; the run explored 61 to 461 and
found nothing there either.

## Not tagged — the separated move count pruning taken back out

`0.4.0-050` had kept its structure after the value revert: `computeLateMoveDecision` returned both
the reduction and the pruning decision, the pruning reading the ramp weight against `mcpDivisor` /
`mcpPvDivisor`.

Taken back out. The two are not independent in the way the split assumed: with divisors that differ,
the pruning can skip a move the reduction would still have searched, or search one the reduction has
already reduced past the remaining depth — in that second case with a negative depth, answered out
of the quiescence. `computeLMR` returns a plain `ply_t` again and the pruning is `depth - lmr < 0` in
the move loop, where `lmr > depth` cannot survive.

Node count after the rollback 91160837, identical to `0.4.0-049`.

Worth keeping in mind for the tuning: the `0.4.0-047` and `0.4.0-048` runs were made on exactly this
derived logic, `mcpDivisor` did not exist yet. Their values are valid for the code as it stands. What
the derived form does mean is that `lmrDivisor` moves the pruning threshold along with the reduction,
so those two effects cannot be told apart in a run.

## 0.4.0-051 — passed pawn pushes are reduced less

Rebuilt on `0.4.0-049` after the first attempt had been made on the discarded structure. The
divisor gets `lmrPassedPawnDivisorAdd` for a pawn no opponent pawn can stop; a promotion counts as
such a push. Since the move count pruning reads the reduction, the same value also makes those
moves survive the pruning longer — one coefficient, two effects, and that is what was tuned here.

The eval keeps its passed pawns in the pawn hash and the move loop never sees them, so
`search/passedpawn.h` carries a front span table of its own, one lookup and one AND per quiet pawn
move.

CLOP over the single value, 2000 samples: seed 128 → 112. The first, discarded run had said 141 for
the weaker version of the same parameter.

- EPD nodes: 91160837 → **90280196**
- SPRT vs 0.4.0-049 at 5+0.01: **H1 accepted**, 50.86 %, ≈ +6.0 Elo, 8883 games

Kept, new baseline.

## Not tagged — passed pawn pushes, first attempt

`lmrPassedPawnDivisorAdd` on the divisor, a promotion counting as such a push, front span table in
`search/passedpawn.h` because the eval keeps its passed pawns in the pawn hash and the move loop
never sees them.

CLOP over the single value, 2000 samples, 46 min: seed 128 → 141.

Not tested. The run was made on the build with the separated pruning, where the larger divisor left
the pruning threshold untouched. Under the derived form it moves the threshold as well, so the
estimate does not carry over. Redone from scratch on `0.4.0-049`.

- EPD nodes with the term at 141: 88402616, at 0: 91160837 — the second is the control that proves
  the rest of the rollback is neutral.

## 0.4.0-052 — all futility margins tunable and re-optimized

Both margins had been fixed expressions of the same shape, `factor * (depth + 1)` with a hard 100
for improving — one slope that dragged the constant part along and an improving term without a
coefficient of its own. They now sit at their call sites with three independent values each, and
nothing is shared between the forward futility and the move loop futility. The depth limits stay
constants, they are ply counts. The restructuring came out at 90280196 nodes, unchanged, with the
flags off and on.

One CLOP over all seven values including `qsAlphaSafetyMargin`, 5000 samples, 114 min. They are all
summands of the same threshold, so none of them can cancel another.

| | old | new |
|---|---|---|
| `ffDepthFactor` | 75 | 83 |
| `ffBase` | 75 | 69 |
| `ffImprovingBonus` | 100 | 101 |
| `futDepthFactor` | 75 | 43 |
| `futBase` | 75 | 80 |
| `futImprovingMalus` | 100 | 77 |
| `qsAlphaSafetyMargin` | 47 | 50 |

The forward futility becomes more conservative — it cuts at `eval - margin >= beta`, so a larger
margin cuts less. The move loop futility becomes clearly more aggressive: it cuts at
`eval + captured + margin < alpha`, where a smaller margin cuts more, and its depth slope nearly
halves. `qsAlphaSafetyMargin` confirms itself, it had been tuned not long ago.

- EPD nodes: 90280196 → **86564295**, success rate 26 % → 24 %
- SPRT vs 0.4.0-051 at 5+0.01: **H1 accepted**, 51.02 %, ≈ +7.1 Elo, 7624 games

Kept, new baseline.

## 0.4.0-053 — IID also in cut nodes

First of the four experiments of todo item 5. The pre search ran in PV nodes only; it now runs in
cut nodes as well, all nodes stay out. The node type existed already but was only set by
`setFromParentNode`, which runs after the pre search — `childNodeType` computes it from the parent
instead, and `setFromParentNode` uses the same function.

- EPD nodes: 86564295 → 91108889, success rate 24 % → 21 %
- SPRT vs 0.4.0-052 at 5+0.01: **H0 accepted**, 49.00 %, ≈ −7.0 Elo, 7049 games

Reverted, `dead/iid-cut`. A pre search costs a whole sub tree and pays only with a better move
order; a cut node is done as soon as one move fails high, so there is little order left to improve.
`childNodeType` stayed, 0.4.0-054 needs it.

## 0.4.0-054 — IID replaced by an internal iterative reduction, in PV and cut nodes

Second experiment, and the same idea as 0.4.0-053 in the other form: the pre search produces a move
and is then thrown away, the reduction just searches such a node one ply shallower and costs
nothing extra. PV and cut nodes, never all nodes. A move from the previous iteration counts like a
tt move, so a node on the former primary variant is not reduced — `hasPVMove` on the move provider,
which is exactly the move the ordering would offer first.

- EPD nodes: 86564295 → **56240905**, success rate 24 % → 23 %
- SPRT vs 0.4.0-052 at 5+0.01: **H1 accepted**, 50.46 %, ≈ +3.2 Elo, 17559 games

Kept, new baseline. 35 % fewer nodes for +3.2 Elo, and the run needed almost the full distance —
the extra depth bought back nearly everything the shallower nodes gave away.

The pair 0.4.0-053 and 0.4.0-054 is worth remembering: the same insight, pre search versus
reduction, −7.0 against +3.2 Elo.

## 0.4.0-055 — IIR: PV nodes reduced by two plies

Third experiment. PV and cut nodes got separate reductions and the PV one went from 1 to 2, on the
argument that a PV node without any move to try first is the more expensive of the two.

- EPD nodes: 56240905 → 53840068, success rate 23 % → 19 %
- SPRT vs 0.4.0-054 at 5+0.01: **H0 accepted**, 48.91 %, ≈ −7.6 Elo, 6255 games

Reverted, `dead/iir-pv2`. The value 3 was not run: the direction is monotone and 2 already loses
clearly.

## 0.4.0-056 — IIR: cut nodes with an upper bound tt value reduced by two

Fourth experiment. A cut node with no move to try first whose tt value did not reach alpha last
time is discouraging twice over, so it was searched two plies shallower instead of one.

- EPD nodes: 56240905 → 45214777, success rate 23 % → 18 %
- SPRT vs 0.4.0-054 at 5+0.01: **H0 accepted**, 49.51 %, ≈ −3.4 Elo, 13138 games

Reverted, `dead/iir-upperbound`. Together with 0.4.0-055 this settles the depth question of the
item: one ply is right in both node types, and every attempt to reduce further loses. `hasPVMove`
and `childNodeType` stay, 0.4.0-054 uses them.

Winner of todo item 5 is 0.4.0-054, four runs in.

## Closing run for todo item 5

`0.4.0-054` against `0.4.0-052`, the version the item started from: **H1 accepted**, 52.41 %,
3148 games.

It is the same pairing as the run under 0.4.0-054 itself, which gave 50.46 % over 17559 games, and
the two numbers are a good illustration of why the closing rule exists — this time in the other
direction. A run that reaches its bound early does so because it was fluctuating upwards, and 3148
games at 52.41 % overstates the case as much as the long run understates nothing.

Pooled over both runs: 10510.5 of 20707 points = 50.76 %, **≈ +5.3 Elo**. That is the number for
the item.

## 0.4.0-057 — quiescence tries the tt move first

Neither path offered it. The capture list is selected by weight only, so the tt move got a weight
above every capture; the evades entered the stage machine behind the stage that offers the tt move
and now start at that stage.

Which tt moves actually took part differs between the two paths. In the capture path only
capturing ones: `computeCaptures` generates the non silent moves alone, and `selectProposedMove`
searches exactly that list, so a quiet tt move is not found and gets no weight. In the evades path
any move of the evade list can be the tt move, quiet king moves included — which is correct there,
the quiescence searches all evades when in check.

- EPD nodes: 56240905 → 56326178 (+0.15 %), success rate unchanged at 23 %
- SPRT vs 0.4.0-054 at 5+0.01: **H0 accepted**, 49.34 %, ≈ −4.6 Elo, 9826 games

Reverted, `dead/qs-ttmove`.

The node count already said the reach is small: the early tt return above the move loop cuts on
most tt hits, so a tt move is rarely available down there at all — that is todo item 8.

What is left is the same pattern that sank 0.4.0-039 and 0.4.0-040: a rule placed ahead of the
material order. In the quiescence the order is the value of the captured piece, and pulling a tt
move that may be a pawn capture in front of a queen capture costs more than the hash knowledge is
worth. Three attempts now, all lost, always in that shape.

A split into the two halves was not run. If it is worth a retry, the capture half is the suspect —
the evades half only adds a stage that offers a move which is in the evade list anyway.

## 0.4.0-058 — aspiration window: delta term repaired and tuned

`setSearchResult` overwrote `_positionValue` before the difference was taken, so the delta term of
the window size was always zero and a value that jumped between iterations never widened the
window. Repaired, and the window size given a coefficient per influence — the two delta cases
independent of each other instead of one being the other divided by ten.

CLOP over the six coefficients, 5000 samples, 114 min. All of them land close to where they stood:
15 → 12, 10 → 10, 100 → 106, 10 → 12, 5 → 4, 30 → 25.

- EPD nodes: 56240905 → 57370149, success rate unchanged at 23 %
- SPRT vs 0.4.0-054 at 5+0.01: **undecided**, 50.01 %, LLR −0.33 after the full 20000 games

## 0.4.0-059 — the same fix with the original values

Since the tuned values came out flat, the second run tested the repaired delta term on its own.

- EPD nodes: 56240905 → 55953846
- SPRT vs 0.4.0-054 at 5+0.01: **H0 accepted**, 49.43 %, ≈ −4.0 Elo, 11827 games

Both reverted, `dead/aspiration-delta`.

The term is now **out of the code** rather than silently computing zero: the window has no delta
part any more, `calculateWindowSize` does not take the argument, and a comment records why. Node
count after the removal 56240905, identical to 0.4.0-054 — the bug had made the term inert, so
deleting it changes nothing.

Why a wider window on a jumping value hurts is worth a thought: the delta is large exactly when the
last iteration moved a lot, and a window opened wide there searches the whole node with a real
window instead of failing fast and re-searching. The re-search is apparently the cheaper of the
two. The four remaining coefficients stay tunable, they were confirmed at their hand written
values.

## 0.4.0-060 — IIR in PV nodes only

Fifth experiment of todo item 5, the counter check to 0.4.0-054: cut nodes out of the reduction
again, to see what the cut node half is actually worth.

- EPD nodes: 56240905 → 82676622, success rate 23 % → 26 %
- SPRT vs 0.4.0-054 at 5+0.01: **H0 accepted**, 48.79 %, ≈ −8.4 Elo, 5597 games

Reverted, `dead/iir-pvonly`. The cut nodes carry the item: without them the reduction saves almost
nothing (82.7 against 56.2 million nodes) and loses 8.4 Elo. `0.4.0-054` stands.

## 0.4.0-061 — quiescence tt return bound to a null window, plus the isPV flag

The early return fired in every node, which left the stand pat refinement below it unreachable in
nodes with a real window. Bound to a null window again, and additionally firing in a pv node when
the entry carries the `isPV` flag — a value from a real window search may cut a pv node.

- EPD nodes: 56240905 → 56052024 (−0.3 %), success rate 23 % → 24 %
- SPRT vs 0.4.0-054 at 5+0.01: **H0 accepted**, 49.17 %, ≈ −5.8 Elo, 8214 games

Reverted, `dead/qs-ttpv`. The plain guard had already lost once, and the `isPV` addition does not
rescue it. Nothing is left to vary here: the return is either unconditional, which is the current
code, or guarded, which loses in both forms tried. Item closed.

The node count says why the stand pat refinement is not the prize it looked like: making it
reachable moves 0.3 % of the nodes. What the guard costs instead is every cheap tt cutoff it gives
up in a pv node.

## In progress — normal search time (todo item 9)

`computeAverageTime` multiplied the fair time slice by a factor clamped to 1.0 below five minutes
of remaining time, reaching 2.0 only beyond two hours — at every time control the engine actually
plays it did nothing. Below it sat a hard halving at 10000 ms with an increment of one millisecond
or less. Both replaced by

```
share = shareMin + (shareMax - shareMin) * timeLeft / (timeLeft + halfTime)
```

monotone, saturating, continuous in every derivative.

The tables below list the time one move gets, every fifth move, under the assumption that every
move takes exactly the normal time and no mode factor applies. The clock is simulated: each move
costs its own time and gains the increment.

**5 s + 10 ms**

| move | 054 | 062 | 064 / 065 |
|---:|---:|---:|---:|
| 1 | 90 ms | 115 ms | 135 ms |
| 6 | 90 ms | 112 ms | 129 ms |
| 11 | 90 ms | 110 ms | 124 ms |
| 16 | 90 ms | 107 ms | 117 ms |
| 21 | 90 ms | 104 ms | 109 ms |
| 26 | 91 ms | 100 ms | 103 ms |
| 31 | 80 ms | 85 ms | 84 ms |
| 36 | 71 ms | 72 ms | 70 ms |
| 41 | 63 ms | 63 ms | 59 ms |
| 46 | 57 ms | 54 ms | 50 ms |
| 51 | 51 ms | 46 ms | 42 ms |
| 56 | 45 ms | 40 ms | 36 ms |
| 61 | 41 ms | 35 ms | 31 ms |
| 66 | 37 ms | 31 ms | 27 ms |
| 71 | 33 ms | 27 ms | 23 ms |
| 76 | 30 ms | 24 ms | 20 ms |
| 81 | 28 ms | 22 ms | 19 ms |
| 86 | 26 ms | 20 ms | 17 ms |
| 91 | 24 ms | 19 ms | 16 ms |
| 96 | 22 ms | 16 ms | 14 ms |
| 101 | 20 ms | 16 ms | 14 ms |
| 106 | 19 ms | 15 ms | 13 ms |
| 111 | 18 ms | 14 ms | 13 ms |
| 116 | 17 ms | 14 ms | 11 ms |
| 121 | 16 ms | 12 ms | 11 ms |
| 126 | 15 ms | 12 ms | 11 ms |
| 131 | 15 ms | 12 ms | 11 ms |
| 136 | 14 ms | 11 ms | 11 ms |
| 141 | 13 ms | 11 ms | 11 ms |
| 146 | 13 ms | 11 ms | 11 ms |
| 151 | 13 ms | 11 ms | 10 ms |
| 156 | 12 ms | 11 ms | 10 ms |
| 161 | 12 ms | 11 ms | 10 ms |
| 166 | 12 ms | 11 ms | 10 ms |
| 171 | 11 ms | 11 ms | 10 ms |
| 176 | 11 ms | 10 ms | 10 ms |
| 181 | 11 ms | 10 ms | 10 ms |
| 186 | 11 ms | 10 ms | 10 ms |
| 191 | 11 ms | 10 ms | 10 ms |
| 196 | 11 ms | 10 ms | 10 ms |

**20 s + 100 ms**

| move | 054 | 062 | 064 / 065 |
|---:|---:|---:|---:|
| 1 | 422 ms | 508 ms | 618 ms |
| 6 | 422 ms | 500 ms | 592 ms |
| 11 | 422 ms | 492 ms | 562 ms |
| 16 | 422 ms | 481 ms | 535 ms |
| 21 | 422 ms | 472 ms | 503 ms |
| 26 | 422 ms | 458 ms | 472 ms |
| 31 | 381 ms | 402 ms | 400 ms |
| 36 | 345 ms | 355 ms | 340 ms |
| 41 | 314 ms | 313 ms | 293 ms |
| 46 | 286 ms | 278 ms | 255 ms |
| 51 | 263 ms | 250 ms | 224 ms |
| 56 | 242 ms | 225 ms | 199 ms |
| 61 | 224 ms | 205 ms | 181 ms |
| 66 | 208 ms | 187 ms | 165 ms |
| 71 | 194 ms | 173 ms | 152 ms |
| 76 | 182 ms | 161 ms | 141 ms |
| 81 | 171 ms | 150 ms | 134 ms |
| 86 | 162 ms | 142 ms | 127 ms |
| 91 | 154 ms | 136 ms | 123 ms |
| 96 | 147 ms | 129 ms | 118 ms |
| 101 | 141 ms | 124 ms | 115 ms |
| 106 | 136 ms | 120 ms | 112 ms |
| 111 | 131 ms | 117 ms | 109 ms |
| 116 | 127 ms | 114 ms | 107 ms |
| 121 | 124 ms | 112 ms | 106 ms |
| 126 | 121 ms | 109 ms | 106 ms |
| 131 | 118 ms | 108 ms | 104 ms |
| 136 | 116 ms | 106 ms | 103 ms |
| 141 | 114 ms | 105 ms | 100 ms |
| 146 | 112 ms | 105 ms | 100 ms |
| 151 | 111 ms | 104 ms | 100 ms |
| 156 | 109 ms | 104 ms | 100 ms |
| 161 | 108 ms | 101 ms | 100 ms |
| 166 | 107 ms | 100 ms | 100 ms |
| 171 | 106 ms | 100 ms | 100 ms |
| 176 | 105 ms | 100 ms | 100 ms |
| 181 | 105 ms | 100 ms | 100 ms |
| 186 | 104 ms | 100 ms | 100 ms |
| 191 | 104 ms | 100 ms | 100 ms |
| 196 | 103 ms | 100 ms | 100 ms |

**60 s + 1 s**

| move | 054 | 062 | 064 / 065 |
|---:|---:|---:|---:|
| 1 | 1967 ms | 2189 ms | 2585 ms |
| 6 | 1967 ms | 2176 ms | 2502 ms |
| 11 | 1967 ms | 2150 ms | 2406 ms |
| 16 | 1967 ms | 2122 ms | 2318 ms |
| 21 | 1968 ms | 2101 ms | 2219 ms |
| 26 | 1968 ms | 2066 ms | 2125 ms |
| 31 | 1844 ms | 1904 ms | 1895 ms |
| 36 | 1736 ms | 1767 ms | 1712 ms |
| 41 | 1641 ms | 1643 ms | 1571 ms |
| 46 | 1559 ms | 1544 ms | 1454 ms |
| 51 | 1488 ms | 1460 ms | 1363 ms |
| 56 | 1425 ms | 1385 ms | 1292 ms |
| 61 | 1371 ms | 1325 ms | 1233 ms |
| 66 | 1323 ms | 1271 ms | 1188 ms |
| 71 | 1282 ms | 1229 ms | 1151 ms |
| 76 | 1246 ms | 1191 ms | 1121 ms |
| 81 | 1214 ms | 1161 ms | 1098 ms |
| 86 | 1187 ms | 1134 ms | 1079 ms |
| 91 | 1163 ms | 1112 ms | 1063 ms |
| 96 | 1142 ms | 1094 ms | 1051 ms |
| 101 | 1124 ms | 1078 ms | 1009 ms |
| 106 | 1108 ms | 1065 ms | 1000 ms |
| 111 | 1094 ms | 1054 ms | 1000 ms |
| 116 | 1082 ms | 1045 ms | 1000 ms |
| 121 | 1072 ms | 1038 ms | 1000 ms |
| 126 | 1062 ms | 1000 ms | 1000 ms |
| 131 | 1054 ms | 1000 ms | 1000 ms |
| 136 | 1047 ms | 1000 ms | 1000 ms |
| 141 | 1041 ms | 1000 ms | 1000 ms |
| 146 | 1036 ms | 1000 ms | 1000 ms |
| 151 | 1032 ms | 1000 ms | 1000 ms |
| 156 | 1027 ms | 1000 ms | 1000 ms |
| 161 | 1000 ms | 1000 ms | 1000 ms |
| 166 | 1000 ms | 1000 ms | 1000 ms |
| 171 | 1000 ms | 1000 ms | 1000 ms |
| 176 | 1000 ms | 1000 ms | 1000 ms |
| 181 | 1000 ms | 1000 ms | 1000 ms |
| 186 | 1000 ms | 1000 ms | 1000 ms |
| 191 | 1000 ms | 1000 ms | 1000 ms |
| 196 | 1000 ms | 1000 ms | 1000 ms |

Two things the tables show. The old code is flat across all three time controls, which is the
point of the item — the factor that was supposed to make a long game slower never left its lower
clamp. And the increment carries most of the load: the times barely fall until the forecast stops
shrinking around move 26, because each move gets its own increment back.

`timeShareMin` came out at 135 in the first run, 5+0.01, 2000 samples, 45 min, tagged
**`0.4.0-062`**. That is a quarter more time per move than the old code takes and the opposite of
what the item assumed — the expectation was that a short time control should be played relatively
faster.

`timeShareMax` came out at 168 in the second run, 60+1, stopped at 1700 of 2000 samples for a
pending reboot, tagged **`0.4.0-063`**. The estimate had plateaued: after rising from 153 at 600
samples the last twenty readings all sit between 165 and 169.

So the share runs from 135 % of the fair slice at an empty clock to 168 % at a full one, 160 % at
60 seconds left. The old code was flat at 100 %. The direction the item expected does hold — more
clock, more time per move — it just sits an entire level higher than assumed.

- SPRT `0.4.0-062` vs `0.4.0-054` at 5+0.01: **H1 accepted**, 52.86 %, ≈ **+19.9 Elo**, 2602 games

The largest single gain of the whole series, and it comes from spending 35 % more time per move.
Every SPRT of this item runs against `0.4.0-054`, at all three time controls, because the goal is
a version that is better at each of them and above all at 60+1.

### What the engine really spends

The ini now writes a pgn with the clock and nothing else; `test/tools/movetime-stats.py` turns it
into the blocks of five above. From the 7705 moves `0.4.0-062` played in that run:

| moves | formula | mean | median | stddev | max |
|---:|---:|---:|---:|---:|---:|
| 1-5 | 115 ms | 118 ms | 100 ms | 47 ms | 400 ms |
| 11-15 | 110 ms | 111 ms | 90 ms | 47 ms | 420 ms |
| 21-25 | 104 ms | 105 ms | 90 ms | 46 ms | 410 ms |
| 31-35 | 85 ms | 75 ms | 70 ms | 34 ms | 340 ms |
| 41-45 | 63 ms | 55 ms | 50 ms | 25 ms | 220 ms |

The mean tracks the formula almost exactly for the first thirty moves, so the normal time is
really what the engine aims at. The median sits well below it: the distribution is skewed to the
right, most moves stop early at the 0.7 or 0.8 threshold and single moves reach four times the
normal time — which is exactly the critical mode factor of 4. From move 30 the practice falls
below the formula, there the maximum time caps it.

### 0.4.0-064 — both share values tuned at 20+0.1

CLOP over `timeShareMin` and `timeShareMax` at 20+0.1, 2500 samples, 5 h: 135 → 155 and 168 → 168.
`shareMax` did not move, which was expected — at 20 seconds left the two sit at 50:50 in the share
and the weight shifts towards `shareMin` as the clock runs down, so that run can barely see
`shareMax`.

- SPRT vs `0.4.0-054` at 20+0.1: **H1 accepted**, 51.82 %, ≈ **+12.7 Elo**, 3702 games

`shareMin` has now risen from 100 to 135 at 5 seconds and to 155 at 20. Together with 168 the
share is nearly flat between 160 and 168 percent, so what is left of the time dependence is little
more than a constant. The engine was simply playing too fast, at every time control.

**A run thrown away, worth recording.** The first attempt at this SPRT passed `tc=20+0.1` after the
second `--engine` block, where it is an option of that engine alone: 064 played with 20 seconds
against 054 with the 5 from the ini and won 87.69 % of 337 games. Nothing in the output says so —
the only signal is the absurd number. The pgn showed it in two lines, 0.5 to 0.8 seconds a move
against 0.07 to 0.09. A time control override belongs in `--each`, before the engines; the rule is
in CLAUDE.md now. The two CLOP runs are not affected, they define a single engine both sides are
derived from, and their runtimes match the time control they were given.

Still open for the item: the formula rebuild — a saturating `movesToGo` instead of the kinked
maximum and the mode factors as coefficients — plus the pieces Spike had that Qapla lacks.

## 0.4.0-065 — time formulas reformulated

`movesToGo` was `max(start - movesPlayed, keep)`, a kink where the slope jumps from −1 to 0. It is
a soft maximum now, `keep + s * ln(1 + exp((start - played - keep) / s))`, which at s = 0.5 gives
the same integer for every ply count from 0 to 400. The four mode factors became coefficients in
percent with the defaults the hard values had. Behaviour identical to `0.4.0-064`.

- SPRT vs `0.4.0-054` at 5+0.01: **H1 accepted**, 52.38 %, ≈ **+16.6 Elo**, 3105 games

## 0.4.0-066 — normal time capped against the maximum

The normal time is the budget the search plans against: it starts another iteration while below
0.7 of it and another root move while below 0.8. Nothing tied that budget to the maximum, so the
room between the deepening decision and the hard cut shrank over the game — at 60+1 from eleven
times the gate down to 1.2 by move 80, and with the critical factor of 4 from move 42 on there is
none left at all. Every iteration begun there dies mid tree and buys nothing for the move choice.

`normalTime = min(normalTime, maxTime * 100 / timeAvgCapDivisor)`, the divisor never below 100 so
the normal time stays under the maximum by construction. CLOP at 20+0.1, stopped at 950 of 2000
samples: 220.

- SPRT vs `0.4.0-065` at 20+0.1: **H0 accepted**, 49.16 %, ≈ −5.8 Elo, 7228 games

Reverted, `dead/time-avg-cap`.

The reasoning was sound and the measurement says no. What it means is that the work in an aborted
iteration is not lost after all: the transposition table keeps it, and the next move starts from a
tree that is already searched deeper. Cutting the budget to hold every iteration inside the maximum
gives up more than the aborted iterations cost. Spike has the same construction and the same
missing cap, which is worth knowing — it is not an oversight there either.

## 0.4.0-067 — the same cap with divisor 150

Second attempt with a milder cap, at 5+0.01 because it decides faster.

- SPRT vs `0.4.0-065` at 5+0.01: **H0 accepted**, 49.59 %, ≈ −2.9 Elo, 15462 games

Reverted, `dead/time-avg-cap-150`. Much closer than 220 and it still needed 15462 games to reach
the bound, but on the wrong side of it. The cap is out of the code for good, and so is
`timeIncrementShare`, which never had an effect at 100 percent.

Two runs on the same idea, both negative, and the milder one closer to neutral: the loss scales
with how hard the budget is cut. That is the shape of a change that costs something real and buys
nothing — the aborted iterations were never the waste they looked like, the transposition table
carries their work into the next move.
## Items 10 to 14, worked in parallel on branch `todo-10-14`

The branch starts at `373bb20b`, right before the ClockManager work of item 9, which runs on
another machine at the same time. Its versions take the block from `0.4.0-081` upwards so that
the two machines cannot collide on a tag. Every run in this block measures against the state at
the branch point, which is `0.4.0-054` behaviour - `0.4.0-057`, `-060` and `-061` were all
reverted, and the EPD node count of 56240905 at the branch point confirms it.

## 0.4.0-081 - forward futility honours ttValueIsLessOrEqualAlpha

Todo item 13. The guard stood in the code as a commented out line, with the note that it never
had any effect because `setFromParentNode` reset the flag between `probeTT` and the call. That
note is out of date: the tt bound flags are deliberately left standing there today, so the line
is reachable and could be measured for the first time.

- EPD nodes: 56240905 -> 54663722 (-2.8 %), success rate 23 % -> 24 %
- SPRT vs the branch point at 5+0.01: **undecided**, 50.02 %, LLR -0.21 after the full 20000
  games (5216 / 9578 / 5206), 98 min

Reverted, `dead/ff-ttalpha`. Node count after the revert 56240905, identical to the baseline.

Two things are worth keeping. The first is that the guard is anything but inert: it moves 2.8 %
of the nodes and lifts the EPD success rate by a point. Skipping the pruning searches the node
properly instead of guessing, and the better tt entry that comes out of it apparently saves more
nodes elsewhere than the skipped cutoff costs - yet none of that turns into Elo.

The second is the shape of the run. At 4208 games the LLR stood at -1.99 of the -2.94 bound and
the winrate at 48.9 %; it looked decided. It ended at -0.21 and 50.02 %. With bounds 5 Elo apart
the swing over thousands of games is larger than the effect being measured, which is exactly why
the log records the final number and nothing else.

## 0.4.0-082 - the loosing captures ordered by their exchange value

Todo item 14, in the one shape the area had not been tried in. The captures the SEE rates as
loosing are deferred out of the capture stage and come back in `REMAINING_MOVES` in the order the
move generator produced them - the only place in the move ordering where no order exists at all.
`computeExactExchangeValue` is back from `0.4.0-042`, but it runs only for a capture the selection
actually reaches and has just found loosing, not for every capture in the preparation stage.

- EPD nodes: 56240905 -> 54575345 (-3.0 %), success rate 23 % -> 22 %, EPD runtime 3.39 s -> 3.08 s
- SPRT vs the branch point at 5+0.01: **H0 accepted**, 49.49 %, about -4 Elo +- 2, 12721 games

Reverted, `dead/see-loosing-order`. Node count after the revert 56240905.

The interesting part is that it is cheaper and still worse: 3 % fewer nodes, a faster run, and
-3.5 Elo. Whatever the generated order of the loosing captures is, it beats sorting them by how
much material the exchange loses. A plausible reading is that the exchange value answers the wrong
question down there - a capture that loses a rook for a bishop may still be the move that saves the
game, and the generator order at least keeps the cheap pieces first by accident of the piece loop.

This is the fourth change to the capture ordering that lost: recapture priority (`0.4.0-039`,
-4.5), queen promotion priority (`0.4.0-040`, flat), exchange value as the capture weight
(`0.4.0-042`, -6.7) and now the order of the loosing captures. The one variant still untried is a
tie break by the capturing piece inside an equal captured value - real MVV/LVA, where today only
the MVV half exists. Item closed without it.

## 0.4.0-083 - opposite coloured bishops, scaled through the signature hash

Todo item 10, first attempt. `KBP*KBP*` registered as an endgame pattern, scaling the value by
45, 50, 65, 85 and 100 percent for a pawn surplus of 0 to 4 and more. Hand written, no CLOP - the
material is far too rare in a normal game for a run to find a signal on it.

- Activation shown on the static evaluation, not on the EPD node count: the wmtest positions do
  not reach this material. Eight positions of the set, baseline against new: -94/-51, 241/116,
  178/85, -435/-287, 359/175, 106/63, -446/-295, -140/-74
- SPRT on the opposite coloured bishop start set at 5+0.01: **undecided**, 50.02 %, LLR 0.05
  after the full 20000 games

The version has a construction fault, found afterwards by comparing the moves the two engines
choose on the set: 9 of 30 differed, which is far more than a scaling that is order preserving
inside its own material class should produce. The reason is the contract of the signature hash.
An entry there **replaces** the value, so `lazyEval` takes the endgame branch and skips the tempo
bonus and the fifty move damping, `result -= result * (halfmoves - 20) / 250`. That damping pulls
towards the draw as well - the version switched it off in exactly the positions it wanted pulled
towards the draw, and the flat result is two opposite effects measured against each other.

A second lesson sits in the start position set. Inside `KBP*KBP*` with a fixed surplus every leaf
is scaled by the same factor, so the minimax result is too and the move choice cannot change. What
the scaling really decides is whether to *enter* such an endgame - and a set that starts inside one
does not contain that decision. The set is the wrong instrument for this change, however well it
covers the material.

## 0.4.0-084 - the same scaling, applied last

The scaling moved out of the signature hash to the end of `lazyEval`, after the tempo bonus and
the fifty move damping, which is where a scaling of the finished value belongs. The material test
is one and plus one compare on the piece signature instead of a hash lookup. The factors are
unchanged.

- EPD nodes: 56240905 -> 55970930, success rate unchanged at 23 %
- Static evaluation now baseline times the factor exactly: -94/-47, 241/120, 178/89, -435/-282,
  359/179, 106/68, -446/-289, -140/-70
- SPRT vs the branch point at 5+0.01: **H1 accepted**, 50.85 %, about +6 Elo +- 3, 8623 games

- SPRT on the opposite coloured bishop start set: **H0 accepted**, 49.89 %, 15324 games

Kept. Two thirds of an hour of runtime separates it from `0.4.0-083`, and the whole difference is
where the multiplication happens.

The two runs together are the interesting part. On the start position set the change is worth
nothing, slightly negative even; in normal games it is worth six Elo. That is precisely what the
mechanism predicts: inside `KBP*KBP*` the scaling multiplies every leaf by the same factor and
cannot change a move, it only decides whether such an endgame is worth entering - and that
decision does not occur in a set that starts inside one. The item asked for the special set
because the material is too rare in the standard book. It is too rare there, and the standard book
is still the only place the change can be measured.

## 0.4.0-085 - the space evaluation switched on

Todo item 12. `spaceWeightMg` stood at 0, which made the term inert, and the call in `lazyEval`
was commented out on top of that. Both switched on, at a weight of 100 - a factor of 1.0 on the
raw bonus, so the term exactly as the port defines it.

A CLOP run came first: 2000 samples over -40 to 40, centred on the 0 the value stood at, estimate
**-2.1**. That is the null point. The run was then deliberately set aside and the ported weight
measured instead, on the argument that a run cannot learn from an inert term what the term would
be worth switched on. Activating it at weight 0 is behaviour neutral, the node count stayed at
55970930, which confirms the CLOP engine only ever differed in the weight.

- EPD nodes: 55970930 -> 56980971, success rate 23 % -> 22 %
- SPRT vs 0.4.0-084 at 5+0.01: **H0 accepted**, 47.18 %, about -20 Elo +- 5, 2641 games

Switched off again. The two measurements agree and the game result is the harsher of the two: the
term is not merely worthless at its ported weight, it costs twenty Elo. CLOP pointing at the null
point was the correct answer, not a failure to see a signal.

The code stays in `eval/space.h` and `eval/space.cpp`, with the number written at the call in
`lazyEval` and at the default weight. It is measured now rather than suspected, which is worth
more standing in the code than the same lines would be worth deleted. Kept as `dead/space-weight`.

## 0.4.0-086 - the pawn shield activated and tuned

Todo item 11. `computePawnShieldValue` had been written but nothing ever called it; the index
lookup already carried a `kShield` entry for it. It is now added to the attack value of the side
whose king is examined, so it shares the midgame scaling of the king attack term and disappears
with it towards the endgame.

Before tuning, the eight factors had to be given a shape a run can work on. Both kings get the
same term and the two are subtracted from each other, so a constant added to all eight cancels
out - up to the rounding of the midgame scaling it changes nothing at all. That is a degree of
freedom carrying no information, and no run could have resolved it. Index 7, the full shield, is
pinned at 0 and the other seven are measured against it; the original set shifted by -10 is the
same evaluation.

CLOP over the seven, 5000 samples, 115 min:

| index | pawns | before | estimate | taken |
|---|---|---|---|---|
| 0 | none | -18 | -12.93 | -13 |
| 1 | east | -19 | -19.06 | -19 |
| 2 | west | -19 | -24.29 | -24 |
| 3 | west+east | -15 | -17.49 | -17 |
| 4 | front | -19 | -15.10 | -15 |
| 5 | front+east | -14 | -7.69 | -8 |
| 6 | front+west | -5 | -9.96 | -10 |

Indices 5 and 6 are mirror images of each other and had stood 9 apart, which was always suspect.
The run pulled them to -8 and -10. Agreement of that kind between two values it optimises
independently is not what noise produces, and it is the best evidence the run found something.

Not tuned together with the other king attack parameters as the item asked: seven shield values
plus seven attack support points plus the queen factor are 15, and a run takes at most 10.

- EPD nodes: 55970930 -> 56158265, success rate 23 % -> 22 %
- SPRT vs 0.4.0-084 at 5+0.01: **H1 accepted**, 51.11 %, about +8 Elo +- 3, 6783 games

Kept.

## Closing run for items 10 to 14

Two of the five items survived, and each of them was accepted at alpha = 0.05 against whatever
the head was at the time. Their numbers must not be added up, so the head was measured against the
branch point once more.

- SPRT `0.4.0-086` vs the state at `373bb20b` at 5+0.01, the standard bounds: **H1 accepted**,
  51.19 %, 6340 games

A second closing run followed, with the bounds placed where the question actually is instead of at
the standard +-2/+3:

- SPRT `0.4.0-086` vs the state at `373bb20b`, H0 = 0, H1 = 10: **H1 accepted**, 52.68 %, 1662
  games, 8 min

### What the closing runs say, and what the first version of this entry got wrong

They say the two survivors together are worth at least 10 Elo.

The first version of this entry said something else. It put the summed single runs, about 14 Elo,
against the first closing run, about 8, and explained the gap as the price of stopping at a bound.
That explanation was invented. The gap is 5 Elo against a standard error of the difference of
about 5 - one sigma, nothing to account for.

Two things went wrong and both are worth naming.

The first is arithmetic dressed up as precision. Writing 8.3 claims the value is known to better
than a tenth. With 6340 games and this draw rate the variance per game is 0.129, the standard
error of the score is 0.45 %, and that is about 3 Elo at one sigma. The correct way to write that
number is "about 8 Elo", or "8 +- 3". The spurious decimal made two indistinguishable figures look
like two different results, and the story followed the decimal.

The second is reading an SPRT as a measurement. It stops the moment the LLR reaches a bound, and
the score at that moment is biased in the direction that caused the stop. The second closing run
shows it plainly: same two engines, and it came out at 52.68 % after 1662 games where the first
had 51.19 % after 6340. The short run is the hotter one, which is why it was short.

Taken together - they are independent samples of the same comparison - 8002 games at 51.50 %, so
**about 10 Elo, +- 3**. The sum of the two single runs, about 14, sits inside that. Whatever the
first version of this entry claimed about the sum being inflated has no support in the data, and
if anything they lean the other way.

The Elo below is the score at the stopping point converted to Elo, with one sigma from the game
count and the draw rate of that run. It is a label on a decision, not a measurement - and the
error bars are the size of the effects being looked for.

| Item | Tag | Result |
|---|---|---|
| 13 forward futility honours the tt bound | `0.4.0-081` | undecided at 50.02 %, 20000 games |
| 14 loosing captures by exchange value | `0.4.0-082` | H0, 49.49 %, about -4 +- 2 Elo |
| 10 opposite bishops through the signature hash | `0.4.0-083` | flat, construction fault |
| 10 opposite bishops scaled last | `0.4.0-084` | **H1, 50.85 %, about +6 +- 3 Elo, kept** |
| 12 space evaluation at its ported weight | `0.4.0-085` | H0, 47.18 %, about -20 +- 5 Elo |
| 11 pawn shield activated and tuned | `0.4.0-086` | **H1, 51.11 %, about +8 +- 3 Elo, kept** |

Three of the six versions were measured on an instrument that first had to be repaired: item 10
needed a start position set that then turned out to be unable to see the effect, item 12 needed a
CLOP run whose answer was set aside, and item 13 needed the code to be reachable at all. The
runtime went into that as much as into the games.

## 0.4.0-087 - material balance re-tuned, and dropped again

Not a todo item. The piece values had been optimized once as `0.4.0-026` (`f830fb9`) and rolled
back in `464ba8e` with the note that they lost the final tournament against `0.4.0-025a`. That
tournament was broken: `025a` won 150 games on time and came out rated far too high, so every
version measured against it afterwards was judged against a number that did not exist. Nothing
had been tuned on the material balance since, so the rollback stood on a comparison worth
nothing - reason enough to run it again.

CLOP over 5000 samples, 117 min, the pawn left fixed at 80/95 as the scale. A common factor over
all material values is a degree of freedom a run resolves badly, and the pawn is what every other
value is read against; `0.4.0-026` had left it alone for the same reason.

| value | 025a | CLOP | taken | 0.4.0-026 had |
|---|---|---|---|---|
| knight mg | 360 | 363 | 365 | 365 |
| knight eg | 310 | 308 | 310 | 310 |
| bishop mg | 360 | 363 | 365 | 365 |
| bishop eg | 330 | 331 | 330 | 340 |
| rook mg | 560 | 576 | 575 | 550 |
| rook eg | 570 | 564 | 565 | 570 |
| queen mg | 1035 | 1072 | 1070 | 1150 |
| queen eg | 1085 | 1060 | 1060 | 1150 |

- EPD nodes: 56158265 -> 55782709, success rate 22 % -> 23 %
- SPRT vs `0.4.0-086` at 5+0.01: **H0 accepted**, 49.23 %, about -5 Elo +- 3, 8666 games

Reverted, `dead/material-retune`. Node count back at 56158265.

Two things are worth keeping. The two runs, four months apart and on different code, both put the
minor pieces at 365 in the midgame and both move the midgame queen up - independently, and from
different starting points. That is the part of the picture that reproduces. What does not
reproduce is the size: 026 wanted the queen 115 higher, this run 35, and the endgame queen moves
the other way entirely.

The other is what the run does not settle. CLOP optimises in self play, where both sides carry the
same shifted values, and material values are the classic case where that says least about play
against another engine. The SPRT says these particular values lose; it does not say the 025a
values are right. Answering that needs the final tournament against the field, not another run of
the engine against itself.

## 0.4.0-088 - end of branch `todo-10-14`, for the final tournament

Not a change of its own. It is the end of the branch that worked todo items 10 to 14, tagged so
that the tournament against the field has a clean version number to run.

What is in it, against the branch point `373bb20b`:

- **0.4.0-084**, opposite coloured bishops scaled towards the draw, at the end of `lazyEval`
- **0.4.0-086**, the pawn shield activated and its seven factors tuned

Everything else that was tried is reverted and present only as a comment at the place where the
idea sits: the futility guard on the tt bound (`0.4.0-081`), the exchange value order of the
loosing captures (`0.4.0-082`), the space evaluation (`0.4.0-085`) and the re-tuned material
values (`0.4.0-087`). Their code is on the `dead/` branches.

- EPD nodes: 56240905 at the branch point -> 56158265, success rate 23 % -> 22 %
- SPRT vs the branch point at 5+0.01, standard bounds: H1 accepted, 51.19 %, 6340 games
- SPRT vs the branch point, H0 = 0 and H1 = 10: H1 accepted, 52.68 %, 1662 games
- Both pooled, 8002 games at 51.50 %: about 10 Elo +- 3

The final tournament against the field is still to run. Self play is what all of the above rests
on, and this is the version that has to prove itself somewhere else - the more so because the last
time a version was judged against that field, the field measurement itself was broken and the
error stood for four months, see `0.4.0-087`.

## 0.4.0-089 — the two lines merged

Branch `todo-10-14` merged into the time management line. The two touch different code: items 10
to 14 sit in the eval, item 9 in the ClockManager, and nothing had to be decided by hand outside
the two plan files.

The node count is the proof. Nothing in the time management can be seen at a fixed depth —
`isInfiniteSearch` short circuits the whole computation — so the merge has to give exactly what the
branch end gave: **56158265**, and it does.

What the merged version carries against `0.4.0-054`:

| | measured at | |
|---|---|---|
| item 9, normal search time | 5+0.01 | ≈ +16.6 Elo, 3105 games |
| item 9, normal search time | 20+0.1 | ≈ +12.7 Elo, 3702 games |
| items 10 to 14, eval | 5+0.01 | ≈ +10 Elo ± 3, 8002 games pooled |

Both figures rest on self play and neither has been measured at 60+1, which is still open for
item 9.

## Notes on reading this log

Seven SPRTs ran in sequence over the same code area, keeping whatever passed. At alpha = 0.05
each single run has a 5 % chance of accepting a change that is worth nothing, and over a chain
that adds up. A closing SPRT of the head against 0.4.0-035 is the honest number for the two
survivors, not the sum of the two individual gains.

## 0.5.0-002 — quiescence ToDo 4, the `doFutilityOnCapture` guard removed

Reverted. SPRT against `0.5.0-001` at 5+0.01, standard bounds: **H0 accepted** after 6532 games. EPD nodes 56158265 → 56158290, different.

The guard turns futility pruning off for a capture whose owner is down to two pieces or fewer,
where the evaluation is no longer a smooth function of material. That the EPD run barely reaches
such positions and the games reject the removal is the useful part of this entry: a node
count difference near zero says the test set does not reach the change, not that the change is
harmless. Code on `dead/qs-todo4`.

## 0.5.0-003 — quiescence ToDo 3, only queen promotions exempt from the capture pruning

Reverted, and it never was a change. `MoveList::addPromote` files the queen promotion as the only
non silent promotion; rook, bishop and knight promotions are silent, and quiescence iterates the
non silent moves alone. Inside `computePruneForewardValue`, `move.isPromote()` and
`getPieceType(move.getPromotion()) == QUEEN` are therefore the same predicate, for every position.

Identical EPD node count, 56158265, confirming the argument. No SPRT was run — there were not two
programs to compare. Code on `dead/qs-todo3`.

## 0.5.0-004 — the two mate distance cutoffs at the quiescence node entry removed

Reverted. SPRT against `0.5.0-001` at 5+0.01, standard bounds: **H0 accepted** after 12540 games. Identical EPD node count, 56158265.

The pair of entries this log should be read together with `0.5.0-002`. Both changes were invisible
in the fixed depth run and both were rejected in games; this one needed 12540 games to settle, twice
the usual. The checks fire when the search window already carries a mate score, which the
aspiration window produces in games and the depth 14 EPD run rarely reaches. Code on
`dead/qs-todomate`.

## 0.5.0-005 — quiescence ToDo 2, node level delta pruning

Reverted. SPRT against `0.5.0-001` at 5+0.01, standard bounds: **H0 accepted** after 6399 games. EPD nodes 56158265 → 54558890, different.

Returning `standPat + queen + margin` when that stays below alpha, with the margin at 200. The
bound is not safe against this evaluation: a capturing promotion gains more than a queen, and the
stand pat value is a full eval whose positional terms move with the capture — only the winning
bonus is guarded against. The ToDo made the CLOP of the margin conditional on H1, so no tuning run
was started, and the failure points at a margin far above the proposed upper limit of 400, not at
the negative values the item expected. Code on `dead/qs-todo2`.

## 0.5.0-006 — quiescence ToDo 5, the beta side probe on the pruning estimate

Reverted, and untestable as written. `SEE::computeExchangeValue` searches a window of ±1 around a
threshold derived from alpha and clamps its result into it, so the pruning estimate is at most
`alpha + 1` and can never exceed beta — for any position and any value of `qsBetaSafetyMargin`.
The CLOP run the item asked for would have tuned a parameter with no effect.

Identical EPD node count, 56158265. The ToDo's own note names the prerequisite, a SEE that cuts at
the beta side, and marks it as not a ToDo yet; that is where the item has to restart. Code on
`dead/qs-todo5`.

## 0.5.0-007 — ToDo 1, no tt cutoff on mate values

Reverted. SPRT against `0.5.0-001` at 10+0.01 with the bounds the item asked for, H0 = −6 and
H1 = −1, maxgames 50000: **H0 accepted** after 6272 games. EPD nodes
56158265 → 54860445, success rate 22 % → 18 %.

`abs(value) < MIN_MATE_VALUE` on the quiescence cutoff and on the one in `SearchNode::probeTT`,
the two places that cut on a tt value. The item was willing to pay a small loss for mate search
stability and set H1 to −1 for exactly that; the run rejects even that, and the drop on `wmtest`,
a mate and tactics set, had already pointed the same way. Blocking the cutoff does not stabilise
the mate search, it discards mate scores the search had proven and makes it prove them again.
Code on `dead/qs-todo1`.

### The round as a whole

Six quiescence ToDos, six reverts, no closing SPRT — the rule for a series exists to check a chain
of accepted changes, and this chain has none. Four SPRTs, 31743 games, about 6½ hours at
concurrency 16 with two runs at a time. Two of the six items were settled by reading the code
instead of running anything. Details in `plan/quiescence-todos-0.5.0.md`.

## 0.5.0-009 — quiescence futility margin with an evaluation dependent part, CLOP values

Reverted. SPRT against `0.5.0-001` at 5+0.01, standard bounds: **H0 accepted** after 6522 games. EPD nodes 56158265 → 56595020, different.

The forward futility margin gets a second term, `(material - eval) * weight / 100`, both from the
view of the side to move, so it widens exactly when the opponent stands better than the material
alone justifies. The reasoning behind it: what the evaluation grants beyond the material sits on
pieces — an advanced passed pawn, the piece carrying a king attack — and capturing such a piece
takes the bonus with it, so the capture gains more than the exchange value says.

The reformulation itself was clean: the weight defaults to 0 and reproduces the old expression
exactly, identical node count with the group flag both false and true. A CLOP run over 3000 samples
estimated `qsAlphaSafetyMargin` 56.19 and `qsEvalMarginWeight` 19.63, rounded to 56 and 20.

The confirming SPRT rejects them. The node count says the term widens the margin on average, and
the older measurements in the code comment at that line (`100: 49%, 35: 50,3%, 40: 49,3%`) say the
engine wants the margin *smaller*, not larger. Two changes pushed that way at once — the fixed
margin from 50 to 56 and the new term — so this run cannot say which one caused the rejection.
`0.5.0-010` isolates the term by putting the fixed margin back. Code on `qs-evalmargin`.

## 0.5.0-010 — the evaluation dependent margin alone, fixed margin back at 50

Reverted. SPRT against `0.5.0-001` at 5+0.01, standard bounds: **H0 accepted** after 5936 games. EPD nodes 56158265 → 58956880, different.

`0.5.0-009` moved two things at once, the fixed margin and the new weight, so it could not say
which one caused it. This run holds the fixed margin at the 50 it always had and changes only
the weight. It loses on its own, by slightly more than the pair did, so the fixed margin move was
not the cause.

The idea behind the term is sound — a captured piece takes its
positional bonus with it — but protecting those captures costs pruning on every other capture in
the position, and that trade is negative here. Code on `qs-evalmargin`.

## 0.5.0-011 — the same weight with the fixed margin at 30

Built, tagged and measured, **SPRT not run**. EPD nodes 55459078, different from the baseline.

Third point of a scan over the fixed margin at weight 20, after 56 and 50, both of which lost. If
it is ever run and wins, it needs a control at fixed margin 30 with weight 0 before the gain is
credited to the new term: two things differ from the baseline in it, and the older measurements at
that line (`35: 50,3%`) suggest a smaller fixed margin may win on its own.

## 0.5.0-008 — mate distance cutoff with `>=` and `<=`

Not decided. SPRT against `0.5.0-001` at 5+0.01 with H0 = −5 and H1 = 0, the bounds of a non
regression test: **inconclusive at the 40000 game limit**. EPD nodes
56158265, identical.

`Search::nonSearchingCutoff` tested `alpha > MAX_VALUE - ply` while `Quiescence::search` tested
`alpha >= MAX_VALUE - ply`. The boundary itself is unreachable — a mate at this ply is worth
exactly `MAX_VALUE - ply` — so `>=` is the correct comparison and the two places now agree.

Undecided is the answer: 40000 games did not separate the correction from the baseline against
bounds of −5 and 0. It is a tidy-up whose effect is provably confined to one boundary case; it is
kept on `qs-matecmp` and not merged, because nothing here argues for it beyond correctness.

## 0.5.0-012 — evaluation dependent margin, author's version, term only in the threshold

Not decided. SPRT against `0.5.0-001`, standard bounds: **inconclusive at 20000 games**, the LLR
stopping just short of the H0 bound. EPD nodes 56053705, different.

The term reached only the SEE threshold, not the returned value. Because `computeExchangeValue`
clamps its result at `threshold + 1`, that caps the return at `alpha - evalMargin + 1`, so in every
node where the term was active *all* captures were pruned — the exact opposite of the intent, which
was to protect them. The version is therefore a different heuristic than the one it was meant to
be: prune harder when the opponent's advantage is positional rather than material. As that
heuristic it was not rejected and not accepted; the run ran out of games near the H0 bound.

The EPD success rate of 29 % against the baseline's 22 % is what a hundred positions can do; the
run over 20000 games says the opposite, and the run is what counts.

## 0.5.0-013 — the same term, corrected into both the threshold and the returned value

Not decided. SPRT against `0.5.0-001`, standard bounds: **inconclusive at 20000 games**. EPD nodes 57257112, different.

The first version of the idea that acts in the direction it was designed for: the node searches
*more*, so the captures carrying a positional bonus are protected from the forward pruning instead
of being cut. Neither accepted nor rejected at the guessed values 30 and 100.

Repeated with the same bounds against the same baseline, `013b`: **H0 accepted** after 15345 games.
Undecided once and rejected once, so unlike `0.5.0-018` the repeat does not overturn the first run,
it sharpens it. No version of this idea ever reached H1, and this is the one that carried it in its
intended form.

The shape is right and free, the coefficients were never fitted - but two CLOP runs and six SPRTs
found nothing to fit them to. Code on `qs-evalmargin-fixed`; the author's revision on
`release0.5` decouples the two coefficients so that the offset sets where the term starts and the
factor how steeply it grows, which is what a CLOP run needs.

## 0.5.0-014 — alpha safety margin 35 instead of 50

Reverted. SPRT against `0.5.0-001`, standard bounds: **H0 accepted** after 18238 games. EPD nodes 56158265 → 56261698, different.

This settles an old comment that used to sit above the parameter, `100: 49%, 35: 50,3%, 40: 49,3%`.
Read as a curve it said 35 was the better value; measured against its own decision it is worse than
50. The three percentages were three indistinguishable numbers without an error range, and carrying
them in the source as prior information for a tuning run was worse than having nothing there. They
are gone from the code, and this entry replaces them with a decision.

`qsAlphaSafetyMargin` stays at 50, and the CLOP run for the evaluation dependent term therefore
searches around that value.

## 0.5.0-015 — the evaluation dependent margin with its CLOP values

Reverted. SPRT against `0.5.0-001`, standard bounds: **H0 accepted** after 11641 games. EPD nodes 55197564 → 54750353, different.

CLOP over both coefficients, 3000 samples, `qsAlphaSafetyMargin` held at 50 because `0.5.0-014`
had just shown 50 is not to be moved. Estimates: offset 144.25, factor 31.38, rounded to 144 and
31. The factor did not move — 30 to 31 is inside the noise of the fit — so the run's whole content
is that the term should start earlier, at 144 instead of 200.

Starting earlier is what the confirming run rejects.

**This closes the item.** Everything tried on it:

| version | shape | result |
|---|---|---|
| `0.5.0-009` | tapered material, weight 20, fixed margin 56 | H0 after 6522 games |
| `0.5.0-010` | same, fixed margin back at 50 | H0 after 5936 games |
| `0.5.0-012` | author's version, term only in the SEE threshold | undecided, 20000 games |
| `0.5.0-013` | the same, corrected into both terms | undecided, 20000 games |
| `0.5.0-015` | decoupled shape with CLOP values | H0 after 11641 games |

No closing run is needed: every one of these ran against `0.5.0-001` directly, none was built on
its predecessor, so `0.5.0-015` already is the run the rule asks for.

The best the idea ever reached is `0.5.0-013`: costs nothing, gains nothing. The mechanism is
sound — a captured piece takes its positional bonus with it — but protecting those few captures is
paid for with pruning on every other capture in the position, and that trade does not come out
positive at any value tried.

Two CLOP runs were made on this term and both produced points that their confirming SPRT rejected.
On a surface this flat, four games per sample fit noise; the CLOP estimate is not evidence of
anything on its own, which is what the confirming run is for.

## 0.5.0-016 — node level delta pruning, all three exemptions mirrored

Reverted. SPRT against `0.5.0-001`, standard bounds: **H0 accepted** after 7401 games. EPD nodes 56158265 → 54818593, different.

The second attempt at the old ToDo 2, after the first one (`0.5.0-005`, also rejected) turned out to have
skipped two of the three exemptions of `computePruneForewardValue`. This version mirrors all three
at node level: no winning bonus, no pawn on the seventh rank, `doFutilityOnCapture` true for the
opponent's colour. It fires only where the move loop would prune every capture anyway, because the
exchange value can never exceed the captured piece and that is at most a queen.

What makes this run worth more than its verdict is what was established before it. A diagnostic
build, delta3, ran the identical condition but kept the move loop and replaced only the returned
value — and gave the same node count to the node, 54818593. Skipping the loop changes nothing at
all. So the only difference this SPRT measures is the returned fail low value:
`standPat + queen + 200` instead of `max(standPat, the pruned forward values)`, at most 1260
centipawns looser.

**That alone is enough to be rejected.** A quiescence node that fails low reports a bound, and the
search is sensitive to how tight that bound is — the run reached H0 after 7401 games, faster than
any other version of this item. Worth remembering before the next idea that trades bound precision
for speed in the quiescence. How much it costs is a separate question and would need its own run
with the bounds placed there.

The saving itself is real but small: the move generation and the SEE calls of a node whose every
move is pruned. It does not come close to paying for the loss.

## 0.5.0-017 — the fixed margin lowered to 10, the term left to cover the critical cases

Reverted. SPRT against `0.5.0-001`, standard bounds: **H0 accepted** after 4702 games. EPD nodes 57289722, different.

`qsAlphaSafetyMargin` 50 → 10, offset 100, factor 20. The sharpest formulation of the item so far:
a margin is only needed where there is more to win than material, so a flat margin pays in every
position for a danger that exists in few. Lower the flat part and let the term raise it where it
matters. Crossover at 300 centipawns of difference — below that the margin is smaller than the old
50, above it larger.

The run reached its bound after 4702 games, fewer than any other version of this item, and
`0.5.0-014` had already rejected 35 in place of 50. Untested and the obvious control if the item is
picked up again: `qsAlphaSafetyMargin` 10 with the term switched off, which would say whether the
flat margin alone is responsible.

## 0.5.0-018 — quiescence cleanup plus the mate bound tested with `>=` and `<=`

**Three runs, the same two binaries, and not the same answer.** All against `0.5.0-001` with
H0 = -10 and H1 = 0:

| run | opening seed | result |
|---|---|---|
| 018 | default | **H0** after 9887 games |
| 018b | 20260901 | **H1** after 4253 games |
| 018c | default, fresh state file | **H1** after 2489 games |

The first run is the outlier, and 018c rules out the openings as the cause - same seed, same
positions, opposite decision. At alpha = 0.05 a run adopts the wrong hypothesis one time in twenty,
and this series ran about fifteen SPRTs. One of them landing wrong was to be expected; this was it.

That matters beyond this entry. **A single SPRT is one decision at its error rate, not a fact.**
Where a result is surprising relative to what the code can plausibly do, repeat it before building
an explanation on it - repeating is cheaper than the explanation, and far cheaper than the wrong
conclusion drawn from it.

The change itself is correct, and the argument is short. Quiescence scores a mated side at ply *p*
as `-MAX_VALUE + p`, so the parent at *p-1* gets at most `MAX_VALUE - p`; the best value reachable
at ply *q* is `MAX_VALUE - q - 1`. Once alpha has reached `MAX_VALUE - ply` the window cannot be
reached any more, and returning that bound is a correct upper bound. Mirrored for beta. `>=` would
even be safe one ply earlier. So `Search::nonSearchingCutoff` may test the bound the way
`Quiescence::search` does.

The cleanup half cannot affect play at all: built without the operator change it produces **byte
identical object files** for both changed translation units, and with the same `QAPLA_VERSION` the
whole binary is byte identical to `0.5.0-001` - same SHA-256.

What stood here before, that the cutoff prevents the search from re-deriving a mate it had already
found, was invented to explain the first run. It is wrong: the cutoff only removes work that could
not have changed the value.

## 0.5.0-019 — the quiescence cleanup alone

The version to keep. Against `0.5.0-001` it changes nothing but comments and dead code:

- every `ToDo` comment replaced by the decision of the SPRT that answered it, bounds and outcome,
  nothing else — no Elo figures, no percentages
- the commented out node level delta cutoff and the commented out beta probe deleted, together
  with the comments that described them

**No SPRT.** Both changed translation units compile to object files byte identical to those of
`0.5.0-001`, which is a stronger statement than any run could make. The EPD node count is
56158265 as expected.

## 0.5.0-020 — the state for release 0.5.0

The end of the quiescence work. Against `0.5.0-001` it carries exactly two things:

- the cleanup of `0.5.0-019` — every `ToDo` comment replaced by the decision of the SPRT that
  answered it, bounds and outcome and nothing else, and the commented out node level delta cutoff
  and beta probe deleted together with the comments describing them. Byte identical object code.
- `Search::nonSearchingCutoff` testing the mate bound with `>=` and `<=`, so it agrees with
  `Quiescence::search`. Correct, because the best value reachable at ply *q* is `MAX_VALUE - q - 1`
  and the bound itself is therefore out of reach too. SPRT with H0 = −10 and H1 = 0: H0 accepted
  once, H1 accepted in both repeats, see the `0.5.0-018` entry.

Everything else tried between `0.5.0-002` and `0.5.0-017` was rejected or left undecided and is
reverted; the code is on the `dead/qs-todo*`, `qs-evalmargin*`, `qs-delta*`, `qs-margin35` and
`qs-matecmp` branches with its tags.

Node count is expected to differ from `0.5.0-001` — the operator change is reached, at depth 18 but
not at depth 14, which is why the EPD ini now runs depth 18.

## 0.5.0-021 — the tt move ordered first among the quiescence captures

Reverted. SPRT against **`0.5.0-020`**, standard bounds: **H0 accepted** after 11587 games. EPD
nodes 243290670 → 243758240 at depth 18, different.

A second attempt at what `0.4.0-057` had already rejected, this time by the cheap route: a new
`MoveProvider::computeCaptures` overload that gives the tt move `MAX_CAPTURE_WEIGHT` right after
the capture weights are computed, so `findNextBestCaptureMove` picks it first. One weight
assignment, no extra selection stage, no separate list pass.

Making it cheaper does not make it right. The answer is the same as in 0.4.0-057.

The overload stays in `moveprovider.h` with the result recorded on it, unused; the quiescence uses
the two argument version again. Removing the call restores the node count of `0.5.0-020` exactly,
243290670.

This is also the first entry measured against `0.5.0-020` rather than `0.5.0-001` — from here on
that is the version a change has to beat.

## 0.5.0-022 — fail soft SEE with a threshold parameter

Kept as it is. SPRT against `0.5.0-020`, standard bounds: **undecided** at the 20000 game limit.
EPD nodes 243290670 → 251447508 at depth 18, different.

`computeSEEValue` is replaced by `computeSEEFailSoft`, which takes the threshold as a parameter and
exits early against it, instead of the caller setting a ±1 window on the member `alpha`/`beta`
before the call. The window members are gone from `clear()`, the bounds are local to the
computation.

It looked at first as though it bought throughput. It does not, and the way that came out is worth
keeping.

The EPD run at depth 18 showed `0.5.0-022` finishing in 12.40 s against 13.26 s, with more nodes -
apparently a tenth more nodes per second. Measured properly, one position at a time and single
threaded, the two are the same speed: 2.21 against 2.19 million nodes per second, `0.5.0-022` a
shade slower, and the same in every phase group.

The wall clock difference is load balancing. The EPD ini runs concurrency 10 over 100 positions, so
the wall time is a makespan, not a sum. Summed over the single position runs, `0.5.0-020` needs
110.05 s of computing time and `0.5.0-022` needs 114.86 s - more, as it must, since it searches
more nodes at the same rate. Scheduling those per position times greedily onto ten workers predicts
12.91 s and 12.10 s, within 0.3 s of what the runs actually took. `0.5.0-020` loses 17 % of the
wall clock to idle workers, `0.5.0-022` only 5 %, because its packets happen to divide better.

**A wall clock time from the EPD run is not a speed measurement when the node counts differ.** The
runtime criterion in `CLAUDE.md` applies to behaviour neutral changes, where the counts are
identical and the work per worker is the same; outside that case it measures how the positions
happened to distribute.

The per position counts also put a number on the chaos the node count rule describes: 44 positions
searched more, 56 searched fewer, single positions moved by factors from 0.44 to 1.77, and the
twenty largest deviations sum to 146 % of the total difference - they nearly cancel. The net
difference between the two totals is a residue, not a trend. There is no phase pattern behind it
either: the opening and middlegame group moved by a factor of 1.06, the late middlegame by 0.89,
and those two groups pull against each other.

So: the restructuring is free, not faster. Undecided over 20000 games is the whole of what the
SPRT says about it.

## 0.5.0-023 — SEE skips the exchange when the opponent cannot recapture

Kept. SPRT against the state before the change, standard bounds: **H1 accepted**, +6 Elo from 9051
games, LLR 2.96, winrate 50.85 % (W:2374 D:4456 L:2221), 50 minutes.
EPD nodes 243290670 -> 251565903 at depth 18, different.

`computeExchangeValue` tests the destination square against `attackMask[opponent]` before it sets
up the exchange. Is the square undefended, the captured piece is the whole result and the sweep
over pawn, knight, bishop, rook and queen - three magic lookups among them - never runs. In the
quiescence that case is the bread and butter, not the exception.

The mask is a lower bound on the attackers of the square. During an exchange pieces are only
removed from `allPiecesLeft`, and the capturing piece lands on the target square itself, where it
blocks no ray to that square. A defender that the departing piece was covering is therefore
missed. The value comes out too positive, so a move is searched that would have been pruned - the
error can cost nodes, never a move.

That the masks are built without the enemy king does not reach SEE. The distortion needs a
checking slider whose ray continues past the king, and the squares behind the king are the only
ones affected. Capturing the checker happens on the near side of the ray; the king capturing there
would stay in check; and any other capture behind the king neither takes the checker nor blocks
the ray, so it is not a legal evasion and never generated.

The 3.4 % extra nodes are the missed defenders, the 5.2 % shorter runtime the saved probes. Both
numbers come from three interleaved pairs against the baseline binary, node counts identical
within each engine, so the wall clock comparison of `0.5.0-022` does not apply here - it was the
same binary shape and the same worker packing on both sides.

Still open: presetting `nextPiece` from per piece type attack masks, so the probes for types that
cannot reach the square are skipped as well. `computeAttackMask` already builds those masks and
discards them. A rook can never hide a bishop attack on the same square - only the queen sits on
both ray kinds - and the `QUEEN` branch already falls back to `BISHOP`, so the preset stays
complete.

## 0.5.0-023 — the quiescence capture handling moved out of MoveProvider

Untested against `0.5.0-022`, and **not** node neutral: EPD nodes 251447508 → 251565903 at depth 18.
It is the baseline the three quiescence tests below were measured against, so what it is worth on
its own is still open.

The capture generation, weighting and selection move from `MoveProvider` into `Quiescence`, which
owns a local move list per node. One thing changed with them: `doFutilityOnCapture` took the
captured piece and derived the colour from it, and for a move that captures nothing — a plain
promotion — `getPieceColor(NO_PIECE)` is WHITE whatever the side to move. It now takes the
opponent's colour directly. That is the node count difference.

## 0.5.0-024 — no recapture bonus in the capture ordering

Reverted. SPRT against `0.5.0-023` with the bounds the ToDo asked for, H0 = −4 and H1 = +1:
**undecided** at the 20000 game limit. EPD nodes 251565903 → 245850456, different.

The ordering added 10 to the weight of a capture on the square the previous move captured on, so
recaptures come ahead of equal captures. Removing it does not separate from keeping it at these
bounds. `0.4.0-039` had already rejected the stronger form of the same idea, every recapture ahead
of every other capture.

## 0.5.0-025 — the selected capture swapped to the front instead of dragged

Kept or reverted at will. SPRT against `0.5.0-023`, standard bounds: **undecided** at the 20000
game limit. EPD nodes 251565903 → 253591386, different.

`selectNextCapture` moved the chosen capture to the front with `dragMoveToTheBack`, shifting
everything between it and the front one step back to keep the relative order of the rest. The order
is not needed — the next move is chosen by weight — so a swap does the same job in constant time
instead of linear.

It is not free of play effects: `findNextBestCaptureMove` takes the first move of equal weight, so
reordering the remainder changes the tie breaks, which is why the node count differs. The run does
not separate the two at these bounds. As a simplification with no measurable price it can stay;
as an improvement it is not one.

Note that the runtime criterion cannot be used here: the node counts differ, and a wall clock from
the EPD run is a makespan, see the `0.5.0-022` entry.

## 0.5.0-026 — the certainly futile captures dropped before weighting

Kept or reverted at will. SPRT against `0.5.0-023`, with the bounds the ToDo asked for, H0 = −3 and
H1 = +2: **undecided** at the 20000 game limit. EPD nodes 251565903, **identical**.

A capture cannot gain more than the piece it takes, so once that value stays below
`alpha - safeValue` the move loop prunes it for certain. Those moves are dropped in one compacting
pass before the weights are computed, which shortens the list the selection scans.

Two things had to be right for the node count to stay identical, and both were worth finding:

- the loop folds the futility value of a pruned move into `bestValue`, so the filter has to carry
  that contribution out with it. For these moves it is `safeValue` plus the captured piece, known
  without a SEE call. Dropping them silently would have lowered the returned bound - and lowered it
  below what the node can actually reach, which is not a valid fail low.
- the removal has to be stable. `findNextBestCaptureMove` takes the first move of equal weight, so
  swapping the survivors around changes the tie breaks. Compacting in order keeps them.

It does not pay. The threshold is `alpha - safeValue` and alpha sits near the stand pat value in
most nodes, so it is usually negative and there is nothing to filter; without a guard for that case
the pass costs more than it saves. With the guard, eight alternating EPD runs give minima of 12.112
against 12.128 seconds and equal means - the same speed, within what can be measured.

So the search is identical and the speed is identical, and the run says undecided, which is the
only thing it could say. Worth noting that two binaries which search identically still score 50.04 %
rather than exactly even: at a time control the same code does not produce the same games.

## The three quiescence tests, together

None of the three separated from `0.5.0-023`. All are simplifications without a measurable price,
none is an improvement:

| tag | test | node count | result |
|---|---|---|---|
| 0.5.0-024 | no recapture ordering bonus | different | undecided, bounds −4/+1 |
| 0.5.0-025 | swap instead of drag in the selection | different | undecided, standard bounds |
| 0.5.0-026 | futile captures dropped before weighting | identical | undecided, bounds −3/+2 |

Whether they go in is a question about the code, not about playing strength. `0.5.0-025` is the
clearest case for taking it: linear work replaced by constant work, at no measurable cost.
`0.5.0-026` is the clearest case for leaving it out: it adds a filter and a `MoveList` method that
buy nothing.

## The capture weight rework, split into its two halves

`1b4c400` carries two things at once: a restructuring of the capture weight computation and move
selection, and one line that adds the promotion value to the weight, so a queen promotion sorts to
the front. Tested apart, because otherwise whatever the restructuring is worth would sit inside the
answer for the line.

| what | node count | SPRT | result |
|---|---|---|---|
| restructuring alone, against the state before it | 251565903, **identical** | h0 = −3, h1 = 2 | undecided at 20000 games |
| the promotion line, against the restructuring | 251565903 → 243826086 | h0 = −2, h1 = 3 | undecided at 20000 games |

The restructuring is node identical, so only its speed could have shown, and it does not separate.
That is the answer a safety run can give: it costs nothing.

The promotion line changes the search and does not separate either.

### A correction to the record above

The entry `0.5.0-023 — the quiescence capture handling moved out of MoveProvider` is wrong and the
number is used twice. It claims the restructuring is not node neutral and blames a colour derived
from `NO_PIECE` in `doFutilityOnCapture`. Measured: the restructuring is node neutral. The node
count difference against `0.5.0-022` comes from the SEE change of the *other* `0.5.0-023` entry,
which was tested and accepted, and whose entry already records exactly the count 251565903. The
number belongs to that one.

## Endgame: more positions capped at a draw

Kept. SPRT against the state before the change, H0 = 0 and H1 = 5: **undecided** at the 20000 game
limit. EPD nodes 251565903 → 248740566, different.

A set of endgames that cannot be won by the stronger side is registered against `notBetterThanDraw`,
which caps the evaluation at the draw value. The point is not Elo: without it the stronger side
avoids a capture because it knows the resulting position is drawn, and plays on in a position that
is drawn anyway. KRN against KRP was the case that prompted it.

The cap was written as `std::min(value, DRAW_VALUE)` for both colours. `REGISTER` instantiates the
function for WHITE and for BLACK, and at that point in `lazyEval` the value is from white's view —
`Eval::eval` applies the side to move afterwards. So `min` capped only the WHITE instantiation and
did nothing where black is the strong side. It now caps by the strong side of the pattern.

On the bounds: undecided does not mean nothing was learned. The LLR drifts in proportion to the
distance of the truth from the *midpoint* of the bounds, so undecided places it near that midpoint —
here below it, the run drifted towards H0. That is what the change was expected to be: correct play
in rare positions, not measurable strength.

## 0.5.0-027 — the parallel search

Kept. SPRT against `0.5.0-001` at 3+0.01, bounds −2 and +2: **H1 accepted** after 15022 games.
EPD nodes with one thread 515722068, identical to the state before the work.

The version carries the whole parallel search, built in steps that each kept the single threaded
node count exactly: split points in the move loop, helper threads that fetch what they read from
the owner's stack themselves, and searches that run beside the master's and share nothing but the
transposition table.

What is shared and what is not: the transposition table without lock or xor scheme (a torn entry
costs nothing measurable, the tt move is looked up in the generated move list before it is played)
and the history, which lives on more information. Per thread are the pawn hash, the quiescence and
the node counter; only the master checks the clock and prints.

UCI options: `Threads` (1..64) is the total, `SplitThreads` (1..64, default 8) the most one search
may have. The total is shared out over as few searches as that allows, sizes n and n − 1 — 11
threads with a limit of 8 are 6 + 5, 17 are 6 + 6 + 5.

Measured on the Mac mini M4, wmtest depth 22, factor = N × time(N processes, 1 thread) /
time(1 process, N threads), which takes the lower clock of N busy cores out of the figure:

| threads | factor | Spike 1.4.3 at depth 16 |
|---|---|---|
| 2 | 1.89 | 1.60 |
| 3 | 2.30 | 2.12 |
| 4 | 2.71 | 2.72 |

Four searches of one thread reach 1.70, two searches of two threads 2.17 — the split points are
what carries the gain as long as one search still scales. Extra searches differing only in their
seed are not worth much; parametrised differently, as Stockfish does it, they would have to be
judged by playing strength, not by these factors.

On the SPRT: the run weighed −2 against +2 and the data favour +2, so the parallel search is not
the neutral rebuild it was meant to be at one thread — it is, at 3+0.01 with one thread, the
better of the two candidates. The single thread node count is identical, so nothing in the search
changed; what the run measures is the rest of the line between `0.5.0-001` and here.

`0.5.0-001` is not tagged in this repository. It is commit `70b0565`, the commit before
`0.5.0-002`, identified by its node count: 56158265 at depth 14, exactly what the `0.5.0-002`
entry records for it. The binary is kept as `new-versions/Qapla-0.5.0-001`.
## 0.5.0-028 — the master reports the nodes and tbhits of every thread

Kept, a bug fix, not decided by an SPRT: at one thread the engine reports node for node and tbhit
for tbhit what it reported before. EPD nodes 248740566 → 248740566, identical.

Three reported figures left threads out, all three because the master reported only what it could
reach from its own pool.

The extra searches were missing from `nodes` and `nps` entirely. They own a `SearchThreads` pool and
a `ComputingInfo` of their own, and `helperNodes()` walks the master's pool — so nothing connected
the two, and their work showed up once at the end as an `info string`. Measured at
`Threads=2 SplitThreads=1`, `go depth 14`: reported 515590 nodes where 1047107 had been searched.
With three searches it would have been a third.

The same sum is what the node limit is measured against, so this was not only the display:
`go nodes 1000000` at that setting searched 2028753 nodes. That one is the reason the fix is worth
more than a tidier info line — every node limited run gave the engine the n-fold budget.

`tbhits` were never summed over any thread, the helper threads included, so the integrated
multi-threading was wrong here too: each `Search` counts into its own `ComputingInfo` and the master
handed its own field to the report. A tablebase endgame at `Threads=2 SplitThreads=8` reported 5461
where the same position at one thread reports 11468.

On the shape: `Search` cannot see `extra-search.h` — that header reaches `search.h` through
`search-thread.h`. So the extra searches answer through `ISearchTotals`, implemented by
`IterativeDeepening`, which is what owns them. The master takes every foreign figure over in
`collectThreadTotals()`, at the two points where it already took over the helper nodes, which keeps
this out of the hot path: `getTotalNodes()` still only adds up members, and that is what the node
check at every node reads. The pointer stays null while there are no extra searches, so the single
search case does not even test for them differently than before.

Two smaller ones found beside it. The `info string master waited` debug line hung on the thread
count alone and not on `_isMaster`, so an extra search with helpers of its own wrote it to
`std::cout` from its own thread, beside the master's info lines — interleaved output. And
`ComputingInfo::_verbose` had no initialiser while neither `initAsHelper` nor `initAsExtraSearch`
sets it; harmless only because `_sendSearchInfo` is null on those, which is what actually kept them
quiet.

The parallel node counts cannot be compared run to run — a parallel search is not reproducible. What
the fix is checked against is the single threaded run, which must not move at all, and the order of
magnitude of the multi-threaded figures, which now matches it.

## 0.5.0-029 — follow-up move after the first killer

Kept. SPRT against 0.5.0-028-8-g19cec17 (the same code with `USE_FOLLOW_UP_MOVE = false`),
`test/sprt/sprt-standard.ini` as it is (5+0.01, bounds −2/+3): **H1 accepted after 4998 games**,
W 1352 D 2443 L 1203. EPD nodes 248740566 → 252572679, different.

The follow-up move is the quiet best move found after the own move two plies back, keyed by piece
and destination of that own move (`ContinuationHistory`, `search/continuation-history.h`). It is
learned where the killer and the butterfly board learn, in negaMax after the move loop, for quiet
best moves only, and read only when the new stage `FOLLOW_UP_MOVE` is reached, between the first
and the second killer.

Before it, behaviour neutral, the move selection was rebuilt (0.5.0-028-5 to -7): the staged
selection runs in `Search::selectNextMove`, the ordering state (stage, pv move, killers) lives in
`SearchNode`, and `MoveProvider` holds the move list and its tools only, with nothing of the search
stored in it. Nodes identical throughout; on Linux, wmtest at depth 18 one position at a time, the
rebuilt version ran 98.6 s against 100.2 s in four interleaved pairs, every run of it faster.

## 0.5.0-030 — follow-up move before the first killer

Branch `dead/followup-before-killer1`, not merged. SPRT against 0.5.0-029 (the follow-up move after the first killer),
`test/sprt/sprt-standard.ini` as it is (5+0.01, bounds −2/+3): **undecided at the 20000 game limit**, LLR −1.91,
W 5026 D 9875 L 5099. EPD nodes 252572679 → 260634821, different. The only change is the place of the stage
`FOLLOW_UP_MOVE`, before `KILLER1` instead of after it.

## 0.5.0-031 — follow-up move after the second killer

Branch `dead/followup-after-killer2`, not merged. SPRT against 0.5.0-029, `test/sprt/sprt-standard.ini` as it is
(5+0.01, bounds −2/+3): **undecided at the 20000 game limit**, LLR −0.58, W 5110 D 9772 L 5118. EPD nodes
252572679 → 252694000, different. The only change is the place of the stage `FOLLOW_UP_MOVE`, after `KILLER2`.
Neither place (030, 031) separated from 029's; 029 stays. Three SPRTs on the follow-up move, so 029 plays a closing
run against 0.5.0-028-8 (CLAUDE.md, closing run after a series of SPRTs).

## Closing run of the follow-up move series

0.5.0-029 against 0.5.0-028-8-g19cec17 (the version the item started from, follow-up switched off), after three SPRTs
on the follow-up move (029 H1; 030 and 031 undecided against 029). `test/sprt/sprt-standard.ini` as it is (5+0.01,
bounds −2/+3), openings with a seed of their own (srand 20261114): **H1 accepted after 7242 games**,
W 1931 D 3532 L 1779. The series holds; 029 is the version to build on.

## 0.5.0-032 — no halving of the butterfly board between searches

`ButterflyBoard::newSearch()` and its call in `Search::startNewSearch` removed: the history values carry over from one
search to the next, as in Stockfish's main history. Tested before the version existed, as history variant 6 of
branch `test/history-points` against variant 0 (identical to 0.5.0-029), `test/sprt/sprt-standard.ini` on the M4 with
`--each tc=2+0.004` (Linux 5+0.01 scaled), bounds −2/+3: **H1 accepted after 3650 games**, W 1041 D 1717 L 892.
EPD nodes 252572679, identical to 029: the EPD run clears the tables before every position, so this change can only
show in games. One of six single tests of Stockfish's history differences (v2, v5, v6, v7 H1; v4 H0; v1 undecided;
v3 alone never acts) - the series needs a closing run against 0.5.0-029 once its winners are in.

## 0.5.0-033 — Stockfish-style history update with CLOP values

The butterfly board's update in the shape of Stockfish's main history (history variant 7: change size and saturation,
H1 accepted against variant 0 after 6429 games), in Volker's scale:
`b = min(128 (d + 1) - historyBonusOffset, 128 * 20)`, `h += b - h |b| / historyGravity` for the best move and
`h += -b - h |b| / historyGravity` for the tried quiet moves. The slope 128 is fixed: the values only sort moves, so
scaling every constant by one factor changes nothing. The cap 128 * 20 is fixed too: it is reached from depth 20 on
only, which test games never search. The halving on a change of sign stays (variant 4 without it: H0).
CLOP on the Studio, 2500 samples at 2+0.004, 12 engines, middles 128 / 12800: historyBonusOffset 130.70 → 131,
historyGravity 13999.65 → 14000. No SPRT of its own; the history work is measured as a whole, see 034.

## 0.5.0-034 — history malus for every tried quiet move

033 plus the malus for every quiet move tried before the best one, not only the first 7 (history variant 5: H1
accepted against variant 0 after 11497 games). EPD nodes 247216911.
- SPRT against 0.5.0-033 on the Studio, `test/sprt/sprt-standard.ini` with `--each tc=2+0.004`, 12 engines, bounds
  −2/+3: **H1 accepted after 3866 games**, W 1069 D 1876 L 921.
- SPRT against 0.5.0-029 with the bounds at the target - the Stockfish history technique measured +23 ±5 Elo over
  029's butterfly board (tournament, 10000 games, Linux 5+0.01) - H0 = 20, H1 = 25, Studio 2+0.004, 12 engines:
  **undecided at the 20000 game limit**, LLR −0.74, W 5531 D 9801 L 4668.

## 0.5.0-035 — all silent moves sorted by history

`AMOUNT_OF_SORTED_NON_CAPTURE_MOVES` 7 → all (300), with the history of 0.5.0-034 (14 instead of 7 was flat twice
under the old history, 0.4.0-037 and 0.4.0-041). EPD nodes 247216911 → 240291488, different.
SPRT against 0.5.0-034 on the Studio, `test/sprt/sprt-standard.ini` with `--each tc=2.3+0.005` (Linux 5+0.01 by the
systemtest), 12 engines, bounds −2/+3: **H0 accepted after 6293 games**, W 1483 D 3194 L 1616.
Reverted, the commit is on `dead/sort-all`.

## 0.5.0-036 — futility values, history term in the late move reduction, cleanup

Built on 0.5.0-034 (035 reverted). No SPRT of the version as a whole; Volker plays it in a tournament.
- **Forward futility values** from the evaluations of `test/todo.md`, each measured on 0.5.0-028-3-g3f460e1 and taken
  over without a new test (Volker): depth limit 12 instead of 10 (item 1, H1 accepted after 16509 games, bounds
  −3/+2), best value divisor 24 instead of 20 (item 2, H1 accepted after 12053 games, bounds −3/+2), margin 90 / 84 /
  122 instead of 83 / 69 / 101 (item 5, H1 accepted after 15304 games, bounds −3/+2). Each result is noted at its line.
- **`forewardFutility2` removed** (item 4: H0 accepted after 514 games); it was switched off, nodes identical.
- **History term in the late move reduction**: `numerator -= history * lmrHistoryFactor / 1024`, the reduction
  clamped at 0, as Stockfish lowers its reduction by statScore. CLOP on the M4 (2000 samples at 3.3+0.007): 39.78 →
  40. SPRT 40 against 0 on the M4, 3.3+0.007, bounds −2/+3: **H1 accepted after 4257 games**, W 1110 D 2180 L 967.
- **Cleanup**: the switch `USE_FOLLOW_UP_MOVE` removed (follow-up move always on), the butterfly board's overflow
  guard removed (with the gravity the entries stay near ±14000), the follow-up placement tests 030 / 031 noted at the
  stage and their branches renamed to `dead/`.
- **History tables**: the butterfly board keeps its values in a `MoveKeyedTable` (768 entries instead of 4096); a
  `ContinuationButterflyBoard` (768 butterfly boards, one per earlier move) exists but is not used yet. There is now
  exactly one butterfly board and one continuation history for the whole engine, owned by `IterativeDeepening`: the
  extra searches share them with the master's search instead of keeping their own - a change of play with more than
  one search, invisible with one thread.
- EPD wmtest depth 18: 0.5.0-034 247216911 → 0.5.0-036 208483416 nodes; every step without an intended change of
  play was node identical.

## 0.5.0-037 — history work retested at tournament depth

Built on 0.5.0-036. Volker's tournament showed 036 only a little ahead of 027 against the field, although 036 beat 027
clearly in direct games. Not halving the butterfly board between searches had won its SPRT at 2+0.004 and is worth
nothing at tournament depth (036 against 036 with halving, 2000 games: −3 ± 10 Elo). Since then everything that reads or
fills the history tables is measured at the equivalent of 20+0.1 (CLAUDE.md), and the history items of 032 – 036 were
measured again that way.
- **Continuation history (ply 1) in the move sorting**: weight = butterfly + row × `contHistWeight` / 1024. CLOP on the M4
  (2000 samples at 3.3+0.007): 1087; 1087 against 0 at 3.3+0.007: H1 accepted after 3090 games, bounds −2/+3. At
  tournament depth (M4, 19.5+0.1) 1087 against 0: **H1 accepted after 2386 games**, bounds −2/+3. CLOP at tournament
  depth (Studio, 2000 samples at 13.5+0.07): 1258.2; 1258 against 1087: **H1 accepted after 10590 games**, bounds −2/+3.
- **`lmrHistoryFactor` 52 instead of 40**: CLOP at tournament depth (Studio, 2000 samples at 13.5+0.07): 51.92. 52
  against 40 at 13.5+0.07: **H1 accepted after 10714 games**, bounds −2/+3 (a first run of 52 against 0 answered the
  wrong question and is not counted).
- **Malus for every tried quiet move (034) kept**: the malus for the first 7 tried moves only against all, 13.5+0.07:
  H0 accepted after 3074 games, bounds −2/+3.
- **Follow-up move stays after the first killer**: before the first killer against after it, 19.5+0.1: stopped
  undecided after 10642 games, bounds −2/+3 (Volker: the placement depends neither on depth nor on the history).
- **History formula kept**: CLOP of `historyBonusOffset` / `historyGravity` on Linux (2500 samples at 29+0.15, 30
  engines): 135.27 / 13897.85 against 131 / 14000 in place; no SPRT.
- **`forewardFutility3` removed** (todo item 6, undecided after 20000 games, bounds −3/+2); it was switched off, nodes
  identical.
- **Closing run** (more than two SPRTs in the series): 037 against 036 at 13.5+0.07 on the Studio: **H1 accepted after
  2144 games**, bounds 0/+5, W 498 D 1286 L 360.
- EPD wmtest depth 18: 0.5.0-036 208483416 → 0.5.0-037 205051066 nodes.

## 0.5.0-038 — continuation history over 2 plies

Built on 0.5.0-037. Volker: continuation history ply by ply, 038 = ply 1 + ply 2, 039 = ply 1 + 2 + 3, … as long as
each step is better than the one before.
- **One shared continuation board for all distances**: a node holds one row per distance d (the move d plies back,
  a dummy row if there is none or it was a null move). Sorting weight = butterfly + Σ_d row_d × weight_d / 1024; the
  update goes into every row with the same bonus / malus. `CONTINUATION_HISTORY_PLIES` = 1 reproduced 037 exactly
  (EPD nodes identical, 205051066).
- **Weights from a joint CLOP at tournament depth** (Volker: all weights of the formula in one run; Studio, 2500
  samples at 13.5+0.07, ranges 0..2516 and 0..2048 around 1258 and 1024): 1459.2 / 1223.1 → `contHistWeight` 1459,
  `contHistWeight2` 1223.
- **SPRT 038 against 037** at 13.5+0.07 on the Studio, 12 engines: **H1 accepted after 6201 games**, bounds −2/+3,
  W 1275 D 3779 L 1147.
- EPD wmtest depth 18: 0.5.0-037 205051066 → 0.5.0-038 212113390 nodes.

## 0.5.0-039 — Spike's endgame mobility for 0..3 squares of bishop, rook and queen

Built on 0.5.0-038 (branch `eval-mobility`, beside 0.5.0-040 so that each is one factor against 038). From the Spike
comparison (`plan/eval-to-try.md`): Spike adds a cramped penalty to the linear mobility of a piece with fewer than 4
squares.
- **Endgame values of the four lowest entries** of the three mobility tables replaced by Spike's cramped penalty plus
  its linear mobility, in cp (Volker: endgame only, only the lowest four values): bishop and rook −96 / −48 / −23 /
  −11, queen −96 / −47 / −21 / −8. Midgame values unchanged. Qapla counts the squares its own way (own pieces and
  squares attacked by enemy pawns excluded), the values were taken over without adjusting for that.
- **SPRT 039 against 038** at 2+0.004 on the M4 (the ini time control scaled to the M4, 8 engines; an eval table does
  not depend on the history tables): **H1 accepted after 17915 games**, bounds −2/+3, W 4831 D 8418 L 4666. A first
  start at 19.5+0.1 was stopped after 268 games (too slow for a change that does not need tournament depth).
- EPD wmtest depth 18: 0.5.0-038 212113390 → 0.5.0-039 207416446 nodes.

## 0.5.0-040 — continuation history over 3 plies

Built on 0.5.0-038. The next step of the series: the continuation history over 3 plies.
- **Weights from a joint CLOP at tournament depth** (Studio, 3000 samples at 13.5+0.07, ranges 0..2918, 0..2446 and
  0..2048 around 1459, 1223 and 1024): 1830.1 / 1286.3 / 957.5 → 1830 / 1286 / 957.
- **SPRT 040 against 038** at 13.5+0.07 on the Studio, 12 engines, bounds −2/+3: **undecided after 20000 games**,
  LLR −1.80, W 3891 D 12160 L 3949. Volker took it as failed while it ran; moved to `dead/contHist3` and reverted on
  release0.5.
- EPD wmtest depth 18: 0.5.0-038 212113390 → 0.5.0-040 192208062 nodes.

## 0.5.0-041 — Spike's endgame mobility for 0..3 squares of the knight

Built on 0.5.0-039 (branch `eval-mobility`). The same change as 039 for the knight, the candidate named in
`plan/eval-to-try.md`.
- **Endgame values of the four lowest entries** of the knight mobility table replaced by Spike's cramped penalty plus
  its linear mobility, in cp: −96 / −47 / −22 / −9 (before −30 / −20 / −10 / 0). Midgame values unchanged.
- **SPRT 041 against 039** at 2+0.004 on the M4, 8 engines: **H0 accepted after 13598 games**, bounds −2/+3,
  W 3472 D 6524 L 3602. Moved to `dead/knight-mobility`, reverted on `eval-mobility`.
- EPD wmtest depth 18: 0.5.0-039 207416446 → 0.5.0-041 206358499 nodes.

## 0.5.0-042 — only the first killer, 14 sorted silent moves, positive history only

Built on 0.5.0-038 (branch `dead/sort14-killer1-only`). Volker: does the follow-up move and the second killer still
pay now that the continuation history orders the silent moves?
- The follow-up move and the second killer removed (the follow-up table is no longer updated), 14 instead of 7 silent
  moves sorted, only moves with a positive history take part (sort floor 0 instead of −MAX_VALUE) - the 14 and the
  floor as a buffer for the dropped stages.
- **SPRT with 0.5.0-038 as the challenger** against 042 as the baseline, 038 had to prove that the two stages are worth
  something; 29+0.15 on Linux (tournament depth, history), 30 engines, bounds −2/+3: **H1 accepted after 10339
  games**, W 2242 D 5992 L 2105 (from 038's side). The follow-up move and the second killer stay.
- EPD wmtest depth 18: 0.5.0-038 212113390 → 0.5.0-042 195612466 nodes.

## 0.5.0-043 — half of Spike's endgame mobility for 0..3 squares

Built on 0.5.0-039 (branch `eval-mobility`). Volker: the endgame values of 039 halved, tested against the full values.
- Bishop and rook −48 / −24 / −12 / −6, queen −48 / −24 / −11 / −4 (half of 039's values, rounded away from zero).
  Midgame values unchanged.
- **SPRT 043 against 039** at 2+0.004 on the M4, 8 engines, bounds −2/+3: undecided after 20000 games (LLR 1.93),
  continued from its state file (Volker: up to 50000): **H1 accepted after 25943 games**, W 6937 D 12242 L 6764.
- EPD wmtest depth 18: 0.5.0-039 207416446 → 0.5.0-043 202760362 nodes.
- **Closing run 043 against 038** (the version the mobility item started from; 039 and 043 had each only played their
  predecessor) at 2+0.004 on the M4, 8 engines, bounds 0/+5: **undecided after 20000 games**, LLR −0.16,
  W 5224 D 9646 L 5130.

## 0.5.0-044 — LMR reads the history value of the move ordering

Built on 0.5.0-038. Volker: after the continuation history entered the move ordering, LMR must use the same history
value - ordering and reduction move together. The move provider hands out every move with its history value (a sorted
silent move its sorting weight, killers and follow-up move the largest value, tt move and captures 0); the move loop
reads it with the move under the split lock. LMR: numerator -= history * lmrHistoryFactor / historyScale(), the scale
1024 + 1459 + 1223 = 3706, so the largest value shifts the reduction as far as the butterfly value alone did. No CLOP
first (Volker).
- **SPRT 044 against 038** at 13.5+0.07 on the Studio, 12 engines, bounds −2/+3: **H0 accepted after 17612 games**,
  W 3446 D 10610 L 3556. Moved to `dead/lmr-history-provider`, reverted on release0.5.
- EPD wmtest depth 18: 0.5.0-038 212113390 → 0.5.0-044 228854731 nodes; nodes/s single threaded unchanged.

## 0.5.0-045 — king shield and pawn storm values from a joint CLOP

Built on 0.5.0-043 + the pawn storm term at 0 (branch `eval-mobility`, c64d348). Volker: the storm term (the
attacker's pawns on the three files of the king's wing and on his ranks 4-6, at least two files, a 9 bit index into a
table built from one value per rank) and the king shield tuned together, the storm value of rank 4 fixed at 10 so it
cannot cancel against the shield's "pawn missing" values.
- **CLOP** on Linux, 5000 samples at 5+0.01, 30 engines: shield { -26, -31, -23, -34, -33, -28, -19, 0 } instead of
  { -13, -19, -24, -17, -15, -8, -10, 0 }, storm rank 5 / 6: -15 / 19. The values and the corrected sets are in
  `plan/king-shield-storm-values.md`.
- **SPRT 045 against 043** at 5+0.01 on Linux, 30 engines: **H0 accepted after 10027 games**, bounds −2/+3,
  W 2504 D 4886 L 2637. Moved to `dead/shield-storm`, reverted on `eval-mobility` (the storm term stays at 0).
- EPD wmtest depth 18: 0.5.0-043 202760362 → 0.5.0-045 206731356 nodes.

## 0.5.0-046 — the best move of a node in check does not enter the history tables

Built on 0.5.0-038 (branch `evade-no-history`). Volker: the best move of a node in check is an evasion and says little
about the quiet moves of the positions without check. It no longer updates the butterfly board and the continuation
history rows (bonus and malus); killer and follow-up move as before.
- **SPRT 046 against 038** at 29+0.15 on Linux (tournament depth, history), 30 engines, bounds −2/+3: **H1 accepted
  after 13967 games**, W 2897 D 8311 L 2759.
- EPD wmtest depth 18: 0.5.0-038 212113390 → 0.5.0-046 206400413 nodes.

## 0.5.0-047 — LMR for loosing captures, one ply less per 100 cp of the captured piece

Built on 0.5.0-038 (branch `dead/lmr-losing-captures`). Volker: captures are never reduced so far; Stockfish reduces
them. A capture SEE rates as loosing (handed out in the last selection stage, read with the move under the split lock)
gets the reduction of a quiet move without the history term, less the move sorting value of the captured piece / 100
(pawn 1, knight and bishop 3, rook 5, queen 10), at least 0. Move count pruning stays for quiet moves only - a loosing
capture is reduced, never skipped (Volker agreed).
- **SPRT 047 against 038** at 2+0.004 on the M4, 8 engines, bounds −2/+3: **H0 accepted after 8391 games**,
  W 2129 D 3999 L 2263.
- EPD wmtest depth 18: 0.5.0-038 212113390 → 0.5.0-047 198950845 nodes.

## 0.5.0-048 — fixed reduction for loosing captures

Built on 0.5.0-047's plumbing on 0.5.0-038 (branch `dead/lmr-losing-captures-fixed`). Volker, after 047 lost: a capture
SEE rates as loosing is reduced by 2 plies when it takes a pawn, 1 ply for a knight or bishop, not at all for a rook or
queen, whatever the move number and depth. Move count pruning stays for quiet moves only.
- **SPRT 048 against 038** at 2+0.004 on the M4, 8 engines, bounds −2/+3: **undecided after 20000 games**, LLR 0.86,
  W 5298 D 9467 L 5235. The state file test/log/sprt-048.state can be continued.
- EPD wmtest depth 18: 0.5.0-038 212113390 → 0.5.0-048 190705570 nodes.

## 0.5.0-049 — loosing captures reduced only when they cannot reach alpha

Built on 0.5.0-047's plumbing on 0.5.0-038 (branch `dead/lmr-losing-captures-futile`). Night program on loosing
captures (Volker), as older Stockfish versions: a capture SEE rates as loosing gets the reduction of a quiet move
without the history term when adjustedEval + the move sorting value of the captured piece <= alpha, else none.
- **SPRT 049 against 038** at 2+0.004 on the M4, 8 engines, bounds −2/+3: **H0 accepted after 10064 games**,
  W 2543 D 4845 L 2676.
- EPD wmtest depth 18: 0.5.0-038 212113390 → 0.5.0-049 203210029 nodes.

## 0.5.0-050 — loosing captures reduced by 1 ply, whatever they take

Built on 0.5.0-047's plumbing on 0.5.0-038 (branch `lmr-losing-captures-one`). Night program on loosing captures
(Volker): a capture SEE rates as loosing is reduced by exactly 1 ply, no move count pruning for captures.
- **SPRT 050 against 038** at 2+0.004 on the M4, 8 engines, bounds −2/+3: **undecided after 20000 games**, LLR 0.60,
  W 5256 D 9538 L 5206.
- **SPRT 050 against 038** at tournament depth, 13.5+0.07 on the Studio, 12 engines, bounds −2/+3: **H1 accepted
  after 7336 games**, W 1509 D 4448 L 1379. Result comment on the branch (6f3f244).
- EPD wmtest depth 18: 0.5.0-038 212113390 → 0.5.0-050 194561138 nodes.

## 0.5.0-051 — own history tables for nodes in check

Built on 0.5.0-046 (branch `evade-boards`, also as `dead/evade-boards`). Volker: instead of keeping the evasions out of
the history (046), give the nodes in check their own tables and enter the evasions there. A class `ButterflyBoards`
holds two butterfly boards indexed by "side to move in check"; the continuation history holds two boards the same way
(`_boards[inCheck]`). Sorting, LMR and the update of a node read and write the boards of its own kind; killer and
follow-up move stay shared.
- **SPRT 051 against 046** at tournament depth, 29+0.15 on Linux, 30 engines, bounds −2/+3: undecided after 20000
  games (LLR 1.37), continued from its state file (Volker: up to 50000), **stopped undecided after 37550 games**
  (Volker: Linux needed for the combination of the winners, 0.5.0-055), LLR −2.31, W 7576 D 22333 L 7641.
- EPD wmtest depth 18: 0.5.0-046 206400413 → 0.5.0-051 197934645 nodes.

## 0.5.0-052 — three quarters of Spike's endgame mobility for 0..3 squares

Built on 0.5.0-043 (branch `eval-mobility-34` from a58faa5, without the pawn storm code). Volker: 039 (full values) won
against 038 and 043 (half values) against 039, but 043 stayed undecided against 038 - so three quarters against 038.
- Bishop and rook −72 / −36 / −17 / −8, queen −72 / −35 / −16 / −6 (three quarters of 039's values, rounded to the
  nearest). Midgame values unchanged.
- **SPRT 052 against 038** at 2+0.004 on the M4, 8 engines, bounds −2/+3: undecided after 20000 games (LLR 1.66),
  continued from its state file (Volker: up to 50000): **H1 accepted after 24652 games**, W 6577 D 11667 L 6408.
  Result comment on the branch (035df01).
- EPD wmtest depth 18: 0.5.0-038 212113390 → 0.5.0-052 202968594 nodes.

## 0.5.0-053 — Stockfish's LMR base formula instead of our two ramps

Built on release0.5 d0946c1 (0.5.0-038 plus the sticky tt pv bit, node neutral; branch `lmr-sf-base`, the tested
commit also as `dead/lmr-sf-base`). Volker: does our hand made base depth of the late move reduction lose much against
Stockfish's? Only the base replaced: (R[depth] * R[moveNo] + 948) / 1024 plies with R[i] = int(2872 / 128 * ln(i))
(Stockfish master, reduction() without its not improving factor) instead of the product of our two clamped ramps. All
other LMR terms ours (PV divisor, passed pawn, not improving, history); the move count pruning reads the reduction and
follows it. None of Stockfish's node type terms (cut node, ttPv, tt move, ...).
- **SPRT 053 against 038** (the d0946c1 binary) at tournament depth, 13.5+0.07 on the Studio, 12 engines, bounds
  −2/+3: **H0 accepted after 1707 games**, W 289 D 1000 L 418.
- EPD wmtest depth 18: 0.5.0-038 212113390 → 0.5.0-053 265091677 nodes.
- Next (Volker): CLOP of Stockfish's two constants together with our LMR values, then the same test with tuned values.

## 0.5.0-054 — LMR base from two monotone splines over move number and depth

Built on release0.5 d0946c1 (branch `lmr-spline`, the tested commit also as `dead/lmr-spline`). Volker: make the base
of the late move reduction smoother without copying Stockfish's logarithm. The product of our two clamped linear ramps
(the move ramp jumped from 23 to 51 between moves 6 and 7) replaced by the product of two monotone cubic splines
(Fritsch-Carlson, new `fillArrayMonotoneSpline` in eval/array-generator) through five points each, kept as a 64x64
table: moves 2, 5, 9, 16, 30 with 0, 25, 48, 55, 55 (0 before move 2), depths 1, 4, 8, 15, 30 with 7, 13, 21, 35, 55
(the last fixed, the product would otherwise have one free factor too many). Start values close to the old ramps but
without the jump, not tuned. Late move reduction computed from the second move on, futility and move count pruning
still from the fourth. All other LMR terms unchanged.
- **SPRT 054 against 038** (the d0946c1 binary) at tournament depth, 19.5+0.1 on the M4, 8 engines, bounds −2/+3:
  **H0 accepted after 6285 games**, W 1220 D 3725 L 1340.
- EPD wmtest depth 18: 0.5.0-038 212113390 → 0.5.0-054 214536734 nodes.
- Next (Volker): CLOP of the nine spline values, then an SPRT with the tuned values.

## 0.5.0-055 — combination of the winners against 038

Branch `combo-winners`: release0.5 with the three branches that won against 038 merged in - 046 (the best move of a
node in check does not enter the history tables), 050 (loosing captures reduced by 1 ply, no move count pruning for
captures), 052 (three quarters of Spike's endgame mobility for 0..3 squares of bishop, rook and queen). 051 (own
history tables for nodes in check) did not win, so 046 is in.
- **SPRT 055 against 038** at tournament depth, 29+0.15 on Linux, 30 engines, bounds −2/+3: **H1 accepted after 5893
  games**, W 1260 D 3506 L 1127. Merged into release0.5.
- EPD wmtest depth 18: 0.5.0-038 212113390 → 0.5.0-055 183352249 nodes.

## 0.5.0-056 — Stockfish's LMR base with all LMR values tuned

Built on 0.5.0-053 (branch `lmr-sf-base`, also as `dead/lmr-sf-tuned`). After 053 lost with Stockfish's constants,
Volker: tune Stockfish's two constants together with our LMR values and test again. CLOP of six values at tournament
depth (Studio, 13.5+0.07, 12 engines, 5000 samples; lmrDivisor fixed at 261, it scales with the four additive values
and cannot be told apart from them): lnScale 2872 → 2758, base offset 948 → 1441, PV divisor 512 → 536, passed pawn
divisor add 112 → 120, not improving add 133 → 172, history factor 52 → 71.
- **SPRT 056 against 038** (the d0946c1 binary) at tournament depth, 13.5+0.07 on the Studio, 12 engines, bounds
  −2/+3: **stopped undecided after 2030 games** (Volker: the question whether Stockfish's base formula is much better
  than ours is answered), LLR −1.73, W 382 D 1181 L 460.
- EPD wmtest depth 18: 0.5.0-038 212113390 → 0.5.0-056 194406863 nodes.

## 0.5.0-057 — pawn storm with a heavy piece behind, values from a CLOP centred on 0

Built on 0.5.0-055 (branch `pawn-storm-heavy`). Volker: a storming pawn of the attacker counts on its ranks 4 to 6 on
the three files of the king's wing (A-C or F-H), if no pawn blocks it and a rook or queen of the attacker stands on its
file behind it; an empty square in front adds half the difference to the next rank (rank 6 none). Midgame only,
bitboards and five popcounts. With the values at 0 identical to 055 (183352249 nodes).
- CLOP (Studio, 3000 samples at 2.3+0.005) from 0 with bounds −100..100: R4 −3, R5 −14, R6 −3. **The setup was
  wrong**: centred on 0 = term off, so with a weak signal the estimate stays near the middle - the values are the
  midpoint plus noise, not a finding, and half the samples tried the wrong sign.
- **SPRT 057 against 055** at 2.3+0.005 on the Studio, 12 engines, bounds −2/+3: stopped after 8688 games (testing
  meaningless values), LLR −2.19, W 2080 D 4424 L 2176.
- EPD wmtest depth 18: 0.5.0-055 183352249 → 0.5.0-057 184539704 nodes.
- Two more CLOPs with the term switched on were started and stopped after 125 samples each: R4 10 / R5 20 / R6 40
  (Volker: 10 points do not even move a rook off an open file, worth 18, to support the storm) and R4 25 / R5 40 /
  R6 60 (Volker: rather a different form).

## 0.5.0-058 — pawn storm as king attack index points

Built on 0.5.0-055 (branch `pawn-storm-heavy`, also as `dead/pawn-storm-index`). Volker: the same storming pawns as in
057 (ranks 4 to 6 on the side of the board where the attacked king stands - files A-C or F-H, none for a king on D/E -
not blocked by a pawn, rook or queen behind) add points to the king attack index instead of centipawns: rank 4 = 2,
rank 5 = 3, rank 6 = 4; an empty square in front adds half the difference to the next rank, the halves summed over all
pawns and rounded down. Values set by Volker, no CLOP.
- **SPRT 058 against 055** at 2.3+0.005 on the Studio, 12 engines, bounds −2/+3: **H0 accepted after 3482 games**,
  W 828 D 1690 L 964.
- EPD wmtest depth 18: 0.5.0-055 183352249 → 0.5.0-058 211588775 nodes.

## 0.5.0-059 — pawn storm as king attack index points 1 / 2 / 2

As 0.5.0-058 (branch `pawn-storm-heavy`) with smaller index points (Volker): rank 4 = 1, rank 5 = 2, rank 6 = 2; with
an empty square in front rank 4 counts 1.5, rank 5 stays 2.
- **SPRT 059 against 055** at 2.3+0.005 on the Studio, 12 engines, bounds −2/+3: undecided after 20000 games
  (LLR 0.54), continued from its state file (Volker: up to 50000): **H0 accepted after 34483 games**,
  W 8472 D 17434 L 8577. Branch `dead/pawn-storm-index-122`.
- EPD wmtest depth 18: 0.5.0-055 183352249 → 0.5.0-059 185609302 nodes.

## 0.5.0-060 — LMR spline with values read from the running CLOP, made monotone

Built on 0.5.0-054 (branch `lmr-spline`, base 038). Volker: read the values from the CLOP of the nine spline values
still running on the M4 (at about 2000 of 5000 samples: moves −6.8 / 11.8 / 43.1 / 73.5 / 68.8, depths 9.1 / 19.3 /
21.2 / 32.5) and made them logical: the move curve must not fall at its end, and move 5 looked too high, pushing move 2
down. Tested: moves 2 / 5 / 9 / 16 / 30 = −2 / 10 / 40 / 70 / 70, depths 1 / 4 / 8 / 15 = 9 / 19 / 21 / 32 (30 fixed at
55).
- **SPRT 060 against 038** (the d0946c1 binary) at tournament depth, 13.5+0.07 on the Studio, 12 engines, bounds
  −2/+3: **H1 accepted after 11791 games**, W 2430 D 7067 L 2294. Result comment on the branch.
- EPD wmtest depth 18: 0.5.0-038 212113390 → 0.5.0-060 249842910 nodes.
- 060 is on 038 and lacks 055; next: the spline on 055 (0.5.0-061) against 055.

## 0.5.0-061 — LMR spline on 055 with the CLOP values

Branch `lmr-spline-055`: 0.5.0-055 with the spline LMR merged in (conflict in computeLMR: the loosing capture reduction
of 050 kept as tested, from the fourth move on). Values from the spline CLOP at 3375 of 5000 samples, rounded, no
correction needed (both curves rise): moves −7 / 12 / 45 / 71 / 77, depths 9 / 18 / 20 / 31.
- **SPRT 061 against 055** at tournament depth, 13.5+0.07 on the Studio, 12 engines, bounds −2/+3: **stopped
  undecided after 7231 games** (Volker: wait for the end of the CLOP, then the final values), LLR 1.01,
  W 1423 D 4432 L 1374.
- EPD wmtest depth 18: 0.5.0-055 183352249 → 0.5.0-061 207192823 nodes.

## 0.5.0-062 — the child of a reduced late move search is a cut node

Built on 0.5.0-055 (branch `lmr-child-cut`). Volker, as in Stockfish: a move searched with a late move reduction was
expected to fail low, so its reply is the move expected to cut off. The parent marks the reduced search, the child's
node type (and the internal iterative reduction, the only reader of cut and all nodes so far) reads it.
- **SPRT 055 against 062** (Volker: the current version 055 as challenger, the change as baseline, a neutrality check
  expected to stay undecided, maxgames 50000) at 2.3+0.005 on the Studio, 12 engines, bounds −2/+3: **undecided after
  50000 games**, LLR 2.73, W 12441 D 25297 L 12262 (from 055's side).
- Volker: taken over into the branch `lmr-node-types`, which starts with this change and continues with LMR values
  per node type (PV incl. ttPv, cut, all); if that becomes a dead end, the branch is dropped. Not in release0.5.
- EPD wmtest depth 18: 0.5.0-055 183352249 → 0.5.0-062 216572536 nodes.

## 0.5.0-063 — LMR spline on 055 with Volker's values of 060

Branch `lmr-spline-055`: 0.5.0-055 with the spline LMR (loosing captures as in 050 from the fourth move on) and the
values Volker set for 060: moves 2 / 5 / 9 / 16 / 30 = −2 / 10 / 40 / 70 / 70, depths 1 / 4 / 8 / 15 = 9 / 19 / 21 /
32. 060 had won against 038, a proof that does not carry over to 055.
- **SPRT 063 against 055** at tournament depth, 13.5+0.07 on the Studio, 12 engines, bounds −2/+3: **H1 accepted
  after 3170 games**, W 691 D 1917 L 562. Merged into release0.5 - 063 is the new best version.
- EPD wmtest depth 18: 0.5.0-055 183352249 → 0.5.0-063 206910726 nodes.

## 0.5.0-064 — LMR spline on 055 with the final CLOP values

Branch `lmr-spline-055`: as 063, but with the final values of the spline CLOP (M4, 5000 samples at 19.5+0.1, run on
base 038, carried over to 055), rounded, no correction needed: moves −7 / 12 / 49 / 71 / 79, depths 9 / 18 / 21 / 26.
- **SPRT 064 against 055** at tournament depth, 19.5+0.1 on the M4, 8 engines, bounds −2/+3: **stopped after 3701
  games** (LLR 0.36, W 788 D 2142 L 770) - 063 had become the best version, so 055 was no longer the opponent that
  counts, and next to 063 (H1 after 3170) the CLOP values lagged far behind. Volker: the values are only the base for
  the next tuning runs anyway.
- EPD wmtest depth 18: 0.5.0-055 183352249 → 0.5.0-064 201115178 nodes.

## 0.5.0-065 — LMR tables per node type, PV table tuned

Branch `lmr-node-types` (tag on ad297fa): 063 + the cut node rule of 062 (the child of a reduced late move search is a
cut node) + three LMR spline tables (PV including tt pv nodes, cut, all) in a constexpr header-only `LmrTable`, a tt pv
node also takes the PV divisor 512 + the PV table at its CLOP values. The cut and all tables stay at 063's values.
- CLOP of the PV table (Studio, 5000 samples at 13.5+0.07, ranges centred on 063's values, base b8b6867), rounded,
  no correction needed (both curves rise): moves 1 / 9 / 36 / 65 / 70, depths 10 / 16 / 24 / 37 (063: −2 / 10 / 40 /
  70 / 70, 9 / 19 / 21 / 32). A first run of this CLOP was stopped at ~420 samples because tt pv nodes shared the PV
  table but still took the non PV divisor.
- **SPRT 065 against 063** at tournament depth, 13.5+0.07 on the Studio, 12 engines, bounds −2/+3: **H0 accepted
  after 10906 games**, W 2252 D 6284 L 2370. The branch stays as documentation; release0.5 is unchanged.
- Found meanwhile: in all versions so far the null window child of a PV node is typed as an all node instead of a cut
  node (Stockfish: `!cutNode`), so below every later move of a PV node cut and all nodes are swapped. 065 still has it;
  its LMR reads only PV / tt pv versus the rest (cut and all tables equal), so the bug reaches 065 through the internal
  iterative reduction only, as in 063. Fixed on the branch `lmr-divisors` (397814f).
- EPD wmtest depth 18: 0.5.0-063 206910726 → 0.5.0-065 247587748 nodes.

## 0.5.0-066 — node types as in Stockfish

Branch `lmr-divisors` (tag on 397814f): 063 + the null window child of a PV node is a cut node instead of an all node
(Stockfish's `!cutNode`) + the child of a reduced late move search is a cut node (062) + the singular extension
verification of a PV node stays an all node; the four LMR divisors at 063's values.
- Measured (30 wmtest positions, depth 14, non PV nodes): share of nodes that fail high - 063: "cut" 50 %, "all"
  72 %; 066: cut 80 %, all 38 %. 063's cut and all labels are swapped. A test build with the corrected labels and the
  internal iterative reduction reading "all" instead of "cut" gives 206910726 nodes, identical to 063: the bug is an
  exact swap, and the IIR - the only reader of the label in 063 - has always reduced the real all nodes.
- So 066 moves the IIR to the real cut nodes (where Stockfish does it) and adds the 062 rule - not the label fix
  alone. **SPRT 066 against 063** at 13.5+0.07 on the Studio, 12 engines, bounds −2/+3: **stopped after 1068 games**
  (LLR −0.77, W 211 D 615 L 245) because of that.
- EPD wmtest depth 18: 0.5.0-063 206910726 → 0.5.0-066 304063634 nodes.

## 0.5.0-067 — correct cut/all node types, behaviour unchanged

On release0.5, on 063: the non PV child of a PV node is a cut node (Stockfish's `!cutNode`) instead of an all node,
which had swapped cut and all nodes in every subtree below. The internal iterative reduction - the only reader of the
type - now asks for an all node and so reduces exactly the nodes it reduced before (the real all nodes).
- Behaviour-neutral: EPD wmtest depth 18 206910726 nodes, identical to 0.5.0-063. No SPRT.

## 0.5.0-068 — singular extension verification of a PV node is an all node

On 067: `se()` sets the node up again with `setFromParentNode`, which derives its type from the parent - since 067 a PV
node became a cut node there. As in Stockfish (`cutNode` passed on unchanged), the verification of a PV node is now an
all node; a non PV node keeps its own type.
- **SPRT 068 against 067** at tournament depth, 13.5+0.07 on the Studio, 12 engines, bounds −2/+3: **H0 accepted
  after 10852 games**, W 2155 D 6425 L 2272. Commit moved to `dead/se-all-node` and reverted on release0.5.
- Measured on 067 (30 wmtest positions, depth 16): the verification searches of PV nodes hold 2.3 % of all nodes.
- EPD wmtest depth 18: 0.5.0-067 206910726 → 0.5.0-068 211860495 nodes.

## 0.5.0-069 — LMR divisors per node type

Branch `lmr-divisors-067`, on 067: one LMR divisor per node type instead of PV / non PV - PV 620, tt pv 432, cut 207,
all 280 (before: PV 512, all others 261). The split itself with the old values is node-identical to 067 (206910726).
- CLOP (Linux, 4000 samples at 29+0.15, node types as in Stockfish, start values PV 512, tt pv 512, cut 261, all 261
  in the middle of their ranges): PV 619.8, tt pv 432.0, cut 206.9, all 279.6, rounded, no correction needed (PV
  reduced least, then tt pv, all, cut most).
- **SPRT 069 against 067** at tournament depth, 29+0.15 on Linux, 30 engines, bounds −2/+3: **H1 accepted after 9596
  games**, W 2175 D 5389 L 2032.
- EPD wmtest depth 18: 0.5.0-067 206910726 → 0.5.0-069 286579731 nodes.

## 0.5.0-070 — 068 plus internal iterative reduction in cut nodes

On 067: the singular extension verification of a PV node is an all node (068, re-applied) and the internal iterative
reduction moves from the real all nodes to the real cut nodes, as in Stockfish (`!allNode`). With it all node types are
right and the IIR reduces where Stockfish reduces (Volker: test the IIR move on 068, since 068's change interacts with
the IIR).
- **SPRT 070 against 067** at tournament depth, 13.5+0.07 on the Studio, 12 engines, bounds −2/+3: **H0 accepted
  after 2503 games**, W 443 D 1492 L 568. Both commits moved to `dead/iir-cut` and reverted on release0.5 (code = 067).
- EPD wmtest depth 18: 0.5.0-067 206910726 → 0.5.0-070 324621097 nodes.

## 0.5.0-071 — internal iterative reduction in cut and all nodes

On 067: the IIR reduces cut and all nodes instead of the real all nodes only (067, inherited from the swapped node
types). 070 (cut nodes only, as Stockfish) had lost; the guess behind 071 was that in Qapla the reduction in all nodes
saves most - Stockfish gets that saving from its LMR (allNode term). TODO in the code: test an all node reduction in the
LMR.
- **SPRT 071 against 067** at tournament depth, 13.5+0.07 on the Studio, 12 engines, bounds −2/+3: **H1 accepted
  after 3706 games**, W 820 D 2197 L 689. Stays on release0.5. Combined with 069 as 072 (SPRT against 069 on Linux).
- EPD wmtest depth 18: 0.5.0-067 206910726 → 0.5.0-071 180811530 nodes.

## 0.5.0-072 — 069 plus internal iterative reduction in cut and all nodes

Branch `lmr-divisors-067`, on 069 (LMR divisors per node type): the IIR reduces cut and all nodes instead of the real all
nodes only - the change of 071, which won against 067.
- **SPRT 072 against 069** at tournament depth, 29+0.15 on Linux, 30 engines, bounds −2/+3: **H1 accepted after 3900
  games**, W 956 D 2127 L 817. Merged into release0.5 - 072 is the new best version (code identical to the tag).
- EPD wmtest depth 18: 0.5.0-069 286579731 → 0.5.0-072 235507760 nodes.

## 0.5.0-073 — LMR search terms by node type and tt capture

Branch `lmr-terms-072`, on 072: between the move count pruning and the late move reduction search, the reduction of
the search (computeLMR now in 1/128 ply; the pruning still reads whole plies) gets terms in 1/128 ply, quiet moves
only, reduction >= 0, never below depth 1: tt pv −56, PV −69, cut +117, all +29, tt move is a capture +123. All
terms 0 are node-identical to the version without them.
- CLOP (Studio, 5000 samples at 13.5+0.07, base 069, start values tt pv −128, PV −64, cut +128, all +32, tt capture
  +128 in the middle of their ranges): −55.5 / −69.0 / +117.0 / +28.6 / +123.0, rounded, no correction needed;
  carried over to 072.
- **SPRT 073 against 072** at tournament depth, 13.5+0.07 on the Studio, 12 engines, bounds −2/+3: **H0 accepted
  after 7505 games**, W 1634 D 4111 L 1760. Kept as `dead/lmr-search-terms`; release0.5 unchanged.
- EPD wmtest depth 18: 0.5.0-072 235507760 → 0.5.0-073 269545240 nodes.

## 0.5.0-074 — move time factor by how expected the position is

Branch `time-expectation`, on 072 (Volker 2026-11-25): the tt keeps, once for the whole table, the root, the
position after the move played and the one after the expected reply of the last search, plus the depth of the reply
position (all 0 after clear, i.e. a new game). Before a search the position is classified - new game / expected (one
of the three) / known (tt pv entry deeper than reply depth − 2) / unexpected - and the computed move time is
multiplied by a factor per class, in 1/128. Settable by UCI (16..512).
- CLOP (Linux, 20+0.1, 15 parallel, base 072, start values 160 / 96 / 112 / 160 in the middle of their ranges),
  stopped by Volker at 3250 of 4000 samples: new game 172.9, expected 115.7, known 128.7, unexpected 164.5 - the
  defaults of 074, rounded. Plausible: less time when the position was expected, about the same when known, more
  when unexpected and on the first move.
- No SPRT (Volker): self play predicts the reply more often than other engines do, so the factors go into the large
  tournament with the CLOP directions amplified (×1, ×2, ×3 of the distance to 128).
- Search unchanged: EPD wmtest depth 18 235507760 nodes, as 072.

## 0.5.0-075 — LMR search terms with the IIR in cut nodes only

Branch `lmr-iir-cut`, on 073 (Volker 2026-11-25): the internal iterative reduction leaves all nodes out again, as in
Stockfish, and the all nodes are to get their saving from the LMR term instead. Cut and all re-tuned together, the
rest at 073's values (divisors PV 620, tt pv 432; terms tt pv −56, PV −69, tt capture +123).
- CLOP (Studio, 4000 samples at 13.5+0.07, centred on 073's values: cut divisor 207, all divisor 280, cut term 117,
  all term 29): cut divisor 203.7, all divisor 263.9, cut term 114.9, all term 52.2, rounded to 204 / 264 / 115 / 52,
  no correction needed.
- **SPRT 075 against 072** at tournament depth, 13.5+0.07 on the Studio, 12 engines, bounds −2/+3: **H0 accepted
  after 2978 games**, W 612 D 1621 L 745. Kept as `dead/lmr-iir-cut`; release0.5 unchanged.
- EPD wmtest depth 18: 0.5.0-073 269545240 → 0.5.0-075 381446655 nodes (072: 235507760).

## 0.5.0-076 — 073 with cut/all LMR divisors and terms re-tuned

Branch `lmr-terms-retune`, on 073 (IIR in cut and all nodes, as 072), Volker 2026-11-26: cut and all tuned again after
075 (IIR in cut nodes only) had lost.
- CLOP (Studio, 13.5+0.07, opening seed 112601, centred on 073: cut divisor 207 [107..307], all divisor 280
  [180..380], cut term 117 [17..217], all term 29 [−71..129]), stopped by Volker at 1825 of 4000 samples: 167.8 /
  252.4 / 116.9 / 20.8 → cut divisor 168, all divisor 252, cut term 117, all term 21.
- **SPRT 076 against 072** at tournament depth, 13.5+0.07 on the Studio, 12 engines, bounds −2/+3, opening seed
  112611: **H0 accepted after 7235 games**, W 1576 D 3957 L 1702. Kept as `dead/lmr-terms-retune`.
- The term ranges kept the terms far below Stockfish's size (cut +3.9 plies there); a CLOP with the terms at Stockfish
  size follows (branch `lmr-terms-sf`).
- EPD wmtest depth 18: 0.5.0-073 269545240 → 0.5.0-076 280091204 nodes.

## 0.5.0-077 — 073 with cut/all LMR divisors and terms re-tuned from Stockfish-size start values

Branch `lmr-terms-sf`, on 076 (Volker 2026-11-26): the same four values as 076, the terms now started at Stockfish
size, the ranges set around those start values; the rest at 073's values (divisors PV 620, tt pv 432; terms tt pv
−56, PV −69, tt capture +123; IIR in cut and all nodes).
- CLOP (Studio, 4000 samples at 13.5+0.07, opening seed 112621: cut divisor 168 [68..268], all divisor 252
  [152..352], cut term 512 = 4 plies [256..768], all term 64 [0..128]): 195.3 / 249.6 / 445.6 / 83.4 → cut divisor
  195, all divisor 250, cut term 446 (3.5 plies), all term 83, no correction needed.
- **SPRT 077 against 072** at tournament depth, 13.5+0.07 on the Studio, 12 engines, bounds −2/+3, opening seed
  112631: **H0 accepted after 4461 games**, W 911 D 2511 L 1039. Kept as `dead/lmr-terms-sf`; release0.5 unchanged.
- EPD wmtest depth 18: 0.5.0-076 280091204 → 0.5.0-077 232431723 nodes.

## 0.5.0-078 — singular extension also in non pv nodes that ever were on the PV

Branch `se-ttpv`, on 072 (Volker 2026-11-27): the singular extension, so far computed in PV nodes only, also in non
pv nodes with the tt pv bit (Stockfish's ttPv), with the non pv margins (0 + 4 · depth); the tt move depth (depth − 6)
and the search depth of the other moves (depth / 2) are shared with the PV nodes and unchanged. Multi cut stays off.
Switch `DO_SE_IN_TT_PV` in search-config.h.
- **SPRT 078 against 072** at tournament depth, 13.5+0.07 on the Studio, 12 engines, bounds −2/+3, opening seed
  112651: **H0 accepted after 3542 games**, W 721 D 1971 L 850. Kept as `dead/se-ttpv`; release0.5 unchanged.
- EPD wmtest depth 18: 0.5.0-072 235507760 → 0.5.0-078 276263167 nodes.

## 0.5.0-079 — singular extension also in cut nodes

Branch `se-cut`, on 072 (Volker 2026-11-27): the singular extension, so far computed in PV nodes only, also in cut
nodes, with the non pv margins (0 + 4 · depth); the tt move depth (depth − 6) and the search depth of the other moves
(depth / 2) are shared with the PV nodes and unchanged. Multi cut stays off. Switch `DO_SE_IN_CUT` in
search-config.h.
- **SPRT 079 against 072** at tournament depth, 19.5+0.1 on the M4, 8 engines, bounds −2/+3, opening seed 112641:
  **H0 accepted after 890 games**, W 137 D 480 L 273. Kept as `dead/se-cut`; release0.5 unchanged.
- EPD wmtest depth 18: 0.5.0-072 235507760 → 0.5.0-079 447762137 nodes.

## 0.5.0-080 — forward futility depth factor per game phase

Branch `ff-depth-phase`, on 072 (Volker 2026-11-28): the depth factor of the forward futility margin gets a midgame and
an endgame value, mixed by `Eval::computeMidgameV2InPercent` (made public for it); both at 90 identical to 072.
- CLOP (Studio, 3000 samples at 13.5+0.07, base 072, each 90 in the middle of 0..180, seed 112671): midgame 107.5,
  endgame 113.0 → 107 / 113.
- **SPRT 080 against 072** at tournament depth, 13.5+0.07 on the Studio, 12 engines, bounds −2/+3, opening seed 112691:
  **stopped undecided by Volker after 8460 games**, W 1836 D 4780 L 1846 - the two values ended too close to each other
  for a real difference between the phases. Kept as `dead/ff-depth-phase`; release0.5 unchanged.
- EPD wmtest depth 18: 0.5.0-072 235507760 → 0.5.0-080 268491558 nodes.

## 0.5.0-081 — SEE pruning of loosing captures

Branch `see-capture`, on 072 via `see-pruning` (Volker 2026-11-28): from the second move on, a capture the move
ordering deferred as loosing is skipped when its exchange value is below −seePruneCapture · depth, as Stockfish's SEE
pruning of captures. The value comes from the ordering: it now computes the exchange value with an open window instead
of a test against 0 (same decision, node count identical to 072) and keeps it in the weight of the deferred capture; a
pawn defended capture carries the captured piece less the capturing one. Not in a mate defence, not with pawns only,
never for promotions.
- CLOP (Linux, 2000 samples at 29+0.15, base 072, Stockfish's 177 scaled to a pawn of 100 = 85 in the middle of 0..170,
  seed 112681): 113.9 → 114.
- **SPRT 081 against 072** at tournament depth, 29+0.15 on Linux, 30 engines, bounds −2/+3, opening seed 112711:
  **H1 accepted after 2817 games**, W 685 D 1580 L 552. Merged into release0.5.
- EPD wmtest depth 18: 0.5.0-072 235507760 → 0.5.0-081 200375839 nodes.

## 0.5.0-082 — SEE pruning of quiet moves

Branch `see-quiet`, on 081 (Volker 2026-11-28): from the second move on, a quiet move (no capture, no check, no
promotion) is skipped when its exchange value - computed for it, by a SEE of its own per search thread - is below
−seePruneQuiet · lmrDepth², lmrDepth = max(0, depth − 1 − its late move reduction), as Stockfish's SEE pruning of quiet
moves. Not in a mate defence, not with pawns only.
- CLOP (Studio, 2000 samples at 13.5+0.07, base 072 - started before 081 was decided -, Stockfish's 23 scaled to a pawn
  of 100 = 11 in the middle of 0..22, seed 112701): 13.7 → 14.
- **SPRT 082 against 081** at tournament depth, 13.5+0.07 on the Studio, 12 engines, bounds −2/+3, opening seed 112731:
  **H1 accepted after 11181 games**, W 2492 D 6336 L 2353. Merged into release0.5.
- EPD wmtest depth 18: 0.5.0-081 200375839 → 0.5.0-082 158573037 nodes.
- **Closing run of the SEE pruning series** (CLAUDE.md, more than two SPRTs for one item): 082 against 072, the
  version the series started from, 13.5+0.07 on the Studio, 12 engines, bounds −2/+3, opening seed 112751:
  **H1 accepted after 1770 games**, W 451 D 999 L 320.

## 0.5.0-083 — SEE pruning of non capturing checks

Branch `see-check`, on 081 (Volker 2026-11-28): from the second move on, a non capturing check is skipped when its
exchange value - computed for it - is below −seePruneCheck · depth, as Stockfish's SEE pruning of checks. Not in a mate
defence, not with pawns only, never for promotions.
- CLOP (Linux, 2000 samples at 29+0.15, base 081, Stockfish's 177 scaled to a pawn of 100 = 85 in the middle of 0..170,
  seed 112721): 77.1 → 77.
- **SPRT 083 against 081** at tournament depth, 29+0.15 on Linux, 30 engines, bounds −2/+3, opening seed 112741:
  **H1 accepted after 17755 games**, W 4011 D 9880 L 3864. Started before 082 was decided, so against 081; not merged
  as it is - the check pruning is put on 082 and tested against it (0.5.0-085).
- EPD wmtest depth 18: 0.5.0-081 200375839 → 0.5.0-083 169310667 nodes.

## 0.5.0-084 — undoMove restores the attack masks (quiescence futility fix)

Branch `undo-attack-masks`, on 082 (Volker 2026-11-29): `undoMove` restores the attack masks of both colours from the
snapshot. The quiescence futility's exchange value precheck read `attackMask[opponent]` left behind by the search of
the previous capture; with the fix it reads the masks of its own position. Only the quiescence reads the masks after
an undo, so only it changes.
- **SPRT 084 against 082** at tournament depth, 13.5+0.07 on the Studio, 12 engines, bounds −2/+3, opening seed
  112761: **stopped undecided by Volker after 14302 games**, LLR −2.05, W 3024 D 8175 L 3101. Kept as
  `dead/undo-attack-masks`.
- The same correction without touching `undoMove` - the quiescence keeps the opponent's attacks before its move loop -
  is branch `qs-attack-mask-082` (on 082) and `qs-attack-mask` (on release0.5): node count identical to 084.
- Speed, Studio, wmtest depth 18 single threaded, interleaved 082 / 084 / kept mask three times: nodes per second
  4.72 / 4.71 / 4.71 M - the same; neither implementation costs speed.
- EPD wmtest depth 18: 0.5.0-082 158573037 → 0.5.0-084 165265529 nodes.

## 0.5.0-085 — SEE pruning of non capturing checks on 082

Branch `see-check-082`: the check pruning of 083 (−77 · depth, H1 against 081) put on 082, the best version once 083
was decided.
- **SPRT 085 against 082** (release0.5) at tournament depth, 29+0.15 on Linux, 30 engines, bounds −2/+3, opening seed
  112771: **H1 accepted after 5351 games**, W 1286 D 2917 L 1148. Merged into release0.5. All three kinds of the SEE
  pruning series are in; no second closing run (Volker: each step won against its predecessor, 081 → 082 → 085, and
  082 passed the closing run against 072).
- EPD wmtest depth 18: 0.5.0-082 158573037 → 0.5.0-085 140261292 nodes.

## 0.5.0-086 — captures of advanced passed pawns are never pruned

Branch `pp-capture-085`, on 085 (Volker 2026-11-30): a capture of an opponent's passed pawn on its 5th to 7th rank
(no pawn of the capturing side ahead of it on its own or an adjacent file, en passant excluded) is never pruned - not by the futility of the move
loop, not by the SEE pruning, not by the futility of the quiescence. The exchange value knows only the material of
such a pawn. The passed pawn test is a bitboard helper in `search/passedpawn.h`, not taken from the eval.
- **SPRT 086 against 085** at tournament depth, 13.5+0.07 on the Studio, 12 engines, bounds −2/+3, opening seed
  112801: **H0 accepted after 11689 games**, W 2403 D 6764 L 2522. Kept as `dead/pp-capture-085`.
- EPD wmtest depth 18: 0.5.0-085 140261292 → 0.5.0-086 142975444 nodes.

## 0.5.0-087 — SEE pruning margins tuned together

Branch `see-retune-085`, on 085 (Volker 2026-11-30): the three SEE pruning margins of 085 tuned in one CLOP run
(Linux, 29+0.15, 30 engines, base 085, each margin at its 085 value in the middle of its range: capture 114 in
0..228, quiet 14 in 0..28, check 77 in 0..154, opening seed 112781). Volker had the SPRT started with the values at
1975 of 3500 samples, as they barely moved any more: capture 140, quiet 18, check 76. The run ended at 3500 samples
with capture 140.1, quiet 18.2, check 83.1.
- **SPRT 087 against 085** at tournament depth, 19.5+0.1 on the M4, 8 engines, bounds −2/+3, opening seed 112811:
  **H0 accepted after 6400 games**, W 1318 D 3641 L 1441. Kept as `dead/see-retune-085`.
- EPD wmtest depth 18: 0.5.0-085 140261292 → 0.5.0-087 141092402 nodes.

## 0.5.0-088 — bishop moves generated before rook moves

Branch `gen-bishop-first`, on 085 (Volker 2026-12-01). Captures are ordered by the value of the victim (plus 10 for a
recapture), ties keep the generation order - which was pawn, knight, rook, bishop, queen, king, so a rook took before
a bishop on the same victim. Now bishop before rook: the cheaper attacker first. Quiet moves of equal history weight
change their order as well.
- **SPRT 088 against 085** at tournament depth, 19.5+0.1 on the M4, 8 engines, bounds −2/+3, opening seed 112831:
  **undecided after 20000 games**, LLR +0.69, W 4351 D 11347 L 4302. Taken as a fix of the ordering (Volker: an
  undecided result keeps it) and put on release0.5 (089) without a run of its own there.
- EPD wmtest depth 18: 0.5.0-085 140261292 → 0.5.0-088 141525835 nodes.

## 0.5.0-089 — null move reduction in the form of Stockfish 11, tuned

Branch `nullmove-sf`, on 085 (Volker 2026-12-01). The constant reduction of 4 plies and the verification of every
cutoff are replaced by R = (a + b · depth + min(c · (eval − beta), cap)) / 1024 and a verification from depth v on
(Stockfish 11: 3.3 + depth / 3.8 + min((eval − beta) / 192, 3), verification from depth 13). The reformulation alone
(fc8991e, defaults a 4096, b c cap v 0) has the node count of 085 with the tuning flag off and on.
- CLOP on the Studio, 13.5+0.07, 12 engines, 5000 samples, base 085, each value started at its Stockfish 11 value in
  the middle of 0..2x (a 3390, b 270, c 11, cap 3072, v 13), opening seed 112821: a 2847, b 307, c 10.7, cap 3157,
  v 18.4. Rounded; v set to 10 (Volker: verification is kept for zugzwang positions, never below 10).
- **SPRT 089 against 085** at tournament depth, 13.5+0.07 on the Studio, 12 engines, bounds −2/+3, opening seed
  112851: **H1 accepted after 1524 games**, W 420 D 815 L 289. Merged into release0.5.
- EPD wmtest depth 18: 0.5.0-085 140261292 → 0.5.0-089 115312549 nodes.

## 0.5.0-090 — null move verification from depth 18

Branch `nullmove-verify18`, on 089 (Volker 2026-12-01): the verification from depth 18, the value the CLOP of 089 found,
instead of the 10 Volker set (verification is kept for zugzwang positions; the question was whether 10 costs
something relevant).
- **SPRT 090 against 089** at tournament depth, 13.5+0.07 on the Studio, 12 engines, bounds **0/+10**, opening seed
  112861: **H0 accepted after 6096 games**, W 1277 D 3533 L 1286. The verification from depth 10 stays. Kept as
  `dead/nullmove-verify18`. Note: 089 and 090 both carry the bug of the failed verification (fixed in 0.5.0-092),
  which 089 meets more often as it verifies more.
- EPD wmtest depth 18: 0.5.0-089 115312549 → 0.5.0-090 116767632 nodes.

## 0.5.0-091 — null move reduction without the eval margin share (not run)

Tag on 089: R = (2847 + 307 · depth) / 1024, the eval margin share removed (Volker 2026-12-01). Not run on 089: the
null move verification bugs found meanwhile came first. The same change ran on the fixed base as 0.5.0-095.

## 0.5.0-092 — the null move verification restores the node state

Branch `nullmove-verify-fix`, on 089 (found by Fable 5.2, 2026-12-01): the verification `negaMaxPreSearch` searches the
same node again and its `setFromParentNode` / `probeTT` overwrote the node. After a failed verification the node went
on with adjustedEval NO_VALUE (the move loop futility cut every quiet move from the fourth on at a remaining depth
below 7), isImproving false, the depth of the verification (also in its tt entry), the tt flags of that depth and a
consumed pvMove. Now the node state is saved before and restored after the verification.
- **Bug fix SPRT, the buggy 089 against 092** at tournament depth, 13.5+0.07 on the Studio, 12 engines, bounds −2/+3,
  maxgames 50000, opening seed 112871: **stopped undecided after 23748 games** (Volker), LLR −1.99, W 4980 D 13724
  L 5044 (089's view). The fix stays (bug fix rule) and is merged into release0.5.
- EPD wmtest depth 18: 0.5.0-089 115312549 → 0.5.0-092 114943814 nodes.

## 0.5.0-093 — quiescence attack mask fix with a futility margin per captured piece

Branch `qs-fix-092`, on 092 (Volker 2026-11-30 / 12-01): the exchange value precheck of the quiescence futility read
`position.attackMask[opponent]`, which the search of the previous capture had overwritten; the fix keeps the
opponent's attacks before the move loop. With the fix, the single safety margin 50 is replaced by one per captured
piece, tuned on the fix: pawn 58, knight 54, bishop 58, rook 34, queen 58.
- CLOP on Linux, 29+0.15, 30 engines, 5000 samples, each at 50 in the middle of 0..100, opening seed 112841: pawn 58.0,
  knight 53.8, bishop 58.0, rook 33.6, queen 57.8.
- **Bug fix SPRT, the buggy 092 against 093** at tournament depth, 29+0.15 on Linux, 30 engines, bounds −2/+3,
  maxgames 50000, opening seed 112881 (paused for Volker's tournament at 29249 games, then continued): **H1 accepted
  for the buggy 092 after 29704 games**, W 6552 D 16758 L 6394 (092's view). By the bug fix rule the fix is blocked;
  the work continues on the fixed version (branch kept).
- EPD wmtest depth 18: 0.5.0-092 114943814 → 0.5.0-093 112836155 nodes.

## 0.5.0-094 — the null move verification really searches without null moves

Branch `nullmove-verify-flag`, on 092 (Volker 2026-12-02): `isVerifyingNullmove` was set before `negaMaxPreSearch`,
whose `setFromParentNode` copied the parent's `false` over it, so the verification searched with null moves. The flag
is now set inside `negaMaxPreSearch` after `setFromParentNode`.
- **Bug fix SPRT, the old 092 as challenger against 094** at tournament depth, 19.5+0.1 on the M4, 8 engines, bounds
  −2/+3, maxgames 50000, opening seed 112891: **H1 accepted for the old 092 after 30918 games**, W 6679 D 17718 L 6521
  (092's view). By the bug fix rule the fix would be blocked; Volker 2026-12-04: merged into release0.5 anyway
  ("ich will Verifikation", the verification is meant to cost something).
- EPD wmtest depth 18: 0.5.0-092 114943814 → 0.5.0-094 116046796 nodes.

## 0.5.0-095 — null move reduction without the eval margin share

Branch `nullmove-no-eval-095`, on release0.5 4d918d3 (089 + 088 + 092), Volker 2026-12-01: R = (2847 + 307 · depth) /
1024, the eval margin share of 089 removed.
- **SPRT 095 against release0.5 4d918d3** at 13.5+0.07 on the Studio, 12 engines, bounds −2/+3, opening seed 112901:
  **stopped by Volker after 224 games** (he had taken the eval share for already rejected; it is part of 089, which
  won its SPRT). Kept as `dead/nullmove-no-eval-095`.
- EPD wmtest depth 18: release0.5 4d918d3 109623880 → 0.5.0-095 134756742 nodes.

## 0.5.0-096 — tournament candidate

Tag on release0.5 4dfd4f1 (Volker 2026-12-02): 089 (null move reduction tuned) + 088 (bishop before rook) + 092 (the
null move verification restores the node state), built on Linux (clang 18) and put into ~/chess/release05/versions as
Qapla_0.5.0-096 for the qcg tournament. No SPRT of its own; the parts were tested as listed above.
- EPD wmtest depth 18: 109623880 nodes (Linux and Studio alike).

## 0.5.0-097 — an imbalance table of its own for the endgame

Branch `imbalance-eg-2`, on 096 (Volker 2026-12-01/02): the analysis of the Spike games (test/eval-weakness/
piece-vs-pawns.py, part-03b, 191108 endgames) showed that Qapla rated the side with pawns for a minor piece too high
in the endgame, by more the more pawns it had. The imbalance gets one coefficient table for the midgame and one for the
endgame, mixed by the game phase; the endgame table started as a copy (node count identical to 096 with the tuning
flag off and on). Tuned in the endgame table: the pawn coefficients of knight, bishop and rook.
- CLOP round 1 on the Studio (each in 0..2x of its value) stopped by Volker at 875 samples: the ranges could move the
  value of e.g. R+B+P against R+4P by at most about 25 cp.
- CLOP round 2 on the Studio, 13.5+0.07, 12 engines, 5000 samples, all six starting at 100 in −100..300 (Volker),
  opening seed 112921: own pawns with knight 125.1, bishop 53.4, rook 28.4; opponent pawns against knight 81.7,
  bishop 126.4, rook 175.5 (before 86 / 9 / 60 and 23 / 51 / −18). R+B+P against R+4P now about +62 cp for the piece
  side (before −1 cp).
- **SPRT 097 against 096** at tournament depth, 13.5+0.07 on the Studio, 12 engines, bounds −2/+3, opening seed
  112931: **H1 accepted after 5776 games**, W 1324 D 3263 L 1189. Merged into release0.5.
- EPD wmtest depth 18: 0.5.0-096 109623880 → 0.5.0-097 116813346 nodes.

## 0.5.0-098 — quiescence: pawn captures without exchange value

Branch `qs-fix-pawn-098`, on 093 (Volker 2026-12-03): after 093 lost, a pawn capture counts with the whole pawn in the
quiescence futility, without an exchange value (the bug only ever made the futility prune less).
- **Bug fix SPRT, the buggy 092 against 098** at 29+0.15 on Linux, 30 engines, bounds −2/+3, opening seed 112941:
  **stopped by Volker after 1434 games**, LLR +1.37, W 346 D 805 L 284 (092's view). Kept as `dead/qs-fix-pawn-098`.
- EPD wmtest depth 18: 0.5.0-093 112836155 → 0.5.0-098 141603356 nodes.

## 0.5.0-099 — quiescence: defenders used twice keep the full victim value

Branch `qs-fix-overload-099`, on 093 (Volker 2026-12-02/03): the exchange computation collects the defenders it used;
when a capture's exchange needs a defender that an earlier capture of the same node already used (overload), the
capture keeps the full victim value in the quiescence futility.
- **Bug fix SPRT, the buggy 092 against 099** at tournament depth, 29+0.15 on Linux, 30 engines, bounds −2/+3,
  maxgames 50000, opening seed 112951: **H1 accepted for the buggy 092 after 11234 games**, W 2537 D 6306 L 2391
  (092's view). The fix is blocked. Volker 2026-12-03: the bug stays, documented at the exchange precheck in
  search/see.h; `qs-fix-092` (093) and `qs-fix-overload-099` kept as `dead/qs-fix-092` and `dead/qs-fix-overload-099`.
- EPD wmtest depth 18: 0.5.0-093 112836155 → 0.5.0-099 120220298 nodes.

## 0.5.0-100 — the endgame pawn coefficients in the midgame imbalance table as well

Branch `imbalance-mg-same`, on 097 (Volker 2026-12-03: are two tables needed?): the midgame table gets the same pawn
coefficients of knight, bishop and rook as the endgame table of 097 (125 / 53 / 28 and 82 / 126 / 176).
- **SPRT 100 against 097** at tournament depth, 13.5+0.07 on the Studio, 12 engines, bounds −2/+3, opening seed 112961:
  **H0 accepted after 1542 games**, W 350 D 696 L 496. The two tables stay. Kept as `dead/imbalance-mg-same`.
- EPD wmtest depth 18: 0.5.0-097 116813346 → 0.5.0-100 127700334 nodes.

## 0.5.0-101 — endgame imbalance of knight, bishop and rook against each other, wide CLOP with a random opponent

Branch `imbalance-eg-minor-101`, on release0.5 89cd626 (097 + 094). Method test (Volker 2026-12-04): the first CLOP of
the six endgame coefficients (own BN/RN/RB, opponent BN/RN/RB) with ranges code value ±200 was stopped at ~3500 samples -
no estimate moved more than ~2.4 cp from its start. Second CLOP on Linux: all six in −2000..2000, the fixed opponent
playing with random values (−158/−544/−581, 33/−596/317) instead of the code values, 29+0.15, 30 engines, 5000 samples,
seed 112991 (UCI limits widened to ±3000 for it): own BN −193, RN −126, RB −291; opponent BN −47, RN 46, RB −309
(before 40 / 42 / 83 and 5 / −18 / −47). A control CLOP on the Studio with the opponent at 0 gave 0.5.0-102.
- SPRT 101 against release0.5 at 29+0.15 on Linux (seed 113001): stopped after ~3960 games (LLR −0.15) as too slow; the
  imbalance does not depend on the search depth, so the ini time control is the right one (Volker 2026-12-05).
- **SPRT 101 against release0.5 89cd626** at 5+0.01 on Linux, 30 engines, bounds −2/+3, maxgames 20000, opening seed
  113021: **undecided after 20000 games**, LLR +0.85, W 5373 D 9317 L 5310. Kept as `dead/imbalance-eg-minor-101` (Volker 2026-12-05: imbalance tuning ends).
- EPD wmtest depth 18: release0.5 89cd626 118765927 → 0.5.0-101 106572708 nodes.

## 0.5.0-102 — endgame imbalance of knight, bishop and rook against each other, wide CLOP with the opponent at 0

Branch `imbalance-eg-minor-102`, on release0.5 89cd626 (097 + 094). Control run to 0.5.0-101: CLOP on the Studio, all six
coefficients in −2000..2000, the fixed opponent at 0 for all six, 13.5+0.07, 12 engines, 5000 samples, seed 112991:
own BN −229, RN −113, RB 270; opponent BN −114, RN −339, RB −181 (before 40 / 42 / 83 and 5 / −18 / −47; 101 had
−193 / −126 / −291 and −47 / 46 / −309).
- **SPRT 102 against release0.5 89cd626** at 5+0.01 on the Studio, 12 engines, bounds −2/+3, maxgames 20000, opening
  seed 113031: **no H1** - ended by Volker at 19187 games, where H1 was out of reach (LLR −1.29, W 4618 D 9908 L 4661).
  Kept as `dead/imbalance-eg-minor-102` (Volker 2026-12-05: imbalance tuning ends).
- EPD wmtest depth 18: release0.5 89cd626 118765927 → 0.5.0-102 112195776 nodes.

## 0.5.0-103 — midgame imbalance of knight, bishop and rook against pawns from the CLOP

Branch `imbalance-mg-pawns-103`, on release0.5 89cd626 (097 + 094). CLOP of the six midgame pawn coefficients on the
Studio (2026-12-03/04), base 097, 13.5+0.07, 12 engines, 5000 samples, all starting at 50 in −150..250 (Volker; a first
try at 100 in −100..300 stopped after 20 min), seed 112971: own NP 29.6, BP 14.8, RP 31.9; opponent NP 59.7, BP 19.7,
RP 10.5 (before 86 / 9 / 60 and 23 / 51 / −18). Rounded to 30 / 15 / 32 and 60 / 20 / 10.
- **SPRT 103 against release0.5** (binary of 3d853c5, plays as 89cd626) at 5+0.01 on the M4, 8 engines, bounds −2/+3,
  maxgames 20000, opening seed 113041: **undecided after 20000 games**, LLR −1.17, W 4956 D 10052 L 4992. Kept as
  `dead/imbalance-mg-pawns-103` (Volker 2026-12-05: imbalance tuning ends).
- EPD wmtest depth 18: release0.5 118765927 → 0.5.0-103 119354720 nodes.

## 0.5.0-104 — endgame imbalance of knight, bishop and rook against each other at arbitrary ±300 (test)

Branch `imbalance-eg-minor-chaos-104`, on release0.5 89cd626. Test (Volker 2026-12-05) whether the group carries
strength at all, after 101 and 102 (two CLOP results 15-35 cp apart) gave no decision against the baseline: the six
coefficients set to alternating ±300 (own BN −300, RN +300, RB +300; opponent BN +300, RN −300, RB −300).
- **SPRT 104 against release0.5 89cd626** at 5+0.01 on Linux, 30 engines, bounds −2/+3, opening seed 113051: **H0
  accepted after 4018 games**, W 1004 D 1864 L 1150. Test only, not meant for merging.
- EPD wmtest depth 18: release0.5 89cd626 118765927 → 0.5.0-104 116587394 nodes.
- Kept as `dead/imbalance-eg-minor-chaos-104` (Volker 2026-12-05: imbalance tuning ends).

## 0.5.0-105 — endgame imbalance, opponent knight/bishop/rook from the CLOP with ten times the range

Branch `imbalance-eg-opp-105`, on release0.5 (play as 89cd626). CLOP on the Studio (2026-12-05) of the three endgame
opponent values only, own values at the code: −20000..20000 (UCI limits ±30000), opponent at the code values, 5+0.01
(not scaled to the Studio), 12 engines, 4000 samples, seed 113061: opponent BN 70, RN 20, RB −199 (before 5 / −18 /
−47).
- **SPRT 105 against release0.5 89cd626** at 5+0.01 on the Studio (not scaled), 12 engines, bounds −2/+3, opening seed
  113071: **H0 accepted after 12283 games**, W 2878 D 6402 L 3003.
- EPD wmtest depth 18: release0.5 89cd626 118765927 → 0.5.0-105 108014636 nodes.
- Kept as `dead/imbalance-eg-opp-105` (Volker 2026-12-05: imbalance tuning ends).

## 0.5.0-106 — endgame imbalance, opponent knight/bishop/rook from the repeated CLOP with ten times the range

Branch `dead/imbalance-eg-opp-106`, on release0.5 (play as 89cd626). Repetition of the 0.5.0-105 CLOP on Linux with
another seed (113081), otherwise identical (opponent values only, −20000..20000, 5+0.01, 30 engines, 4000 samples):
opponent BN 148, RN −26, RB −11 (before 5 / −18 / −47; the Studio run gave 70 / 20 / −199).
- **SPRT 106 against release0.5 89cd626** at 5+0.01 on Linux, 30 engines, bounds −2/+3, maxgames 20000, opening seed
  113091: **undecided after 20000 games**, LLR +0.36, W 5278 D 9482 L 5240. A confirmation run on the Studio (same
  values, unscaled 5+0.01, seed 113101) was stopped at 2047 games (LLR −0.41) once H1 was out of reach on Linux.
- EPD wmtest depth 18: release0.5 89cd626 118765927 → 0.5.0-106 116239482 nodes.
- Kept as `dead/imbalance-eg-opp-106` (Volker 2026-12-05: imbalance tuning ends).

## 0.5.0-107 — two passed pawns far apart in pawn endgames

Branch `dead/pawn-separated-passers-107`, on release0.5 (play as 89cd626). Volker 2026-12-05 saw Qapla misjudge passed
pawns on both wings. In pawn endgames (K+Ps against K+Ps) a bonus for the two outermost passed pawns of a side: 30 per
file between them (minus one) times the progress of the less advanced one, plus 100 times that progress when it is not
larger than the file distance (smaller, if the opponent is to move) - the lone king cannot reach both.
- **SPRT 107 against release0.5 89cd626** at 5+0.01 on Linux, 30 engines, bounds −2/+3, opening seed 113111: **H0
  accepted after 17613 games**, W 4591 D 8304 L 4718. Moved to `dead/pawn-separated-passers-107`.
- EPD wmtest depth 18: release0.5 118765927 → 0.5.0-107 119119742 nodes.

## 0.5.0-108 — outside passed pawn, tables taken over

Branch `dead/pawn-outside-passer-108`, on release0.5 (play as 89cd626). A passed pawn far from the opponent king gets
material factor × file factor × rank factor, midgame and endgame alike (factors 0,0,0,1,2,3,5,8 by opponent material
points / files to the opponent king, 0,1,1,2,2,4,6,6 by rank); also with pieces on the board.
- **SPRT 108 against release0.5 89cd626** at 2.3+0.01 on the Studio, 12 engines, bounds −2/+3, opening seed 113121:
  undecided at 20000 games (LLR +2.01), continued towards 30000 and stopped by Volker at 29156 games, LLR −1.12,
  W 7795 D 13541 L 7820: **no H1**. The continuation was a mistake - H1 was hardly reachable and the reformulated,
  tuned form (0.5.0-110) already ran. Moved to `dead/pawn-outside-passer-108`.
- EPD wmtest depth 18: release0.5 118765927 → 0.5.0-108 115111242 nodes.

## 0.5.0-109 — outside passed pawn as splines, endgame only (CLOP base)

Branch `pawn-outside-passer-spline-109`, on release0.5. Volker's reformulation of 108: material factor out, endgame
only (the game phase takes its role), file value × rank value / 16, both monotone splines through 0 and two points;
the file value at 7 files is fixed at 40 so that file and rank cannot scale against each other. Start values fitted
to 108 with a knight on the board (largest deviation ~18 cp): file 10 at 4 files, rank 32 / 96 at index 4 / 6.
No SPRT of its own; the CLOP ran on it.
- CLOP on Linux, 5+0.01, 30 engines, 3000 samples, seed 113131, file P4 0..40, rank P4 0..160, rank P6 0..400:
  file P4 10.5, rank P4 26.7, rank P6 168.7.
- EPD wmtest depth 18: release0.5 118765927 → 0.5.0-109 118021429 nodes.

## 0.5.0-110 — outside passed pawn as splines with the CLOP values

Branch `pawn-outside-passer-110`, on 0.5.0-109: file 0 / 10 / 40 at 0 / 4 / 7 files, rank 0 / 27 / 169 at index
0 / 4 / 6 (CLOP on 109), endgame only.
- **SPRT 110 against release0.5 89cd626** at 5+0.01 on Linux, 30 engines, bounds −2/+3, maxgames 20000, opening seed
  113141: **undecided after 20000 games**, LLR −0.41, W 5724 D 8552 L 5724.
- EPD wmtest depth 18: release0.5 118765927 → 0.5.0-110 116022448 nodes.

## 0.5.0-111 — correction history by pawn structure

Branch `correction-history`, on release0.5 (play as 89cd626). Volker 2026-12-05, idea 19: a table per search thread
(2 × 16384 int16, by side to move and the low bits of the pawn hash, cleared for a new game) learns at the end of every
node the difference between the best value and the corrected static eval (bonus = difference × depth / 8, limited to
±256; entry += bonus − entry × |bonus| / 1024), not in check, not after a capture or promotion as best move, not for
mate values and only when the bound allows it. The static eval of the search (before a TT value replaces it) and the
stand-pat value of quiescence get entry / 16 added - so forward futility, the null move condition, improving and stand
pat work with the corrected value. chGrain (16) and chDepthDivisor (8) are tunable in SearchConfig::optimizeCorrectionHistory.
- **SPRT 111 against release0.5 89cd626** at tournament depth, 13.5+0.07 on the Studio, 12 engines, bounds −2/+3,
  opening seed 113151: **H1 accepted after 988 games**, W 299 D 532 L 157.
- **Second SPRT of the same pairing, bounds 23/28** (Volker), Studio, 13.5+0.07, 12 engines, seed 113161:
  **H1 accepted after 1693 games**, W 491 D 922 L 280 (2026-12-06 00:06).
- Tournament candidate: release0.5 with 111 tagged as 0.5.0-112 for the big qcg tournament on Linux (Volker).
- Merged into release0.5 (Volker 2026-12-05); release0.5 now 113052993 nodes.
- EPD wmtest depth 18: release0.5 118765927 → 0.5.0-111 113052993 nodes.

## 0.5.0-112 — tournament candidate: release0.5 with the correction history

Tag on release0.5 6a2cea3 (play as 0.5.0-111 merged, d867426). Built on Linux with NATIVE=1 and copied to
~/chess/release05/versions/Qapla_0.5.0-112 for the big qcg tournament (Volker). EPD wmtest depth 18: 113052993.

## 0.5.0-113 — correction history by material signature

Branch `correction-history-material`, on 0.5.0-112. Idea 19, second index: a second correction table by side to move
and the hashed material signature (24 bits), with its own grain chMatGrain (16) and depth divisor chMatDepthDivisor (8).
Both tables learn the same difference between search result and corrected static eval; the correction is the sum.
- EPD wmtest depth 18: with the material update disabled 113052993 (identical to 112), active 123340983.
- **SPRT 113 against 0.5.0-112** at tournament depth, 13.5+0.07 on the Studio, 12 engines, bounds −2/+3, seed 113181:
  **H1 accepted after 3170 games**, W 827 D 1658 L 685 (2026-12-06 00:12 – 02:39).

## 0.5.0-114 — correction history by previous move

Branch `correction-history-continuation`, on 0.5.0-112 (without 113). Idea 19, third index: a second correction table by
side to move and moving piece + target square of the previous move, with its own grain chContGrain (16) and depth
divisor chContDepthDivisor (8). Both tables learn the same difference; the correction is the sum.
- EPD wmtest depth 18: with the continuation update disabled 113052993 (identical to 112), active 114629159.
- **SPRT 114 against 0.5.0-112** at tournament depth, 19.5+0.1 on the M4, 8 engines, bounds −2/+3, seed 113191:
  **H1 accepted after 2080 games**, W 540 D 1133 L 407 (2026-12-06 00:15 – 03:43).

## 0.5.0-115 — correction history with pawn, material and previous move tables

Branch `correction-history-combined`, on 0.5.0-113. 113 plus the previous move table of 114 (chContGrain 16,
chContDepthDivisor 8); all three tables learn the same difference, the correction is the sum.
- EPD wmtest depth 18: 123715372 (113: 123340983).
- **SPRT 115 against 0.5.0-113** at tournament depth, 19.5+0.1 on the M4, 8 engines, bounds −2/+3, seed 113211:
  **H1 accepted after 4589 games**, W 1154 D 2423 L 1012 (2026-12-06 03:45 – 11:18).
- The bonus cap of every table (former fixed limit / 4 = 256) became a tunable value on this branch (chBonusLimit,
  chMatBonusLimit, chContBonusLimit); node count identical, 123715372.
- Merged into release0.5 (22c862d, 2026-12-06); release0.5 now 123715372 nodes.

## 0.5.0-116 — pawn correction table with its CLOP values

Branch `correction-history-pawn-values`, on 0.5.0-115 (release0.5 22c862d). chGrain 16 → 20, chDepthDivisor 8 → 10:
the two-value CLOP of the pawn table on 112 at tournament depth (Linux, 29+0.15, stopped for Volker's tournament at
1825/2000 samples, estimate 20.4 / 10.4), rounded. Bonus cap unchanged at 256.
- EPD wmtest depth 18: 113781515 (115: 123715372).
- **SPRT 116 against 0.5.0-115** at tournament depth, 19.5+0.1 on the M4, 8 engines, bounds −2/+3, seed 113241:
  **H0 accepted after 11537 games**, W 2682 D 6048 L 2807 (2026-12-06 12:20 – 2026-12-07 07:28; stopped by mistake
  at 20:42 and resumed from the state file at 20:44). In the new form these values are 51 cp / 13 cp / 82.
  Moved to `dead/correction-history-pawn-values-116`.

## 0.5.0-117 — material correction table with its CLOP values

Branch `correction-history-material-values`, on 0.5.0-115 (release0.5). chMatGrain 16 → 40, chMatDepthDivisor 8 → 14,
chMatBonusLimit 256 → 544: three-value CLOP of the material table on 113 at tournament depth (Studio, 13.5+0.07, 3000
samples, estimate 39.8 / 13.6 / 544), rounded; carried over to 115.
- EPD wmtest depth 18: 115018980 (115: 123715372).
- **SPRT 117 against 0.5.0-115** at tournament depth, 13.5+0.07 on the Studio, 12 engines, bounds −2/+3, seed 113251:
  **no decision after 20000 games**, LLR 0.07, W 4681 D 10660 L 4659 (2026-12-06 17:14 – 2026-12-07 08:33; stopped by
  mistake at 20:42 and resumed from the state file at 20:44). In the new form these values are 26 cp / 14 cp / 30.

## 0.5.0-118 — previous move correction table with own values

Branch `correction-history-cont-values`, on release0.5 (play of 115, new form). chContMaxCorrection 64 → 50 cp,
chContMaxStep 16 → 13 cp, chContLearnRate 128 → 80 - the values of the pawn table CLOP, in place of the copied ones.
- EPD wmtest depth 18: 115395337 (115: 123715372).
- **SPRT with reversed proof direction**: challenger 0.5.0-115 (copied values) against 118, tournament depth 29+0.15
  on Linux, 30 engines, bounds −2/+3, seed 113281: **no decision after 20000 games**, LLR 0.04, W 4739 D 10543 L 4718
  (copied values' view; 2026-12-06 21:12 – 2026-12-07 10:22).

## 0.5.0-119 — correction history: one set of values, own step 15 cp and learn rate 100

Branch `correction-history-step-rate`, on release0.5 (the three tables share one set of values, play of 115).
chMaxStep 16 → 15 cp, chLearnRate 128 → 100, chMaxCorrection unchanged 64 cp - for all three tables.
- EPD wmtest depth 18: 113206248 (115: 123715372).
- SPRT with reversed proof direction: challenger 0.5.0-115 against 119, tournament depth 13.5+0.07 on the Studio,
  12 engines, bounds −2/+3, seed 113291: stopped on Volker's word after 275 games (LLR 0.06) for the weighted form.

## 0.5.0-120 — correction tables weighted, all three weights 500 of 1000

Branch `correction-history-weights-500`, on the weighted form (correction-history-weights 5c5eef2, itself on 119:
chPawnWeight, chMaterialWeight, chMoveWeight out of a fixed 1000, 1000 each = plain sum, node count identical to 119).
All three weights 500; largest correction 64 cp, step 15 cp, learn rate 100 unchanged.
- EPD wmtest depth 18: 106222216 (119: 113206248).
- **SPRT 120 against 0.5.0-119** at tournament depth, 13.5+0.07 on the Studio, 12 engines, bounds −2/+3, seed 113321:
  **H0 accepted after 5358 games**, W 1181 D 2866 L 1311 (2026-12-07 11:58 – 16:07). Moved to
  `dead/correction-history-weights-500-120`.

## 0.5.0-121 — correction tables weighted 500, largest correction 100 cp

Branch `correction-history-weights-500-mc100`, on 120. chMaxCorrection 64 → 100 cp; weights 500, step 15 cp, learn
rate 100 unchanged.
- EPD wmtest depth 18: 113689766 (120: 106222216).
- **SPRT 121 against 0.5.0-119** at 13.5+0.07 on the Studio, 12 engines, bounds −2/+3, seed 113341: **H0 accepted
  after 8282 games**, W 1847 D 4462 L 1973 (2026-12-07 16:07 – 22:27). Moved to
  `dead/correction-history-weights-500-mc100-121`.

## 0.5.0-122 — correction history with own values

Branch `correction-history-own-values`, from the weighted form (correction-history-weights). Table weights 654 / 565 /
614 of 1000 (pawn / material / previous move; CLOP on the 119 form at 29+0.15, 3000 samples, opponent the plain sum),
largest correction 92 cp (CLOP on 120 at 19.5+0.1 on the M4, value at 1100 of 2000 samples), step 15 cp, learn rate 100.
No number taken from Stockfish.
- EPD wmtest depth 18: 113104288 (115: 123715372).
- SPRT with reversed proof direction: challenger 0.5.0-115 (release0.5) against 122, tournament depth 29+0.15 on Linux,
  30 engines, bounds −2/+3, seed 113351: **stopped at 17490 games, 50.0 %**, LLR −0.25, W 4112 D 9272 L 4106
  (115's view; 2026-12-07 21:07 – 2026-12-08 08:38). Volker: no decision is reachable before 20000 games; the copied
  values are not better - take 122.
- **Merged into release0.5** (ac4df89, 2026-12-08). Tournament candidate: ~/chess/release05/versions/Qapla_0.5.0-122
  (Linux, NATIVE=1). Tuning of the correction history closed.

## 0.5.0-123 — correction history, second set of own values

Branch `correction-history-own-values-b`, from the weighted form. Table weights 750 / 600 / 700 of 1000, largest
correction 80 cp, step 18 cp, learn rate 120 (Volker).
- EPD wmtest depth 18: 116825774.
- SPRT with reversed proof direction: challenger 0.5.0-115 against 123, 13.5+0.07 on the Studio, 12 engines, bounds
  −2/+3, seed 113361: **stopped at 9091 games, 50.0 %**, LLR −0.08, W 2130 D 4835 L 2126 (115's view) - together with
  122, when Volker closed the tuning.

## 0.5.0-124 — ProbCut

Branch `probcut`, on release0.5 (122). In non-PV inner nodes from depth 5 on, not in check: a capture whose SEE reaches
beta + margin − corrected static eval is searched by the quiescence and, if it holds, 4 plies shallower than the node,
both with a null window at beta + margin; if both hold, the node is cut. Margin 150 cp (own value, probCutMargin).
- EPD wmtest depth 18: 118433843 (122: 113104288); switched off identical to 122.
- SPRT 124 against 0.5.0-122 at tournament depth, 13.5+0.07 on the Studio, 12 engines, bounds −2/+3, seed 113371:
  **stopped undecided after 2810 games**, LLR −0.61, W 634 D 1516 L 660 (2026-12-08 08:43 – 10:53) - no real chance of
  H1 any more (Volker's condition); replaced by the CLOP of the margin.


## 0.5.0-125 — ProbCut with the tuned margin 210 cp

Branch `probcut-125`, on release0.5 (122): the code of 124 with probCutMargin 210 cp.
- CLOP (Studio, 13.5+0.07, 12 engines, base 124, opponent 150, range 50..400 cp, seed 113381): stopped at 1003 of 2000
  samples, estimate 205 (205..219 for the last three hours) - taken as 210.
- EPD wmtest depth 18: 114047661 (122: 113104288).
- SPRT 125 against 0.5.0-122, 13.5+0.07 on the Studio, 12 engines, bounds −2/+3, srand 113391: **stopped undecided
  after 10410 games**, LLR −1.40, W 2380 D 5594 L 2434 (2026-12-08 14:01 – 21:50) - no real chance of H1 any more,
  stopped by Volker.
- Result (Volker 12:25): ProbCut stays in release0.5 as commented-out code with both SPRT results (d8a3300), no dead/
  branch; EPD afterwards 113104288, as 122.

## 0.5.0-126 — Nalimov tablebases

Committed on the Studio (Nalimov session), pushed from the M4: clean-room access code with the UCI options NalimovPath
and NalimovCache, probed in the search. Node count unchanged, 113104288 (no tables set).

## 0.5.0-127 — king distances to a passed pawn by rank

Branch `dead/passer-king-distance`, on Qapla HCE 1.0 (release0.5). Endgame only: the distance of each king to the
square in front of a passed pawn, weighted by the pawn's rank - opponent king bonus 0/0/0/2/12/21/33/33 cp, own king
malus 0/0/0/2/8/12/20/20 cp per square (ranks 1-8). Replaces the bonus/malus for kings closer than 4 squares. Idea and
weights from Spike, converted from its internal units to cp (Volker 2026-12-09, after the position
rn6/P4ppk/1B2p2p/3p4/8/3P4/5PPP/R5K1 b - - 0 1).
- EPD wmtest depth 18: 121606399 (1.0: 113104288).
- SPRT 127 against Qapla HCE 1.0, 3.2+0.01 on the M4, 8 engines, bounds −2/+3, srand 113401: **H0 accepted after
  12510 games**, LLR −2.98, W 3396 D 5581 L 3533 (2026-12-09 12:43 – 15:38).

## 0.5.0-128 — passed pawn attacked, defended or neither; bonus for a defended passer

Branch `dead/passer-defended`, on Qapla HCE 1.0 (release0.5). Proposed by Volker after the position
rn6/P4ppk/1B2p2p/3p4/8/3P4/5PPP/R5K1 b - - 0 1. The attacked bit of the passed pawn threat table (from rank 4 on) now
means "the opponent has the upper hand on the pawn's square", a new bit "defended" the reverse, neither when nobody
covers it or both equally. Only a square covered by both sides is resolved further, by masks only: own pawn, then
minor piece, then rook, then king - the first kind only one side has decides; the queen is left out. A defended
passer gets rank value x ppThreatDefendBonus / 100 whether it is blocked or not (it ties the blockader down); the
first form, a defended factor on the free squares ahead, was dropped before any run because it gave a blocked passer
nothing.
- CLOP (Linux, 5+0.01, 30 engines, base 1.0, 5000 samples x 4 games, seed/srand 113421): attack 6.8 (start 5,
  1..15), defend bonus 55.1 (30, 5..100), support 29.5 (30, 15..50), not blocked 15.9 (20, 10..35), rank 19.7 (22,
  15..30); advance stays 5. Taken as 7/55/29/16/20 (defended bonus R4..R7 5/10/21/43 cp).
- EPD wmtest depth 18: 115146367 (1.0: 113104288).
- SPRT 128 against Qapla HCE 1.0, 5+0.01 on Linux, 30 engines, bounds −2/+3, srand 113431: undecided at 20000
  games (LLR −1.92), continued to maxgames 30000: **H0 accepted after 22855 games**, LLR −2.95, W 6254 D 10223
  L 6378 (2026-12-09 22:31 – 2026-12-10 00:55).

## 0.5.0-129 — null move only from eval >= beta - x * depth - y * improving + z

Branch `dead/nullmove-margin`, on Qapla HCE 1.0 (release0.5). Proposed by Volker: the null move condition eval >= beta
gets a margin that shrinks with the depth and when the position is improving (start values 5 / 20 / 130 cp, Stockfish's
form, values of our own). Neutral at 0 / 0 / 0 (EPD 113104288 identical, also with optimizeNullmove = true).
- CLOP (M4, 19.5+0.1, 8 engines, base 1.0, opponent the same binary at 0 / 0 / 0, 4 games a sample, seed/srand 113441):
  stopped at sample 1855 of 2000 (no more movement): depth 5.00 (start 5, 1..9), improving 19.57 (20, 4..36), constant
  74.1 (130, 30..230). Taken as 5 / 20 / 75: margin 70 cp at depth 1, below zero from depth 15.
- EPD wmtest depth 18: 129714685 (1.0: 113104288).
- SPRT 129 against Qapla HCE 1.0, 19.5+0.1 on the M4, 8 engines, bounds −2/+3, srand 113452: **H0 accepted after
  9488 games**, LLR −2.95, W 2152 D 5059 L 2277 (2026-12-10 21:11 – 2026-12-11 12:58).

## Qapla HCE 1.0 and 1.0-time — the release candidates (Volker 2026-12-08)

Engine name "Qapla HCE", release number 1.0: the play of 0.5.0-122 with Nalimov (126), Syzygy, Chess960
(UCI_Chess960, X-FEN and Shredder-FEN) and the parallel search - functionally complete for a hand crafted
evaluation engine.
- **1.0** (tag on release0.5): EPD wmtest depth 18 113104288, as 122.
- **1.0-time** (tag on branch time-stretch): 1.0 plus the move time factors by how expected the position is (074, CLOP
  values new game 173, expected 116, known 129, unexpected 164, settable by UCI) with their distance to 1 stretched by
  the time per move: s = 1 + log2(T / 275 ms) + 2 · (increment share − 0.39), 0..5, factor between a third and three
  times. EPD 113104288 (search unchanged).
- Test (Volker): both in the Linux tournament; if 1.0-time is not worse there, a longer tournament with fewer
  opponents, then delivery tests on Linux, Windows and macOS. Binaries on Linux: ~/chess/release05/versions/
  Qapla_HCE_1.0 and Qapla_HCE_1.0-time (Release, x86-64-v2 as 122).
- 2026-12-09 (Volker: 1.0 had not played anywhere yet): both tags moved to the commits with the Chess960 fix ad756fd
  (clear() rebuilds the castling rights mask) and ProbCut commented out - 1.0 = 5dbd2df on release0.5, 1.0-time =
  7d298fc on time-stretch; standard chess unchanged (EPD 113104288). Linux binaries rebuilt from the moved tags.

## 1.0-005 — value 0 only for the draw by rule (bug fix, stopped)

On 1.0-004. Volker's rule: no evaluation is 0, 0 stands for the repetition draw only, and that draw does not belong
into the TT. (a) `CorrectionHistory::correct` returns ±1 (side of the uncorrected eval) instead of 0. (b) A node whose
result is 0 is neither stored in the TT nor teaches the correction history.
- EPD wmtest depth 18: 130440297 → 135192533, different.
- SPRT on the M4 at 3.2+0.01, 8 engines, bounds −2/+3, srand 51207, the unchanged 1.0-004 as challenger against the
  fix (bug fix rule): **stopped undecided by Volker after 15335 games**, LLR +2.61, W 4190 D 7095 L 4047 for 1.0-004
  (2026-12-13 13:29 – 17:05). Reason: two more false zeros found - insufficient material and stalemate score 0 - and
  (b) treated them as draws by rule as well. Followed by 1.0-006.

## 1.0-006 — stalemate and insufficient material DRAW_VALUE, 0 never stored (bug fix, H0 for the fix)

On 1.0-005. Stalemate and insufficient material score `DRAW_VALUE` instead of 0; the pv store and the root store skip
a value 0 like the search node of 1.0-005; debug asserts `!= 0` in `Eval::eval` and `TT::setEntry`.
- EPD wmtest depth 18: 135192533 → 135174129, different. 48 debug games without an assert.
- SPRT on the M4 at 3.2+0.01, 8 engines, bounds −2/+3, srand 73841, 1.0-004 as challenger against the fix:
  **H1 accepted for 1.0-004 after 6763 games** (2026-12-13 17:29 – 19:04).
- Cause found with Volker afterwards: the skips were a misreading of "0 does not enter the TT". Only the position of
  the repetition or the fifty move rule itself must store nothing, and it never did (it returns in
  `nonSearchingCutoff`). A node above that finds the draw has a searched result 0; since 1.0-005 such nodes stored no
  entry at all, best move included. Followed by 1.0-007.

## 1.0-007 — a searched 0 is stored and cuts off, only the draw by rule position itself stores nothing (bug fix, kept)

On 1.0-006, replaces its store skips (Volker): the position where the repetition or the fifty move rule happens gets
its 0 in `nonSearchingCutoff` and stores nothing, as before; a node above that finds the draw has a searched result 0,
stores it like any value and the TT cutoff uses it (the exception for 0 in `probeTT` is gone); the correction history
learns from it again. Kept from 005/006: the corrected eval is never 0, stalemate and insufficient material score
`DRAW_VALUE`, assert in `Eval::eval`. Net change against 1.0-004: exactly these false zeros plus the cutoff on 0.
- EPD wmtest depth 18: 130440297 → 133394104, different. 48 debug games without an assert.
- SPRT on the M4 at 3.2+0.01, 8 engines, bounds −2/+3, srand 40619, 1.0-004 as challenger against the fix:
  **H0 accepted for 1.0-004 after 8501 games** (2026-12-13 19:30 – 21:29). The fix stays.
- SPRT on the M4 at tournament depth 19.5+0.1, 8 engines, bounds −2/+3, srand 62287, 1.0-004 as challenger against
  the fix: **H0 accepted for 1.0-004 after 13048 games**, LLR −2.96, W 3000 D 6925 L 3123 for 1.0-004
  (2026-12-13 21:30 – 2026-12-14 19:05). The fix stays.

## 1.0-008 — root: only the first move gets a pv window at every depth; same-position replacement rule (stopped)

On 1.0-007. At every root depth only the first root move is searched with a pv window (before: all root moves at
depth <= 1). A new result for the same position replaces the stored one when it is exact and the old one is not, or
when its depth + 2 per pv flag + 2 is at least the old depth + 2 per pv flag; otherwise it is discarded.
- EPD wmtest depth 18: 133394104 → 138479314, different.
- SPRT on the Studio at 202.3+0.68 (Linux 5 min + 1 s), 12 engines, Hash 32, bounds 0/+10, srand 90431, against
  1.0-007: **stopped undecided by Volker after 796 games**, LLR −1.44, W 147 D 479 L 170 for 1.0-008
  (2026-12-13 22:00 – 2026-12-14 06:30). Reason: the analysis behind it (points A–D, reuse of the tt when the same
  position is searched twice) does not address the question; the long time control analysis restarts.

## 1.1-001 — move count pruning separated from the late move reduction (reverted)

Release 1.1, on 63d4c9b (Volker: separate move count pruning and LMR first, then tune the move count pruning).
Before, a quiet move was skipped once its reduction exceeded the remaining depth (`lmr > depth`), so the pruning never
started before move 9 and never in PV nodes above remaining depth 3. Now a quiet later move without check is skipped
once `movesTried` reaches a threshold over the remaining depth - a monotone spline through depth 1 / 3 / 6 / 10 / 16
in 1/16 moves - plus `mcpImprovingAdd` in an improving node; it reads neither the reduction nor the node type. The
reduced search keeps at least depth 1, so a move the pruning keeps does not drop into the quiescence.
- Start values fitted to where the coupled rule started in all nodes (176 / 208 / 320 / 480 / 720, improving 32);
  EPD wmtest depth 18 133394104 → 122867495. A first form A + B · depth² was dropped unrun (Stockfish's form).
- CLOP (Studio, 13.5+0.07, 12 engines, 5000 samples): 209.5 / 186.7 / 392.9 / 745.3 / 552.9, improving 63.8. Depth
  16 set to 745 (the value of depth 10) instead of 553 - a threshold falling with depth would prune more where the
  search is deepest. EPD 134721083.
- **SPRT 1.1-001 against 63d4c9b** at tournament depth 13.5+0.07 on the Studio, 12 engines, bounds −2/+3, srand
  71933: **H0 accepted after 3427 games**, W 718 D 1862 L 847 (2026-12-16 13:59 – 16:35). Moved to
  `dead/mcp-separated`, reverted on release1.1.

## 1.1-002 — move count pruning redesigned: thresholds from a principle, improving bonus in proportion (postponed)

Release 1.1, c315db3 on 63d4c9b, tuned values tagged 1.1-002. Redesign instead of 1.1-001's fit to the old values
(Volker): a quiet later move without check is skipped once `movesTried` reaches a threshold over the remaining depth,
a monotone spline through depth 1 / 3 / 6 / 10 / 16 in 1/16 moves, multiplied by (1024 + `mcpImprovingBonus`) / 1024
in an improving node. Start values from the principle - a handful of moves next to the leaves, growing faster than
the depth, beyond the number of legal moves from a middle depth on, twice the moves when improving: 4 / 10 / 24 /
56 / 128 moves, bonus 1024. EPD wmtest depth 18 with the start values 126582351.
- CLOP (Studio, 13.5+0.07, 12 engines, 5000 samples, 2026-12-17 05:52 – 21:08): 146.5 / 176.8 / 360.5 / 774.5 /
  1372.9, bonus 1032.3; set to 146 / 177 / 361 / 774 / 1373 and 1032 (9 / 11 / 23 / 48 / 86 moves, twice when
  improving). Checked against the idea: monotone, faster than the depth, beyond the legal moves from depth 10 on;
  nothing adjusted. EPD 133542725 (different from the start values: active).
- **SPRT 1.1-002 against 63d4c9b** at tournament depth 13.5+0.07 on the Studio, 12 engines, bounds −2/+3, srand
  52817: **H0 accepted after 2076 games**, LLR −2.95, W 432 D 1080 L 564 (2026-12-17 21:19 – 2026-12-18 01:37,
  paused 22:33 – 01:19 for the branching measurements). Kept on release1.1 nevertheless, as agreed before the run
  (Volker): the redesign counts only together with the planned change of the reduction of moves 2 to 8.
- Postponed on 2026-12-18 (Volker): release 1.1 now works on the transposition table, the reduction of moves 2 to 8
  is not next, and the version is weaker than its base. The three commits (redesign, tuned values, comment) were
  taken off release1.1 and kept on the branch `parked/mcp-redesign-1.1-002` - not discarded, set aside.


## 1.1-003 — transposition table: both slots of a bucket equal, the lighter entry is replaced (kept)

Release 1.1, on the base without 1.1-002. Measured gap (`plan/release-1.1-tt-analysis.md`): once the table is
overloaded, the old rule (a new entry with a move always takes the primary slot, the displaced one goes to an
always-replace slot) loses the entries of the topmost nodes and the tree grows. New: every entry has a weight - 16 per
ply of depth, +32 for pv entries; a new position replaces the lighter of the two slots; the same position is
overwritten if the new value is exact, the old one is from an earlier search, or the new depth is at most 4 plies
smaller; an entry used (read or written) neither in this nor in the previous search counts as empty (Volker). The
quiescence stores nothing. Code behind switches (`optimizeTT`), all off: EPD identical (133394104); 1.1-003 EPD
135712055 (active).
- Preselection (base, WM positions, depth 32, nodes against the old rule, paired, 95 % range of the mean): bucket
  layouts A 0.730, B 0.557, C 0.616 (20 positions); B over the loads with 40 positions: 4 MB 0.681 (0.543-0.855),
  32 MB 0.679 (0.531-0.869), 512 MB 0.855 (0.593-1.232). Weights pv 0 / 32 / 128 / 384, move -64 / 0 / 256, bound
  type -48 / 0 / +48, same position margin 0 / 4 / 8 / 64: the start values were best or not distinguishable.
  Quiescence entries added nodes (B with them 1.34, without displacing 1.02 of B).
- Game-like sequences (20 WM positions, 31 searches each, table kept between the moves, 32 MB): depth 24 B 0.989
  (0.934-1.047) of the old rule; depth 28 (about 35 M nodes per move) **B 0.675 (0.627-0.727)**. Age: 8 plies off
  for entries of the previous search 1.017 (0.947-1.092) of Volker's rule - no lever.
- **SPRT 1.1-003 against the base** at 3.2+0.01 on the M4, 8 engines, bounds −2/+3, srand 38261: **H1 accepted after
  7076 games**, LLR 2.95, W 1958 D 3310 L 1808 (2026-12-19 00:35 – 02:12).
- **SPRT 1.1-003 against the base** at tournament depth 13.5+0.07 on the Studio, 12 engines, bounds −2/+3, srand
  70913: **H1 accepted after 8980 games**, LLR 2.96, W 2118 D 4889 L 1973 (2026-12-19 00:33 – 07:27).
- **SPRT 1.1-003 against the base** at 3 min + 1.5 s on Linux, 30 engines (Volker), bounds −2/+3, srand 91447:
  **H1 accepted after 3781 games**, LLR 2.97, W 875 D 2164 L 742 (2026-12-19 06:57 – 2026-12-20 01:20).

## 1.1-004 — transposition table: the lighter slot is replaced only by an entry at least as heavy (reverted)

Release 1.1, on 1.1-003. One change: a new position takes the lighter of the two slots only if it weighs at least
as much (layout C), otherwise it is dropped. Basis: game-like sequences (table kept between the moves, sum of the
nodes of 31 searches, paired against 1.1-003's rule): depth 28 / 32 MB 0.921 (0.878-0.965, 40 sequences), depth 24
0.927 (0.860-1.000), 4 MB depth 26 0.878 (0.827-0.931), 512 MB depth 28 1.009 (0.954-1.068). EPD 138611652.
- SPRT 1.1-004 against 1.1-003 at 3.2+0.01 on the M4, 8 engines, bounds −2/+3, srand 64519: **undecided after 20000
  games**, LLR −1.66, W 5290 D 9359 L 5351.
- SPRT at 13.5+0.07 on the Studio, 12 engines, srand 27751: stopped without a decision after 13155 games, LLR −0.34,
  W 2999 D 7154 L 3002 (32 MB is not overloaded at this time control, the run could not see the effect).
- SPRT at 13.5+0.07 with Hash 1 for both (overloaded table), srand 55183: stopped without a decision after 8012 games,
  LLR −2.29, W 1795 D 4331 L 1891.
- SPRT at 3 min + 1.5 s on Linux, 30 engines, srand 18839: stopped after 245 games (Volker: the Studio runs all point
  the same way, four days of Linux are not worth it).
Fewer nodes per depth did not turn into strength. Moved to `dead/tt-replace-only-heavier`, reverted on release1.1.

## 1.1-005 — quiescence stores its results in the transposition table, depth −1, without a move (kept)

Release 1.1, on 1.1-003 (after the cleanup that removed the replacement variants, same behaviour). The quiescence
stores its result at its three exits (stand pat cutoff, end of the capture loop, check evasion) with depth −1 and
without a move: it does not try the tt move first (rejected in 0.4.0-057 and 0.5.0-021), and its captures must not
replace the move of a main search entry. A quiescence entry never overwrites a main search entry of the same
position, not even its move. The depth is stored with an offset of one so that −1 fits into the unsigned field; the
quiescence probes with remaining depth −1. EPD wmtest depth 18: 131450394 (1.1-003: 135712055).
- SPRT 1.1-005 against 1.1-003 at tournament depth on the Mac mini M6, 11.2+0.05, 10 engines, bounds −2/+3,
  srand 60337: **H1 accepted after 18242 games**, LLR 2.95, W 4260 D 9874 L 4108 (2026-12-21 18:41 – 2026-12-22
  08:02).

## 1.1-006 — node types fixed: reduced LMR child cut, null move child all, singular verification of a PV node all (kept)

Release 1.1, on 1.1-005 plus the refactoring that makes the node type a parameter of every search call (07b5e4c,
node count identical to 1.1-005). Bug fix of the node types (Knuth/Moore, as the target assigns them): a reduced
later move is expected to be refuted, its child is a cut node whatever the parent is (before: the opposite of the
parent, so the reduced moves of a cut node led to all nodes); the child of the null move is an all node (before:
the opposite of the parent); the singular verification of a PV node is an all node (before: cut; tried alone as
0.5.0-068, H0). The null move verification keeps the node's own type. EPD wmtest depth 18: 129188936 (1.1-005:
131450394). The refactoring costs 1.0 % speed (Studio, 50 positions depth 19, one thread, 4 rounds all 0.8-1.3 %).
- Bug fix SPRT, the buggy version (07b5e4c, old types) as challenger against 1.1-006 at tournament depth on the Mac
  mini, 11.2+0.05, 10 engines, bounds −2/+3, srand 41729: **H0 accepted after 7889 games**, LLR −2.95, W 1778
  D 4206 L 1905 for the buggy version (2026-12-22 12:54 – 18:39). The fix stays.

## 1.1-007 — null move verification runs the move loop of negaMax, negaMaxPreSearch removed (kept)

Release 1.1, on 1.1-006. The verification searches the node again with the move loop of negaMax - pruned, reduced,
with its tt entry and the history updates (the part after the loop is storeMoveLoopResult, used by both) - instead of
its own loop with every move at full depth and no tt entry, whose subtree filled the tt with values a normal search
of the same positions would not find. The node checks before the loop are not repeated (Volker's reason for the
separate function: they were made for the node already), so no null move at the node itself. EPD wmtest depth 18:
131828121 (1.1-006: 129188936).
- Bug fix SPRT, 1.1-006 as challenger against 1.1-007 at 11.2+0.05 on the Mac mini, 10 engines, bounds −2/+3, srand
  72851: **H0 accepted after 15519 games**, LLR −2.96, W 3413 D 8577 L 3529 for 1.1-006 (2026-12-22 20:05 –
  2026-12-23 07:22). The fix stays.
- Bug found afterwards (2026-12-23), in 1.1-007 to 1.1-010: the second `probeTT` of the verification cleared the eval of
  the node when the tt had no entry; its tt entry was stored without eval and the correction history learned nothing.
  Rare (30 of 120847 stores in a traced search). Fixed on release1.1 without an SPRT (Volker: the effect is too small).

## 1.1-008 — LMR divisors of cut and all nodes retuned for the fixed node types: cut 243, all 261 (kept)

Release 1.1, on 1.1-007 (Volker: base 1.1-007, expecting it to win its bug fix SPRT). The divisors were tuned on the
old node types (0.5.0-069: cut 207, all 280). CLOP on 1.1-006 at tournament depth, 13.5+0.07 on the Studio, 12
engines, 3000 samples, ranges cut 133-300 / all 180-380: cut 242.5, all 260.5, rounded, no correction (PV 620 > tt pv
432 > all > cut stays). EPD wmtest depth 18: 109270830 (1.1-007: 131828121).
- SPRT 1.1-008 against 1.1-007 at 13.5+0.07 on the Studio, 12 engines, bounds −2/+3, srand 19463: **H1 accepted
  after 6164 games**, LLR 2.96, W 1367 D 3560 L 1237 (2026-12-22 23:41 – 2026-12-23 04:23).

## 1.1-009 — tt entry with the eval only, written as soon as the static eval is computed (reverted)

Release 1.1, on 1.1-008. A node cut before its move loop stored nothing; now its eval goes into the tt at once, as an
entry without a value (the free fourth value of the precision bits), with the lowest weight and never over an entry
with a value. It replaces the lighter entry of the bucket. EPD wmtest depth 18: 103940001 (1.1-008: 109270830).
- SPRT 1.1-009 against 1.1-008 at tournament depth on the Studio, 13.5+0.07, 12 engines, bounds −2/+3, srand 27581:
  **H0 accepted after 18593 games**, LLR −2.96, W 3766 D 10951 L 3876 (2026-12-23 07:25 – 21:26).
- Why (`plan/release-1.1-tt-analysis.md`): such an entry saves only an eval, in games 6.8 % of all evals, and all evals
  together take about 13 % of the time; it searches 1.2 % fewer nodes per second than 1.1-008.
Moved to `dead/tt-eval-only`, reverted on release1.1. With the eval fix of 1.1-007 release1.1 now has EPD 109372292;
without that fix it is identical with 1.1-008.

## 1.1-010 — tt entry with the eval only, only into free slots (not taken over)

Variant of 1.1-009 on its own branch `tt-eval-only-free-slots` (Volker): the entry goes into an empty slot or replaces
an entry used neither in this nor in the previous search, otherwise it is not stored. EPD wmtest depth 18: 101927969
(1.1-009: 103940001, 1.1-008: 109270830).
- SPRT 1.1-010 against 1.1-008 at tournament depth on the Mac mini, 11.2+0.05, 10 engines, bounds −2/+3, srand 64187:
  **undecided**, stopped after 19208 games (Volker), LLR −1.36, W 4077 D 11011 L 4120 (2026-12-23 08:30 – 22:19).
- Why (`plan/release-1.1-tt-analysis.md`): in games 74 % of these entries find no free slot, 2.8 % of the evals are
  saved, at most 0.4 % of the time.
The best version stays 1.1-008 with the eval fix of the null move verification (release1.1).

## 1.1-011 — the first later moves of cut and all nodes reduced more, move count pruning unchanged (reverted)

Release 1.1, on 1.1-008 with the eval fix of the null move verification. Gap: with a neutral history the target reduces
moves 2 to 6 by 7 to 9 plies in cut and 3 to 5 plies in all nodes, Qapla by 0 to 2. Volker: close about half of it. Moves
2 to 6 get 3.5 plies more in cut and 1.75 plies more in all nodes, fading out to move 12; not in PV and tt pv nodes,
quiet moves only, added before the cut at 0 (a good history takes it back), never below depth 0. computeLMR returns two
reductions: move count and SEE pruning keep the one of today, only the search reads the larger one. With the extra at 0
the node count is identical (109372292); EPD wmtest depth 18: 95134876.
- SPRT 1.1-011 against 1.1-008 with the eval fix at tournament depth on the Mac mini, 11.2+0.05, 10 engines, bounds
  −2/+3, srand 35603: **H0 accepted after 1733 games**, LLR −2.95, W 328 D 946 L 459 (2026-12-23 22:55 – 2026-12-24
  00:10).
- Volker, before the run: if half of the distance does not win, the full distance will not either. The separation from
  the move count pruning was node-identical here, so this result is about the stronger reduction alone.
Moved to `dead/lmr-early-moves`, reverted on release1.1.

## 1.1-012 — losing captures reduced like quiet moves (not taken over)

On 1.1-008 with the eval fix (Volker: test the losing captures again how the target does it, after the node type fix of
1.1-006). The target reduces a capture by the formula of the quiet moves, less for a more valuable captured piece; Qapla
reduces a losing capture by 1 ply from the fourth move on. One change: a losing capture from the fourth move on gets the
reduction of a quiet move without the history term, less 0.2 plies per 100 cp of the captured piece, at least 1 ply.
Captures that do not lose are still not reduced. EPD wmtest depth 18: 104258985 (base 109372292).
- SPRT 1.1-012 against 1.1-008 with the eval fix at tournament depth on the Mac mini, 11.2+0.05, 10 engines, bounds
  −2/+3, srand 50227: **H0 accepted after 11360 games**, LLR −2.96, W 2335 D 6574 L 2451 (2026-12-24 04:01 – 12:12).
Kept on `dead/lmr-losing-captures-quiet`.

## 1.1-013 — null move only in cut nodes (not taken over)

On 1.1-008 with the eval fix (Volker: test again how the target does it, after the node type fix of 1.1-006). The target
tries the null move only where the node is expected to fail high; Qapla in cut and all nodes. One change: no null move in
all nodes. The target's shallower search after a null move that failed just below beta is not part of it. EPD wmtest
depth 18: 118752009 (base 109372292).
- SPRT 1.1-013 against 1.1-008 with the eval fix at tournament depth on the Studio, 13.5+0.07, 12 engines, bounds
  −2/+3, srand 81649: **H0 accepted after 2024 games**, LLR −2.96, W 361 D 1178 L 485 (2026-12-24 04:01 – 05:32).
Kept on `dead/nullmove-cut-nodes`.

## 1.1-014 — internal iterative reduction only in PV and cut nodes (not taken over)

On 1.1-008 with the eval fix (Volker: test again how the target does it, after the node type fix of 1.1-006). The target
leaves the all nodes out and reduces PV and cut nodes without a tt move, from the same depth on as Qapla; Qapla reduces
every node. One change: no reduction in all nodes. EPD wmtest depth 18: 181914539 (base 109372292).
- SPRT 1.1-014 against 1.1-008 with the eval fix at tournament depth on Linux, 29+0.15, 30 engines, bounds −2/+3, srand
  23993: **H0 accepted after 1843 games**, LLR −2.95, W 327 D 1061 L 455 (2026-12-24 04:02 – 05:15).
- The same answer as before the node type fix (0.5.0-070 cut nodes only, H0; 0.5.0-075). Kept on
  `dead/iir-not-all-nodes`.

## 1.1-015 — reverse futility flatter and deeper (not taken over)

On 1.1-008 with the eval fix. Gap: at remaining depth 12 the target ends 24 % of its nodes by this pruning, Qapla 9 %, from
14 on none. One change: margin 30 per ply + 20 − 60 when improving instead of 90 / 84 / 122, up to depth 17 instead of 11.
EPD wmtest depth 18: 54597224 (base 109372292).
- SPRT 1.1-015 against 1.1-008 with the eval fix at tournament depth on Linux, 29+0.15, 30 engines, bounds −2/+3, srand
  36913: **H0 accepted after 1508 games**, LLR −2.95, W 285 D 803 L 420 (2026-12-24 23:28 – 2026-12-25 00:27).
- Volker: the null move acts on the same idea and lets the opponent answer first, so the margins must differ clearly. Here
  the pruning asked for less than the null move at depth 1 (50 against 70 cp above beta) and for 15 cp more at depth 2.
Kept on `dead/rfp-flat`.

## 1.1-016 — 1.1-015 plus the tt entry with the eval only in free slots (not taken over)

On 1.1-015 (Volker: the pair may win although the pruning alone does not). More nodes end before their move loop, so more of
them leave nothing but their eval; the entries are those of 1.1-010. EPD wmtest depth 18: 53703873 (1.1-015: 54597224).
- SPRT 1.1-016 against 1.1-008 with the eval fix at tournament depth on the Mac mini, 11.2+0.05, 10 engines, bounds −2/+3,
  srand 48479: **H0 accepted after 1322 games**, LLR −2.96, W 228 D 729 L 365 (2026-12-24 23:29 – 2026-12-25 00:27).
Kept on `dead/rfp-flat-tt-eval-only`.

## 1.1-017 — reverse futility margin tied to the null move margin (not taken over)

On 1.1-008 with the eval fix. Idea (Volker): this pruning and the null move act on the same condition, but the null move lets
the opponent answer first; that answer must be worth clearly more than a few centipawns. The margin is the one the null move
needs (75 − 5 per ply − 20 improving) plus 100 + 50 per ply, up to depth 17: larger than the tuned margin at depth 0 and 1,
and at every low depth when improving, smaller above. EPD wmtest depth 18: 143836572 (base 109372292).
- SPRT 1.1-017 against 1.1-008 with the eval fix at tournament depth on the Studio, 13.5+0.07, 12 engines, bounds −2/+3,
  srand 95317: **H0 accepted after 2161 games**, LLR −2.95, W 396 D 1245 L 520 (2026-12-25 00:08 – 01:46).
Kept on `dead/rfp-above-nullmove`.

## 1.1-018 — reverse futility margin flat above depth 4 (not taken over)

On 1.1-008 with the eval fix. The tuned margin (90 per ply + 84 − 122 improving) stays up to depth 4, above it 40 per ply
instead of 90, up to depth 17 instead of 11: only the deep part of 1.1-015. EPD wmtest depth 18: 106816895 (base 109372292).
- SPRT 1.1-018 against 1.1-008 with the eval fix at tournament depth on the Mac mini, 11.2+0.05, 10 engines, bounds −2/+3,
  srand 61547: **undecided**, stopped after 3227 games, LLR 0.23, W 695 D 1850 L 682 (2026-12-25 00:27 – 02:46), to free the
  machine for 1.1-021. The state file is kept, the run can be continued.
Branch `rfp-deep-flat`.

## 1.1-019 — no reverse futility pruning in nodes with the tt pv bit (not taken over)

On 1.1-008 with the eval fix. The target prunes this way in no node that is or ever was on the PV; Qapla only leaves out the PV
nodes. One line. EPD wmtest depth 18: 109533784 (base 109372292).
- SPRT 1.1-019 against 1.1-008 with the eval fix at tournament depth on Linux, 29+0.15, 30 engines, bounds −2/+3, srand
  73861: **undecided**, stopped after 5060 games, LLR 0.42, W 1096 D 2892 L 1072 (2026-12-25 00:29 – 03:46), to free the
  machine for 1.1-023. The state file is kept, the run can be continued.
Branch `rfp-not-ttpv`.

## 1.1-021 — null move search two plies shallower (not taken over)

On 1.1-008 with the eval fix. The constant of the null move reduction 4895 instead of 2847 (in 1/1024 plies); the target
reduces by about three plies more than Qapla. EPD wmtest depth 18: 94491706 (base 109372292).
- SPRT 1.1-021 against 1.1-008 with the eval fix at tournament depth on the Mac mini, 11.2+0.05, 10 engines, bounds −2/+3,
  srand 58913: **undecided**, stopped after 3455 games, LLR 0.35, W 736 D 2003 L 716 (2026-12-25 02:47 – 05:16), to free the
  machine for 1.1-022. The state file is kept, the run can be continued.
Branch `nullmove-r-plus2`.

## 1.1-020 — move loop futility pruning on the reduced depth (not taken over)

On 1.1-008 with the eval fix. The futility pruning of the move loop takes the depth the move would be searched with (after its
late move reduction) instead of the depth of the node, for the limit (below 7) and for the margin, as the target does. EPD
wmtest depth 18: 93977214 (base 109372292).
- SPRT 1.1-020 against 1.1-008 with the eval fix at tournament depth on the Studio, 13.5+0.07, 12 engines, bounds −2/+3,
  srand 40127: **undecided**, stopped after 5981 games, LLR 0.69, W 1261 D 3494 L 1226 (2026-12-25 01:47 – 06:18), to free
  the machine for 1.1-024; the change is part of 1.1-023. The state file is kept, the run can be continued.
Branch `futility-reduced-depth`.

## 1.1-022 — tt pv bit handed down on a fail low (not taken over)

On 1.1-008 with the eval fix. A node that fails low below a parent with the tt pv bit (or a PV parent) stores the bit in its own
tt entry, as the target does; such nodes are reduced less later. EPD wmtest depth 18: 112038295 (base 109372292).
- SPRT 1.1-022 against 1.1-008 with the eval fix at tournament depth on the Mac mini, 11.2+0.05, 10 engines, bounds −2/+3,
  srand 67409: **undecided**, stopped after 3522 games, LLR 0.05, W 738 D 2051 L 733 (2026-12-25 05:17 – 07:49), because
  1.1-023 had become the best version.
Branch `ttpv-inherited`.

## 1.1-023 — deep flat reverse futility, not with the tt pv bit, move loop futility on the reduced depth (kept)

1.1-018, 1.1-019 and 1.1-020 together, on 1.1-008 with the eval fix: reverse futility margin as tuned up to depth 4 and 40 per
ply above, up to depth 17 instead of 11; no reverse futility in nodes with the tt pv bit; move loop futility with the reduced
depth of the move. EPD wmtest depth 18: 95100350 (base 109372292).
- SPRT 1.1-023 against 1.1-008 with the eval fix at tournament depth on Linux, 29+0.15, 30 engines, bounds −2/+3, srand
  86243: **H1 accepted after 6065 games**, LLR 2.97, W 1349 D 3500 L 1216 (2026-12-25 03:47 – 07:45).
- Each part alone was stopped undecided; which part carries the package is open.
Merged into release1.1. Best version from here on.

## 1.1-024 — reverse futility margin at least 100 above the null move margin (not taken over)

On 1.1-008 with the eval fix. The hint of 1.1-017 alone: the tuned margin stays, but is never less than 100 cp above the
margin the null move needs. It changes only the low depths, above all when improving. EPD wmtest depth 18: 143779066 (base
109372292).
- SPRT 1.1-024 against 1.1-008 with the eval fix at tournament depth on the Studio, 13.5+0.07, 12 engines, bounds −2/+3,
  srand 24971: **H0 accepted after 1974 games**, LLR −2.96, W 359 D 1127 L 488 (2026-12-25 06:17 – 07:46). In the first
  minute the ended run of 1.1-020 still played on the same machine.
Kept on `dead/rfp-floor-above-nullmove`.

## 1.1-025 — null move search two plies shallower, on 1.1-023 (not taken over)

On 1.1-023. The change of 1.1-021 on the new base. EPD wmtest depth 18: 91670104 (1.1-023: 95100350).
- SPRT 1.1-025 against 1.1-023 at tournament depth on Linux, 29+0.15, 30 engines, bounds −2/+3, srand 31957: **undecided**, stopped by Volker after 903
  games, LLR −0.04, W 195 D 513 L 195 (2026-12-25 07:47 – 08:23): all three machines tune the reverse futility margin now.
Branch `nullmove-r-plus2-on-023`.

## 1.1-026 — reverse futility margin 25 per ply above depth 4 (not taken over)

On 1.1-023. 25 instead of 40 per ply. EPD wmtest depth 18: 95198712 (1.1-023: 95100350).
- SPRT 1.1-026 against 1.1-023 at tournament depth on the Studio, 13.5+0.07, 12 engines, bounds −2/+3, srand 77291: **undecided**, stopped by Volker after 767
  games, LLR −0.18, W 149 D 461 L 157 (2026-12-25 07:48 – 08:23): all three machines tune the reverse futility margin now.
Branch `rfp-deep-25`.

## 1.1-027 — move loop futility up to a reduced depth of 11 (not taken over)

On 1.1-023. 11 instead of 6. EPD wmtest depth 18: 91408429 (1.1-023: 95100350).
- SPRT 1.1-027 against 1.1-023 at tournament depth on the Mac mini, 11.2+0.05, 10 engines, bounds −2/+3, srand 53299: **undecided**, stopped by Volker after 786
  games, LLR 0.01, W 172 D 443 L 171 (2026-12-25 07:50 – 08:23): all three machines tune the reverse futility margin now.
Branch `futility-limit-12`.

## 1.1-028 — reverse futility margin as a spline, values tuned on Linux (not taken over)

On 1.1-023. The new shape of the margin described under 1.1-030. Values of the CLOP on Linux (2026-12-25, 5000 samples, seed
38917), only rounded: rfpDepth0 87, rfpDepth4 434, rfpDepth17 1001, rfpImproving 136, rfpImprovingDepth 2,
rfpNoTTHitDepth 1, rfpCorrection 418. EPD wmtest depth 18: 96057027 (1.1-023: 95100350).
- SPRT 1.1-028 against 1.1-023 at tournament depth on Linux, 29+0.15, 30 engines, bounds −2/+3, srand 71843:
  **H0 accepted after 12045 games**, LLR −2.97, W 2506 D 6915 L 2624 (2026-12-25 23:37 – 2026-12-26 07:27).
Kept on `dead/rfp-spline-set-linux`.

## 1.1-029 — reverse futility margin as a spline, values tuned on the Studio (not taken over)

On 1.1-023. The new shape of the margin described under 1.1-030. Values of the CLOP on the Studio (2026-12-25, 5000 samples,
seed 64403), only rounded: rfpDepth0 64, rfpDepth4 474, rfpDepth17 923, rfpImproving 133, rfpImprovingDepth 15,
rfpNoTTHitDepth −1, rfpCorrection 349. EPD wmtest depth 18: 101525347 (1.1-023: 95100350).
- SPRT 1.1-029 against 1.1-023 at tournament depth on the Studio, 11.6+0.06, 12 engines, bounds −2/+3, srand 26519:
  **undecided after 20000 games** (the limit), LLR 0.40, W 4199 D 11637 L 4164 (2026-12-25 23:37 – 2026-12-26 12:34).
Branch `rfp-spline-set-studio`.

## 1.1-030 — reverse futility margin as a spline, values tuned on the Mac mini (not taken over)

On 1.1-023. The margin is a monotone spline through the depths 0, 4 and 17, less when improving (fixed and per ply) and
without a tt hit (per ply), more the more the correction history changed the eval. Values of the CLOP on the Mac mini
(2026-12-25, 5000 samples, seed 90217), only rounded: rfpDepth0 66, rfpDepth4 465, rfpDepth17 983, rfpImproving 86,
rfpImprovingDepth 9, rfpNoTTHitDepth 7, rfpCorrection 539. EPD wmtest depth 18: 105278608 (1.1-023: 95100350).
- SPRT 1.1-030 against 1.1-023 at tournament depth on the Mac mini, 11.2+0.05, 10 engines, bounds −2/+3, srand 48067:
  **H0 accepted after 8381 games**, LLR −2.96, W 1697 D 4866 L 1818 (2026-12-25 23:37 – 2026-12-26 05:37).
Kept on `dead/rfp-spline-set-mini`.

## 1.1-031 — reverse futility margin 10 per ply smaller when improving (H1 not confirmed, not taken over)

On 1.1-023, one change: when improving the margin loses 122 + 10 per ply instead of 122. EPD wmtest depth 18: 96663969
(1.1-023: 95100350).
- SPRT 1.1-031 against 1.1-023 at tournament depth on the Mac mini, 11.2+0.05, 10 engines, bounds −2/+3, srand 90371:
  **H1 accepted after 9502 games**, LLR 2.95, W 2073 D 5491 L 1938 (2026-12-26 05:39 – 12:29).
One of many similar tries at this margin (1.1-015 to 1.1-031), so it was played again with new opening seeds, the games of the
first run not counted in:
- Studio, 11.6+0.06, 12 engines, srand 36947: **undecided**, ended by Volker after 18220 games, LLR 0.41, W 3827 D 10601 L 3792
  (2026-12-26 15:29 – 2026-12-27 03:16).
- Mac mini, 11.2+0.05, 10 engines, srand 58213: **undecided after 20000 games** (the limit), LLR −2.73, W 4182 D 11535 L 4283
  (2026-12-26 15:27 – 2026-12-27 05:51); it was still running when Volker decided.
The H1 was not confirmed; Volker decided on 2026-12-27 not to take it over. 1.1-023 stays the best version. Kept on
`dead/rfp-improving-per-ply`.

## 1.1-032 — late move reduction reads all three histories, with a shift per node type (not taken over)

On 1.1-023 with the move count pruning on values of its own and the tt pv fix at split points (both node-identical). The
history term of the reduction is (shift − history) / divisor instead of the butterfly value alone; the history is the weighted
mean of the butterfly and both continuation histories, as in the move ordering. New as well: a quiet move is not reduced into
the quiescence search. Values of the CLOP on Linux (2026-12-26/27, 5000 samples, seed 40823), only rounded: shift cut 1670,
all 4050, PV −4250, divisor 1380. No move is reduced more in a PV node than elsewhere. EPD wmtest depth 18: 84484782
(1.1-023: 95100350).
- SPRT 1.1-032 against 1.1-023 at tournament depth on Linux, 29+0.15, 30 engines, bounds −2/+3, srand 60427:
  **H0 accepted after 4813 games**, LLR −2.96, W 942 D 2804 L 1067 (2026-12-27 12:12 – 15:20).
The opponent in the CLOP was the same code with shift 0 and divisor 1260, not 1.1-023. This starting form, the common history
together with the floor above the quiescence, has not been measured against 1.1-023. Kept on `dead/lmr-history-term-set-linux`.

## 1.1-033 — the history term of 1.1-032 with the values of the CLOP on the Studio (no result, ended)

Same code as 1.1-032, values of the second, independent CLOP (Studio, 2026-12-27, 5000 samples, seed 67291), only rounded:
shift cut 2370, all 2850, PV −3890, divisor 1000. EPD wmtest depth 18: 89552333 (1.1-023: 95100350).
- SPRT 1.1-033 against 1.1-023 at tournament depth on the Studio, 11.6+0.06, 12 engines, bounds −2/+3, srand 74819:
  **undecided**, ended by Volker after 7052 games, LLR −0.71, W 1458 D 4110 L 1483 (2026-12-27 16:18 – 20:51), to make room for
  1.1-034.
Not taken over. Kept on `lmr-history-term-set-studio`.

## 1.1-034 — own reduction for cut nodes, as strong as in the reference (reverted)

On 1.1-023 with the move count pruning on values of its own and the tt pv fix at split points (both node-identical). Cut nodes
have a reduction of their own; PV and all nodes keep the common one. In a cut node every move from the second one on is reduced:
the exceptions for early moves, good and losing captures and checks are gone. The history term is (shift − history) / divisor
with the weighted mean of all three histories; captures count as 0. A search of depth 0 always remains. Futility and SEE pruning
still read the common reduction. Shift 10000 and divisor 500, chosen so that the mean reduction is that of the reference (quiet
moves 8.3 plies against 8.5, captures 6.2 against 7.4, checks 7.5 against 8.0). EPD wmtest depth 18: 227534369
(1.1-023: 95100350).
- SPRT 1.1-034 against 1.1-023 at tournament depth on the Studio, 11.6+0.06, 12 engines, bounds −2/+3, srand 52963:
  **H0 accepted after 1008 games**, LLR −2.95, W 175 D 518 L 316 (2026-12-27 20:52 – 21:32).
Kept on `dead/lmr-cut-nodes-reference-values`. The two CLOPs of the shift and the divisor (branches `lmr-cut-nodes` and
`lmr-cut-nodes-floor`) were still running at that time.

## 1.1-035 — own reduction for cut nodes with the values of the CLOP (H1, not taken over in this form)

Same code as 1.1-034 except that a cut node may reduce a move straight into the quiescence. Every later move of a cut node is
reduced, captures and checks included; the history term is (shift − history) / divisor with the weighted mean of all three
histories, captures count as 0. Values of the CLOP on Linux, ended at 2625 of 5000 samples (shift −497, divisor 516), rounded:
shift −500, divisor 520. EPD wmtest depth 18: 96994339 (1.1-023: 95100350).
- SPRT 1.1-035 against 1.1-023 at tournament depth on Linux, 29+0.15, 30 engines, bounds −2/+3, srand 31847: **H1 accepted
  after 15491 games**, LLR 2.95, W 3373 D 8882 L 3230 (2026-12-28 02:56 – 13:01).
Merged into release1.1 and taken out again on the same day (Volker): the separate function for cut nodes was made for the tests
only. The idea is to be integrated into the common reduction and has to win again there. 1.1-023 stays the best version. Kept on
`lmr-cut-nodes`.

## 1.1-036 — as 1.1-035, but a search of depth 0 always remains (without result)

Values of the finished CLOP on the Mac mini (5000 samples): shift −100, divisor 530. EPD wmtest depth 18: 99013177
(1.1-023: 95100350).
- SPRT 1.1-036 against 1.1-023 at tournament depth on the Mac mini, 11.2+0.05, 10 engines, bounds −2/+3, srand 63841:
  **undecided**, ended by Volker after 6340 games, LLR 1.68, W 1377 D 3667 L 1299 (2026-12-28 10:35 – 15:09): the separate
  function for cut nodes is not taken over anyway, see 1.1-035.
Kept on `lmr-cut-nodes-floor`.

## 1.1-037 — no exception for checking moves in the late move reduction (without result)

On 1.1-023. A checking move is reduced like any other move of its kind. EPD wmtest depth 18: 95829186 (1.1-023: 95100350).
- SPRT 1.1-023 as challenger against 1.1-037 at tournament depth on the Studio, 11.6+0.06, 12 engines, bounds −2/+3, srand 58213:
  **undecided**, ended after 16206 games, LLR 1.31, W 3494 D 9287 L 3422 for 1.1-023, the version with the limit (2026-12-28
  11:28 – 21:58).
The change is part of 1.1-039. Kept on `lmr-checks`.

## 1.1-038 — no exception for captures in the late move reduction, on 1.1-035 (limit not needed there)

On 1.1-035. A capture is reduced like a quiet move with a history of 0; before, good captures were never reduced and losing ones
by 1 ply from the fourth move on. The cut nodes of 1.1-035 did so already, so this is about PV and all nodes and the reduction the
futility pruning reads. EPD wmtest depth 18: 99885811 (1.1-035: 96994339).
- SPRT 1.1-035 as challenger against 1.1-038 at tournament depth on Linux, 29+0.15, 30 engines, bounds −2/+3, srand 90437:
  **H0 accepted after 7584 games**, LLR −2.94, W 1527 D 4412 L 1647 for 1.1-035, the version with the limit (2026-12-28 13:04 –
  17:58).
The same change on 1.1-023 is part of 1.1-039. Kept on `lmr-captures`.

## 1.1-039 — no exceptions for captures and checking moves in the late move reduction (taken over, new best version)

On 1.1-023, the changes of 1.1-037 and 1.1-038 together: a capture is reduced like a quiet move with a history of 0, a checking
move like any other move of its kind. EPD wmtest depth 18: 97081403 (1.1-023: 95100350).
- SPRT 1.1-039 against 1.1-023 at tournament depth on the Mac mini, 11.2+0.05, 10 engines, bounds −2/+3:
  **undecided within 20000 games**, LLR −2.29, W 4176 D 11567 L 4257 (2026-12-28 15:11 – 2026-12-29 05:36).
Taken over because it is the simpler code (Volker): the two limits are only kept if they prove to be needed.
Merged from `lmr-checks-captures`.

## 1.1-040 — the history of the move ordering in cut nodes, in the common reduction (without result, not taken over)

On 1.1-039. The idea of 1.1-035 without a separate function: in cut nodes the history term reads the weighted mean of all three
histories with the factor 126 instead of 52 and a shift of −500, the values of 1.1-035 converted, not tuned in this form. There
is one reduction only, the futility and the SEE pruning read it too. EPD wmtest depth 18: 91778941 (1.1-039: 97081403).
- SPRT 1.1-040 against 1.1-039 at tournament depth on Linux, 29+0.15, 30 engines, bounds −2/+3, srand 36191:
  **undecided within 20000 games**, LLR −0.71, W 4227 D 11533 L 4240 (2026-12-28 17:59 – 2026-12-29 07:02).
Kept on `lmr-cut-common`.

## 1.1-041 — checking moves are the exception again, captures stay reduced (kept, undecided)

On 1.1-039. A move that gives check, captures included, is not reduced; every other capture is reduced like a quiet move with a
history of 0. EPD wmtest depth 18: 100544214 (1.1-039: 97081403).
- SPRT 1.1-041 against 1.1-039 at tournament depth on the Mac mini, 11.2+0.05, 10 engines, bounds −2/+3, srand 74521:
  **undecided within 20000 games**, LLR 0.51, W 4267 D 11506 L 4227 (2026-12-29 08:25 – 22:46).
Taken over as the best version by decision of Volker (2026-12-29), merged into release1.1 (b615585).

## 1.1-042 — capture history in the ordering of the captures (kept, H1)

On 1.1-041. A table over captured piece type, moving piece and destination learns from the main search with the formula of the
quiet history: bonus for the best capture, malus for the captures tried before the best move. Main search, root and quiescence
now order their captures by the same function: captured value, recapture bonus and history · 51 / 1024. LMR unchanged.
- With weight 0 the node count is identical to 1.1-041 (100544214). EPD wmtest depth 18 with weight 51: 99446778.
- CLOP of the weight, 4..100, 2000 samples: 50.7, relevance 1 % (no measurable influence of the weight in this range).
- SPRT 1.1-042 against 1.1-041 at tournament depth on the Mac mini, 11.2+0.05, 10 engines, bounds −2/+3, srand 61847:
  **H1 accepted after 4269 games**, LLR 2.96, W 961 D 2481 L 827 (2026-12-30 05:43 – 08:48).
Merged into release1.1.

## 1.1-043 — capture history in LMR (kept, H1)

On 1.1-042. A capture enters the late move reduction with its capture history value, factor 55 / 1024, in place of the history 0;
quiet moves keep the factor 52 on their own history. Nothing else changed.
- With factor 0 the node count is identical to 1.1-042 (99446778). EPD wmtest depth 18 with factor 55: 95941848.
- CLOP of the factor, 4..120, 2000 samples: 55.4, relevance 2 % (no measurable influence of the exact value in this range).
- SPRT 1.1-043 against 1.1-042 at tournament depth on the Mac mini, 11.2+0.05, 10 engines, bounds −2/+3, srand 35927: undecided
  within 20000 games (LLR 2.12), continued with the same state file, limit 30000: **H1 accepted after 21676 games**, LLR 2.95,
  W 4608 D 12605 L 4463 (2026-12-30 14:57 – 2026-12-31 06:31).
Merged into release1.1.

## 1.1-044 — quiet moves in cut nodes read the history of the move ordering in LMR (undecided, not taken over)

On 1.1-043. In cut nodes the history term of a quiet move in the common reduction reads the weighted mean of all three histories with
a factor of its own, 157 / 1024, and a constant of −60; all other nodes and the captures are unchanged. The idea of 1.1-035 and
1.1-040, this time tuned in this form. EPD wmtest depth 18: 97006754 (1.1-043: 95941848).
- CLOP of both values, −200..80 and 22..230, 3000 samples: −59.8 (relevance 64 %) and 157.4 (28 %).
- SPRT 1.1-044 against 1.1-043 at tournament depth on the Mac mini, 11.2+0.05, 10 engines, bounds −2/+3, srand 44917:
  **undecided within 20000 games**, LLR −1.88, W 4123 D 11691 L 4186 (2026-12-31 19:54 – 2027-01-01 10:16).
Kept on `lmr-cut-common-tuned`.

## 2.0.0-007 — the search of 1.1-039 with the net of 2.0.0-005

1.1-039 merged into release2.0: the search is line for line the one of 1.1-039 plus the hooks of the net. The evaluation is the net;
KQKQ and KRKR count as draws and the piece values of the search are those of 1.1. Bug fix: the net is set up before the evaluation
of the root, not after it (the first iteration of a search used the state of the search before). EPD wmtest depth 18: 83643375,
59 % (before: 100605681, 53 %). Tournament against the 16 opponents of release20 (2026-12-29, Linux, 30+0.15, 30 engines, 16000 games): **47.81 %**, 2585 +- 4,
rank 12 of 17. 2.0.0-005, the same net with the search of September, had 33.3 % against the same opponents (20+0.1, 15 in parallel,
about the same depth): about +105 Elo from the search. Table in `plan/run-goals.md`.

## 2.0.0-008 — the search of 1.1-043 with the net trained with the corrected target (candidate for release 2.0)

1.1-043 merged into release2.0 (new against 2.0.0-007: the learned history of the captures in their ordering and in LMR), and the
embedded net is q1234-02abcd-03ab-l16-no16-b75-rs135 (trainer 6.5.0, `--result-scale 135`). 1.1-044 is not in it.
- EPD wmtest depth 18, 57 %: 95319614, the same with the net read from its file. 2.0.0-007 with the new net 93880773, 2.0.0-008 with the
  old net 84824363, 2.0.0-007 83643375 as before - both changes are in effect.
- The net, played with the search of 2.0.0-007: see the tournament in `plan/run-goals.md`. The captures' history with a net has not
  been measured in games yet; its SPRTs were played with the HCE.

## 2.0.0-009 — 2.0.0-008 with its final name and AVX2 as the default on x86 (candidate for release 2.0)

The engine calls itself Qapla NNUE, x86 is built for x86-64-v3, binaries of their own for older processors (`make Ship`). Search and net as
in 2.0.0-008. EPD wmtest depth 18: 95319614, as 2.0.0-008.
- Speed on Linux (Ryzen 9 5900XT), 30 processes at once as in the tournament, wmtest depth 11, seconds, two runs: PGO x86-64-v3 11.06 /
  11.07, PGO native 11.13 / 11.05, x86-64-v3 11.24 / 11.22, native 11.26 / 11.17, without AVX2 12.12 / 12.31, without popcount 25.52.
  So PGO gives 1.5 %, native nothing over v3, and AVX2 is worth 9 %.
- Other builds, all with AVX2 and PGO, relative to clang 18 -O3 -funroll-loops (six runs): clang 23 -O2 −0.7 % (+-1.0), clang 18 -O2
  −0.2 % (+-0.4), clang 23 -O3 −0.2 % (+-0.2): no measurable difference. Without -funroll-loops +5 to +9 %, gcc 13 +5 %, -O3 at link time
  +0.5 to +1.3 % (two runs). Linux stays with clang 18 -O3 -funroll-loops.
- macOS, Apple clang 21, PGO, M5 Max, 10 processes, four runs: apple-m1 2.680 s, native 2.678 s, -O2 3 % slower in both. Shipped for apple-m1.
- Tournament in the GUI on Linux since 2027-01-02, the PGO build as it is shipped, against the 15 opponents of release20, 30+0.15.
