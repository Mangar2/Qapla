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
