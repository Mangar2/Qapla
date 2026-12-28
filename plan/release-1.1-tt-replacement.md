# Release 1.1 - rebuilding the transposition table

Status: plan for review (18.12.), no code yet. Measurements behind it: `plan/release-1.1-tt-analysis.md`.

## Why

1. **Deep entries get lost.** Today a new non-pv entry with a move always takes the primary slot, however shallow
   it is; the displaced entry moves to the second slot, which every new entry overwrites. Once the table holds
   fewer slots than the tree has nodes, the most valuable entries - those of the topmost nodes - disappear between
   two iterations. Measured: base at 32 MB, depth 30: half of the entries at remaining depth 27-29 lost (4 GB: none).
   c53 at 4 MB, depth 35: 1.42 times the nodes of 32 MB. A rule that keeps the deeper entry took that back
   completely (0.71 of the nodes of the old rule, as many as 32 MB).
2. **The quiescence writes nothing.** It reads the table but never stores. At remaining depth 1-2 about 87-90 % of
   Qapla's nodes find no entry (target 52-66 %, of which part are quiescence entries).

How much the table is overloaded depends on thinking time and table size; in long games it is far beyond these
tests. The new table must therefore work at **every** load, from no overload to heavy overload. Nothing in it may
depend on the table size.

## What changes

### 1. The quiescence stores its results

- Exactly as the main search does: same call, same content. The only difference is the depth.
- Depth: the main search stores depths from 0 up (a node with depth 0 still belongs to the main search; the
  quiescence starts below 0). The quiescence stores -1.
- The depth field is unsigned, so every entry stores depth + 1 and reading subtracts 1. Nothing else changes: a
  quiescence entry can never cut in the main search (remaining depth >= 0 > -1) but gives eval and move there.
- To decide while building: `isTTCutoffValueBelowBeta` probes with remaining depth 0 and would no longer see
  quiescence entries; the validity check `_info != 0` in `getTTCutoffValue` no longer detects empty entries since
  `clear()` sets the age - replace it by a real check.

### 2. Replacement by the value of an entry

Every entry gets a weight; the entry with the larger weight stays. Influences, each with its own coefficient:

- depth of the search,
- best move present,
- pv node,
- kind of value: exact, lower bound (cut node), upper bound (all node),
- age: searches since the entry was written.

The same position already in the table is a separate case: the new result replaces the old one if it is exact, not
much shallower, or the old one is from an earlier search; otherwise only the move is updated.

### 3. Use of the two slots of a bucket

To be measured, not decided in advance:

- **A** as today: first slot by weight, second slot always overwritten.
- **B** both slots equal, the new entry always replaces the lighter one.
- **C** both slots equal, the new entry replaces the lighter one only if it is not lighter itself.

Start values: this is a redesign, so they come from the measured target, not from today's rule - depth 1 per ply,
age 8 per search, pv 2, everything else 0. The ranges reach both the target and today's behaviour.

## How it is measured

All switches default to today's behaviour; with all of them off the EPD node count stays identical.

For every step, on the 100 WM positions to depth 35, one thread:

- load from none to heavy, by the table size: 512 MB, 32 MB, 4 MB, 1 MB,
- tt hit table per remaining depth (no hit, cutoff, tt move best), iterations 28-35,
- growth per depth step and paired node ratio at depth 35 against today's rule,
- nodes per second (storing in the quiescence costs memory traffic).

A step is kept only if it is at least as good as today's rule at every load and better at some.

Order:

1. Quiescence entries alone, with today's replacement.
2. Bucket variants A, B, C with the start weights.
3. The coefficients of the best variant, one at a time, where the measurement shows an effect.

Then the version: tag, EPD, SPRT against the release 1.1 base at tournament depth (the overload depends on the
thinking time), and at the short time control.

## Open

- Which search is measured: the version will be the base search of release1.1 (the move count pruning redesign is
  parked); c53 exists only as options on `exp/sf-branching`. Proposal: measure the base, which is what the version
  is, and c53 as a second, narrower tree.

## Results so far (19.12.)

Two measurements, both on the base search of release1.1, Hash 32 unless stated, paired, 95 % range of the mean:
single positions (20 or 40 WM positions, `go depth 32`, empty table) and game-like sequences (20 or 40 WM positions,
the old rule played 30 moves from each, every variant replays them with the table kept between the moves; sum of the
nodes of the 31 searches; `game-seq.py`, `gs-eval.py`). The sequences are far tighter (about ±5 % instead of ±25 %).

| question | measurement | result |
|---|---|---|
| bucket layout | single positions, 20 | A 0.730, **B 0.557**, C 0.616 of the old rule |
| B over the load | single positions, 40 | 4 MB 0.681 (0.543-0.855), 32 MB 0.679 (0.531-0.869), 512 MB 0.855 (0.593-1.232) |
| B in games | sequences, depth 24 / 28 | 0.989 (0.934-1.047) / 0.700 (0.649-0.755, 39) of the old rule |
| C against B | sequences | depth 28: 0.921 (0.878-0.965, 40); depth 24: 0.927 (0.860-1.000); 4 MB depth 26: 0.878 (0.827-0.931) |
| weights | single positions / sequences | pv 0 worse (1.28), 32 / 128 / 384 alike; move, bound type, same position margin: start values best or alike; pv 128 in sequences 0.994 (0.929-1.064) |
| age | sequences, depth 28 | 8 plies off for the previous search 1.017 (0.947-1.092) of Volker's rule (previous search counts fully, older is always replaced) |
| quiescence entries | single positions / sequences | B with them 1.34 of B; never displacing main search entries 1.02 (single) and 1.105 (1.036-1.178, sequences) |
| four entries per bucket | sequences, depth 28 | 1.027 (0.968-1.090) of two |

Versions: 1.1-003 = B (SPRT H1 at 3.2+0.01 and at 13.5+0.07 against the base; 3 min + 1.5 s on Linux running).
1.1-004 = C: no SPRT showed a gain (3.2+0.01 undecided after 20000 games, LLR −1.66; 13.5+0.07 stopped at LLR −0.34;
13.5+0.07 with Hash 1 stopped at LLR −2.29; 3 min + 1.5 s stopped after 245 games); reverted.

Time instead of nodes (sequences, depth 28, 32 MB, B and C of a sequence run right after each other, 20 sequences):
C / B nodes 0.929 (0.875-0.987), time 0.851 (0.746-0.971). C is not slower per node. So C reaches the same depth
with fewer nodes and less time and still does not play stronger: for the replacement rule, fewer nodes per depth do
not predict strength. Probably C changes what the search finds, not only how fast - dropping new entries loses
fresh information. A replacement variant has to go to games; the node measurement only preselects.
