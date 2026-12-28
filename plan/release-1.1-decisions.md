# Release 1.1: decisions per topic

## Topic 1 - reduction of checking moves (2026-12-15, step 1)

- **Touches:** later moves (from the second on) that give check, in the move loop of negaMax. Today they get no late
  move reduction, and since futility and move count pruning hang on the same condition, they are never pruned by
  those either; only SEE pruning can drop a losing check (`search.cpp`, `doLmr = movesTried > 1 && !isCheckMove`).
- **Why it could lower the factor:** every check below a node is searched at full depth at every depth; reducing
  them shrinks those subtrees. How much at most is measured in step 2.
- **Depth:** the reduction depends on the depth directly - every run at the tournament depth of its machine.
- **Tunable group:** `optimizeLMR`, the group of the reduction formula.
- **Shape:** checks get coefficients of their own in the reduction (no factor derived from quiet moves or captures),
  inert at the defaults; the exact form follows from the step 2 numbers.
- **Step 2:** subtrees of later moves searched without reduction (check, capture, quiet) and of first moves,
  diag/release1.1 ce39264, 100 games on the M4 at 9.7+0.04 (the Studio bench scaled; the Studio runs the 1.0-009
  SPRT), `tmp/long-tc/estat/run-unreduced.sh`.
- **Step 2 result:** 15632 iteration steps (N(d-1) >= 100000, d <= 50). Share of the nodes of an iteration step that
  lie below a later check searched without reduction (an upper bound: a node counts for every kind on its path):

  | iteration | steps | check | capture | quiet search |
  |---|---|---|---|---|
  | all | 15632 | 22.6 % | 26.1 % | 40.3 % |
  | 10-12 | 1289 | 17.9 % | 27.3 % | 47.4 % |
  | 13-15 | 6949 | 18.6 % | 28.8 % | 43.5 % |
  | 16-18 | 3809 | 23.9 % | 26.8 % | 39.5 % |
  | 19-22 | 1243 | 34.0 % | 19.1 % | 33.9 % |
  | 23-50 | 2334 | 36.0 % | 9.7 % | 21.4 % |

  Normal steps (growth < 1.75) 23.4 %, explosions (>= 2.0) 21.0 %. Large enough, and growing with the depth - the
  direction of the long time control weakness. Topic stays open, next step 3.
- **Step 3:** 63d4c9b. `computeLMR` gives a check the base value less `lmrCheckOffset` (default 2048, above the
  largest base value 1820), divided by `lmrCheckDivisor` (400); group `optimizeLmrCheck`. EPD wmtest depth 18:
  133394104 nodes with the flag off and on, identical to the base; offset 0 changes the count, the code is reached.
- **Step 4, extreme first:** offset 0, divisor 133 (the strongest reduction), diag/release1.1 91b3f9f, same bench and
  srand as step 2 (`run-lmrcheck.sh`, `growth.py`). Median growth per iteration band, base / extreme:
  10-12 1.499 / 1.480, 13-15 1.486 / 1.482, 16-18 1.436 / 1.441, 19-22 1.328 / 1.371, 23-50 1.202 / 1.237.
  Share below unreduced checks 22.6 % -> 13.2 %. Score against Viridithas 50/100 -> 39/100.
  The node factor does not move even at the extreme: reducing checks takes nodes away at every depth alike, it does
  not change how fast the tree grows from one iteration to the next.

## Move count pruning separated from the late move reduction (Volker 2026-12-15 ~22:30)

Volker: first separate move count pruning and LMR, then tune the move count pruning - the edge counts show many
differences there (skill long-tc-weakness, "Move count pruning by node type").
- **What:** `isMoveCountPruned` in search.cpp, a quiet later move without check is skipped once
  `movesTried * 1024 >= A + B * depth^2`, own A/B for improving and not improving, group flag
  `optimizeMoveCountPruning`. Before: `lmr > depth` (coupled, never before move 9). The reduced search is bounded
  below by depth 1 (`std::max(moveDepth - 1 - lmr, min(moveDepth - 1, 1))`): a move the pruning keeps must not drop
  into the quiescence - the reason the earlier separation of 0.4.0-050 was taken back without a test (only its tuned
  divisors had an SPRT, H0 at 5+0.01).
- **Defaults** fitted to where the old rule started in all nodes without history: not improving A 10854, B 266
  (first pruned move 11 / 12 / 13 / 15 at depth 1-4, as before), improving A 12800, B 266 (13 / 14 / 15 / 17 against
  13 / 14 / 14 / never). Not reproducible exactly: cut nodes prune 1-3 moves later than before, PV nodes from about
  move 11 instead of never, depth 5+ with a growing threshold instead of never.
