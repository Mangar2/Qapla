# Release 1.1: the transposition table in the branching analysis

Status 2026-12-23. Part of the branching experiment (`plan/release-1.1-branching-experiment.md`); this document
collects what was measured about the transposition table (tt) and what follows from it, and replaces the scattered tt
paragraphs there.

## Question

Does the tt cutoff in non-PV nodes explain why the target engine's search grows less per ply at large depth than
Qapla's - and if so, why does it act differently in the two engines?

## Setup

- **Engines.** The target engine; Qapla **base** = the experiment binary with every experiment option off (release
  1.1 search with the move count pruning redesign c315db3 at its start values); Qapla **c53** = the base with the
  experiment settings of step c53 (reverse futility 30 cp per ply up to level 18, ProbCut margin 100 from depth 2,
  null move verification from depth 16, cut node reduction +2.5 plies, all node reduction +3.5 plies bounded at 7,
  captures reduced like quiet moves). "Without tt" = tt cutoffs in non-PV nodes switched off (target: ablation switch,
  Qapla: `ttExpNoCut`); the tt is still probed and stored, its move is still used.
- **Positions.** Two independent sets of 100: game positions from Qapla's games (move 23 to 25, mostly late middle
  game: 14 with both queens and much material, 67 late middle game, 19 endgame) and the WM test (`test/epd/wmtest.epd`).
- **Search.** One search per position, `go depth 35`, empty table, Hash 32, one thread. The engines are
  deterministic: a position searched twice gives the same node counts to the node.
