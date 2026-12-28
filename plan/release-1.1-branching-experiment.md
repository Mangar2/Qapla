# Release 1.1: branching experiment - which changes lower the growth per iteration

Started 2026-12-17 (Volker): find out *how* the growth of the search per iteration can be lowered and where the levers
are. Playing strength does not count here; the code is test code on branch `exp/sf-branching` (never merged). Every
step is added on top of the previous ones. Target values: growth per iteration in bench games about 1.22 overall,
about 1.33 at depth 15-19 and about 1.12 from depth 20 on; in single deep searches about 1.31 at depth 19-22, 1.23 at
23-26 and 1.15 at 27-32, and about 4.0 M nodes at depth 28.

## Measures

- **Deep single searches:** 20 middle game positions from bench games (`tmp/long-tc/estat/game-positions-20.txt`),
  one search each with an empty hash table, one thread, Hash 32 (`exp-run.sh`, `deep-edges.py`, `loggrowth.py`,
  `exits.py`). Reported: geometric mean of the nodes at a depth, median growth N(d)/N(d-1) per depth band, and per
  level (remaining depth + 1) the share of nodes entering the move loop and the shares ending before it, by reason.
- **Bench games:** 100 games on the M4 at 9.7+0.04 against a fixed opponent (`run-tree-bench.sh`), growth from the
  plain UCI info lines (`growth-uci.py`): median of N(d)/N(d-1) over all steps with N(d-1) >= 100000, and per depth
  band.
- **Replay:** the searches of bench games replayed move by move in one process to the depth reached in the game, with
  the state carried from move to move or with `ucinewgame` before every move (`replay-growth.py`).

## Findings before any change

| measurement | growth, base |
|---|---|
| bench games, all steps | 1.48 (depth 15-19: 1.50, 20+: 1.32) |
| deep single searches, depth 19-22 / 23-26 / 27-30 | 1.33 / 1.26 / 1.34 |
| replay with carried state / fresh state, depth 15-19 | 1.50 / 1.37 |

- The growth per iteration from one position on its own is similar to the target up to depth 22; the difference
  is a constant factor in nodes per depth (about 5 at depth 12) and, from depth 23 on, a growth that does not fall.
- Per node that enters the move loop the number of reduced later moves is about the target value; the difference is
  how many nodes enter the move loop at all: base 71-78 % per level, target 43-47 %.
- The state carried from one move of a game to the next raises the growth (depth 15-19: 1.50 instead of 1.37).
- Move count pruning at small depth (release 1.1 redesign, start values) does not change the growth (bench 1.46 /
  1.46, deep searches 1.34-1.36); it lowers the nodes of shallow iterations only.

## Steps (all UCI options of the experiment binary, each on top of the previous)

Deep single searches; nodes at depth 24 and 28, growth per band, share of nodes entering the move loop at level 8 /
12 / 16 / 20 and the main pre-loop exits at level 12.

| step | change | nodes d24 | nodes d28 | growth 19-22 / 23-26 / 27-32 | into move loop L8/12/16/20 | exits at level 12 |
|---|---|---|---|---|---|---|
| base | - | 9.58 M | - | 1.33 / 1.26 / 1.34 | 72 / 75 / 74 / 58 % | rfp 4 %, null 15 % |
| rfp1 | reverse futility up to level 18 (`rfpDepthLimit` 18), 45 cp per ply (`rfpDepthFactor`) | 6.95 M | - | 1.27 / 1.33 / - | 69 / 73 / 77 / 59 % | rfp 10 %, null 12 % |
| rfp2 | margin 25 cp per ply + 20 (`rfpBase`), improving 60 | 4.31 M | - | 1.31 / 1.31 / - | 68 / 72 / 78 / 55 % | rfp 15 %, null 8 % |
| + probcut | ProbCut on from depth 2, margin 120 cp | 3.87 M | - | 1.32 / 1.38 / - | 61 / 64 / 69 / 33 % | rfp 10 %, null 10 %, probcut 12 % |
| + lmr1 | additive reduction 3.5 plies in cut nodes, 1.5 plies in all nodes (`lmrExpCutAdd` 56, `lmrExpAllAdd` 24, 1/16 ply) | 3.57 M | 14.0 M | 1.32 / 1.27 / 1.26 | 64 / 67 / 68 / 31 % | rfp 8 %, null 8 %, probcut 13 % |
| c2 | + every later quiet move reduced by at least 1 ply (`lmrMinQuiet` 1) | - | 12.7 M | 1.28 / 1.23 / 1.32 | 62 / 65 / 68 / 68 % | rfp 10 %, null 9 %, probcut 13 % |
| c3 | reverse futility 15 cp per ply, ProbCut margin 80 cp | 1.99 M | 6.23 M | 1.25 / 1.28 / 1.24 | 58 / 62 / 66 / 65 % | rfp 13 %, null 7 %, probcut 15 % |
| **c4** | + at least 2 plies (`lmrMinQuiet` 2), reduction divisors cut 150, all 200 (`lmrCutDivisor`, `lmrAllDivisor`) | **1.35 M** | **3.70 M** | **1.30 / 1.19 / 1.22** | 58 / 60 / 64 / 66 % | rfp 15 %, null 7 %, probcut 15 % |
| c5 | c4 + null move reduction growing faster with depth (`nullmoveRDepth` 500), no eval margin (`nullmoveEvalConst` 0) | - | 4.03 M | 1.28 / 1.22 / 1.23 | 55 / 60 / 64 / 63 % | rfp 14 %, null 7 %, probcut 15 % |

Bench games (growth median, all / depth 15-19 / depth 20+):

| step | all | 15-19 | 20+ |
|---|---|---|---|
| base | 1.48 | 1.50 | 1.32 |
| c4 | **1.34** | **1.35** | 1.32 |

## What brings what

- **Reverse futility to larger depth and with a small margin:** the largest single drop in nodes (9.6 M -> 4.3 M at
  depth 24). It mostly takes over nodes the null move cut before; the share entering the move loop falls only a few
  points and the growth per depth hardly moves.
- **ProbCut:** ends 12-15 % of the nodes at every level; nodes -10 %, the share entering the move loop -7 points.
- **More reduction of every later quiet move (at least 2 plies, smaller divisors, additive reduction by node type):**
  the step that lowers the growth at large depth (23-26: 1.27 -> 1.19) and halves the nodes at depth 28 (6.2 M ->
  3.7 M). The additive node-type reduction alone changes little.
- **Null move reduction growing faster with depth:** no further gain.
- Together (c4): nodes at depth 28 from about 4 times the target to the target; growth in bench games 1.48 -> 1.34,
  at depth 15-19 1.50 -> 1.35 (target 1.33). Open: depth 20+ in games (1.32, target 1.12), single deep searches
  27-32 (1.22, target 1.15), and the share of nodes entering the move loop (58-66 %, target 43-47 %).
- A bench run whose options reached the engine as one string (only the first option set) showed no change; checked
  by the setoption lines in the engine log and repeated.

## Second round: constraint and a steadier measure

Constraint (Volker): no single mechanism may be much more aggressive than the target engine's; slightly more is
acceptable. Larger reductions at large depth in particular cost strength at long time controls before (0.5.0-132
reduced them on purpose). c4 broke the constraint in PV nodes: later moves of PV nodes dropped 1.8-3.6 plies at level
12-16, the target 0.2-1.6 (searched deeper, not reduced).

The median of single growth steps over 20 positions scatters strongly at large depth. From here the measure is the
geometric mean of the nodes at depth 16 / 20 / 24 / 28 over the positions that reach depth 28 in every run compared
(19 of 20), and the growth per ply between these depths (`nodegrowth.py`). Target: 0.16 / 0.66 / 2.30 / 4.57 M,
per ply 1.42 / 1.37 / 1.19.

