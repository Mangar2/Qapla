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