- **EPD** wmtest depth 18: 133394104 -> 124859297, different; identical with the group flag on (f06917e).
- **Depth dependence:** direct (depth in the formula) -> tournament depth.
- **CLOP:** M4, 8 engines, 19.5+0.1, 4000 samples (4 values), 4 games per sample, srand and seed 58231 (new),
  ranges A 2048..18432, B 0..1024 (never tuned, so wide; the bases were widened from 4096 so that pruning from
  move 2-3 at depth 1 is inside). Binary `new-versions/Qapla-1.1-mcp-clop` (flag on). About 16000 games at about
  0.17 games/s (SPRT 1.0-007 on the M4 at the same setting): about 26 hours, ready about 2026-12-17 01:00.
  Step 4 of the procedure (bracketing) skipped: the question is the strength of the separated pruning, not the node
  factor, and a CLOP over the wide ranges answers it directly. Then SPRT against release1.1 at tournament depth.
- **~22:40, form replaced (Volker):** A + B * depth^2 with an improving pair is Stockfish's form - not ours. The M4
  CLOP was stopped after 24 samples. New form (3bad5d8): threshold over the remaining depth as a monotone spline
  through depth 1 / 3 / 6 / 10 / 16, in 1/16 moves, plus `mcpImprovingAdd` for an improving node. Defaults 176 / 208
  / 320 / 480 / 720 and 32: first pruned move 11 / 12 / 13 / 15 at depth 1-4 as the coupled rule in all nodes,
  improving 13 / 14 / 15 / 17 (before 13 / 14 / 14 / never); depth 6 / 10 / 16 (20 / 30 / 45 moves) a guess - the
  coupled rule pruned there only through a bad history. EPD wmtest depth 18: 122867495 with the flag off and on.
- **CLOP on the Studio** instead (free since the 1.0-009 decision): 12 engines, 13.5+0.07 (tournament depth), 5000
  samples (6 values), srand and seed 64817, ranges mcpDepth1 32..384, mcpDepth3 32..448, mcpDepth6 64..640,
  mcpDepth10 96..960, mcpDepth16 160..1024, mcpImprovingAdd 0..128; started 22:50, `tmp/analysis/clop-mcp/` on the
  Studio. About 20000 games at about 0.37 games/s: ready about 2026-12-16 14:00. Then SPRT against release1.1 before
  the separation (63d4c9b) at tournament depth.
- **CLOP result (13:57, 5000 samples):** 209.5 / 186.7 / 392.9 / 745.3 / 552.9, improving 63.8 (13.1 / 11.7 / 24.6 /
  46.6 / 34.6 moves, improving +4.0). Checked against the idea: the threshold should not fall with depth; depth 16
  (34.6 moves below the 46.6 of depth 10) rests on the fewest nodes and would prune more where the search is deepest,
  so it is set to 745 like depth 10. The small dip from depth 1 (13.1) to depth 3 (11.7) is kept - both points carry
  most of the nodes. Tagged 1.1-001 (EPD wmtest depth 18: 134721083).
- **SPRT 1.1-001 against 63d4c9b** on the Studio (directly after the CLOP, same machine): 13.5+0.07, 12 engines,
  bounds −2/+3, srand 71933 (new), maxgames 20000, started 13:59, `tmp/analysis/sprt-1.1-001/` on the Studio.

## Move count pruning redesign (Volker 2026-12-17 ~05:50)

After the H0 of 1.1-001 and the measurement of its pruning (M4 bench, `treeq-mcp-1.1-001`: at remaining depth 1 to 3
it pruned even less in all and cut nodes than the coupled rule; only PV nodes moved toward the target), Volker: derive
start values from the principle of the target's thresholds - roughly, not its numbers - then CLOP, then SPRT; **if
the SPRT does not show an improvement, do not revert** - it may pay only together with the LMR change that follows.
- Gap it closes: at remaining depth 1 to 3 the pruning started only from move 8 to 15 (all nodes 0 / 1.8 % of the
  move loop nodes by move 4-5 / 6-8, target 18 / 41 %); the start values prune from move 4 at depth 1.
- Form (c315db3): threshold spline over the remaining depth for a node that is not improving, start 4 / 10 / 24 / 56
  / 128 moves at depth 1 / 3 / 6 / 10 / 16; improving bonus in proportion to the threshold (`mcpImprovingBonus`,
  start 1024 = twice the moves) - the former fixed amount could not grow with the depth. Base points and bonus are
  tuned in one run, so the ratio can move with the curve. Reduced search at least depth 1. EPD 126582351.
- CLOP on the Studio: 12 engines, 13.5+0.07, 5000 samples (6 values), srand and seed 83149, ranges mcpDepth1
  32..256, mcpDepth3 32..384, mcpDepth6 64..768, mcpDepth10 128..1536, mcpDepth16 256..3200, mcpImprovingBonus
  0..2048; started 05:52, ready about 2026-12-17 20:00. Then SPRT against 63d4c9b at tournament depth.