| step | change | d16 | d20 | d24 | d28 | per ply 16-20 / 20-24 / 24-28 | result |
|---|---|---|---|---|---|---|---|
| base | - | 0.63 M | 2.90 M | 10.9 M | - | 1.46 / 1.39 / - | |
| c4 | see above (breaks the PV constraint) | 0.16 M | 0.52 M | 1.37 M | 3.83 M | 1.34 / 1.27 / 1.29 | nodes as target; growth from depth 24 on too high |
| c4pv | c4, no least reduction in PV nodes | 0.16 M | 0.55 M | 1.69 M | 6.32 M | 1.37 / 1.32 / 1.39 | **negative**: the PV reduction of c4 carried its result at large depth |
| c4pv + captures | captures reduced like quiet moves less 1 ply (`lmrExpCaptureOn`, `lmrExpCaptureMinus` 16) | 0.15 M | 0.57 M | 2.00 M | 5.78 M | 1.40 / 1.37 / 1.30 | small, unclear |
| c4pv + checks | checks reduced (`lmrCheckOffset` 0, `lmrCheckDivisor` 400) | 0.15 M | 0.52 M | 1.36 M | 5.09 M | 1.37 / 1.27 / 1.39 | small, unclear |
| c7 | c4pv with the default reduction divisors, additive reduction 4 plies cut / 2.5 plies all, ProbCut margin 100 | 0.15 M | 0.52 M | 1.48 M | 5.88 M | 1.35 / 1.30 / 1.41 | within the constraint; growth from depth 24 on too high |
| c8 | c7 with the move curve raised for moves 2 and 5 (`lmrMove2` 30, `lmrMove5` 50) instead of the additive all-node reduction | 0.16 M | 0.67 M | 2.14 M | 8.31 M | 1.42 / 1.34 / 1.40 | **negative**: reduction per move band close to the target, tree larger |
| c9 | c8 + captures and checks reduced, PV divisor 2000 | 0.22 M | 0.71 M | 2.81 M | - | 1.34 / 1.41 / - | **negative**: tree larger still |
| c10 | c7 + null move verification only from depth 16 (`nullmoveVerifyDepth` 16) | 0.15 M | 0.51 M | 1.71 M | 4.85 M | 1.37 / 1.35 / 1.30 | growth 24-28 1.41 -> 1.30 |
| c11 | c10 + null move reduction growing faster with depth (`nullmoveRDepth` 450, at most the target's) | 0.13 M | 0.43 M | 1.52 M | 4.18 M | 1.35 / 1.37 / 1.29 | nodes -14 % at every depth, growth unchanged |

Negative results of the first round, for completeness: c5 (null move reduction growing faster, no eval margin, on
top of c4) brought no gain; a steeper reduction curve over the depth was not run (against the constraint).

What brings what, second round:
- **Least reduction in PV nodes:** the single setting that lowered the growth at large depth in c4 - not allowed by
  the constraint.
- **Reduction per move band brought close to the target in cut and all nodes (c8, c9):** does not lower the growth;
  the tree got larger.
- **Null move verification only from depth 16:** lowers the growth at depth 24-28 (1.41 -> 1.30).
- **Larger null move reduction at large depth:** fewer nodes at every depth, same growth.
- Open: depth 24-28 (1.29, target 1.19). At level 18-24 the share of nodes entering the move loop is 47-20 % in c11
  against about 44 % in the target; null move and ProbCut end most of the others.

## Third round: large depth (from c11; measure as in the second round, 20 positions reaching depth 28)

| step | change | d28 | per ply 24-28 | result |
|---|---|---|---|---|
| c11 | see above | 4.04 M | 1.30 | reference of this round |
| c12 | + singular extension in non-PV nodes (`seExpNonPv`) | 7.22 M | 1.24 | growth lower, nodes almost doubled; multi cut ends no node (0 %) |
| hash 256 MB | c11 with Hash 256 instead of 32 | 4.54 M | 1.35 | **negative**: no gain (target engine with 256 MB: no gain either) |
| c13 | + wider aspiration window (`awMinSize` 30, `awRetryFactor` 60) | 4.52 M | 1.32 | **negative**: root fail iterations 53 % -> 18-20 %, growth unchanged |
| c14 | + smaller aspiration window (`awMinSize` 5, `awRetryFactor` 10, `awValueFactor` 2) | 5.28 M | 1.36 | **negative**: fail iterations 70-85 %, each fail a full re-search |
| c15 | c14 + after a fail high the next root pass one ply shallower per fail high (`awExpFailHighReduce` 1) | 4.40 M | 1.31 | **negative** |
| c16 | c11 + fail-high reduction alone | 3.93 M | 1.30 | **negative**: no change |
| c17 | c11 + window centred on a moving average of the iteration values (`awExpAverage` 2) | 4.09 M | 1.30 | **negative**: fail iterations still about 50 % |

Iterations split by whether the root failed high or low (`itfails.py`), depth 24-28:

| | iterations with a root fail | growth with fail | growth without fail |
|---|---|---|---|
| base | 33 % | 1.54 | 1.23 |
| c11 | 53 % | 1.34 | 1.20 |
| target | about 4 % (bound lines are printed after 3 s only) | 1.23 | 1.19 |

What brings what, third round:
- Iterations without a root fail already grow as flat as the target (1.20 against 1.19). The remaining difference at
  large depth comes from the share of iterations whose root value leaves the aspiration window: about half in c11,
  a few per cent in the target. The extra pruning of c11 raised that share (33 % -> 53 %).
- No change of the aspiration window removes it: wider windows cut the fails but make the other iterations dearer,
  smaller windows multiply the fails, a cheaper re-search after a fail high and a centre on a moving average change
  nothing. The root value itself changes more from one iteration to the next than in the target - a property of the
  search and the evaluation, not of the window.
- Singular extension in non-PV nodes lowers the growth at large depth but nearly doubles the nodes.
- A larger hash table changes nothing at this node count.

## Fourth round: why the growth does not fall at large depth

**Correction of the third round:** the root fail share is a companion, not the cause. With the evaluation of the
target engine on Qapla's search (`Qapla-1.0-007-sfeval-pvdiag`, base search) the root value changes as little as in
the target (median 3-6 cp from iteration to iteration instead of 11-12 cp) and the fail share drops to 14-18 %, yet
the growth gets larger (depth 20-24 per ply 1.50 against 1.38 with the HCE). The wider window of c13 showed the same:
fewer fails, unchanged growth. Iterations without a fail grow flat only because the fail iterations take the rest.

Root value change between finished iterations (median, share above 10 cp):

| depth | target | Qapla base | Qapla c11 | Qapla search, target evaluation |
|---|---|---|---|---|
| 12-17 | 5 cp, 22 % | 12 cp, 53 % | 10 cp, 49 % | 6 cp, 34 % |
| 18-23 | 3 cp, 23 % | 11 cp, 52 % | 10 cp, 47 % | 3 cp, 20 % |
| 24-28 | 2 cp, 18 % | 5 cp, 24 % | 8 cp, 42 % | 4 cp, 26 % |

**Where a deep iteration grows** (`plyprofile.py`, tree counters, iterations of depth 24-28, nodes of iteration d
against d-1 by ply from the root):

| ply | 4 | 8 | 12 | 16 | 20 | 24 | 28 | nodes beyond ply 20 | growth |
|---|---|---|---|---|---|---|---|---|---|
| target | 1.08 | 1.09 | 1.10 | 1.11 | 1.12 | 1.11 | 1.12 | 53 % | 1.12 |
| base | 1.13 | 1.29 | 1.38 | 1.48 | 1.62 | 1.95 | 2.53 | 21 % | 1.49 |
| c11 | 1.03 | 1.00 | 1.02 | 1.25 | 1.83 | 2.50 | 1.57 | 19 % | 1.27 |
| c12 (c11 + SE in non-PV) | 0.93 | 1.03 | 1.13 | 1.22 | 1.51 | 1.83 | 1.28 | 15 % | 1.19 |

The target's tree grows by the same factor at every ply and half of its nodes lie beyond ply 20 (lines longer than
most of Qapla's). Qapla's tree stays the same near the root and grows in the thin tail of long lines. Singular
extension in non-PV nodes is the one change that spreads the growth more evenly.

| step | change | d28 | per ply 24-28 | result |
|---|---|---|---|---|
| c19 | c11 + fail high value pulled toward beta by depth (`expFailHighDamp`) | 5.31 M | 1.36 | **negative** |
| c20 | c11 + null move reduction near the target's at large depth (`nullmoveRConst` 5694, `nullmoveRDepth` 340) | 5.73 M | 1.39 | **negative**: the share of null move cutoffs does not rise |
| c21 | c12 with a smaller non-PV singular margin (`seNonPvMarginFactor` 2) | 10.2 M | 1.30 | **negative** |

Note: singular extension in non-PV nodes was tested for strength before (0.5.0-078 tt pv nodes, 0.5.0-079 cut
nodes: H0 both); here it is tested for the tree shape only.

## Fifth round: internal iterative reduction and the shape of the tree

Qapla reduces every node without a move to try first (no tt move, no pv move) by one ply in PV, cut **and** all
nodes (0.5.0-071). In new territory deep in the tree, where the tt holds nothing yet, this shortens nearly every node
of a line. Iterations of depth 24-28, growth by ply as in the fourth round:

| step | change | d28 | per ply 24-28 | nodes beyond ply 20 | growth by ply (4 / 12 / 20 / 28) |
|---|---|---|---|---|---|
| target | - | 4.57 M | 1.19 | 53 % | 1.08 / 1.10 / 1.12 / 1.12 |
| c11 | IIR as is | 4.18 M | 1.29 | 19 % | 1.03 / 1.02 / 1.83 / 1.57 |
| c22 | c11, IIR in PV and cut nodes only, from depth 6 (`iirExpMode` 1, `iirExpMinDepth` 5) | 8.54 M | 1.37 | 28 % | 1.13 / 1.52 / 2.09 / 1.87 |
| c23 | c11, IIR off (`iirExpMode` 2) | 25.9 M | 1.60 | **51 %** | **1.11 / 1.32 / 1.31 / 1.46** |
| c24 | c22 + singular extension in non-PV nodes | 14.0 M | 1.32 | 28 % | 1.13 / 1.40 / 1.60 / 1.77 |
| c25 | c22 with the additive all-node reduction 4 plies instead of 2.5 | 5.08 M | 1.33 | 28 % | 1.15 / 1.44 / 1.62 / 2.00 |

What brings what:
- **IIR in all nodes shapes the tree:** without it the tree has the target's shape - half of the nodes beyond ply 20
  and the same growth at every ply - but grows by 1.3 per ply instead of 1.1 and has six times the nodes. With it the
  lines are cut short; a deeper iteration leaves the part near the root unchanged and grows in the thin tail.
- IIR restricted to PV and cut nodes, with or without singular extension in non-PV nodes or a larger all-node
  reduction (c22, c24, c25): **negative**, more nodes and no lower growth than c11.
- Best state within the constraint so far: c11 - nodes at depth 28 as the target, growth at depth 24-28 1.29 against
  1.19.

## Sixth round: pruning inside the move loop

Children per node at level 14 (edge counts, deep single searches): the target searches about 7 reduced later moves
per node that enters the move loop, c11 about 10 - the target skips more moves inside the loop (futility on the
reduced depth up to a reduced depth of 12, pruning by history), Qapla only by futility below remaining depth 7 on the
full depth.

| step | change | d28 | per ply 24-28 | reduced later moves per loop node (level 14) | result |
|---|---|---|---|---|---|
| c11 | - | 4.04 M | 1.30 | 9.6 | |
| c26 | c11 + move loop futility on the reduced depth (`futExpLmrDepth` 1) below reduced depth 12 (`futExpDepthLimit` 12), Qapla's margins | 4.07 M | 1.34 | **6.3** (target 7) | loop width as the target; nodes and growth unchanged |
| c27 | c26 + history pruning of quiet moves below -3500 x depth (`histExpFactor`) | 4.27 M | 1.33 | 6.6 | **negative** |
| c28 | c26 + IIR off | 28.0 M | 1.65 | - | **negative**: the growth moves into the long lines entirely |
| c29 | c26 + IIR in PV and cut nodes only, from depth 6 | 7.88 M | 1.36 | - | **negative** |

What brings what:
- Futility on the reduced depth brings the number of later moves searched per loop node to the target's, but the
  tree does not get smaller - the moves it skips were cheap.
- History pruning adds nothing on top.
- With the loop as wide as the target's, the nodes ending before the loop as many as (or more than) the target's,
  and the nodes at depth 28 as the target's, the growth from depth 24 on stays at 1.30-1.34 against 1.19. The
  difference that remains is the shape of the tree (fifth round): Qapla's lines stay short and a deeper iteration
  grows in the thin tail; removing the cause (IIR in all nodes) gives the target's shape but a tree several times
  larger in every combination tried.

## Seventh round: singular extension details

| step | change | d28 | per ply 24-28 | result |
|---|---|---|---|---|
| c30 | c11 + singular extension in non-PV nodes + multi cut (`seExpMultiCut`; it ends 2-3 % of the nodes at level 12-20, as the target) | 7.10 M | 1.38 | **negative** |
| c31 | c30 + a second ply of extension when every other move stays 30 cp below the singular window (`seExpDoubleMargin` 30) | 7.76 M | 1.38 | **negative** |

| c32 | c11 + captures and checks reduced (`lmrExpCaptureOn` 1, `lmrExpCaptureMinus` 16, `lmrCheckOffset` 0, `lmrCheckDivisor` 400) | 5.90 M | 1.41 | **negative** |
| c33 | c32 + move loop futility on the reduced depth (as c26) | 4.13 M | 1.34 | **negative**: as c11 |

A pattern over the rounds: more reduction outside the PV (larger additive reduction, least reduction, captures,
checks) lowers the nodes at middle depth but raises the growth at large depth - the reduced lines catch up with
every iteration. The only reduction that lowered the deep growth was the one in PV nodes (c4), excluded by the
constraint.

## State after seven rounds

Reached within the constraint (c11, c26): nodes at depth 28 as the target; the share of nodes ending before the
move loop and the number of reduced later moves per loop node at or near the target's; growth per ply up to depth
24 at or below the target's. Not reached: the growth from depth 24 on (1.29-1.34 against 1.19). In the target a
deeper iteration grows evenly at every ply and half of its nodes lie beyond ply 20; in Qapla the lines stay short
and the growth collects in the thin tail. The one change that gives the target's shape (no IIR in all nodes)
makes the tree several times larger in every combination tried; singular extension in non-PV nodes lowers the deep
growth somewhat but nearly doubles the nodes.

## Eighth round: reductions without the cap at 7 plies

The edge counts capped the depth drop at 7 plies; with the cap at 15 (Qapla diag `DROPS` 16, the target's counter
the same) the mean drop of later moves by move number (2 / 3 / 4 / 5 / 6-8 / 9-15 / 16+):

| level | type | target | c11 |
|---|---|---|---|
| 12-16 | cut | 5.2 / 6.5 / 7.4 / 8.1 / 8.8 / 9.7 / 10.4 | 3.0 / 3.0 / 3.3 / 4.2 / 6.7 / 10.1 / 10.9 |
| 12-16 | all | 2.5 / 3.6 / 4.5 / 5.1 / 5.7 / 6.7 / 7.7 | 2.0 / 2.2 / 2.7 / 3.3 / 5.1 / 8.5 / 9.7 |
| 23-26 | all | 2.0 / 3.2 / 4.2 / 4.8 / 5.7 / 6.8 / 8.0 | 1.7 / 2.1 / 2.5 / 2.7 / 4.4 / 7.7 / 8.9 |
| 27-31 | all | 1.7 / 2.9 / 3.8 / 4.5 / 5.4 / 6.6 / 7.9 | - |

- The target's reduction does not grow with the depth (all nodes: the same at level 12 to 31; cut nodes slightly
  falling). A reduction growing with the depth is not what flattens its deep growth.