- **Measure.** For every single depth step d-1 → d the factor N(d) / N(d-1) of the cumulative node count, geometric
  mean over the positions that reach depth d in every compared run. The range in brackets is the 95 % range **of the
  mean**, not the spread of the positions: single positions scatter widely (at depth 30-35 80 % of the single steps of
  the base lie between 1.16 and 2.08, outliers above 6; the target's between 1.03 and 1.40). No depth steps are
  combined.
  A position that hits the time limit of one hour before depth 35 drops out of the deeper rows of all columns.

## Result: growth per depth step

Game positions:

| step (factor, 95 % range of the mean) | target with tt | target without | base with tt | base without | c53 with tt | c53 without | positions |
|---|---|---|---|---|---|---|---|
| 15→16 | 1.52 (1.45-1.59) | 1.60 (1.50-1.71) | 1.44 (1.39-1.49) | 1.59 (1.51-1.66) | 1.35 (1.29-1.40) | 1.38 (1.33-1.43) | 98 |
| 16→17 | 1.54 (1.46-1.62) | 1.66 (1.55-1.77) | 1.52 (1.46-1.59) | 1.52 (1.45-1.59) | 1.31 (1.27-1.35) | 1.36 (1.31-1.41) | 98 |
| 17→18 | 1.39 (1.34-1.44) | 1.51 (1.45-1.58) | 1.44 (1.38-1.49) | 1.50 (1.44-1.56) | 1.35 (1.30-1.40) | 1.36 (1.31-1.41) | 98 |
| 18→19 | 1.41 (1.35-1.47) | 1.53 (1.46-1.60) | 1.42 (1.36-1.48) | 1.52 (1.45-1.59) | 1.35 (1.29-1.40) | 1.36 (1.31-1.42) | 98 |
| 19→20 | 1.41 (1.35-1.46) | 1.50 (1.43-1.57) | 1.39 (1.34-1.44) | 1.47 (1.41-1.52) | 1.34 (1.30-1.39) | 1.37 (1.32-1.43) | 98 |
| 20→21 | 1.35 (1.30-1.40) | 1.45 (1.39-1.51) | 1.41 (1.36-1.47) | 1.41 (1.35-1.46) | 1.36 (1.29-1.44) | 1.36 (1.31-1.41) | 98 |
| 21→22 | 1.28 (1.24-1.33) | 1.35 (1.30-1.40) | 1.41 (1.35-1.46) | 1.49 (1.41-1.57) | 1.35 (1.29-1.41) | 1.35 (1.29-1.40) | 98 |
| 22→23 | 1.27 (1.23-1.31) | 1.38 (1.33-1.43) | 1.41 (1.35-1.48) | 1.42 (1.37-1.48) | 1.31 (1.26-1.37) | 1.31 (1.26-1.35) | 98 |
| 23→24 | 1.28 (1.24-1.34) | 1.36 (1.32-1.41) | 1.36 (1.32-1.40) | 1.44 (1.39-1.49) | 1.32 (1.27-1.38) | 1.33 (1.28-1.39) | 97 |
| 24→25 | 1.23 (1.20-1.27) | 1.32 (1.28-1.36) | 1.36 (1.30-1.41) | 1.43 (1.38-1.48) | 1.24 (1.20-1.29) | 1.34 (1.28-1.40) | 97 |
| 25→26 | 1.23 (1.19-1.27) | 1.30 (1.26-1.34) | 1.38 (1.32-1.44) | 1.47 (1.41-1.53) | 1.28 (1.22-1.33) | 1.35 (1.29-1.42) | 96 |
| 26→27 | 1.21 (1.18-1.24) | 1.29 (1.25-1.33) | 1.39 (1.33-1.45) | 1.44 (1.38-1.49) | 1.29 (1.23-1.36) | 1.36 (1.29-1.43) | 96 |
| 27→28 | 1.22 (1.18-1.26) | 1.31 (1.27-1.36) | 1.43 (1.36-1.49) | 1.50 (1.43-1.58) | 1.25 (1.20-1.30) | 1.33 (1.28-1.38) | 96 |
| 28→29 | 1.23 (1.19-1.27) | 1.25 (1.22-1.28) | 1.43 (1.36-1.50) | 1.47 (1.40-1.54) | 1.28 (1.23-1.34) | 1.34 (1.28-1.40) | 96 |
| 29→30 | 1.22 (1.18-1.27) | 1.26 (1.22-1.29) | 1.46 (1.39-1.53) | 1.46 (1.40-1.53) | 1.29 (1.23-1.35) | 1.33 (1.27-1.39) | 96 |
| 30→31 | 1.19 (1.15-1.22) | 1.25 (1.22-1.29) | 1.49 (1.43-1.56) | 1.43 (1.38-1.49) | 1.36 (1.26-1.46) | 1.38 (1.31-1.45) | 96 |
| 31→32 | 1.20 (1.17-1.24) | 1.24 (1.21-1.27) | 1.48 (1.41-1.56) | 1.42 (1.36-1.47) | 1.33 (1.25-1.41) | 1.32 (1.26-1.37) | 96 |
| 32→33 | 1.18 (1.15-1.21) | 1.26 (1.22-1.29) | 1.51 (1.44-1.58) | 1.48 (1.42-1.54) | 1.32 (1.24-1.41) | 1.32 (1.27-1.38) | 94 |
| 33→34 | 1.17 (1.14-1.21) | 1.23 (1.20-1.26) | 1.56 (1.47-1.65) | 1.39 (1.34-1.44) | 1.36 (1.29-1.43) | 1.32 (1.26-1.38) | 94 |
| 34→35 | 1.17 (1.14-1.21) | 1.24 (1.21-1.28) | 1.50 (1.44-1.56) | 1.43 (1.37-1.49) | 1.29 (1.23-1.36) | 1.36 (1.29-1.42) | 94 |

WM test:

| step (factor, 95 % range of the mean) | target with tt | target without | base with tt | base without | c53 with tt | c53 without | positions |
|---|---|---|---|---|---|---|---|
| 15→16 | 1.53 (1.46-1.60) | 1.68 (1.56-1.81) | 1.46 (1.40-1.52) | 1.58 (1.49-1.67) | 1.38 (1.32-1.43) | 1.37 (1.32-1.41) | 100 |
| 16→17 | 1.67 (1.54-1.82) | 1.85 (1.68-2.03) | 1.42 (1.37-1.48) | 1.49 (1.43-1.56) | 1.37 (1.32-1.43) | 1.37 (1.32-1.42) | 100 |
| 17→18 | 1.49 (1.41-1.59) | 1.78 (1.66-1.90) | 1.44 (1.38-1.49) | 1.51 (1.44-1.59) | 1.34 (1.28-1.40) | 1.38 (1.33-1.44) | 100 |
| 18→19 | 1.45 (1.37-1.52) | 1.70 (1.55-1.87) | 1.39 (1.34-1.44) | 1.49 (1.42-1.56) | 1.32 (1.27-1.38) | 1.41 (1.35-1.46) | 100 |
| 19→20 | 1.37 (1.31-1.43) | 1.53 (1.44-1.62) | 1.37 (1.32-1.42) | 1.41 (1.36-1.46) | 1.33 (1.27-1.38) | 1.36 (1.31-1.42) | 100 |
| 20→21 | 1.36 (1.29-1.42) | 1.45 (1.38-1.52) | 1.35 (1.31-1.40) | 1.41 (1.36-1.47) | 1.28 (1.24-1.33) | 1.30 (1.26-1.34) | 100 |
| 21→22 | 1.31 (1.26-1.37) | 1.45 (1.36-1.55) | 1.35 (1.30-1.40) | 1.47 (1.39-1.55) | 1.30 (1.25-1.36) | 1.34 (1.29-1.38) | 100 |
| 22→23 | 1.28 (1.23-1.33) | 1.45 (1.35-1.55) | 1.38 (1.33-1.43) | 1.47 (1.40-1.55) | 1.26 (1.22-1.30) | 1.31 (1.26-1.36) | 100 |
| 23→24 | 1.26 (1.22-1.31) | 1.37 (1.30-1.44) | 1.38 (1.32-1.45) | 1.45 (1.39-1.51) | 1.30 (1.25-1.36) | 1.35 (1.29-1.42) | 100 |
| 24→25 | 1.24 (1.19-1.28) | 1.36 (1.30-1.42) | 1.38 (1.32-1.44) | 1.54 (1.47-1.61) | 1.26 (1.22-1.31) | 1.33 (1.27-1.39) | 100 |
| 25→26 | 1.20 (1.16-1.24) | 1.37 (1.29-1.45) | 1.38 (1.32-1.43) | 1.43 (1.37-1.49) | 1.23 (1.19-1.27) | 1.28 (1.24-1.32) | 99 |
| 26→27 | 1.21 (1.17-1.24) | 1.30 (1.24-1.36) | 1.40 (1.34-1.45) | 1.44 (1.39-1.50) | 1.27 (1.22-1.32) | 1.29 (1.25-1.33) | 99 |
| 27→28 | 1.22 (1.18-1.26) | 1.24 (1.20-1.28) | 1.37 (1.31-1.44) | 1.43 (1.38-1.48) | 1.22 (1.18-1.27) | 1.35 (1.29-1.42) | 99 |
| 28→29 | 1.23 (1.18-1.27) | 1.25 (1.21-1.29) | 1.41 (1.36-1.48) | 1.45 (1.39-1.52) | 1.31 (1.24-1.39) | 1.31 (1.26-1.37) | 99 |
| 29→30 | 1.20 (1.15-1.25) | 1.21 (1.17-1.24) | 1.44 (1.36-1.52) | 1.43 (1.37-1.49) | 1.31 (1.24-1.37) | 1.35 (1.27-1.43) | 99 |
| 30→31 | 1.18 (1.15-1.22) | 1.23 (1.20-1.27) | 1.44 (1.37-1.51) | 1.42 (1.36-1.49) | 1.29 (1.22-1.36) | 1.32 (1.26-1.38) | 99 |
| 31→32 | 1.18 (1.13-1.24) | 1.23 (1.19-1.27) | 1.50 (1.43-1.57) | 1.44 (1.38-1.50) | 1.25 (1.20-1.30) | 1.35 (1.28-1.41) | 99 |
| 32→33 | 1.16 (1.13-1.19) | 1.23 (1.20-1.27) | 1.46 (1.40-1.51) | 1.43 (1.37-1.49) | 1.24 (1.20-1.28) | 1.40 (1.31-1.49) | 98 |
| 33→34 | 1.18 (1.15-1.22) | 1.23 (1.19-1.27) | 1.40 (1.34-1.45) | 1.46 (1.37-1.56) | 1.30 (1.24-1.36) | 1.31 (1.26-1.36) | 98 |
| 34→35 | 1.17 (1.14-1.20) | 1.19 (1.16-1.22) | 1.48 (1.37-1.60) | 1.42 (1.35-1.50) | 1.28 (1.22-1.34) | 1.35 (1.28-1.41) | 96 |

- **Target.** With and without tt cutoffs the factor falls steadily with the depth: without them from about 1.6-1.8
  at depth 16 to 1.19-1.25 at depth 35, with them about 0.02-0.10 lower, down to 1.17.
- **Qapla base.** Up to about depth 20 at the target's level. From there on it no longer falls: 1.35-1.55 with tt
  cutoffs, 1.39-1.54 without. From about depth 29 on "with" and "without" are the same - there the cutoffs no longer
  slow the growth at all.
- **Qapla c53.** Lower than the base, close to the target up to about depth 28, then 1.22-1.36 with and 1.28-1.40
  without tt cutoffs, without a fall.
- **The difference already exists without tt cutoffs.** Without them the target falls to about 1.2, Qapla stays at
  about 1.4. The tt cutoffs widen the gap (the target gains more from them up to depth 28, the base nothing beyond
  29), they do not create it.
- Both position sets show the same picture, so it is not an accident of the selection.

## What was measured about the table itself

The shares below are counted over all iterations of a search and summed over the positions before dividing (not the
fixed per step form of the tables above): they show the picture of the whole search, dominated by its last iterations
and by expensive positions. Two runs counted the same way on the same positions can be compared with each other.

- **Share of tt cutoffs.** Per node, Qapla's tt cutoffs are rarer in the upper part of the tree: share of the nodes
  at ply 1-4 / 5-8 / 9-12 ending with a tt cutoff, target 18 / 13 / 9 %, c53 15 / 9-10 / 7 %; deeper in the tree it
  is the other way round (target 4-5 %, c53 6-7 %). The share hardly changes from one iteration to the next in either
  engine.
- **Outcome of the probes in non-PV nodes** (depth 28-29, share of the probes): no entry at all / only a static eval
  (stored by the target only) / search value too shallow / deep enough but the bound does not cut / cut.

  | plies | target | c53 |
  |---|---|---|
  | 1-4 | 14 / 25 / 34 / 10 / 18 % | 61 / - / 24 / 3 / 13 % |
  | 5-8 | 30 / 24 / 25 / 9 / 12 % | 76 / - / 13 / 2 / 9 % |
  | 9-12 | 41 / 22 / 22 / 7 / 8 % | 81 / - / 10 / 1 / 7 % |
  | 13-16 | 47 / 21 / 20 / 5 / 6 % | 83 / - / 10 / 1 / 7 % |

  Near the root the target has no entry at all for 14 % of its probes, Qapla for 61 %; a quarter of the target's
  probes there find a position it entered before and ended before its move loop.
- **Size of the table.** Hash 1024 instead of 32: no change of the growth (paired factor against c53 1.008,
  0.992-1.025). Nothing that depends on the size of the table limits it. The share of probes without any entry hardly
  changes either (c53, all iterations up to depth 25, by remaining depth):

  | remaining depth | no entry, Hash 32 | no entry, Hash 1024 | cut, 32 -> 1024 |
  |---|---|---|---|
  | 2 | 88.7 % | 88.4 % | 7.9 -> 8.1 % |
  | 4 | 67.8 % | 67.4 % | 5.7 -> 5.7 % |
  | 8 | 60.5 % | 59.6 % | 4.0 -> 4.0 % |
  | 12 | 53.2 % | 51.4 % | 3.9 -> 3.9 % |
  | 16 | 42.7 % | 40.7 % | 4.3 -> 4.2 % |
  | 20 | 28.9 % | 27.0 % | 4.6 -> 4.4 % |

  A table 32 times larger finds an entry in at most 2 % more of the probes: Qapla's missing entries are not entries
  that were stored and pushed out again.
- **Number of probes by remaining depth** (depth 24, non-PV nodes, summed over the positions): the target probes 18
  times as often at remaining depth 12 (2.9 M against 0.16 M) and 57 times as often at remaining depth 20 (256 k against
  4.5 k), at remaining depth 2 slightly less (23 M against 28 M). Its tree holds many more nodes at large remaining
  depth.
- **What is stored, checked in the code.** Both engines store the depth after the internal iterative reduction; in
  Qapla neither the singular extension search (excluded move) nor the null move verification stores under the node's
  own position. The target stores a static eval entry for every node it enters; Qapla stores only after a search of
  the move loop, nothing for a node that ends before it (tt cutoff, reverse futility, null move, ProbCut).
- **More visits of the same positions through the aspiration window** (c79 / c81: minimum window 5 / 2 cp, 1.7 / 2.7
  aspiration fails per iteration as the target's 2.5): cut nodes at large depth need fewer later moves (level 24: 5.4
  -> 3.0 / 2.4, target 1.25), the growth does not change (paired 0.999 and 1.012).
- **Replacement.** An entry with a move no longer replacing a deeper one, and the target's rule for an entry of the
  same position (kept unless the new one is exact, at most 3 plies shallower, or the old one from a former search):
  no change (1.007, 0.989-1.025).
- **Cutoff condition.** Fail-low entries accepted from one ply shallower: fewer nodes, same growth. The target's
  condition is not looser than Qapla's (for fail highs it is stricter).

## What a tt hit brings, per node

20 WM positions, one search each to depth 35 (target, Qapla base, Qapla c53), counted over the whole search. Every
share is a share of **all** nodes at that remaining depth (Qapla: depth + 1, the target's depth), computed per
position and averaged with every position weighing the same; the second table of each engine gives the smallest and
the largest value among the 20 positions. Categories: no hit (no entry at all); tt cutoff; the tt move was the
node's best move; hit, and the node ended before its move loop (reverse futility, null move, ProbCut, ...); hit, the
tt move was not the best; hit without a tt move. Rows end where the positions have fewer than 20 nodes.

Target:

| remaining depth | positions | no hit | tt cutoff | tt move was the best move | Treffer. Knoten endete vor der Zugschleife | Treffer. TT-Zug nicht der beste | hit without tt move |
|---|---|---|---|---|---|---|---|
| 1 | 20 | 70.4 % | 4.3 % | 3.7 % | 17.0 % | 0.6 % | 4.0 % |
| 2 | 20 | 55.5 % | 5.7 % | 5.8 % | 20.4 % | 1.6 % | 11.0 % |
| 3 | 20 | 52.8 % | 5.8 % | 6.2 % | 20.2 % | 1.6 % | 13.3 % |
| 4 | 20 | 50.2 % | 5.9 % | 6.7 % | 20.8 % | 1.6 % | 14.8 % |
| 5 | 20 | 48.7 % | 6.8 % | 6.7 % | 21.1 % | 1.5 % | 15.3 % |
| 6 | 20 | 46.8 % | 6.6 % | 6.7 % | 22.7 % | 1.6 % | 15.6 % |
| 7 | 20 | 44.1 % | 6.5 % | 7.4 % | 24.1 % | 1.8 % | 16.1 % |
| 8 | 20 | 41.0 % | 6.3 % | 7.9 % | 25.3 % | 2.2 % | 17.3 % |
| 9 | 20 | 38.6 % | 6.2 % | 8.5 % | 26.9 % | 2.5 % | 17.2 % |
| 10 | 20 | 36.5 % | 6.1 % | 9.2 % | 28.5 % | 2.8 % | 17.0 % |
| 11 | 20 | 34.8 % | 5.9 % | 9.7 % | 30.2 % | 3.0 % | 16.4 % |
| 12 | 20 | 33.1 % | 5.7 % | 10.2 % | 31.7 % | 3.2 % | 16.1 % |
| 13 | 20 | 31.7 % | 5.7 % | 10.7 % | 33.0 % | 3.3 % | 15.6 % |
| 14 | 20 | 30.6 % | 5.7 % | 11.1 % | 34.1 % | 3.4 % | 15.0 % |
| 15 | 20 | 29.5 % | 5.7 % | 11.7 % | 35.3 % | 3.5 % | 14.3 % |
| 16 | 20 | 28.4 % | 5.6 % | 12.3 % | 36.2 % | 3.6 % | 13.9 % |
| 17 | 20 | 26.9 % | 5.6 % | 13.1 % | 37.3 % | 3.7 % | 13.4 % |
| 18 | 20 | 25.3 % | 5.6 % | 13.7 % | 38.4 % | 3.8 % | 13.2 % |
| 19 | 20 | 23.8 % | 5.6 % | 14.6 % | 39.2 % | 3.9 % | 12.8 % |
| 20 | 20 | 22.3 % | 5.5 % | 15.6 % | 39.7 % | 4.0 % | 12.9 % |
| 21 | 20 | 20.9 % | 5.3 % | 16.8 % | 40.2 % | 4.1 % | 12.6 % |
| 22 | 20 | 19.4 % | 5.3 % | 18.1 % | 40.3 % | 4.3 % | 12.5 % |
| 23 | 20 | 18.2 % | 5.2 % | 19.5 % | 40.0 % | 4.5 % | 12.7 % |
| 24 | 20 | 16.8 % | 5.0 % | 21.0 % | 39.8 % | 4.8 % | 12.6 % |
| 25 | 20 | 15.5 % | 5.1 % | 22.6 % | 38.7 % | 5.1 % | 13.0 % |
| 26 | 20 | 14.4 % | 5.0 % | 24.7 % | 37.7 % | 5.4 % | 12.8 % |
| 27 | 20 | 13.7 % | 4.7 % | 26.1 % | 36.8 % | 5.6 % | 13.1 % |
| 28 | 20 | 12.6 % | 4.6 % | 28.2 % | 35.2 % | 6.2 % | 13.2 % |
| 29 | 20 | 11.6 % | 4.4 % | 30.1 % | 33.6 % | 6.7 % | 13.6 % |
| 30 | 20 | 10.7 % | 4.4 % | 32.7 % | 31.3 % | 7.1 % | 13.9 % |
| 31 | 20 | 8.9 % | 3.1 % | 38.3 % | 26.5 % | 9.0 % | 14.3 % |

| remaining depth | no hit min-max | tt cutoff min-max | tt move best min-max | ended before loop min-max |
|---|---|---|---|---|
| 1 | 56.0-77.8 % | 2.3-8.3 % | 2.0-6.0 % | 13.9-23.0 % |
| 2 | 38.0-65.1 % | 2.7-11.4 % | 3.7-8.8 % | 17.1-25.0 % |
| 3 | 36.2-62.7 % | 2.7-11.2 % | 4.0-9.6 % | 16.6-25.4 % |
| 4 | 34.0-59.7 % | 2.7-11.4 % | 4.4-10.3 % | 16.5-25.5 % |
| 5 | 32.5-58.7 % | 3.0-13.3 % | 4.3-10.2 % | 16.6-26.8 % |
| 6 | 29.6-57.9 % | 2.9-13.0 % | 4.5-8.7 % | 18.0-31.8 % |
| 7 | 25.9-56.5 % | 2.9-12.6 % | 5.1-10.4 % | 18.7-34.9 % |
| 8 | 22.1-54.9 % | 2.8-12.2 % | 5.5-11.4 % | 18.9-37.0 % |
| 9 | 19.7-54.1 % | 2.8-11.7 % | 5.9-12.3 % | 19.5-39.7 % |
| 10 | 18.1-53.3 % | 2.8-10.7 % | 6.1-13.7 % | 20.2-42.9 % |
| 11 | 17.1-52.7 % | 2.8-9.9 % | 6.3-14.6 % | 21.1-46.2 % |
| 12 | 15.5-52.1 % | 2.8-9.2 % | 6.5-15.7 % | 21.7-49.3 % |
| 13 | 14.0-51.6 % | 2.8-9.1 % | 6.8-16.4 % | 22.0-53.1 % |
| 14 | 11.4-51.5 % | 2.7-9.3 % | 7.1-17.0 % | 22.3-55.6 % |
| 15 | 9.7-51.5 % | 2.7-9.7 % | 7.5-18.7 % | 22.6-58.6 % |
| 16 | 7.8-51.0 % | 2.7-9.5 % | 7.9-19.8 % | 23.1-61.0 % |
| 17 | 5.8-50.1 % | 2.7-10.0 % | 8.4-20.8 % | 23.9-62.9 % |
| 18 | 3.8-48.6 % | 2.8-9.7 % | 8.4-22.0 % | 24.5-65.8 % |
| 19 | 2.1-47.2 % | 2.9-10.2 % | 8.9-23.5 % | 24.5-66.1 % |
| 20 | 1.8-45.2 % | 2.8-9.7 % | 9.2-25.8 % | 24.8-67.3 % |
| 21 | 1.3-43.0 % | 3.0-8.1 % | 10.0-27.1 % | 25.3-66.4 % |
| 22 | 0.7-40.4 % | 2.9-8.2 % | 11.0-30.2 % | 25.8-65.9 % |
| 23 | 0.3-38.3 % | 2.6-7.6 % | 13.1-31.0 % | 26.0-63.3 % |
| 24 | 0.5-36.7 % | 2.7-7.3 % | 14.4-34.4 % | 26.6-60.0 % |
| 25 | 0.2-34.8 % | 2.4-7.8 % | 15.0-35.3 % | 27.2-56.0 % |
| 26 | 0.0-32.7 % | 2.8-9.4 % | 15.7-41.8 % | 26.7-55.0 % |
| 27 | 0.6-30.5 % | 2.7-7.8 % | 16.9-38.9 % | 26.3-52.0 % |
| 28 | 0.0-28.3 % | 2.5-7.2 % | 17.9-47.1 % | 26.4-50.0 % |
| 29 | 0.0-26.5 % | 2.3-8.6 % | 19.1-46.5 % | 24.4-48.4 % |
| 30 | 0.0-25.0 % | 0.6-9.3 % | 20.5-62.8 % | 14.7-45.3 % |
| 31 | 0.0-20.9 % | 0.0-6.3 % | 25.1-71.2 % | 6.3-37.7 % |

Qapla base:

| remaining depth | positions | no hit | tt cutoff | tt move was the best move | Treffer. Knoten endete vor der Zugschleife | Treffer. TT-Zug nicht der beste | hit without tt move |
|---|---|---|---|---|---|---|---|
| 1 | 20 | 95.6 % | 3.6 % | 0.2 % | 0.1 % | 0.1 % | 0.4 % |
| 2 | 20 | 91.5 % | 5.5 % | 1.4 % | 0.1 % | 0.3 % | 1.2 % |
| 3 | 20 | 84.6 % | 4.4 % | 4.4 % | 0.2 % | 0.6 % | 5.9 % |
| 4 | 20 | 81.2 % | 4.9 % | 6.9 % | 0.4 % | 1.3 % | 5.3 % |
| 5 | 20 | 76.7 % | 4.2 % | 8.6 % | 0.6 % | 1.3 % | 8.6 % |
| 6 | 20 | 76.6 % | 2.8 % | 9.2 % | 0.7 % | 1.6 % | 9.0 % |
| 7 | 20 | 75.8 % | 2.6 % | 10.1 % | 0.8 % | 1.5 % | 9.1 % |
| 8 | 20 | 74.4 % | 2.5 % | 10.9 % | 1.0 % | 1.5 % | 9.6 % |
| 9 | 20 | 72.7 % | 2.5 % | 11.8 % | 1.1 % | 1.7 % | 10.2 % |
| 10 | 20 | 71.6 % | 2.4 % | 12.6 % | 1.3 % | 1.7 % | 10.3 % |
| 11 | 20 | 69.5 % | 2.4 % | 13.8 % | 1.6 % | 1.8 % | 10.9 % |
| 12 | 20 | 67.8 % | 2.3 % | 14.7 % | 1.8 % | 1.9 % | 11.5 % |
| 13 | 20 | 66.1 % | 2.3 % | 15.7 % | 2.0 % | 2.0 % | 12.0 % |
| 14 | 20 | 64.9 % | 2.3 % | 16.3 % | 2.3 % | 2.0 % | 12.2 % |
| 15 | 20 | 63.4 % | 2.3 % | 17.1 % | 2.5 % | 2.1 % | 12.7 % |
| 16 | 20 | 62.1 % | 2.3 % | 17.9 % | 2.6 % | 2.1 % | 12.9 % |
| 17 | 20 | 61.2 % | 2.3 % | 18.4 % | 2.9 % | 2.2 % | 13.1 % |
| 18 | 20 | 60.4 % | 2.2 % | 18.8 % | 3.1 % | 2.2 % | 13.3 % |
| 19 | 20 | 59.6 % | 2.2 % | 19.2 % | 3.4 % | 2.2 % | 13.4 % |
| 20 | 20 | 59.2 % | 2.1 % | 19.3 % | 3.6 % | 2.3 % | 13.5 % |
| 21 | 20 | 59.0 % | 2.1 % | 19.3 % | 3.9 % | 2.3 % | 13.3 % |
| 22 | 20 | 59.3 % | 2.0 % | 19.0 % | 4.3 % | 2.3 % | 13.1 % |
| 23 | 20 | 59.0 % | 1.9 % | 19.0 % | 4.5 % | 2.4 % | 13.1 % |
| 24 | 20 | 59.1 % | 1.8 % | 19.1 % | 4.7 % | 2.5 % | 12.8 % |
| 25 | 20 | 59.8 % | 1.8 % | 18.3 % | 4.9 % | 2.5 % | 12.8 % |
| 26 | 20 | 60.1 % | 1.6 % | 18.0 % | 5.3 % | 2.4 % | 12.5 % |
| 27 | 20 | 60.8 % | 1.5 % | 17.2 % | 5.9 % | 2.6 % | 12.1 % |
| 28 | 20 | 62.5 % | 1.2 % | 16.4 % | 6.0 % | 2.3 % | 11.6 % |
| 29 | 20 | 63.3 % | 1.2 % | 15.4 % | 7.5 % | 2.2 % | 10.4 % |
| 30 | 20 | 65.8 % | 0.5 % | 13.8 % | 6.4 % | 2.6 % | 10.8 % |
| 31 | 20 | 66.4 % | 0.5 % | 13.2 % | 9.5 % | 1.9 % | 8.4 % |

| remaining depth | no hit min-max | tt cutoff min-max | tt move best min-max | ended before loop min-max |
|---|---|---|---|---|
| 1 | 93.2-97.1 % | 2.4-6.0 % | 0.1-0.4 % | 0.0-0.1 % |
| 2 | 88.4-93.5 % | 3.8-8.4 % | 1.2-1.7 % | 0.0-0.1 % |
| 3 | 80.2-87.7 % | 3.0-7.3 % | 3.4-5.3 % | 0.1-0.4 % |
| 4 | 76.3-84.8 % | 3.4-7.8 % | 5.8-8.4 % | 0.1-0.6 % |
| 5 | 71.7-81.3 % | 2.8-6.8 % | 7.0-10.2 % | 0.2-0.9 % |
| 6 | 71.3-81.6 % | 1.7-4.9 % | 7.5-10.8 % | 0.2-1.2 % |
| 7 | 70.8-80.6 % | 1.7-4.5 % | 8.3-11.6 % | 0.3-1.4 % |
| 8 | 70.2-79.4 % | 1.6-4.2 % | 9.0-12.9 % | 0.3-1.6 % |
| 9 | 68.3-77.8 % | 1.6-4.1 % | 9.6-13.7 % | 0.4-1.8 % |
| 10 | 66.7-77.4 % | 1.6-3.9 % | 10.0-14.8 % | 0.4-2.1 % |
| 11 | 64.2-75.6 % | 1.6-3.9 % | 11.1-16.1 % | 0.5-2.6 % |
| 12 | 62.1-74.3 % | 1.6-3.8 % | 11.7-17.2 % | 0.5-3.2 % |
| 13 | 59.8-72.9 % | 1.6-3.7 % | 12.5-18.1 % | 0.6-3.8 % |
| 14 | 57.6-72.3 % | 1.6-3.7 % | 12.9-19.0 % | 0.7-4.3 % |
| 15 | 55.1-70.5 % | 1.6-3.5 % | 13.7-20.0 % | 0.7-4.7 % |
| 16 | 52.5-69.7 % | 1.6-3.6 % | 14.1-21.6 % | 0.8-5.3 % |
| 17 | 50.7-68.5 % | 1.6-3.2 % | 13.9-22.4 % | 0.9-6.0 % |
| 18 | 48.8-68.3 % | 1.5-3.3 % | 13.4-23.2 % | 0.9-6.3 % |
| 19 | 46.7-67.1 % | 1.5-3.6 % | 14.3-24.3 % | 0.9-6.8 % |
| 20 | 44.9-67.3 % | 1.4-3.3 % | 13.6-25.1 % | 1.0-7.4 % |
| 21 | 43.7-68.4 % | 1.3-3.4 % | 13.4-25.7 % | 1.0-7.7 % |
| 22 | 41.9-69.1 % | 1.2-3.3 % | 13.9-26.3 % | 1.0-10.2 % |
| 23 | 40.5-69.0 % | 1.1-3.3 % | 13.2-27.5 % | 0.9-12.3 % |
| 24 | 40.8-69.0 % | 1.0-3.8 % | 12.3-27.9 % | 1.1-13.4 % |
| 25 | 41.5-72.3 % | 0.8-4.7 % | 14.1-26.7 % | 1.2-14.1 % |
| 26 | 41.2-73.9 % | 0.4-3.4 % | 12.2-26.2 % | 1.2-16.3 % |
| 27 | 44.9-76.3 % | 0.2-5.1 % | 10.1-23.5 % | 1.7-22.6 % |
| 28 | 43.7-77.2 % | 0.2-5.4 % | 10.1-22.5 % | 1.4-17.4 % |
| 29 | 41.0-80.1 % | 0.1-3.7 % | 7.3-22.1 % | 2.6-26.0 % |
| 30 | 45.0-77.6 % | 0.0-2.6 % | 6.5-26.7 % | 2.7-25.4 % |
| 31 | 37.2-82.5 % | 0.0-3.3 % | 4.6-24.6 % | 2.3-22.6 % |

Qapla c53:

| remaining depth | positions | no hit | tt cutoff | tt move was the best move | Treffer. Knoten endete vor der Zugschleife | Treffer. TT-Zug nicht der beste | hit without tt move |
|---|---|---|---|---|---|---|---|
| 1 | 20 | 89.7 % | 8.0 % | 0.5 % | 0.2 % | 0.3 % | 1.2 % |
| 2 | 20 | 91.7 % | 5.4 % | 1.5 % | 0.2 % | 0.4 % | 0.9 % |
| 3 | 20 | 76.2 % | 4.0 % | 5.2 % | 3.3 % | 1.2 % | 10.2 % |
| 4 | 20 | 73.6 % | 4.7 % | 6.8 % | 3.4 % | 1.8 % | 9.7 % |
| 5 | 20 | 72.5 % | 4.7 % | 7.0 % | 3.0 % | 1.7 % | 11.0 % |
| 6 | 20 | 72.5 % | 3.1 % | 7.8 % | 2.8 % | 1.9 % | 11.8 % |
| 7 | 20 | 70.7 % | 3.0 % | 8.9 % | 2.8 % | 2.1 % | 12.6 % |
| 8 | 20 | 69.2 % | 3.0 % | 9.8 % | 2.8 % | 2.2 % | 13.0 % |
| 9 | 20 | 67.7 % | 3.0 % | 10.7 % | 2.9 % | 2.4 % | 13.3 % |
| 10 | 20 | 66.8 % | 3.0 % | 11.3 % | 3.0 % | 2.6 % | 13.4 % |
| 11 | 20 | 64.3 % | 3.1 % | 12.6 % | 3.1 % | 2.8 % | 14.2 % |
| 12 | 20 | 62.7 % | 3.1 % | 13.4 % | 3.3 % | 3.0 % | 14.4 % |
| 13 | 20 | 61.1 % | 3.1 % | 14.2 % | 3.6 % | 3.2 % | 14.8 % |
| 14 | 20 | 59.5 % | 3.3 % | 14.9 % | 3.9 % | 3.4 % | 15.1 % |
| 15 | 20 | 57.6 % | 3.4 % | 16.0 % | 4.1 % | 3.5 % | 15.4 % |
| 16 | 20 | 55.7 % | 3.5 % | 16.9 % | 4.5 % | 3.7 % | 15.7 % |
| 17 | 20 | 54.1 % | 3.6 % | 17.7 % | 4.9 % | 3.8 % | 15.8 % |
| 18 | 20 | 53.2 % | 3.5 % | 18.1 % | 5.2 % | 4.1 % | 15.9 % |
| 19 | 20 | 51.7 % | 3.6 % | 18.8 % | 5.7 % | 4.1 % | 16.0 % |
| 20 | 20 | 49.7 % | 3.6 % | 19.9 % | 6.4 % | 4.5 % | 15.9 % |
| 21 | 20 | 48.1 % | 3.8 % | 20.4 % | 7.0 % | 4.6 % | 16.1 % |
| 22 | 20 | 45.2 % | 4.0 % | 21.2 % | 7.7 % | 4.9 % | 17.0 % |
| 23 | 20 | 44.4 % | 4.0 % | 22.3 % | 8.5 % | 4.8 % | 15.9 % |
| 24 | 20 | 40.3 % | 4.4 % | 23.1 % | 9.4 % | 5.3 % | 17.4 % |
| 25 | 20 | 34.2 % | 4.9 % | 26.0 % | 10.7 % | 5.7 % | 18.5 % |
| 26 | 20 | 33.7 % | 4.4 % | 26.6 % | 11.2 % | 5.8 % | 18.4 % |
| 27 | 20 | 32.5 % | 4.5 % | 26.4 % | 12.4 % | 5.7 % | 18.5 % |
| 28 | 20 | 30.4 % | 4.6 % | 27.3 % | 13.3 % | 5.6 % | 18.9 % |
| 29 | 20 | 29.8 % | 4.2 % | 27.3 % | 14.9 % | 5.8 % | 18.0 % |
| 30 | 20 | 28.4 % | 3.5 % | 28.9 % | 15.8 % | 6.3 % | 17.1 % |
| 31 | 20 | 37.8 % | 4.3 % | 24.5 % | 20.0 % | 4.0 % | 9.4 % |

| remaining depth | no hit min-max | tt cutoff min-max | tt move best min-max | ended before loop min-max |
|---|---|---|---|---|
| 1 | 86.5-92.0 % | 6.0-10.5 % | 0.3-0.9 % | 0.1-0.5 % |
| 2 | 88.9-94.0 % | 3.5-8.2 % | 1.2-2.3 % | 0.1-0.3 % |
| 3 | 70.2-81.1 % | 2.8-6.4 % | 4.2-7.2 % | 2.0-5.2 % |
| 4 | 67.8-78.4 % | 3.0-7.9 % | 5.2-8.6 % | 2.1-5.5 % |
| 5 | 66.9-77.6 % | 3.0-7.7 % | 5.4-9.4 % | 2.0-4.9 % |
| 6 | 65.6-78.8 % | 2.1-5.6 % | 5.7-10.3 % | 1.8-4.7 % |
| 7 | 63.9-77.8 % | 2.0-5.1 % | 6.4-11.7 % | 1.7-4.6 % |
| 8 | 61.7-76.8 % | 1.9-5.1 % | 6.7-12.9 % | 1.6-4.6 % |
| 9 | 60.1-75.6 % | 2.0-4.8 % | 7.3-13.7 % | 1.7-4.7 % |
| 10 | 58.6-75.6 % | 1.9-4.5 % | 8.1-15.1 % | 1.7-4.9 % |
| 11 | 56.0-73.3 % | 2.0-4.5 % | 9.4-16.5 % | 1.6-5.0 % |
| 12 | 52.8-71.5 % | 1.9-4.4 % | 10.4-18.0 % | 1.8-5.5 % |
| 13 | 51.3-70.9 % | 1.8-4.7 % | 10.5-19.0 % | 1.9-5.6 % |
| 14 | 49.6-69.3 % | 1.8-5.3 % | 11.2-19.2 % | 2.0-6.0 % |
| 15 | 48.6-66.2 % | 1.9-5.7 % | 12.2-20.4 % | 2.0-6.6 % |
| 16 | 46.7-64.3 % | 2.1-6.2 % | 13.0-21.7 % | 2.2-7.1 % |
| 17 | 44.9-63.2 % | 1.9-6.9 % | 13.8-22.0 % | 2.4-7.8 % |
| 18 | 42.1-65.2 % | 2.3-6.4 % | 13.9-21.6 % | 2.4-8.4 % |
| 19 | 41.2-59.3 % | 2.0-7.3 % | 14.5-23.4 % | 3.2-9.4 % |
| 20 | 39.5-60.2 % | 2.0-7.9 % | 15.6-25.5 % | 3.3-11.5 % |
| 21 | 36.2-60.6 % | 2.4-7.4 % | 16.1-26.1 % | 4.0-11.4 % |
| 22 | 33.9-54.8 % | 2.1-8.6 % | 14.8-27.6 % | 4.5-12.9 % |
| 23 | 32.5-57.1 % | 2.2-7.6 % | 14.3-29.4 % | 4.7-19.1 % |
| 24 | 26.7-56.4 % | 2.1-9.5 % | 15.1-27.3 % | 5.1-15.7 % |
| 25 | 25.2-41.7 % | 2.0-9.6 % | 20.0-30.7 % | 6.6-17.7 % |
| 26 | 25.4-41.5 % | 1.7-7.9 % | 18.1-35.2 % | 6.8-21.0 % |
| 27 | 20.5-44.6 % | 1.7-9.0 % | 18.5-33.5 % | 7.0-19.5 % |
| 28 | 18.3-42.0 % | 1.3-7.6 % | 19.1-35.7 % | 7.1-21.1 % |
| 29 | 13.8-62.3 % | 0.6-9.1 % | 14.4-37.6 % | 7.8-28.6 % |
| 30 | 9.8-55.3 % | 0.0-9.3 % | 15.9-40.6 % | 5.3-31.0 % |
| 31 | 7.2-75.9 % | 0.0-13.6 % | 13.3-40.9 % | 4.8-40.1 % |

- **Tt cutoffs per node.** Target 4.4-6.8 % at every remaining depth. Qapla base 3.6-5.5 % up to remaining depth 5,
  then 2.1-2.5 % and from remaining depth 24 on falling to 0.5 %; c53 3-5 %.
- **No hit.** Target falls steadily to 9-11 %. The base falls to 59 % at remaining depth 20 and rises again to 66 %
  above; c53 falls to 28-30 %.
- **Tt move best.** At middle remaining depth Qapla's tt move is the best move more often than the target's (base 18-19
  % against 12-16 % at 16-20); from remaining depth 24 on the base falls back (14 % at 30 against 33 %).
- **Hit before an early end of the node.** Target 17-40 % of all nodes, Qapla base 0.1-10 %: these are the
  target's placeholder entries, which Qapla does not store. They bring no cutoff and no move.
- At large remaining depth the base's table gets weaker (fewer hits, almost no cutoffs, the tt move less often best),
  which fits the measurement that its tt cutoffs no longer slow the growth from depth 29 on.
- **c53 against the target at large remaining depth (24-30):** tt cutoffs about equal (4.4-4.6 % against 4.4-5.0 %,
  3.5 % at 30), the tt move about equally often the best (23-29 % against 21-33 %). The clear difference is "no
  hit": 28-40 % of c53's nodes against 11-17 % of the target's. At small and middle remaining depth (6-20) c53 has
  fewer cutoffs (3.0-3.6 % against 5.5-6.6 %).

**Where the target's useful hits come from** (20 WM positions to depth 28; useful = cutoff or tt move best): 65-92 %
from lower bound entries of the main search, 7-19 % upper bound, up to 15 % quiescence results near the horizon,
0 % from placeholder and stand pat entries (they hold neither a search value nor a move).

## Only the deep iterations (28 and up)

The cumulative counters are printed after every iteration, so a table can be restricted to the nodes of the
iterations from 28 on: state after the last iteration minus state after iteration 27 (`tthit-window.py`). Remaining
depth 2 then only counts nodes of deep searches, not of the shallow iterations at the start.

Target and c53, iterations 28-35, same 20 WM positions, shares of all nodes of that remaining depth:

| remaining depth | no hit target / c53 | tt cutoff target / c53 | tt move best target / c53 | ended before move loop target / c53 |
|---|---|---|---|---|
| 1 | 69.8 / 89.9 % | 4.6 / 8.0 % | 3.8 / 0.5 % | 16.5 / 0.2 % |
| 2 | 55.8 / 92.0 % | 6.3 / 5.2 % | 5.8 / 1.5 % | 18.6 / 0.2 % |
| 4 | 49.7 / 74.4 % | 6.7 / 4.8 % | 7.0 / 6.5 % | 19.4 / 3.2 % |
| 8 | 41.5 / 70.4 % | 7.6 / 2.9 % | 8.7 / 9.4 % | 22.5 / 2.6 % |
| 12 | 35.6 / 64.0 % | 7.2 / 3.0 % | 10.9 / 12.9 % | 27.5 / 3.0 % |
| 16 | 31.7 / 57.4 % | 7.1 / 3.4 % | 12.6 / 16.3 % | 32.0 / 4.1 % |
| 20 | 23.3 / 51.6 % | 7.1 / 3.5 % | 15.3 / 19.2 % | 38.4 / 5.7 % |
| 24 | 16.2 / 41.9 % | 6.5 / 4.4 % | 20.6 / 22.9 % | 40.3 / 7.8 % |
| 28 | 11.4 / 30.4 % | 5.9 / 4.6 % | 28.8 / 27.3 % | 36.3 / 13.3 % |
| 30 | 9.6 / 28.4 % | 5.3 / 3.5 % | 34.6 / 28.9 % | 32.3 / 15.8 % |

It differs little from the table over all iterations, because with a growth of 1.2-1.4 per step most nodes belong
to the last iterations anyway. In the middle (remaining depth 6-20) the target's cutoffs rise to about 7 % against
c53's 3 %.

## Base with a table larger than its tree

Question: is the weak tt of the base at large remaining depth a property of the table or a consequence of the larger
tree, and does a table without overload make the base's tree narrower?

Run: base (`Qapla-exp6`, no options) with Hash 4096 (256 M entries) instead of 32 MB, same 20 WM positions to depth
30, compared with the base run at 32 MB. The largest tree at depth 30 has 203 M nodes, so the table is larger than
every tree. The M4 swapped during the run; that changes the time, not the node counts.

Growth per step, geometric mean, 95 % range of the mean, 20 positions:

| step | base 32 MB | base 4 GB | c53 32 MB |
|---|---|---|---|
| 19->20 | 1.385 (1.296-1.480) | 1.341 (1.236-1.456) | 1.454 (1.302-1.624) |
| 20->21 | 1.367 (1.252-1.492) | 1.370 (1.256-1.495) | 1.263 (1.197-1.333) |
| 21->22 | 1.335 (1.204-1.480) | 1.379 (1.293-1.471) | 1.291 (1.170-1.425) |
| 22->23 | 1.381 (1.287-1.482) | 1.350 (1.271-1.434) | 1.315 (1.221-1.417) |
| 23->24 | 1.335 (1.268-1.406) | 1.410 (1.294-1.536) | 1.249 (1.158-1.348) |
| 24->25 | 1.401 (1.294-1.518) | 1.383 (1.212-1.578) | 1.236 (1.147-1.332) |
| 25->26 | 1.324 (1.207-1.453) | 1.431 (1.306-1.569) | 1.151 (1.121-1.182) |
| 26->27 | 1.312 (1.211-1.421) | 1.448 (1.302-1.611) | 1.271 (1.137-1.422) |
| 27->28 | 1.332 (1.220-1.455) | 1.365 (1.234-1.509) | 1.274 (1.180-1.377) |
| 28->29 | 1.442 (1.290-1.611) | 1.414 (1.225-1.631) | 1.334 (1.193-1.491) |
| 29->30 | 1.500 (1.337-1.683) | 1.387 (1.210-1.589) | 1.280 (1.180-1.389) |

Nodes at depth 30, 4 GB against 32 MB per position: geometric mean 1.149, 95 % range of the mean 0.892-1.480;
single positions from 0.53 to 4.31.

Tt hit table, iterations 28-30 only, shares of all nodes of that remaining depth:

| remaining depth | no hit 32 MB / 4 GB / c53 | tt cutoff 32 MB / 4 GB / c53 | tt move best 32 MB / 4 GB / c53 | ended before move loop 32 MB / 4 GB / c53 |
|---|---|---|---|---|
| 1 | 95.2 / 94.0 / 89.3 % | 3.9 / 4.5 / 8.3 % | 0.3 / 0.3 / 0.6 % | 0.1 / 0.1 / 0.2 % |
| 2 | 90.9 / 88.6 / 91.4 % | 6.0 / 7.4 / 5.6 % | 1.5 / 1.8 / 1.6 % | 0.1 / 0.1 / 0.2 % |
| 4 | 80.3 / 75.4 / 73.1 % | 5.7 / 7.2 / 4.7 % | 7.0 / 8.5 / 6.9 % | 0.4 / 0.7 / 3.7 % |
| 8 | 73.3 / 66.4 / 68.5 % | 3.2 / 4.3 / 3.0 % | 11.3 / 13.7 / 9.9 % | 1.1 / 1.6 / 3.2 % |
| 12 | 66.3 / 57.0 / 60.7 % | 3.1 / 4.3 / 3.5 % | 15.3 / 19.2 / 13.9 % | 1.9 / 2.9 / 4.0 % |
| 16 | 59.7 / 45.2 / 53.2 % | 3.3 / 4.9 / 3.5 % | 18.8 / 25.0 / 17.9 % | 3.1 / 5.4 / 5.8 % |
| 20 | 52.7 / 32.1 / 36.5 % | 3.4 / 5.0 / 4.0 % | 22.3 / 31.3 / 25.5 % | 4.8 / 9.1 / 8.6 % |
| 24 | 48.7 / 17.5 / 24.4 % | 3.2 / 4.7 / 4.3 % | 24.8 / 38.8 / 31.1 % | 7.1 / 13.9 / 11.0 % |
| 26 | 41.9 / 8.4 / 22.1 % | 2.9 / 3.8 / 3.5 % | 28.6 / 47.0 / 33.8 % | 5.3 / 11.6 / 13.9 % |
| 28 | 45.8 / 1.7 / 22.7 % | 3.0 / 6.2 / 4.5 % | 26.9 / 47.8 / 27.0 % | 13.7 / 28.4 / 35.4 % |


All four runs, iterations 28-30, every remaining depth (the target has 19 positions with at least 20 nodes at
one remaining depth, the others 20):

| remaining depth | no hit target | c53 | base 32 MB | base 4 GB |
|---|---|---|---|---|
| 1 | 67.4 % | 89.3 % | 95.2 % | 94.0 % |
| 2 | 52.8 % | 91.4 % | 90.9 % | 88.6 % |
| 3 | 49.5 % | 75.6 % | 83.9 % | 79.9 % |
| 4 | 46.5 % | 73.1 % | 80.3 % | 75.4 % |
| 5 | 44.4 % | 72.2 % | 75.8 % | 69.4 % |
| 6 | 42.5 % | 71.8 % | 75.7 % | 69.2 % |
| 7 | 40.1 % | 69.9 % | 74.7 % | 68.1 % |
| 8 | 37.3 % | 68.5 % | 73.3 % | 66.4 % |
| 9 | 35.3 % | 66.6 % | 71.6 % | 64.2 % |
| 10 | 33.4 % | 65.2 % | 70.4 % | 62.8 % |
| 11 | 32.1 % | 62.3 % | 68.1 % | 59.6 % |
| 12 | 30.5 % | 60.7 % | 66.3 % | 57.0 % |
| 13 | 29.0 % | 58.9 % | 64.4 % | 54.2 % |
| 14 | 27.9 % | 57.7 % | 63.0 % | 51.7 % |
| 15 | 26.2 % | 54.7 % | 61.2 % | 48.3 % |
| 16 | 24.5 % | 53.2 % | 59.7 % | 45.2 % |
| 17 | 22.6 % | 49.0 % | 58.3 % | 42.0 % |
| 18 | 20.7 % | 47.6 % | 56.7 % | 38.7 % |
| 19 | 18.9 % | 43.8 % | 54.6 % | 35.4 % |
| 20 | 17.0 % | 36.5 % | 52.7 % | 32.1 % |
| 21 | 14.9 % | 32.1 % | 51.5 % | 28.5 % |
| 22 | 13.7 % | 31.1 % | 50.9 % | 25.8 % |
| 23 | 12.3 % | 28.7 % | 48.5 % | 21.9 % |
| 24 | 10.8 % | 24.4 % | 48.7 % | 17.5 % |
| 25 | 10.0 % | 17.0 % | 47.8 % | 14.3 % |
| 26 | 8.8 % | 22.1 % | 41.9 % | 8.4 % |
| 27 | 8.2 % | 18.0 % | 41.9 % | 1.1 % |
| 28 | 7.6 % | 22.7 % | 45.8 % | 1.7 % |
| 29 | 7.8 % | 17.6 % | 50.1 % | 0.1 % |

| remaining depth | tt cutoff target | c53 | base 32 MB | base 4 GB |
|---|---|---|---|---|
| 1 | 5.1 % | 8.3 % | 3.9 % | 4.5 % |
| 2 | 6.9 % | 5.6 % | 6.0 % | 7.4 % |
| 3 | 7.0 % | 4.1 % | 4.9 % | 6.1 % |
| 4 | 7.2 % | 4.7 % | 5.7 % | 7.2 % |
| 5 | 8.5 % | 4.6 % | 5.0 % | 6.4 % |
| 6 | 8.4 % | 3.2 % | 3.5 % | 4.8 % |
| 7 | 8.4 % | 3.1 % | 3.3 % | 4.5 % |
| 8 | 8.3 % | 3.0 % | 3.2 % | 4.3 % |
| 9 | 8.2 % | 3.1 % | 3.2 % | 4.3 % |
| 10 | 8.1 % | 3.2 % | 3.1 % | 4.2 % |
| 11 | 8.1 % | 3.3 % | 3.1 % | 4.2 % |
| 12 | 8.0 % | 3.5 % | 3.1 % | 4.3 % |
| 13 | 8.3 % | 3.3 % | 3.2 % | 4.4 % |
| 14 | 8.5 % | 3.5 % | 3.2 % | 4.5 % |
| 15 | 8.8 % | 3.7 % | 3.2 % | 4.7 % |
| 16 | 9.2 % | 3.5 % | 3.3 % | 4.9 % |
| 17 | 9.1 % | 3.6 % | 3.3 % | 4.9 % |
| 18 | 8.9 % | 3.7 % | 3.4 % | 5.0 % |
| 19 | 9.2 % | 4.0 % | 3.4 % | 5.0 % |
| 20 | 8.4 % | 4.0 % | 3.4 % | 5.0 % |
| 21 | 8.1 % | 4.5 % | 3.7 % | 5.0 % |
| 22 | 8.1 % | 4.7 % | 3.2 % | 5.0 % |
| 23 | 7.5 % | 4.1 % | 3.7 % | 4.8 % |
| 24 | 7.2 % | 4.3 % | 3.2 % | 4.7 % |
| 25 | 6.7 % | 4.0 % | 2.7 % | 3.8 % |
| 26 | 6.1 % | 3.5 % | 2.9 % | 3.8 % |
| 27 | 5.4 % | 5.6 % | 4.4 % | 4.4 % |
| 28 | 5.4 % | 4.5 % | 3.0 % | 6.2 % |
| 29 | 4.0 % | 2.4 % | 1.2 % | 5.2 % |

Facts:
- At 32 MB the base loses the entries of the topmost nodes: at remaining depth 27-29 (34-440 nodes per position,
  the nodes near the root that every iteration visits again) 42-50 % of the nodes find no hit, with 4 GB 0.1-1.7 %
  (pooled over the positions 47.8 % against 0.3 % at remaining depth 29). Between two visits of such a node lies a
  whole iteration, at depth 30 about 61 M nodes for 2 M slots, and the replacement keeps the deep entry in only
  about half of the cases. The target at 32 MB (about 3 nodes per slot at depth 30) misses 7.6-8.2 % there, c53
  (about 4 nodes per slot) 17.6-22.7 %.
- With 4 GB the base's table works as well as c53's or better: at remaining depth 20-28 "no hit" falls from 42-53 %
  to 2-32 %, cutoffs and best moves rise.
- The tree does not get narrower: the growth per step stays at 1.34-1.45, every range overlaps the one at 32 MB, and
  the node count at depth 30 is not smaller (1.149, range 0.892-1.480).
- At remaining depth 1-2 the share without a hit stays at 89-95 % with 4 GB (target 53-67 % in the same iterations);
  it does not depend on the size.
- From remaining depth 6 on all three Qapla runs cut in 3-5 % of the nodes, the target in 8-9 %.

## Replacement that keeps the depth (base, 32 MB)

Qapla's rule (`TTEntry::isNewBetterForPrimary`): a new non-pv entry with a move always replaces the primary entry,
however shallow it is; the displaced entry moves to the secondary slot, which is always replaced. Only a new entry
without a move has to be at least as deep (old depth + 2 if the old entry has a move). Option `ttExpReplace=1`
applies the depth rule to entries with a move as well; the secondary slot stays always-replace.

Run: base, Hash 32, `ttExpReplace=1`, same 20 WM positions to depth 30, iterations 28-30 for the table.

| remaining depth | no hit 32 MB / 32 MB depth rule / 4 GB | tt cutoff 32 MB / depth rule / 4 GB | tt move best 32 MB / depth rule / 4 GB |
|---|---|---|---|
| 1 | 95.2 / 95.2 / 94.0 % | 3.9 / 4.1 / 4.5 % | 0.3 / 0.2 / 0.3 % |
| 2 | 90.9 / 91.5 / 88.6 % | 6.0 / 5.7 / 7.4 % | 1.5 / 1.3 / 1.8 % |
| 4 | 80.3 / 82.1 / 75.4 % | 5.7 / 6.2 / 7.2 % | 7.0 / 5.6 / 8.5 % |
| 8 | 73.3 / 75.1 / 66.4 % | 3.2 / 4.2 / 4.3 % | 11.3 / 10.1 / 13.7 % |
| 12 | 66.3 / 63.8 / 57.0 % | 3.1 / 4.4 / 4.3 % | 15.3 / 16.5 / 19.2 % |
| 16 | 59.7 / 49.9 / 45.2 % | 3.3 / 4.8 / 4.9 % | 18.8 / 23.6 / 25.0 % |
| 20 | 52.7 / 36.7 / 32.1 % | 3.4 / 5.0 / 5.0 % | 22.3 / 29.8 / 31.3 % |
| 24 | 48.7 / 22.9 / 17.5 % | 3.2 / 5.2 / 4.7 % | 24.8 / 36.1 / 38.8 % |
| 26 | 41.9 / 12.4 / 8.4 % | 2.9 / 4.0 / 3.8 % | 28.6 / 46.6 / 47.0 % |
| 28 | 45.8 / 4.0 / 1.7 % | 3.0 / 7.8 / 6.2 % | 26.9 / 45.9 / 47.8 % |
| 29 | 50.1 / 4.5 / 0.1 % | 1.2 / 4.2 / 5.2 % | 22.6 / 39.3 / 37.9 % |

Growth per step, 20 positions, 95 % range of the mean:

| step | base 32 MB | base 32 MB depth rule | base 4 GB |
|---|---|---|---|
| 19->20 | 1.385 (1.296-1.480) | 1.458 (1.287-1.652) | 1.341 (1.236-1.456) |
| 20->21 | 1.367 (1.252-1.492) | 1.479 (1.328-1.647) | 1.370 (1.256-1.495) |
| 21->22 | 1.335 (1.204-1.480) | 1.303 (1.232-1.379) | 1.379 (1.293-1.471) |
| 22->23 | 1.381 (1.287-1.482) | 1.388 (1.265-1.522) | 1.350 (1.271-1.434) |
| 23->24 | 1.335 (1.268-1.406) | 1.306 (1.223-1.395) | 1.410 (1.294-1.536) |
| 24->25 | 1.401 (1.294-1.518) | 1.329 (1.167-1.514) | 1.383 (1.212-1.578) |
| 25->26 | 1.324 (1.207-1.453) | 1.285 (1.193-1.383) | 1.431 (1.306-1.569) |
| 26->27 | 1.312 (1.211-1.421) | 1.335 (1.236-1.443) | 1.448 (1.302-1.611) |
| 27->28 | 1.332 (1.220-1.455) | 1.258 (1.179-1.343) | 1.365 (1.234-1.509) |
| 28->29 | 1.442 (1.290-1.611) | 1.354 (1.222-1.500) | 1.414 (1.225-1.631) |
| 29->30 | 1.500 (1.337-1.683) | 1.324 (1.171-1.496) | 1.387 (1.210-1.589) |

Nodes at depth 30 against base 32 MB, paired: depth rule 0.828 (0.623-1.101), single positions 0.23-4.53; 4 GB
1.149 (0.892-1.480), single positions 0.53-4.31.

Facts:
- The depth rule keeps the deep entries at 32 MB almost as well as 4 GB: no hit at remaining depth 27-29 4.0-4.5 %
  against 42-50 %; cutoffs and best moves at remaining depth 12-29 reach the values of 4 GB.
- At remaining depth 3-8 slightly more nodes find no hit (1-2 points): the shallow entries give way.
- At remaining depth 1-2 nothing changes (91-95 % without a hit).
- The node count at depth 30 changes by a factor whose range (0.62-1.10) includes 1; 20 positions do not decide it.

## c53 against the target on 100 WM positions: displacement measured

Question: are the differences between c53 and the target in the tt hit table caused by displacement in the table?
Runs (Studio, one thread, `go depth 35`, 100 WM positions): target Hash 32 (tt hit diag build); c53 Hash 32; c53
Hash 32 with `ttExpReplace=1`; c53 Hash 512 (32 M slots, no displacement possible: c53 creates about one entry per
13 nodes). Node counts of target and c53 at 32 MB identical with the earlier runs `deep-sf35-wm` and
`exp-q-c53-wm35`. Tables: iterations 28-35, shares of all nodes of that remaining depth, every position weighs the
same, 100 positions in every row.

| remaining depth | no hit target | c53 32 MB | c53 depth rule | c53 512 MB |
|---|---|---|---|---|
| 1 | 65.6 % | 86.9 % | 86.8 % | 86.6 % |
| 2 | 52.2 % | 89.9 % | 90.1 % | 89.6 % |
| 3 | 49.7 % | 73.7 % | 74.1 % | 72.8 % |
| 4 | 47.2 % | 71.3 % | 71.7 % | 70.3 % |
| 5 | 45.6 % | 69.1 % | 69.7 % | 67.8 % |
| 6 | 43.8 % | 68.8 % | 69.3 % | 67.4 % |
| 7 | 41.4 % | 66.7 % | 67.2 % | 65.3 % |
| 8 | 38.8 % | 65.4 % | 66.0 % | 64.1 % |
| 9 | 36.8 % | 63.5 % | 64.1 % | 62.1 % |
| 10 | 35.2 % | 62.2 % | 62.7 % | 60.7 % |
| 11 | 34.0 % | 59.8 % | 60.3 % | 58.3 % |
| 12 | 32.8 % | 58.0 % | 58.4 % | 56.6 % |
| 13 | 31.8 % | 56.3 % | 56.4 % | 54.6 % |
| 14 | 31.0 % | 54.8 % | 54.8 % | 53.0 % |
| 15 | 30.0 % | 52.8 % | 52.5 % | 50.8 % |
| 16 | 28.9 % | 51.2 % | 50.6 % | 49.0 % |
| 17 | 27.5 % | 49.9 % | 48.9 % | 47.3 % |
| 18 | 25.8 % | 48.8 % | 47.2 % | 46.0 % |
| 19 | 24.0 % | 47.6 % | 45.8 % | 44.4 % |
| 20 | 22.1 % | 46.0 % | 43.9 % | 42.7 % |
| 21 | 20.4 % | 44.3 % | 41.6 % | 41.1 % |
| 22 | 18.7 % | 42.0 % | 39.2 % | 38.0 % |
| 23 | 17.2 % | 40.7 % | 37.0 % | 35.7 % |
| 24 | 15.7 % | 37.5 % | 34.0 % | 32.5 % |
| 25 | 14.4 % | 32.4 % | 29.6 % | 27.7 % |
| 26 | 13.2 % | 30.7 % | 26.6 % | 25.0 % |
| 27 | 12.2 % | 28.8 % | 24.2 % | 21.9 % |
| 28 | 11.2 % | 27.2 % | 22.2 % | 19.8 % |
| 29 | 10.2 % | 25.4 % | 20.0 % | 17.4 % |
| 30 | 9.3 % | 24.9 % | 17.1 % | 14.4 % |
| 31 | 7.3 % | 31.8 % | 20.8 % | 14.3 % |

| remaining depth | tt cutoff target | c53 32 MB | c53 depth rule | c53 512 MB |
|---|---|---|---|---|
| 1 | 6.3 % | 9.8 % | 10.0 % | 9.9 % |
| 2 | 8.1 % | 7.1 % | 7.0 % | 7.3 % |
| 3 | 8.1 % | 6.4 % | 6.4 % | 6.5 % |
| 4 | 8.2 % | 7.2 % | 7.3 % | 7.4 % |
| 5 | 9.4 % | 7.4 % | 7.5 % | 7.6 % |
| 6 | 9.1 % | 5.6 % | 5.7 % | 5.7 % |
| 7 | 9.0 % | 5.5 % | 5.6 % | 5.6 % |
| 8 | 8.7 % | 5.3 % | 5.5 % | 5.4 % |
| 9 | 8.6 % | 5.3 % | 5.4 % | 5.3 % |
| 10 | 8.4 % | 5.2 % | 5.3 % | 5.2 % |
| 11 | 8.1 % | 5.2 % | 5.3 % | 5.2 % |
| 12 | 7.8 % | 5.1 % | 5.3 % | 5.1 % |
| 13 | 7.7 % | 5.1 % | 5.2 % | 5.1 % |
| 14 | 7.5 % | 5.1 % | 5.3 % | 5.2 % |
| 15 | 7.3 % | 5.1 % | 5.3 % | 5.2 % |
| 16 | 7.3 % | 5.1 % | 5.2 % | 5.1 % |
| 17 | 7.2 % | 5.1 % | 5.3 % | 5.1 % |
| 18 | 7.2 % | 4.9 % | 5.3 % | 5.1 % |
| 19 | 7.2 % | 5.0 % | 5.2 % | 5.1 % |
| 20 | 7.0 % | 4.9 % | 5.2 % | 5.1 % |
| 21 | 7.1 % | 4.8 % | 5.2 % | 5.0 % |
| 22 | 6.9 % | 4.9 % | 5.2 % | 5.0 % |
| 23 | 6.9 % | 4.8 % | 5.1 % | 5.1 % |
| 24 | 6.5 % | 4.8 % | 5.1 % | 5.0 % |
| 25 | 6.4 % | 4.9 % | 4.9 % | 4.9 % |
| 26 | 6.2 % | 4.8 % | 5.2 % | 4.9 % |
| 27 | 5.9 % | 4.6 % | 4.9 % | 4.9 % |
| 28 | 5.6 % | 4.3 % | 4.5 % | 4.4 % |
| 29 | 5.1 % | 4.1 % | 4.3 % | 4.3 % |
| 30 | 4.9 % | 3.3 % | 4.1 % | 3.7 % |
| 31 | 3.8 % | 3.8 % | 4.2 % | 4.3 % |

| remaining depth | tt move best target | c53 32 MB | c53 depth rule | c53 512 MB |
|---|---|---|---|---|
| 1 | 4.6 % | 0.8 % | 0.7 % | 0.8 % |
| 2 | 6.5 % | 1.5 % | 1.5 % | 1.5 % |
| 3 | 7.0 % | 5.4 % | 5.2 % | 5.5 % |
| 4 | 7.7 % | 7.1 % | 6.9 % | 7.4 % |
| 5 | 7.8 % | 7.6 % | 7.3 % | 7.8 % |
| 6 | 7.9 % | 8.6 % | 8.3 % | 8.9 % |
| 7 | 8.8 % | 9.7 % | 9.5 % | 10.1 % |
| 8 | 9.5 % | 10.6 % | 10.3 % | 10.9 % |
| 9 | 10.3 % | 11.6 % | 11.4 % | 12.0 % |
| 10 | 11.1 % | 12.5 % | 12.3 % | 12.9 % |
| 11 | 11.7 % | 13.7 % | 13.6 % | 14.2 % |
| 12 | 12.2 % | 14.6 % | 14.5 % | 15.1 % |
| 13 | 12.7 % | 15.5 % | 15.4 % | 15.9 % |
| 14 | 13.1 % | 16.2 % | 16.2 % | 16.7 % |
| 15 | 13.5 % | 17.2 % | 17.4 % | 17.8 % |
| 16 | 14.0 % | 18.1 % | 18.3 % | 18.7 % |
| 17 | 14.5 % | 18.7 % | 19.1 % | 19.5 % |
| 18 | 15.1 % | 19.3 % | 19.9 % | 20.1 % |
| 19 | 15.8 % | 20.0 % | 20.7 % | 20.9 % |
| 20 | 16.6 % | 20.9 % | 21.7 % | 21.9 % |
| 21 | 17.5 % | 21.7 % | 22.8 % | 22.6 % |
| 22 | 18.7 % | 22.5 % | 23.9 % | 24.0 % |
| 23 | 19.9 % | 23.3 % | 25.0 % | 24.7 % |
| 24 | 21.1 % | 25.0 % | 26.8 % | 26.7 % |
| 25 | 22.6 % | 27.4 % | 29.2 % | 29.1 % |
| 26 | 24.3 % | 28.4 % | 30.9 % | 30.7 % |
| 27 | 26.0 % | 29.0 % | 31.6 % | 31.4 % |
| 28 | 28.2 % | 29.5 % | 32.0 % | 32.2 % |
| 29 | 30.2 % | 30.2 % | 34.0 % | 33.2 % |
| 30 | 33.2 % | 32.0 % | 34.4 % | 34.4 % |
| 31 | 39.2 % | 27.6 % | 30.8 % | 30.6 % |

| remaining depth | ended before move loop target | c53 32 MB | c53 depth rule | c53 512 MB |
|---|---|---|---|---|
| 1 | 18.2 % | 0.4 % | 0.4 % | 0.4 % |
| 2 | 19.4 % | 0.2 % | 0.2 % | 0.2 % |
| 3 | 19.2 % | 3.1 % | 3.0 % | 3.3 % |
| 4 | 19.7 % | 3.1 % | 3.0 % | 3.3 % |
| 5 | 19.7 % | 2.9 % | 2.8 % | 3.2 % |
| 6 | 20.9 % | 2.9 % | 2.7 % | 3.1 % |
| 7 | 21.8 % | 2.9 % | 2.8 % | 3.2 % |
| 8 | 22.8 % | 3.0 % | 2.8 % | 3.3 % |
| 9 | 24.0 % | 3.1 % | 3.0 % | 3.5 % |
| 10 | 25.3 % | 3.3 % | 3.1 % | 3.7 % |
| 11 | 26.4 % | 3.5 % | 3.3 % | 3.9 % |
| 12 | 27.7 % | 3.8 % | 3.7 % | 4.3 % |
| 13 | 28.7 % | 4.3 % | 4.1 % | 4.8 % |
| 14 | 29.7 % | 4.6 % | 4.5 % | 5.2 % |
| 15 | 30.8 % | 4.9 % | 4.8 % | 5.6 % |
| 16 | 32.0 % | 5.3 % | 5.3 % | 6.1 % |
| 17 | 33.3 % | 5.7 % | 5.8 % | 6.7 % |
| 18 | 34.6 % | 6.1 % | 6.2 % | 7.2 % |
| 19 | 35.9 % | 6.4 % | 6.7 % | 7.7 % |
| 20 | 37.0 % | 7.0 % | 7.3 % | 8.3 % |
| 21 | 38.1 % | 7.5 % | 7.9 % | 9.0 % |
| 22 | 38.6 % | 8.1 % | 8.7 % | 10.0 % |
| 23 | 39.0 % | 8.8 % | 9.4 % | 10.9 % |
| 24 | 39.2 % | 9.2 % | 9.8 % | 11.5 % |
| 25 | 39.0 % | 9.4 % | 9.9 % | 11.8 % |
| 26 | 38.5 % | 9.6 % | 9.8 % | 11.7 % |
| 27 | 37.7 % | 12.5 % | 13.0 % | 15.4 % |
| 28 | 36.7 % | 13.2 % | 14.0 % | 16.5 % |
| 29 | 35.3 % | 14.9 % | 15.6 % | 18.7 % |
| 30 | 33.3 % | 15.7 % | 18.4 % | 21.0 % |
| 31 | 27.9 % | 21.2 % | 27.3 % | 34.1 % |

Growth per step, 100 positions, 95 % range of the mean:

| step | target | c53 32 MB | c53 depth rule | c53 512 MB |
|---|---|---|---|---|
| 25->26 | 1.202 (1.164-1.241) | 1.234 (1.191-1.278) | 1.254 (1.210-1.301) | 1.303 (1.233-1.377) |
| 26->27 | 1.207 (1.173-1.242) | 1.264 (1.214-1.317) | 1.269 (1.225-1.313) | 1.286 (1.232-1.344) |
| 27->28 | 1.216 (1.174-1.260) | 1.224 (1.184-1.267) | 1.292 (1.228-1.360) | 1.263 (1.220-1.308) |
| 28->29 | 1.223 (1.181-1.268) | 1.312 (1.239-1.389) | 1.277 (1.212-1.346) | 1.252 (1.210-1.296) |
| 29->30 | 1.200 (1.151-1.250) | 1.303 (1.242-1.367) | 1.302 (1.246-1.360) | 1.315 (1.253-1.381) |
| 30->31 | 1.181 (1.144-1.219) | 1.289 (1.223-1.358) | 1.270 (1.223-1.319) | 1.316 (1.250-1.386) |
| 31->32 | 1.183 (1.132-1.236) | 1.253 (1.203-1.304) | 1.230 (1.182-1.279) | 1.246 (1.193-1.300) |
| 32->33 | 1.173 (1.136-1.211) | 1.237 (1.199-1.277) | 1.261 (1.196-1.329) | 1.233 (1.172-1.296) |
| 33->34 | 1.192 (1.151-1.235) | 1.295 (1.241-1.352) | 1.253 (1.201-1.308) | 1.246 (1.197-1.298) |
| 34->35 | 1.167 (1.136-1.199) | 1.278 (1.221-1.337) | 1.330 (1.252-1.413) | 1.267 (1.216-1.320) |

Nodes at depth 35 against c53 32 MB, paired: depth rule 1.006 (0.877-1.154), 512 MB 1.012 (0.882-1.160).

Facts:
- Up to remaining depth 20 the table of c53 with 512 MB differs from 32 MB by at most 2.5 points; the difference
  to the target (e.g. no hit 64-65 % against 39 % at remaining depth 8, cutoffs 5 % against 8-9 % at 6-24) is not
  caused by displacement.
- From remaining depth 21 on displacement contributes: no hit at remaining depth 30 falls from 24.9 % (32 MB) to
  14.4 % (512 MB), target 9.3 %; the depth rule reaches 17.1 % at 32 MB.
- Neither variant changes c53's tree: node count at 35 1.006 and 1.012, growth per step stays at 1.22-1.33
  against the target's 1.17-1.22.
## c53 under overload: 4 MB, old rule against the depth rule

Question: does the replacement rule change the tree once the table is overloaded? c53 at 32 MB is not overloaded
up to depth 35; with Hash 4 (262 k slots) it is, in about the ratio the base has at 32 MB.
Runs (Studio, 100 WM positions, depth 35, one thread): c53 Hash 4 with the old rule and with `ttExpReplace=1`;
compared with c53 Hash 32 and the target Hash 32. Tables: iterations 28-35, shares of all nodes.

| remaining depth | no hit target | c53 32 MB | c53 4 MB | c53 4 MB depth rule |
|---|---|---|---|---|
| 1 | 65.6 % | 86.9 % | 88.8 % | 88.6 % |
| 2 | 52.2 % | 89.9 % | 91.3 % | 91.8 % |
| 4 | 47.2 % | 71.3 % | 73.9 % | 75.5 % |
| 8 | 38.8 % | 65.4 % | 68.6 % | 71.1 % |
| 12 | 32.8 % | 58.0 % | 62.1 % | 64.2 % |
| 16 | 28.9 % | 51.2 % | 57.0 % | 57.1 % |
| 20 | 22.1 % | 46.0 % | 53.9 % | 51.0 % |
| 24 | 15.7 % | 37.5 % | 50.1 % | 41.7 % |
| 28 | 11.2 % | 27.2 % | 50.7 % | 32.0 % |
| 30 | 9.3 % | 24.9 % | 55.5 % | 30.1 % |

| remaining depth | tt cutoff target | c53 32 MB | c53 4 MB | c53 4 MB depth rule |
|---|---|---|---|---|
| 1 | 6.3 % | 9.8 % | 8.8 % | 9.0 % |
| 2 | 8.1 % | 7.1 % | 6.1 % | 5.8 % |
| 4 | 8.2 % | 7.2 % | 5.9 % | 6.1 % |
| 8 | 8.7 % | 5.3 % | 4.3 % | 4.7 % |
| 12 | 7.8 % | 5.1 % | 4.1 % | 4.9 % |
| 16 | 7.3 % | 5.1 % | 4.0 % | 5.0 % |
| 20 | 7.0 % | 4.9 % | 3.6 % | 4.9 % |
| 24 | 6.5 % | 4.8 % | 3.3 % | 4.9 % |
| 28 | 5.6 % | 4.3 % | 2.4 % | 4.1 % |
| 30 | 4.9 % | 3.3 % | 1.9 % | 4.2 % |

| remaining depth | tt move best target | c53 32 MB | c53 4 MB | c53 4 MB depth rule |
|---|---|---|---|---|
| 1 | 4.6 % | 0.8 % | 0.7 % | 0.6 % |
| 2 | 6.5 % | 1.5 % | 1.4 % | 1.3 % |
| 4 | 7.7 % | 7.1 % | 6.7 % | 6.0 % |
| 8 | 9.5 % | 10.6 % | 10.0 % | 8.9 % |
| 12 | 12.2 % | 14.6 % | 13.7 % | 12.6 % |
| 16 | 14.0 % | 18.1 % | 16.5 % | 16.3 % |
| 20 | 16.6 % | 20.9 % | 18.5 % | 19.6 % |
| 24 | 21.1 % | 25.0 % | 20.3 % | 24.6 % |
| 28 | 28.2 % | 29.5 % | 20.2 % | 29.4 % |
| 30 | 33.2 % | 32.0 % | 18.7 % | 33.1 % |

Growth per step, 100 positions, 95 % range of the mean:

| step | target | c53 32 MB | c53 4 MB | c53 4 MB depth rule |
|---|---|---|---|---|
| 25->26 | 1.202 (1.164-1.241) | 1.234 (1.191-1.278) | 1.261 (1.209-1.316) | 1.345 (1.279-1.415) |
| 26->27 | 1.207 (1.173-1.242) | 1.264 (1.214-1.317) | 1.254 (1.209-1.302) | 1.298 (1.250-1.347) |
| 27->28 | 1.216 (1.174-1.260) | 1.224 (1.184-1.267) | 1.328 (1.259-1.400) | 1.281 (1.230-1.334) |
| 28->29 | 1.223 (1.181-1.268) | 1.312 (1.239-1.389) | 1.344 (1.282-1.410) | 1.263 (1.223-1.304) |
| 29->30 | 1.200 (1.151-1.250) | 1.303 (1.242-1.367) | 1.293 (1.245-1.343) | 1.273 (1.208-1.342) |
| 30->31 | 1.181 (1.144-1.219) | 1.289 (1.223-1.358) | 1.373 (1.303-1.448) | 1.210 (1.181-1.239) |
| 31->32 | 1.183 (1.132-1.236) | 1.253 (1.203-1.304) | 1.390 (1.322-1.461) | 1.273 (1.227-1.319) |
| 32->33 | 1.173 (1.136-1.211) | 1.237 (1.199-1.277) | 1.310 (1.252-1.370) | 1.295 (1.238-1.355) |
| 33->34 | 1.192 (1.151-1.235) | 1.295 (1.241-1.352) | 1.331 (1.269-1.395) | 1.305 (1.243-1.371) |
| 34->35 | 1.167 (1.136-1.199) | 1.278 (1.221-1.337) | 1.334 (1.275-1.395) | 1.318 (1.255-1.384) |

Nodes at depth 35, paired: c53 4 MB against 32 MB 1.419 (1.263-1.594); 4 MB depth rule against 32 MB 1.009
(0.899-1.131); 4 MB depth rule against 4 MB old rule 0.711 (0.620-0.815).

Facts:
- Overload makes c53's tree larger: at 4 MB with the old rule 1.42 times the nodes of 32 MB at depth 35; growth
  per step 1.29-1.39 from step 30->31 on against 1.24-1.30.
- The depth rule takes that back completely: at 4 MB it needs 0.71 times the nodes of the old rule (range
  0.62-0.82) and as many as 32 MB (1.009). This is the first measured effect of the tt on the size of the tree.
- With the depth rule no hit at remaining depth 28-30 falls from 51-56 % to 30-32 % and cutoffs and best moves
  return to the values of 32 MB; at remaining depth 4-12 slightly more nodes find no hit (1.5-2.5 points).
## When a table of 32 MB is full

Qapla prints `hashfull` once per second: the entries written in the current search in permille of the slots
(`TT::getHashFillRateInPermill`, 2.1 M slots of 16 bytes at 32 MB). Read from the 100 WM positions at Hash 32
(`exp-q-base-wm35`, `exp-q-c53-wm35`), depth of the iteration running when the value is first reached:

| run | half full (>= 500) | 90 % (>= 900) | full (>= 990) |
|---|---|---|---|
| base, depth: median (10-90 % of the positions) | 24 (21-28), 100 positions | 27 (24-31), 98 positions | 29 (26-32), 94 positions |
| base, nodes up to there (median) | 6.3 M | 15.8 M | 27.7 M |
| c53, depth: median (10-90 %) | 31 (28-34), 72 positions | 34 (29-35), 49 positions | 34 (30-35), 28 positions |

The base fills the table at about depth 29, after about 28 M nodes: about one new entry per 13 nodes. Up to depth
35 c53 does not fill it in most positions. A value below 1000 does not mean that nothing is displaced: a bucket has
two slots, and many buckets are full long before the table is.

## How the target replaces and ages entries

Read from the target's source (`tt.cpp`, `search.cpp`):

- Age: a 5 bit generation, raised once per root search (`new_search()`, once per `go`) - the same as Qapla's age
  indicator. There is no aging within a search, neither by reading nor by not reading an entry.
- Closest to aging within a search: an entry deep enough whose bound points the wrong way loses one ply of depth
  (`penalize(1)`, only above depth 5); the source comment calls a more general aging within the search a known
  anti-scaler. An entry that is not replaced and holds a decisive value also loses one ply.
- Buckets of three entries (32 bytes), Qapla two (32 bytes).
- New position: the victim is always the entry with the smallest depth - 8 x age in searches. Within one search the
  shallowest of the three goes; a deep entry goes only if the other two are deeper still. Placeholders (depth
  "unsearched") are the first victims.
- Same position: overwritten if the new value is exact, or new depth + 2 x pv > old depth - 4, or the old entry is
  from an earlier search; otherwise the old value stays and only the move is updated.
- Qapla by contrast: a new non-pv entry with a move always replaces the primary entry, the displaced one moves to
  the always-replace secondary slot. The depth is protected only against entries without a move.

## The column "ended before move loop" is not built the same way

The target writes a placeholder holding only the static eval when it enters a node. A node that ends before its
move loop after a hit on such an entry counts as a hit in that column. Qapla stores nothing in that case, so the same
node counts as "no hit". Added together, "no hit" + "ended before move loop" are much closer (remaining depth 8,
20 positions, iterations 28-35: target 41.5 + 22.5 = 64.0 %, c53 70.4 + 2.6 = 73.0 %; remaining depth 20: 61.7 %
against 57.3 %).

Counted (`tthit-origin.py`, the target's run `tthit100-ref`: 100 WM positions, Hash 32, iterations 28-35; the diag
records for every hit the origin of the entry). Hits in "ended before move loop" by origin, shares of all nodes:

| remaining depth | total | placeholder | stand pat | quiescence | main search lower bound | upper | exact |
|---|---|---|---|---|---|---|---|
| 1 | 18.2 % | 10.6 % | 4.3 % | 1.6 % | 1.4 % | 0.2 % | 0.0 % |
| 2 | 19.4 % | 8.9 % | 5.8 % | 2.6 % | 1.8 % | 0.2 % | 0.0 % |
| 4 | 19.7 % | 10.8 % | 4.8 % | 1.3 % | 2.7 % | 0.1 % | 0.0 % |
| 8 | 22.8 % | 13.2 % | 2.3 % | 0.5 % | 6.9 % | 0.0 % | 0.0 % |
| 12 | 27.7 % | 14.9 % | 1.4 % | 0.3 % | 11.1 % | 0.0 % | 0.0 % |
| 16 | 32.0 % | 15.4 % | 0.9 % | 0.1 % | 15.6 % | 0.0 % | 0.0 % |
| 20 | 37.0 % | 12.9 % | 0.8 % | 0.1 % | 23.3 % | 0.0 % | 0.0 % |
| 24 | 39.2 % | 10.5 % | 0.8 % | 0.0 % | 27.9 % | 0.0 % | 0.0 % |
| 28 | 36.7 % | 7.9 % | 0.4 % | 0.0 % | 28.3 % | 0.0 % | 0.0 % |
| 30 | 33.3 % | 6.4 % | 0.3 % | 0.0 % | 26.6 % | 0.0 % | 0.0 % |

The target's hits on entries without a search value (placeholder and stand pat, in all columns) added to its "no
hit", against c53's "no hit" (100 positions, iterations 28-35):

| remaining depth | target no hit | target placeholder | target stand pat | target without search value (sum) | c53 no hit |
|---|---|---|---|---|---|
| 1 | 65.6 % | 10.9 % | 5.0 % | 81.5 % | 86.9 % |
| 2 | 52.2 % | 9.3 % | 7.3 % | 68.8 % | 89.9 % |
| 4 | 47.2 % | 11.6 % | 6.1 % | 64.9 % | 71.3 % |
| 8 | 38.8 % | 15.4 % | 3.5 % | 57.7 % | 65.4 % |
| 12 | 32.8 % | 16.5 % | 1.9 % | 51.1 % | 58.0 % |
| 16 | 28.9 % | 16.2 % | 1.0 % | 46.1 % | 51.2 % |
| 20 | 22.1 % | 13.3 % | 0.8 % | 36.2 % | 46.0 % |
| 24 | 15.7 % | 10.6 % | 0.8 % | 27.2 % | 37.5 % |
| 28 | 11.2 % | 7.9 % | 0.5 % | 19.5 % | 27.2 % |
| 30 | 9.3 % | 6.4 % | 0.3 % | 16.0 % | 24.9 % |

Facts:
- Up to remaining depth 16 about half or more of the target's hits that end before the move loop are placeholders
  and stand pat entries; above that hits on lower bounds of the main search dominate (up to 28 % of the nodes).
- Counted as "no entry with a search value", the gap to c53 shrinks from 20-27 points to 5-10 points (remaining
  depth 1 and 3-30); at remaining depth 2 it stays at 21 points.
- A placeholder hit cannot give a cutoff or a move. It saves the static eval and carries the pv flag, and the hit
  itself makes the target prune less (`futilityMult -= 20 * !ss->ttHit`, no reverse futility pruning on pv-flagged
  nodes).

What ends those nodes (diag `ttearly`: for every node that ends before its move loop after a hit,
origin of the entry, reason of the exit, and whether the tt value had replaced the static eval; run `ttearly100-ref`,
100 WM positions to depth 35, node counts identical with `tthit100-ref`; iterations 28-35, shares of all nodes):

Lower bound entries of the main search:

| remaining depth | total | rfp, eval from tt value | rfp, static eval | null, eval from tt | null, static eval | probcut, eval from tt | probcut, static eval | multicut / tb |
|---|---|---|---|---|---|---|---|---|
| 1 | 1.4 | 0.8 | 0.2 | 0.0 | 0.0 | 0.0 | 0.3 | 0.0 |
| 4 | 2.7 | 1.2 | 0.6 | 0.0 | 0.1 | 0.3 | 0.4 | 0.0 |
| 8 | 6.9 | 1.0 | 0.2 | 0.1 | 0.7 | 1.9 | 1.4 | 1.6 |
| 12 | 11.1 | 0.9 | 0.1 | 0.5 | 2.2 | 3.0 | 2.6 | 1.7 |
| 16 | 15.6 | 0.6 | 0.2 | 1.0 | 4.8 | 3.9 | 3.3 | 1.7 |
| 20 | 23.3 | 0.0 | 0.0 | 1.8 | 9.7 | 4.8 | 4.9 | 2.0 |
| 24 | 27.9 | 0.0 | 0.0 | 2.3 | 12.0 | 4.8 | 6.1 | 2.7 |
| 28 | 28.3 | 0.0 | 0.0 | 2.4 | 12.1 | 4.4 | 5.9 | 3.5 |
| 30 | 26.6 | 0.0 | 0.0 | 2.4 | 11.0 | 4.2 | 5.4 | 3.6 |

Placeholders: up to remaining depth 4 almost all end by reverse futility (8.9-10.6 % of the nodes), from 20 on by
null move (6.3-11.8 %).

Facts:
- The tt value replaces the static eval in only a small part of these exits (at most 4.2 + 2.4 + 1.2 % of the
  nodes); the assumption that the target mainly profits from the stored value as a better eval is wrong.
- Most of them are revisits of nodes that end early again with their own static eval (null move 9.7-12.1 % at
  remaining depth 20-30). The column "ended before move loop" therefore overstates what the target's table brings.

## Entries with the eval only: why 1.1-010 brings nothing (2026-12-23)

Question: 1.1-009 and 1.1-010 store the static eval as soon as it is computed, as the target does with its
placeholder. 1.1-009 lets such an entry replace the lighter entry, 1.1-010 only puts it into a free slot (empty, or
used neither in this nor in the previous search). Why does neither show a gain against 1.1-008 in its SPRT?

Runs (Linux, one thread per search, Hash 32; branch `diag/tt-eval-only`, node counts identical with the three versions):
- **Game-like:** 20 games of 31 searches each, table kept between the moves, depth 22, about 2 M nodes per move (close
  to the tournament). Only here old entries, and so free slots in the sense of 1.1-010, exist.
- **As before:** 100 WM positions, one search each from an empty table, depth 35, iterations 28-35; the target's run is
  `tthit100-ref`.

What happens to the entries, game-like, sums over all games:

| | 1.1-008 | 1.1-009 | 1.1-010 |
|---|---|---|---|
| eval only writes tried | - | 630 M | 673 M |
| into an empty slot | - | 3.1 % | 2.9 % |
| into an old slot | - | 22.8 % | 22.8 % |
| replaced an entry in use | - | 74.1 % | - |
| not stored | - | - | 74.3 % |
| main search: eval taken from an eval only entry | - | 9.8 % | 4.1 % |
| quiescence: eval taken from an eval only entry | - | 2.0 % | 0.7 % |
| **evals saved, both searches** | - | **6.8 %** | **2.8 %** |
| main search nodes cut by the tt | 8.3 % | 8.2 % | 8.4 % |
| tt move was the best move | 6.3 % | 6.3 % | 6.4 % |

Time, the same games at depth 21, 15 engines in parallel, 4 rounds, mean over the 20 games with its 95 % range:

| compared with 1.1-008 | nodes per second | nodes |
|---|---|---|
| 1.1-009 | 0.988 (0.983-0.992) | 1.052 (0.982-1.127) |
| 1.1-010 | 0.987 (0.982-0.992) | 1.038 (0.959-1.125) |
| 1.1-008 + the write attempts of 1.1-010, nothing stored | 0.998 (0.995-1.000) | identical |
| 1.1-008 + every eval computed twice | 0.883 (0.877-0.889) | identical |

The table against the target, 100 WM positions, iterations 28-35, shares of all nodes of that remaining depth:

| remaining depth | no hit target / 008 / 009 / 010 | eval only entry, node ended before its move loop: target / 009 / 010 | tt cutoff target / 008 / 009 / 010 |
|---|---|---|---|
| 1 | 65.6 / 84.1 / 79.8 / 84.1 % | 10.6 / 4.1 / 0.1 % | 6.3 / 5.7 / 5.5 / 5.7 % |
| 2 | 52.2 / 82.2 / 75.4 / 82.1 % | 8.9 / 6.4 / 0.1 % | 8.1 / 6.6 / 6.4 / 6.6 % |
| 4 | 47.2 / 77.6 / 67.7 / 77.4 % | 10.8 / 9.0 / 0.2 % | 8.2 / 8.3 / 8.1 / 8.2 % |
| 8 | 38.8 / 71.9 / 61.5 / 71.8 % | 13.2 / 10.0 / 0.2 % | 8.7 / 6.7 / 6.5 / 6.6 % |
| 12 | 32.8 / 61.4 / 53.2 / 61.5 % | 14.9 / 8.4 / 0.1 % | 7.8 / 7.4 / 7.1 / 7.3 % |
| 16 | 28.9 / 44.8 / 41.2 / 45.2 % | 15.4 / 4.6 / 0.0 % | 7.3 / 7.8 / 7.5 / 7.7 % |
| 20 | 22.1 / 29.1 / 27.2 / 29.7 % | 12.9 / 3.1 / 0.0 % | 7.0 / 7.3 / 7.2 / 7.3 % |
| 24 | 15.7 / 16.9 / 15.7 / 17.4 % | 10.5 / 2.3 / 0.0 % | 6.5 / 6.3 / 6.4 / 6.5 % |
| 28 | 11.2 / 7.0 / 6.9 / 7.5 % | 7.9 / 0.9 / 0.0 % | 5.6 / 5.0 / 5.3 / 5.3 % |
| 30 | 9.3 / 3.7 / 4.1 / 3.8 % | 6.4 / 0.4 / 0.0 % | 4.9 / 4.3 / 4.5 / 4.4 % |

Facts:
- **There is almost nothing to win.** An eval only entry gives neither a cutoff nor a move, it saves one eval. All evals
  together take about 13 % of the time (computing each one twice costs 13.3 %). 1.1-010 saves 2.8 % of them: at most
  0.4 % of the time. Even 1.1-009 with 6.8 % could save at most 0.9 %.
- **1.1-010 rarely finds a free slot.** In games the table is full of entries in use: 74 % of the writes are dropped.
  In a long search from an empty table it stores practically nothing after the table has filled (0.0-0.2 %).
- **It costs more than it saves.** The write attempts alone cost 0.2 %, and as a whole 1.1-010 searches 1.3 % fewer nodes
  per second than 1.1-008. Where the rest of about 1 % comes from is not measured.
- The tree is not smaller: the ranges of the node counts include 1, cutoffs and best moves are unchanged.
- The gap to the target in "no hit" up to remaining depth 12 is mostly nodes that end before their move loop: in
  1.1-008 38-52 % of all nodes up to remaining depth 12 find no entry and end that way. Storing their eval closes part of the
  gap in the table (1.1-009), but not a gap in search quality: the target's placeholder brings no cutoff and no move either.
- The search did not stay the same tree although only an already known eval is read. One cause is the slot: an entry with
  a value lands in the other slot of the bucket, and at equal weight always the first one is replaced. The other is a bug
  of 1.1-007: the null move verification calls `probeTT` again, which drops the eval of the node; without a hit the
  verification stores its entry without eval and teaches the correction history nothing. With both removed the node
  counts are identical (20 positions, depth 18, Hash 1, 32 and 2048); 5.4 M evals read were all correct, the pawn cache
  has no influence.

## Conclusions

1. Qapla's tt is not a weaker table: an entry it finds cuts as often as the target's. At 32 MB the base's table is
   overloaded at depth 30 (its weak hit shares at large remaining depth vanish with 4 GB): its replacement rule
   gives up about half of the entries of the topmost nodes, the most expensive ones, between two iterations. A
   table without overload still does not make the base's tree narrower. The difference between base and c53 in the tt is a consequence
   of the larger tree, not a cause of it.
2. In the upper part of the tree Qapla's probes find no entry at all much more often (ply 1-4: 61 % against 14 %).
   Of three possible causes one is ruled out for c53 at 32 MB: the entries are not lost to replacement (a table 32
   times larger changes the share by at most 2 %; on 100 WM positions to depth 35 a table of 512 MB changes the hit
   table by at most 2.5 points up to remaining depth 20, and only above that displacement contributes). Open between the other two: the search reaches these positions for the first
   time, or it entered them before but ended before the move loop, where Qapla stores nothing and the target keeps a
   static eval entry. Fewer entries in the upper tree mean fewer large subtrees cut, which fits the larger gain of
   the target from its cutoffs up to depth 28.
3. The main difference does not lie in the tt: without any tt cutoffs the target's growth falls with the depth and
   Qapla's does not. Whatever makes the target's search narrower with increasing depth works without the table.
4. Replacement matters once the table is overloaded: at 32 MB the base fills it at about depth 29 and then loses
   about half of the entries of its topmost nodes per iteration; a depth rule keeps them almost as well as 4 GB.
   c53 at 32 MB is not overloaded up to depth 35 and its tree does not change with either variant (node count at 35:
   1.006 and 1.012). In games with long thinking time the tree per move is far larger than in these tests, so the
   overload of the base is the case that matters there.

## Corrections of earlier statements

- "The tt is less effective in Qapla" was an over-interpretation of one ablation measurement; the table itself is not
  weaker (see conclusion 1).
- A per-step calculation from window sums (iteration d against d-1, summed over the positions) gave tt gains of
  0.094 / 0.069 and once 0.110 / 0.013; it measured the growth of single iterations instead of the cumulative node
  count and was dominated by a few expensive positions. Discarded; only the measure above is used.
- "The base's tree does not get narrower with 4 GB" was too strong: on 20 positions the paired factor 1.149
  (0.892-1.480) does not exclude a clear gain; single positions ranged from 0.53 to 4.31.
- "The differences between c53 and the target are not caused by displacement" was first stated from the fill level
  alone, which cannot show it (buckets fill before the table); it is now measured with 512 MB (conclusion 2).
- The loss of half of the base's top entries at 32 MB was first left out of the conclusions as rare; a node at
  remaining depth 29 governs a subtree of millions of nodes, so the share of nodes says nothing about its weight.
- Numbers from depth windows 16-20, 20-24, 22-28 etc., from 20 positions, from medians of single steps and from
  bands of remaining depth or plies are not comparable with the measure above and are not used any more.

## Open

- Next topic (Volker 18.12.): optimize the tt. First a measurement for its benefit, then step by step: the depth
  rule as the first replacement change, then a node quality from several parameters (move, depth, node type, pv,
  distance of the value to the window bound, possibly use) to decide about replacement; only after the benefit is
  measured the playing strength. Overload has to be produced on purpose (deep searches, or a small table for c53).

- Why Qapla finds no entry at remaining depth 1-2 in about 90 % of the nodes (target 53-67 %, iterations 28-30), independent of the
  table size.

- What narrows the target's search with increasing depth without the tt (the target's growth falls from about 1.7 to
  1.2 even without tt cutoffs, Qapla's stays at 1.4).
- Why Qapla's probes in the upper part of the tree find no entry so often: first visit or not stored after an early
  end of the node. Test: Qapla stores an entry without a search value for every node that ends before its move loop,
  as the target does, and the probes are counted again; the share that then finds such an entry is the share of
  "not stored".
