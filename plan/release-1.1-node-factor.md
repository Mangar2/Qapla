# Release 1.1: topics for a lower node factor per iteration

Measured 2026-12-14 on the Studio bench (100 games each against Viridithas 5.1.0, 6.7 s + 0.03 s): the nodes of an
iteration grow by a median factor of about 1.45 per iteration in Qapla against about 1.18 in Stockfish. Iteration
depth is engine specific, so the factor compares growth per nominal ply, not strength per ply; a topic only counts
if it lowers the factor without costing strength (SPRT as always).

Order since 2026-12-15: by measurement, not by estimate. Every main search call of both engines was counted by kind,
parent remaining depth, depth drop, move number and node type (diag/release1.1 `SearchEdges`, the same count patched
into Stockfish; M4 bench, 100 games each at 9.7 s + 0.04 s; skill long-tc-weakness, sections from "Branching per
remaining depth" on). The first order was estimated from shares of nodes and ranked the reduction of checks first;
its extreme value saved only 8 % of the nodes at depth 19.

Topics only - every value is Qapla's own, found by CLOP and confirmed by SPRT.

1. **Reduction of the early later moves (moves 2 to 8), per node type.** Qapla searches moves 2 and 3 at full depth
   in 99-100 % of the cases in every node type and reduces moves 4 to 8 by 0 to 1.5 plies; the number of moves
   searched per node is the same in both engines, the difference is how far these moves are reduced, largest in cut
   nodes, then in all nodes. A full-depth later quiet move is the single largest group of extra edges: about 0.45
   per node at remaining depth 8 to 16. Bracketing on fixed positions, every later quiet move reduced by at least one
   / two plies: nodes x0.74 / x0.51 at depth 19, the saving growing with depth.
2. **Move count pruning independent of the reduction.** Qapla skips a quiet move only when its reduction exceeds the
   remaining depth; as moves 2 to 8 are hardly reduced, it never starts before move 9 and never in PV nodes above
   remaining depth 4. A pruning by move count and depth alone would start earlier at small depth.
3. **Reduction of captures that are not losing.** Qapla never reduces them; measured 0.02-0.07 full-depth later
   captures per node at remaining depth 8 to 17 - small.
4. **Reduction of checking moves.** Measured small: 0.07-0.09 full-depth later checks per node; the extreme value
   of the former topic 1 (step 4, plan/release-1.1-decisions.md) saved 8 % of the nodes at depth 19 and lost games on the bench.
5. **Move loop futility pruning on the reduced depth.** Qapla's futility pruning works only below a fixed remaining
   depth and uses the full remaining depth.
6. **Pruning of quiet moves by their history.** Qapla has none.
7. **Size of the quiescence search.** 35-43 % of Qapla's nodes are quiescence nodes (Stockfish 21-27 % on the same
   bench): pruning of captures and evasions inside the quiescence search.
8. **Late move reduction at the root and the first ply.** Qapla does not reduce there.
9. **Reverse futility pruning at larger depth.** Depth limit and margin per ply.
10. **Null move reduction and its conditions.** Growth of the reduction with depth, the precondition on the eval,
    the verification search. The margin of 129 and the fix 138 are part of the long time control fix.
11. **Stability of the pv and aspiration windows.** Qapla's pv nodes fail high far more often in normal iterations
    (45 % against 27 % on the bench); window size and widening.
12. **Transposition table cutoffs in pv nodes.** Qapla never cuts a pv node by the table.
13. **Negative singular extension and multi-cut.** Reducing or cutting nodes whose tt move is not singular.
14. **ProbCut.** Present in the code but switched off after its SPRTs; worth a new attempt with the other changes.
15. **Internal iterative reduction.** Minimum depth and size of the reduction.
16. **Singular extension margin and depth.** How often and how far moves are extended.

Not a topic - part of the fix of the long time control weakness, never to be reversed: the flat reduction of late
moves at large remaining depth (in the edge counts at four times the bench time control Qapla's reduction of moves 6+
stays flat or falls at levels 17-22 while Stockfish's rises) is the intended effect of 0.5.0-132, the LMR depth curve
set from 32 / 55 to 23 / 26 at depth 15 / 30. 132 went into 1.0-003 together with 129 (null move margin), 135
(history cap at depth 10) and 138 (null move verification fix); with them the loss from 20 s to 5 min + 1 s over the
Linux field is −10 ±10 (1.0-004, 3345 games, 2026-12-15). A topic that makes the reduction grow with depth again
was removed from this list on 2026-12-15.

Not a node factor topic, but measured on the way: in PV nodes Qapla reduces late moves more than Stockfish, which
hardly reduces later moves of PV nodes at all - a question of strength, not of the node factor.

Lower in the list because measured as not different: move ordering at cut nodes (cutoff by the first move in about
91 % in both engines), reuse of the transposition table across searches, share of pv re-search nodes, re-searches
after a reduced search (rare in both engines).