- c11 broke the constraint in all nodes: late moves (9-15, 16+) about 2 plies more than the target, early moves less.

| step | change | d28 | per ply 24-28 | result |
|---|---|---|---|---|
| c34 | c11 with the all-node reduction bounded at 6 plies (`lmrExpAllMax` 6): late moves 6.8 / 6.9 as the target | 5.79 M | 1.36 | within the constraint; nodes 1.5 times the target's |

Corrected state: within the constraint the best variant is c34 (or c11 with the bound) - nodes at depth 28 about
1.5 times the target's, growth at depth 24-28 1.36 against 1.19. Part of c11's result came from late moves reduced
more than allowed.

| step | change | d28 | per ply 24-28 | result |
|---|---|---|---|---|
| c36 | c34 base with the early moves reduced up to the target's: additive 6 plies cut, 3.5 plies all (`lmrExpCutAdd` 96, `lmrExpAllAdd` 56), all-node bound 7 | 5.16 M | 1.34 | cut 3.9 / 3.9 / 4.4 / 5.5 / 8.3 / 10.7 / 11.1, all 2.5 / 2.7 / 3.4 / 4.0 / 6.0 / 7.8 / 7.9 |
| **c35** | c36 + captures reduced like quiet moves less 1 ply | **5.10 M** | **1.30** | best within the constraint so far |

Remaining difference in the move numbers: moves 2 and 3 are searched at full depth in about half of the cases
(captures and checks of the move ordering's front; the target 8-36 %).

## Uncertainty of the deep growth measure

Per position growth per ply from depth 24 to 28, geometric mean over the 20 positions and its 95 % range:

| | per ply 24-28 | 95 % range |
|---|---|---|
| target | 1.19 | 1.14 - 1.24 |
| c11 | 1.30 | 1.24 - 1.36 |
| c34 | 1.36 | 1.28 - 1.45 |
| c35 | 1.30 | 1.22 - 1.39 |
| c37 (c35 + checks reduced, divisor 300) | 1.36 | 1.31 - 1.42 |

With 20 positions the deep growth carries about ±0.06-0.08. Most differences between the variants from the third
round on (1.24-1.41) lie inside that range: the verdicts "negative" there mean "no gain shown", not "worse". What
stands: the large effects on the nodes (base -> c4 about a fifth, IIR off six times) and the gap to the target at
depth 24-28. Measured from here on 100 positions.

## 100 positions: the main result

Same measure on 100 game positions (`game-positions-100.txt`), growth per ply (geometric mean, 95 % range):

| depth | target | Qapla base | Qapla c35 |
|---|---|---|---|
| 16-20 | 1.43 (1.39-1.47) | 1.44 (1.42-1.47) | 1.37 (1.34-1.40) |
| 20-24 | 1.29 (1.26-1.32) | 1.40 (1.37-1.43) | 1.37 (1.34-1.41) |
| 22-26 | 1.25 (1.23-1.27) | 1.38 (1.35-1.41) | 1.37 (1.34-1.41) |
| 24-28 | 1.22 (1.20-1.24) | - | 1.34 (1.30-1.38) |
| nodes at depth 24 | 1.56 M | 9.15 M | 1.56 M |

- In the target the growth per ply falls with the depth (1.43 -> 1.22). In Qapla it stays flat at about 1.37-1.40,
  in the base and in c35 alike.
- All changes up to c35 lower the nodes by a constant factor (about a sixth at depth 24, to exactly the target's)
  and leave the growth at large depth unchanged.
- The lever for the deep branching is something whose effect grows with the depth in the target; none of the
  mechanisms tried so far, alone or combined, does that in Qapla.

## Ablation in the target engine: which mechanism makes its growth fall with the depth

Instead of guessing in Qapla, one mechanism at a time switched off in the target engine (100 positions, depth 28,
growth per ply with 95 % range):

| target without | 16-20 | 20-24 | 24-28 | nodes d28 |
|---|---|---|---|---|
| - (complete) | 1.43 ±0.04 | 1.29 ±0.03 | 1.22 ±0.02 | 3.46 M |
| singular extension | 1.36 ±0.02 | 1.30 ±0.03 | 1.25 ±0.02 | 1.11 M |
| internal iterative reduction | 1.43 ±0.04 | 1.29 ±0.03 | 1.22 ±0.02 | 4.01 M |
| null move | 1.48 ±0.04 | 1.32 ±0.03 | 1.26 ±0.03 | 5.23 M |
| ProbCut | 1.43 ±0.04 | 1.29 ±0.02 | 1.24 ±0.02 | 3.20 M |
| reverse futility (2 positions stopped after 30 min) | 1.40 ±0.03 | 1.29 ±0.03 | 1.22 ±0.02 | 4.99 M |
| depth term of the reduction (frozen at depth 10) | 1.47 ±0.04 | 1.29 ±0.03 | 1.25 ±0.02 | 4.57 M |
| move count pruning | 1.44 ±0.04 | 1.27 ±0.03 | 1.22 ±0.02 | 3.30 M |
| move loop futility | 1.43 ±0.04 | 1.29 ±0.02 | 1.23 ±0.02 | 5.17 M |
| history term of the reduction | 1.42 ±0.04 | 1.30 ±0.02 | 1.21 ±0.02 | 3.48 M |
| **tt cutoffs in non-PV nodes** | **1.54 ±0.04** | **1.38 ±0.03** | **1.30 ±0.02** | **14.7 M** |
| (Qapla c35) | 1.37 ±0.03 | 1.37 ±0.04 | 1.34 ±0.04 | 5.07 M |

- Only without tt cutoffs does the target lose its falling growth: 1.30 at depth 24-28, about Qapla's, and four times
  the nodes. Every other mechanism changes the node count, none the fall of the growth.
- The target's cutoff condition accepts an entry whose value is at or below beta already when it was searched one
  ply shallower than the node needs; a value above beta needs the full depth. A deeper iteration can therefore take
  over the fail-low results of the previous one directly. Qapla requires the full depth for every entry.
  (Corrected below: this reading of the condition is wrong.)

### Correction of the ablation reading, and two tt measurements in Qapla

The reading above does not hold. Without tt cutoffs the target's growth still falls with the depth, from 1.54 to
1.30, by as much as with them (1.43 to 1.22). The cutoffs lower its growth at every depth; they do not carry the
fall. None of the single ablations removes the fall.

**Fail-low entries one ply shallower accepted (Qapla, option ttExpShallowFailLow).** An entry whose value is at or
below beta cuts already when it was searched one ply shallower than the node needs.

| | 16-20 | 20-24 | 24-28 | nodes d24 |
|---|---|---|---|---|
| base | 1.44 ±0.03 | 1.40 ±0.03 | - | 9.15 M |
| base + shallower fail-low | 1.44 ±0.03 | 1.42 ±0.03 | - | 8.05 M |
| c35 | 1.37 ±0.03 | 1.37 ±0.04 | 1.34 ±0.04 | 1.56 M |
| c38 = c35 + shallower fail-low | 1.34 ±0.03 | 1.34 ±0.04 | 1.41 ±0.04 | 1.21 M |

Negative for the growth: fewer nodes by a constant factor, the growth per ply unchanged.

**What the tt cutoffs save, Qapla against the target.** Nodes without tt cutoffs in non-PV nodes divided by nodes
with them, same positions and depth:

| depth | Qapla base | target |
|---|---|---|
| 16 | 1.61 | 1.87 |
| 20 | 1.88 | 2.53 |
| 24 | 2.19 | 3.28 |

Growth per ply without tt cutoffs: Qapla 1.50 ±0.03 / 1.44 ±0.03 (16-20 / 20-24), target 1.54 ±0.04 / 1.38 ±0.03 /
1.30 ±0.02. The cutoffs take about 0.04-0.06 off Qapla's growth per ply and about 0.08-0.11 off the target's. Their
effect grows with the depth in both engines, in the target clearly faster. That is one lever with an effect growing
with the depth; where the difference lies (which entries survive in the table, what is stored, the depth stored)
is the next question.

**Depth-preferred replacement and a larger table (Qapla).** Two causes on the side of the table, both negative:

| | 16-20 | 20-24 | 24-28 | nodes |
|---|---|---|---|---|
| base | 1.44 ±0.03 | 1.40 ±0.03 | - | 9.15 M (d24) |
| base, an entry with a move no longer replaces a deeper one (ttExpReplace) | 1.44 ±0.03 | 1.42 ±0.04 | - | 9.60 M (d24) |
| base, Hash 256 instead of 32 | 1.43 ±0.02 | 1.41 ±0.03 | - | 9.55 M (d24) |
| c35 | 1.37 ±0.03 | 1.37 ±0.04 | 1.34 ±0.04 | 5.07 M (d28) |
| c39 = c35 + depth-preferred replacement | 1.37 ±0.03 | 1.38 ±0.04 | 1.32 ±0.04 | 4.73 M (d28) |

Neither the replacement rule nor the size of the table limits what the tt cutoffs save in Qapla.

## Unreduced later moves at large remaining depth

The edge counts of the existing runs (c35 against the target, depth 28, 100 positions) show where Qapla's tree is
wider at large remaining depth. Later moves searched without reduction, per node at level p:

| p | target | Qapla c35 |
|---|---|---|
| 16 | 0.06 | 0.33 |
| 19 | 0.07 | 0.41 |
| 22 | 0.08 | 0.49 |

In Qapla these are mostly later captures (0.20 per node), checks (0.07) and quiet moves with a reduction of 0 (0.08).
In the target nearly every later move is reduced at this depth, also captures and checks; the reduction of early
later moves grows with the depth there.

| step | change | 16-20 | 20-24 | 24-28 | d28 | result |
|---|---|---|---|---|---|---|
| c35 | - | 1.37 ±0.03 | 1.37 ±0.04 | 1.34 ±0.04 | 5.07 M | |
| c40 | c35 + later captures get the node type addition of quiet moves (`lmrExpCaptureAdd`) | 1.35 ±0.03 | 1.34 ±0.03 | 1.34 ±0.03 | 4.39 M | fewer nodes, growth unchanged |
| c41 | c40 + checks reduced like captures (`lmrExpCheckMode` 1) | 1.35 ±0.03 | 1.33 ±0.03 | 1.36 ±0.04 | 4.47 M | **negative** on top of c40 |

Reducing the later captures lowers the nodes by about a seventh, by a constant factor again; the unreduced later
moves per node drop, the growth stays.

## Wasted PV re-searches

A later move of a PV node whose null window search ends above alpha is searched again with the full window. When that
search ends at or below alpha the re-search was wasted ("refuted"). Share of all nodes spent inside such re-searches,
summed over 100 positions:

| depth | target: confirmed / refuted | Qapla base | Qapla c35 |
|---|---|---|---|
| 16 | 15 % / 15 % | 24 % / 22 % | 25 % / 30 % |
| 20 | 17 % / 21 % | 26 % / 25 % | 28 % / 37 % |
| 24 | 19 % / 25 % | 27 % / 32 % | 33 % / 44 % |

Re-searches per million nodes at depth 24: target 555 confirmed / 276 refuted, c35 1422 / 970; PV nodes 0.50 % of
all nodes in the target, 1.73 % in c35.

- The refuted share grows with the depth in every engine, in c35 fastest: at depth 24 almost half of c35's tree is
  spent on re-searches that change nothing. This is an effect that grows with the depth, the kind looked for.
- c35 has three times the re-searches per node of the target. Its non-PV nodes prune and reduce much more than its
  PV nodes; a null window search then reports a move above alpha that the PV search does not confirm.
- Candidate: the addition of 6 plies to the reduction of later moves in cut nodes (`lmrExpCutAdd` 96). The child of
  a later PV move is such a cut node; with its later moves reduced to depth 1 at large depth it misses refutations.
  At level 16 half of c35's cut node later moves are reduced by 14 plies or more, the target's spread over 6-14.

**Smaller addition in cut nodes.** The same as c35 with the cut node addition at 2.5 plies (c42, the target's) and
4 plies (c43) instead of 6:

| step | cut addition | 16-20 | 20-24 | 24-28 | d24 | d28 | refuted re-searches d20 / d24 |
|---|---|---|---|---|---|---|---|
| target | - | 1.43 ±0.04 | 1.29 ±0.03 | 1.22 ±0.02 | 1.56 M | 3.46 M | 21 % / 25 % |
| c35 | 6 plies | 1.37 ±0.03 | 1.37 ±0.04 | 1.34 ±0.04 | 1.56 M | 5.07 M | 37 % / 44 % |
| c43 | 4 plies | 1.33 ±0.03 | 1.33 ±0.03 | 1.32 ±0.03 | 1.29 M | 3.88 M | 31 % / 35 % |
| **c42** | **2.5 plies** | **1.32 ±0.02** | **1.31 ±0.03** | **1.31 ±0.03** | **1.10 M** | **3.27 M** | **27 % / 30 %** |

- **Less reduction in cut nodes gives a smaller tree.** c42 reduces less than c35 and has a third fewer nodes at
  depth 28, fewer than the target. The wasted re-searches fall from 44 % to 30 % of the tree at depth 24.
- The growth from depth 24 on drops from 1.34 to 1.31, the first step at large depth that also lowers the nodes and
  stays within the constraint. The target's 1.22 is not reached.
- Lesson: a reduction that is too large where a refutation is expected costs more in re-searches above than it saves
  below. Further steps go towards the target's values where Qapla is more aggressive, measured by the wasted
  re-searches.

**Smaller addition in all nodes (negative).** On c42, the all node addition at 1.5 plies (c44) or 0 (c45) instead of
3.5:

| step | all addition | 24-28 | d28 | refuted re-searches d24 |
|---|---|---|---|---|
| c42 | 3.5 plies | 1.31 ±0.03 | 3.27 M | 30 % |
| c44 | 1.5 plies | 1.35 ±0.04 | 5.23 M | 37 % |
| c45 | 0 | 1.40 ±0.04 | 6.57 M | 38 % |

The reduction in all nodes saves what it costs: there is no refutation to miss there. Cut and all nodes behave
oppositely, the addition stays 2.5 plies in cut nodes and 3.5 plies in all nodes.

**Reverse futility back towards the target's margin.** c42 prunes with 15 cp per ply up to level 18, about three
times as aggressive as the target (about 45 cp per ply in Qapla's units, up to level 13). On c42:

| step | reverse futility | 16-20 | 20-24 | 24-28 | d28 | refuted re-searches d24 |
|---|---|---|---|---|---|---|
| c42 | 15 cp per ply, up to level 18 | 1.32 ±0.02 | 1.31 ±0.03 | 1.31 ±0.03 | 3.27 M | 30 % |
| c46 | 45 cp per ply, up to level 13 | 1.37 ±0.03 | 1.32 ±0.03 | 1.30 ±0.03 | 6.00 M | 33 % |
| c47 | 45 cp per ply, up to level 18 | 1.37 ±0.03 | 1.33 ±0.03 | 1.31 ±0.03 | 6.30 M | 34 % |

- The target's margin nearly doubles the nodes; the growth at large depth stays the same.
- With it the growth falls with the depth (1.37 -> 1.32 -> 1.30), the shape of the target's curve, at a higher level.
- The small margin of c42 lies outside the constraint; a margin in between (30 cp) is measured next.

| step | reverse futility | 16-20 | 20-24 | 24-28 | d28 | refuted re-searches d24 |
|---|---|---|---|---|---|---|
| c48 | 30 cp per ply, up to level 13 | 1.33 ±0.03 | 1.33 ±0.03 | 1.29 ±0.03 | 5.01 M | 31 % |
| c49 | 30 cp per ply, up to level 18 | 1.34 ±0.03 | 1.33 ±0.03 | 1.27 ±0.03 | 4.94 M | 32 % |

c49 has the lowest growth at depth 24-28 so far (1.27), with half again c42's nodes; slightly more aggressive than
the target, within the constraint.

## Correction: aspiration fails of the target

The third round compared the share of iterations with a root fail by the bound info lines. The target prints these
lines only above 10 M nodes, so its fails were not seen. Counted by a diagnostic line of its own on every fail
(depth 20-28, 100 positions):

| | fails high / low per iteration | no fail | fail high only | fail low only | both |
|---|---|---|---|---|---|
| target | 1.66 / 0.89 | 34 %, growth 1.15 | 17 %, 1.24 | 1 %, 1.41 | 48 %, 1.37 |
| c42 | 0.35 / 0.36 | 46 %, 1.23 | 25 %, 1.38 | 25 %, 1.40 | 4 %, 1.59 |
| c49 | 0.33 / 0.36 | 53 %, 1.22 | 21 %, 1.42 | 24 %, 1.40 | 3 %, 1.59 |

- The target fails far more often than Qapla (two thirds of its iterations, 2.5 fails each on average), not less.
  The statement of the third round ("a few per cent in the target") is wrong, and so is the conclusion drawn from it.
- What differs is the price of a fail high: an iteration that only failed high costs the target little more than one
  without a fail (1.24 against 1.15), Qapla a lot (1.38-1.42 against 1.22). The target searches the pass after a fail
  high one ply shallower per fail high.
- The test of this in the third round (c16, 20 positions, total growth only) is repeated on 100 positions.

**The pass after a fail high one ply shallower, repeated (negative).**

| step | change | 16-20 | 20-24 | 24-28 | d28 |
|---|---|---|---|---|---|
| c42 | - | 1.32 ±0.02 | 1.31 ±0.03 | 1.31 ±0.03 | 3.27 M |
| c50 | c42 + one ply less per fail high (`awExpFailHighReduce` 1) | 1.32 ±0.04 | 1.30 ±0.03 | 1.28 ±0.03 | 3.30 M |
| c49 | - | 1.34 ±0.03 | 1.33 ±0.03 | 1.27 ±0.03 | 4.94 M |
| c51 | c49 + the same | 1.35 ±0.05 | 1.30 ±0.03 | 1.27 ±0.04 | 4.62 M |

The fails get fewer (0.76 -> 0.60 per iteration at depth 24-28), but the next full depth iteration pays what the
shallower pass saved; growth and nodes stay within the uncertainty. The price of a fail high in Qapla is not the
depth of the pass after it.

Note on resolution: with 100 positions a growth per ply is known to about ±0.03; two runs differing by less than
about 0.04 are not distinguishable. The target's 1.22 against c49's 1.27 is just at that limit.

**Later captures on c49.** The edge weights of c49 still show later captures searched unreduced as a large share.

| step | change | 16-20 | 20-24 | 24-28 | d28 |
|---|---|---|---|---|---|
| c49 | - | 1.34 ±0.03 | 1.33 ±0.03 | 1.27 ±0.03 | 4.94 M |
| c52 | c49 + captures with the node type addition | 1.35 ±0.03 | 1.30 ±0.02 | 1.30 ±0.03 | 4.56 M |
| c53 | c52 without the capture minus of one ply | 1.34 ±0.02 | 1.34 ±0.03 | 1.27 ±0.03 | 4.21 M |

Fewer nodes by a constant factor (-15 %), the growth within the uncertainty. c53 is the new base.

**Later root moves searched reduced first (negative).** The target reduces later root moves; Qapla searches them at
full depth. Option `rootExpLmr`: a later root move is first searched with the PV node reduction, then as before.

| step | change | 16-20 | 20-24 | 24-28 | d28 |
|---|---|---|---|---|---|
| c53 | - | 1.34 ±0.02 | 1.34 ±0.03 | 1.27 ±0.03 | 4.21 M |
| c54 | c53 + root reduction | 1.35 ±0.03 | 1.33 ±0.03 | 1.30 ±0.03 | 4.50 M |
| c42 | - | 1.32 ±0.02 | 1.31 ±0.03 | 1.31 ±0.03 | 3.27 M |
| c55 | c42 + root reduction | 1.33 ±0.02 | 1.30 ±0.03 | 1.32 ±0.03 | 3.31 M |

The later root moves are not where the growth comes from.

PV nodes per search grow by about the same factor per ply in both engines (target 1.27 / 1.20 at 16-20 / 20-24,
c53 1.23 / 1.24); Qapla has about twice as many at every depth, a constant factor.

## Depth 32

Target, c53 and c42 searched to depth 32 (100 positions):

| | 16-20 | 20-24 | 24-28 | 28-32 | d24 | d28 | d32 |
|---|---|---|---|---|---|---|---|
| target | 1.43 ±0.04 | 1.29 ±0.03 | 1.22 ±0.02 | 1.21 ±0.02 | 1.56 M | 3.46 M | 7.36 M |
| c53 | 1.34 ±0.02 | 1.34 ±0.03 | 1.27 ±0.03 | 1.31 ±0.04 | 1.63 M | 4.21 M | 12.5 M |
| c42 | 1.32 ±0.02 | 1.31 ±0.03 | 1.31 ±0.03 | 1.31 ±0.04 | 1.10 M | 3.27 M | 9.52 M |

- c53's 1.27 at 24-28 was low by chance: from 28 to 32 it grows 1.31 again. Qapla's growth settles at about 1.31 and
  stays there, the target's keeps falling slowly (1.21). The gap at large depth is about 0.10 per ply, outside the
  uncertainty.
- The edge weights at a growth of 1.2 (each child weighted by 1.2^-drop) sum to 0.90-1.04 per node at levels 8-12 in
  the target and to 1.65-1.71 in c53. The largest part of the excess are the later moves of all nodes (0.75-0.79
  against 0.34-0.50) and of cut nodes (0.29-0.38 against 0.14-0.17).

**Move loop futility on the reduced depth, to depth 32 (negative).**

| step | change | 20-24 | 24-28 | 28-32 | d32 |
|---|---|---|---|---|---|
| c53 | - | 1.34 ±0.03 | 1.27 ±0.03 | 1.31 ±0.04 | 12.5 M |
| c56 | c53 + futility on the reduced depth below 12 | 1.32 ±0.03 | 1.29 ±0.03 | 1.30 ±0.04 | 11.7 M |
| c57 | the same below 16 | 1.31 ±0.03 | 1.29 ±0.03 | 1.32 ±0.04 | 12.4 M |

The edge weight of the all node later moves falls by a third (0.75 -> 0.53 at level 8), nodes and growth stay. The
edge weights are no reliable guide to the growth: they leave out what the tt cutoffs take away.

**Correction: the tt cutoff condition of the target.** It cuts with an entry whose value is at or below beta when
the entry was searched at least as deep as the node needs, and with a value above beta only when the entry was
searched at least one ply deeper. It is stricter than Qapla's for fail highs, never looser. The option
`ttExpShallowFailLow` therefore tested a condition that the target does not have; that the target's tt saves more
is not due to its cutoff condition.

**Later quiet moves reduced one ply more when the tt move is a capture (negative).** On c53, option `lmrExpTTCapture`
16 (the target has this term): 1.33 / 1.33 / 1.28 / 1.30 (±0.03) at 16-20 / 20-24 / 24-28 / 28-32, 12.5 M at depth
32 - unchanged.

Every pruning and reduction setting tried on c42/c53 ends at a growth of about 1.30 from depth 24 on. The fourth
round showed the other difference: the target's lines are long (half of its nodes beyond ply 20), Qapla's short.
Singular extension in non-PV nodes was the one change that moved that shape; it is measured again on c53 to depth 32.

**Singular extension in non-PV nodes on c53, to depth 32 (negative).**

| step | change | 16-20 | 20-24 | 24-28 | 28-32 | d32 |
|---|---|---|---|---|---|---|
| c53 | - | 1.34 ±0.02 | 1.34 ±0.03 | 1.27 ±0.03 | 1.31 ±0.04 | 12.5 M |
| c59 | c53 + singular extension in non-PV nodes | 1.35 ±0.02 | 1.32 ±0.03 | 1.31 ±0.03 | 1.29 ±0.03 | 24.6 M |
| c60 | c59 + multi cut + double extension (margin 50) | 1.38 ±0.03 | 1.32 ±0.03 | 1.31 ±0.03 | 1.30 ±0.03 | 18.6 M |

Twice the nodes, the growth at about 1.30 like every other variant. The PV nodes halve (0.88 % -> 0.51 % at depth
28), the re-search shares stay.

## Search or evaluation?

c53's search with the evaluation of the target engine (c61; values checked: real evaluations, not 0):

| | 16-20 | 20-24 | 24-28 | d28 |
|---|---|---|---|---|
| target | 1.43 ±0.04 | 1.29 ±0.03 | 1.22 ±0.02 | 3.46 M |
| c53, Qapla's evaluation | 1.34 ±0.02 | 1.34 ±0.03 | 1.27 ±0.03 | 4.21 M |
| c61, c53 with the target's evaluation | 1.33 ±0.03 | 1.31 ±0.02 | 1.26 ±0.02 | 3.63 M |

The growth is the same with either evaluation: the difference lies in the search, not in the evaluation. (With the
other evaluation the root fails less often, 28 % of the iterations at depth 24-28 instead of 46 %, without changing
the growth.)

## Long lines: extensions

Ply profile of the iterations of depth 24-28 and 28-32 (growth of the nodes at each ply from the root):

| | p4 | p8 | p12 | p16 | p20 | p24 | p28 | nodes beyond ply 20 |
|---|---|---|---|---|---|---|---|---|
| target 24-28 | 1.08 | 1.11 | 1.12 | 1.15 | 1.18 | 1.20 | 1.23 | 54 % |
| c53 24-28 | 1.07 | 1.17 | 1.22 | 1.30 | 1.47 | 1.89 | 2.05 | 22 % |
| target 28-32 | 1.10 | 1.14 | 1.15 | 1.18 | 1.23 | 1.24 | 1.23 | 58 % |
| c53 28-32 | 1.09 | 1.25 | 1.33 | 1.37 | 1.42 | 1.57 | 1.81 | 35 % |

The target's deeper iteration grows evenly over all plies and more than half its nodes lie beyond ply 20; Qapla's
grows mostly far from the root. Singular extension in non-PV nodes (c59), multi cut (c60) and the other evaluation
(c61) leave Qapla's shape unchanged (19 % beyond ply 20).

Edges whose child keeps the parent's depth (extended by one ply against a normal move), share of all edges from
level 4 on: **target 4.0 %, c53 0.1 %** (c59 0.7 %). In the target they come from later moves whose reduction is
negative (1.9 %: a move with a very good history searched one ply deeper), from the re-search after a reduced
search that came back far above the best value (1.0 %, one ply deeper) and from the singular extension of the first
move (0.9 %). Qapla has neither of the first two: its reduction never goes below 0 and the re-search always uses
the normal depth. Both are measured next as options (`lmrExpNeg`, `lmrExpDeeper`).

**Later moves one ply deeper (first round).** On c53, to depth 32:

| step | change | 20-24 | 24-28 | 28-32 | d32 | extended edges |
|---|---|---|---|---|---|---|
| target | - | 1.29 ±0.03 | 1.22 ±0.02 | 1.21 ±0.02 | 7.36 M | 4.0 % |
| c53 | - | 1.34 ±0.03 | 1.27 ±0.03 | 1.31 ±0.04 | 12.5 M | 0.07 % |
| c62 | reduction with history and node addition below -1 ply: one ply deeper (`lmrExpNeg`) | 1.33 ±0.03 | 1.28 ±0.03 | 1.30 ±0.04 | 12.3 M | 0.07 % |
| c63 | re-search one ply deeper after a reduced search 20 cp + depth above the best value (`lmrExpDeeper`) | 1.31 ±0.03 | 1.29 ±0.03 | 1.30 ±0.04 | 13.4 M | 0.84 % |
| c64 | both | 1.31 ±0.03 | 1.30 ±0.03 | 1.29 ±0.04 | 13.4 M | 0.85 % |
| c65 | c62 with the threshold at 0 | 1.31 ±0.03 | 1.32 ±0.03 | 1.30 ±0.04 | 12.7 M | 0.08 % |
| c66 | c62 with the threshold at +1 ply | 1.36 ±0.03 | 1.28 ±0.03 | 1.28 ±0.04 | 11.8 M | 0.12 % |

- The negative reduction is almost never reached: the node type addition (2.5 / 3.5 plies) lifts every reduction
  above it. Measured next without the addition in the condition.
- The deeper re-search extends a fifth of what the target extends; the nodes rise, the growth stays.

**Later moves one ply deeper, without the node addition in the condition.**

| step | change | 20-24 | 24-28 | 28-32 | d32 | extended edges | nodes beyond ply 20 (24-28) |
|---|---|---|---|---|---|---|---|
| target | - | 1.29 ±0.03 | 1.22 ±0.02 | 1.21 ±0.02 | 7.36 M | 4.0 % | 54 % |
| c53 | - | 1.34 ±0.03 | 1.27 ±0.03 | 1.31 ±0.04 | 12.5 M | 0.07 % | 22 % |
| c67 | base reduction less history below -1 ply: one ply deeper | 1.33 ±0.03 | 1.29 ±0.03 | 1.29 ±0.03 | 12.2 M | 0.26 % | 22 % |
| c68 | the same below 0 | 1.32 ±0.03 | 1.30 ±0.03 | 1.30 ±0.03 | 17.4 M | 3.5 % | 25 % |

c68 extends about as many edges as the target. The nodes rise by 40 %, the growth and the shape of the tree stay:
the long lines of the target do not come from the number of its extensions.

**Internal iterative reduction only in PV and cut nodes from depth 6 (c69, negative).** On c53: 1.34 / 1.39 / 1.34 /
1.36 (±0.03-0.04) at 16-20 / 20-24 / 24-28 / 28-32, 28.8 M at depth 32 (2.3 times c53), 31 % of the nodes beyond
ply 20. Longer lines, larger growth.

## The target with several mechanisms off at once

Instead of one mechanism at a time, six at once (singular extension, IIR, ProbCut, move count pruning, move loop
futility, history term of the reduction), 100 positions to depth 26; growth per ply on the 98 positions common to all
three runs:

| | 14-18 | 18-22 | 22-26 | d24 | nodes beyond ply 20 (20-24) |
|---|---|---|---|---|---|
| target | 1.52 ±0.04 | 1.36 ±0.03 | 1.25 ±0.02 | 1.56 M | 45 % |
| target without the six | 1.39 ±0.03 | 1.34 ±0.02 | 1.27 ±0.02 | 1.32 M | 4 % |
| c53 | 1.34 ±0.03 | 1.35 ±0.03 | 1.29 ±0.03 | 1.63 M | 9 % |

- Without the six mechanisms the target's growth still falls with the depth, its tree is even smaller at depth 24.
  None of them, alone or together, makes the fall; it lies in what remains: the reduction formula over depth and move
  number, null move, reverse futility, the tt and the move ordering.
- The long lines go away with the six (4 % of the nodes beyond ply 20 instead of 45 %); the growth does not change.
  The shape of the tree is not what decides the growth - the line of investigation "long lines" is closed.
- The target's remaining core is measured next with everything off but the tt cutoffs.

The core run without null move and reverse futility as well was stopped: the tree grew several hundred times (23 M
nodes at depth 14 in one position), depth 22 was out of reach. Instead seven mechanisms off (the six above and the
depth term of the reduction frozen at depth 10), null move, reverse futility and tt on, to depth 26 (98 positions):

| | 14-18 | 18-22 | 22-26 | d24 |
|---|---|---|---|---|
| target | 1.52 ±0.04 | 1.36 ±0.03 | 1.25 ±0.02 | 1.75 M |
| target without the six | 1.39 ±0.03 | 1.34 ±0.02 | 1.27 ±0.02 | 1.43 M |
| target without the six and with the depth term frozen | 1.40 ±0.03 | 1.34 ±0.02 | 1.31 ±0.02 | 1.57 M |
| c53 | 1.34 ±0.03 | 1.35 ±0.03 | 1.29 ±0.03 | 1.63 M |

With the reduction no longer growing with the depth the target's growth nearly stops falling (1.31 at 22-26, Qapla's
level). The reduction growing with the depth carries part of the fall. Qapla's all node reduction is bounded at
7 plies (`lmrExpAllMax`): its mean drop stays at 7.1-7.3 from level 12 to 24, the target's grows from 5.8 to 7.0.
A bound growing with the depth is measured next.

## Paired comparison: a measure three times sharper

Two runs on the same positions compared position by position (difference of the log growth per ply, mean and 95 %
range; `paired.py`) remove the spread between positions. The range shrinks from about ±3 % to ±1.5 %.

Against c53, factor on the growth per ply (below 1 = slower growth), depth 24-32:

| run | factor | run | factor |
|---|---|---|---|
| target | **0.944 (0.922-0.966)** | c42 | 1.015 (0.995-1.034) |
| c56 loop futility | 1.004 (0.987-1.021) | c58 tt capture | 1.002 (0.985-1.018) |
| c59 singular ext. non-PV | 1.005 (0.991-1.020) | c62 negative reduction | 0.999 (0.993-1.006) |
| c63 deeper re-search | 1.002 (0.982-1.021) | c68 extensions | 1.010 (0.994-1.027) |
| c69 IIR as the target | 1.044 (1.022-1.066) | c70 bound 4 + depth/4 | 0.990 (0.972-1.008) |
| c71 bound 3 + depth/3 | 0.996 (0.979-1.013) | | |

The target grows 5.6 % per ply slower; none of the Qapla variants moves the growth by more than about 1 %, except
c69 which makes it faster. (c70/c71 raise the mean all node drop at level 24 to 8.6 / 9.0 plies against the
target's 7.0.)

The ablations of the target, paired against the complete target (factor on its growth per ply, 22-28):

| off | factor | off | factor |
|---|---|---|---|
| **tt cutoffs non-PV** | **1.068 (1.053-1.084)** | **null move** | **1.028 (1.012-1.045)** |
| singular extension | 1.020 (1.003-1.038) | depth term of the reduction | 1.015 (0.999-1.031) |
| ProbCut | 1.006 | reverse futility | 0.995 |
| IIR | 0.998 | move count pruning | 0.994 |
| move loop futility | 1.001 | history term of the reduction | 0.995 |

Four mechanisms slow the target's growth measurably: tt cutoffs (7 %), null move (3 %), singular extension (2 %) and
the reduction growing with the depth (1.5 %). At level 20-24 the null move ends 31-35 % of the target's nodes and
16-20 % of c53's: measured next.

**Null move condition as the target's (negative).** The eval condition relaxed with the depth like the target's
(9 cp per ply below a constant of 187 cp, instead of 5 cp below 75 cp):

| step | change | paired factor 24-32 vs c53 | null cuts at level 12 / 20 | d32 |
|---|---|---|---|---|
| c72 | target's eval condition | 1.035 (1.014-1.057) | 6.5 % / 14.2 % | 19.8 M |
| c73 | c72 + verification from depth 20 | 1.028 (1.008-1.048) | 6.4 % / 14.1 % | 19.1 M |

Fewer null moves (the constant makes it stricter at small depth), faster growth. At level 20 the target tries the
null move in 48 % of its nodes and cuts in 73 % of the tries; c53 tries it in 31 % and cuts in 52 %. c53's
null move child is searched about 4 plies deep at depth 20, the target's about 8: the reduction is measured next.

**Null move reduction as the target's (negative).** 5 plies + depth/3 + 1 ply per 111 cp above beta, at most 6
(c74), and with verification from depth 20 (c75): paired factor 24-32 against c53 0.997 (0.978-1.017) and 1.003
(0.985-1.021); null cuts at level 20 unchanged at 16 %. The depth of the null move search is not the difference.

Why c53 does not try the null move (share of the nodes that reach the null move check, diagnostic `nullwhy`):

| level | eval below the margin | material | tt value below beta | tried |
|---|---|---|---|---|
| 8 | 65 % | 5 % | 2 % | 28 % |
| 12 | 51 % | 7 % | 5 % | 37 % |
| 16 | 45 % | 8 % | 9 % | 38 % |
| 20 | 30 % | 10 % | 11 % | 49 % |

## The lever: what the tt cutoffs save

The tt cutoffs in non-PV nodes switched off, paired against the same engine with them (factor on the growth per ply):

| | 16-21 | 21-26 |
|---|---|---|
| target | 1.076 (1.049-1.104) | 1.065 (1.046-1.084) |
| Qapla c53 | 1.015 (0.996-1.035) | 1.027 (1.004-1.050) |

The tt cutoffs slow the target's growth by 6.5-7.6 % per ply, Qapla's by 1.5-2.7 %. The difference, about 4-6 % per
ply, is about the whole gap between c53 and the target (5.6 %). Qapla's table does not do for its search what the
target's table does. Next: the outcome of every tt probe in non-PV nodes per level, in both engines (no entry, entry
too shallow, bound does not cut, cut).

**Outcome of the tt probe in non-PV nodes** (depth 24, 100 positions; "no value" = an entry holding only the static
eval, no search result):

| level | target: none / no value / too shallow / bound / cut | c53: none / too shallow / bound / cut | probes target / c53 |
|---|---|---|---|
| 2 | 52 / 17 / 19 / 6 / 6.1 % | 87 / 3 / 1 / 8.7 % | 23.4 M / 28.3 M |
| 8 | 26 / 30 / 34 / 4 / 6.2 % | 49 / 44 / 2 / 4.5 % | 6.6 M / 0.77 M |
| 12 | 15 / 32 / 44 / 4 / 5.4 % | 34 / 60 / 2 / 4.5 % | 2.9 M / 0.16 M |
| 20 | 5 / 21 / 65 / 4 / 4.4 % | 0 / 94 / 2 / 4.0 % | 256 k / 4.5 k |

- The share of probes that cut is about the same in both engines (4-9 %). Qapla's table is not worse per probe.
- The trees are distributed very differently: at level 12 the target has 18 times, at level 20 57 times as many
  non-PV nodes as c53, at level 2 slightly fewer. Its tree carries much of its mass at large remaining depth.
- One mechanism of the target not yet considered changes exactly the remaining depth: on entry of a node reached
  by a reduced move it adds one ply back when the reduction was 3 plies or more and the eval of the side that moved
  did not get worse, and takes one ply away when it got clearly worse. Measured next (`hindsightExp`).

**Depth of a node reached by a reduced move adjusted on entry (c76, negative).** +1 ply when the reduction was 3
plies or more and the eval of the side that moved did not get worse, -1 ply when the evals of both sides sum above
80 cp: paired factor against c53 1.001 (0.988-1.015) at 16-24, 0.999 (0.980-1.018) at 24-32; 13.7 M at depth 32.

**The tt split into what depends on its size and what does not** (Volker): a huge table rules out everything that
only keeps more entries; what remains independent of the size is the replacement of an entry of the same position.
Qapla always overwrites it; the target keeps it unless the new entry is exact, at most 3 plies shallower (2 plies
credit for a PV entry) or the old one is from a former search, and only takes over a new move. Both measured on c53
to depth 32: Hash 1024 instead of 32 (c77) and the target's rule for the same position (c78, `ttExpSameRule`).

| step | change | paired factor 16-24 vs c53 | 24-32 | d32 |
|---|---|---|---|---|
| c77 | Hash 1024 instead of 32 | 1.000 (0.988-1.013) | 1.008 (0.992-1.025) | 13.4 M |
| c78 | same position replaced as the target does | 0.998 (0.983-1.012) | 1.007 (0.989-1.025) | 12.7 M |

Both negative. Nothing that depends on the size of the table and not the replacement of an entry of the same position
changes the growth.

**What the tt cutoffs measure, read again.** Per probe both tables cut equally often, the size does not matter and
the replacement does not either. That the target loses much more without its tt cutoffs then says something about
its search, not its table: its tree visits the same positions at large remaining depth again and again (the probes
at level 12-20 are 18-57 times Qapla's at the same depth, its aspiration window fails 2.5 times per iteration), and
each such visit costs nothing as long as the tt answers it. Switched off, every visit becomes a search. Qapla visits
much less often, so its table has less to save. The tt is a condition of the target's way of searching, not a lever
of its own.

## Depth 36: the gap grows with the depth

| | 24-28 | 28-32 | 32-36 | d36 |
|---|---|---|---|---|
| target | 1.22 ±0.02 | 1.21 ±0.02 | 1.18 ±0.02 | 14.0 M |
| c53 | 1.27 ±0.03 | 1.31 ±0.04 | 1.32 ±0.04 | 38.4 M |

Paired, the target grows 2 % faster than c53 at 16-24, 5.6 % slower at 24-32 and 9.5 % slower at 28-36
(0.905, 0.882-0.928). Its growth keeps falling, c53's stays where it is. The cause is something that changes steadily
with the depth.

**Later moves searched per node entering its move loop** (by the node's type):

| level | cut: target | cut: c53 | all: target | all: c53 |
|---|---|---|---|---|
| 8 | 2.4 | 5.7 | 4.2 | 11.4 |
| 12 | 3.0 | 6.1 | 7.6 | 14.6 |
| 16 | 2.9 | 5.9 | 12.5 | 18.4 |
| 20 | 2.0 | 5.8 | 17.0 | 21.1 |
| 24 | 1.25 | 5.4 | 21.5 | 23.7 |

- In the target a cut node is refuted the sooner the deeper it is: at level 24 it needs 1.25 later moves, c53's
  needs 5.4 at every level. This changes with the depth in the target and not in Qapla.
- The mean reduction of the later moves is about equal (cut 9.5-10.4, all 7.0-7.3 plies at level 20-28 in both).
- Assumption to test: the target visits the same positions at large depth again and again (2.5 aspiration fails per
  iteration with a small window, tt probes at level 12-20 many times Qapla's), so its cut nodes there almost always
  have a reliable tt move. Measured next: c53 with a small aspiration window (c79) and in addition the pass after a
  fail high one ply shallower (c80).

**Small aspiration window (c79).** On c53 minimum 5 cp, 10 cp more per retry, 2 % of the value:

| | fails per iteration 24-28 | later moves per cut loop node, level 8 / 16 / 24 | paired factor 24-32 vs c53 |
|---|---|---|---|
| target | 2.5 | 2.4 / 2.9 / 1.25 | 0.944 |
| c53 | 0.8 | 5.7 / 5.9 / 5.4 | 1 |
| c79 | 1.7 | 5.2 / 4.5 / 2.95 | 0.999 (0.984-1.014) |

More revisits make the cut nodes at large depth much cheaper, as assumed - but the all nodes get wider
(23.7 -> 27.1 at level 24) and the growth stays. c80 (c79 + the pass after a fail high one ply shallower) gives no
usable measure: the shallower passes leave out the depth lines of many positions, only 41 of 100 are comparable
(0.976, 0.951-1.002). Next: an even smaller window (c81).

**Smaller still (c81, negative).** Minimum 2 cp, 6 cp per retry, 1 % of the value: 2.7 fails per iteration at
24-28 (the target's 2.5), later moves per cut loop node at level 24 2.4 (target 1.25), paired factor 24-32 against c53
1.012 (0.993-1.030). As many revisits as the target makes the cut nodes nearly as cheap; the growth does not move.

## The four mechanisms together

The target with the four mechanisms off that each slowed its growth measurably (tt cutoffs in non-PV nodes, null
move, singular extension, depth term of the reduction), 100 positions to depth 24:

| | 12-16 | 16-20 | 20-24 |
|---|---|---|---|
| target | 1.60 | 1.43 | 1.29 |
| target without the four | 1.60 | 1.56 | 1.50 |
| c53 | 1.38 | 1.34 | 1.34 |

Paired against the complete target: 1.030 (0.999-1.062) at 12-18, 1.135 (1.107-1.163) at 18-24. Without the four
the target's growth hardly falls any more; their single effects (7 + 3 + 2 + 1.5 %) add up to the combined 13.5 %.
These four carry the fall. Qapla has all four; its tt cutoffs act far more weakly (1.5-2.7 % against 7 %). The other
three are measured the same way in c53 next (options `nullExpOff`, `seExpOff`, `lmrExpDepthFreeze`).

**The four in Qapla.** Each switched off in c53, paired against c53, factor on the growth per ply at 22-28 (target
for comparison):

| off | target | c53 |
|---|---|---|
| tt cutoffs non-PV | 1.068 (1.053-1.084) | 1.027 (1.004-1.050) at 21-26 |
| null move | 1.028 (1.012-1.045) | **1.062 (1.038-1.087)** |
| singular extension | 1.020 (1.003-1.038) | 1.008 (0.987-1.029) |
| depth term of the reduction (frozen at 10) | 1.015 (0.999-1.031) | 1.019 (0.998-1.040) |

Null move and the depth term act in Qapla as much as in the target or more; only the tt cutoffs act far more weakly.
Since the table itself is not the reason (same cut rate per probe, size and same-position replacement irrelevant),
the difference lies in how often the search comes back to positions at large remaining depth.

Where the nodes at a level come from (edge kind of the move into them) is about the same in both engines (50-70 %
reduced later moves, 25-30 % first moves). The number of nodes per level falls by about 1.25 per level upwards in
the target and by 1.4 in c53: each node of c53 searches about twice the later moves (level 12: cut 6.1 against
3.0, all 14.6 against 7.6 per loop node).

**A narrower move loop (negative).** On c53, paired, factor 24-32; later moves per cut / all loop node at level 8:

| step | change | factor | level 8 cut / all |
|---|---|---|---|
| target | - | 0.944 | 2.4 / 4.2 |
| c53 | - | 1 | 5.7 / 11.4 |
| c56 | futility on the reduced depth below 12 | 1.004 (0.987-1.021) | 3.8 / 7.1 |
| c82 | c56 + history pruning of quiet moves below -3500 x depth | 0.999 (0.982-1.017) | 3.9 / 7.1 |
| c83 | history pruning alone | 1.004 (0.988-1.021) | 5.3 / 11.8 |

A loop a third narrower changes the nodes slightly and the growth not at all.

Next: node types as the target assigns them. There every node reached by a reduced move is a cut node; in Qapla the
type alternates, so a reduced move of a cut node leads to an all node and gets the all node reductions (option
`nodeTypeExpReducedCut`, c84).

**Node types as the target's (c84, negative).** Paired factor 24-32 against c53 1.006 (0.988-1.024); cut loop nodes
narrower (level 24: 3.0 later moves), all loop nodes wider (27.8).

**All at once (c85).** Every change towards the target that did nothing alone, together on c53: c82, c79, c84, c60,
c68, c63, c76, c78, c69, c72 and c74. If the growth stays at 1.30 even then, the difference lies below these rules
(move ordering, history, quiescence).

## The tt question, written again from the start

This section replaces the scattered tt paragraphs above; where they differ, this one holds.

**What was measured**

1. Tt cutoffs in non-PV nodes switched off, paired against the same engine with them, factor on the growth per ply:
   target 1.072 (16-22) / 1.068 (22-28); Qapla c53 1.015 (16-21) / 1.027 (21-26). Switching the cutoffs off costs
   the target about 7 % per ply, Qapla 1.5-2.7 %. (Qapla base, unpaired: 1.50 / 1.44 against 1.44 / 1.40.)
2. Outcome of every tt probe in non-PV nodes, by level (depth 24): the share that cuts is the same in both engines
   (target 4.4-6.7 %, c53 3.9-8.7 %). The target finds no value more often (no entry or an entry holding only the
   static eval: 47 % at level 12 against Qapla's 34 % without entry).
3. Size of the table: Hash 256 instead of 32 (base) and 1024 instead of 32 (c77, paired 1.008, 0.992-1.025): no
   effect.
4. Replacement: an entry with a move no longer replacing a deeper one (c39), the target's rule for an entry of the
   same position (c78, paired 1.007, 0.989-1.025): no effect.
5. Cutoff condition: fail-low entries accepted from one ply shallower (c38): fewer nodes, same growth. The target's
   condition is not looser than Qapla's (stricter for fail highs).
6. Number of probes per level: at the same depth the target probes 18 times as often at level 12 and 57 times as
   often at level 20 as c53; per node one level lower its node count falls by 1.25, c53's by 1.40.

**What follows from it**

- The table itself is not weaker: per probe it cuts as often, and neither its size nor its replacement limits it.
  "The tt is less effective in Qapla" is not a property of Qapla's table.
- What is established is only the ablation result: without its tt cutoffs the target loses much more growth than
  Qapla does. Why is not established. Point 6 describes the different shape of the two trees; it does not explain
  why a cut saves more in the target, and more probes are not a goal - the goal is a narrower tree.
- The attempts to give Qapla's table more to do (more revisits through a small aspiration window, c79 / c81) were
  aimed at the wrong quantity and did not narrow the tree.

**What was done about it:** c38, c39, Hash 256, c77, c78 (no effect), tt probe diagnostics in both engines, c79 / c81
(wrong goal).

**How it goes on:** the open question is whether a tt cut saves more in the target than in Qapla at the same level,
or whether the target's search without the cutoffs gets worse in other ways. Measured directly: in the runs without
tt cutoffs, the nodes searched below every node whose probe would have cut, by level, in both engines. Equal savings
per cut at equal level mean the difference is the tree shape and the tt is no lever; larger savings in the target
point at what its cut nodes stand for.

## The transposition table

What was measured about the tt, with the per step tables of both position sets, is collected in
`plan/release-1.1-tt-analysis.md`; it replaces the tt paragraphs above where they differ.
