# Release 1.1: topics for a lower node factor per iteration

Measured 2026-12-14 on the Studio bench (100 games each against Viridithas 5.1.0, 6.7 s + 0.03 s): the nodes of an
iteration grow by a median factor of about 1.45 per iteration in Qapla against about 1.18 in Stockfish. Iteration
depth is engine specific, so the factor compares growth per nominal ply, not strength per ply; a topic only counts
if it lowers the factor without costing strength (SPRT as always).

Sorted by how likely each topic is to lower the factor, most likely first. Topics only - every value is Qapla's own,
found by CLOP and confirmed by SPRT.

1. **Reduction of checking moves.** Qapla never reduces a move that gives check; every check is searched at full
   depth at every depth.
2. **Growth of the late move reduction with depth and move number.** How fast the reduction rises at large remaining
   depth and for late moves.
3. **Reduction of captures that are not losing.** Qapla reduces only captures that SEE rates as losing.
4. **Move count pruning at larger depth.** Qapla skips a quiet move only when its reduction exceeds the remaining
   depth, which in practice limits it to small depths.
5. **Move loop futility pruning on the reduced depth.** Qapla's futility pruning works only below a fixed remaining
   depth and uses the full remaining depth.
6. **Pruning of quiet moves by their history.** Qapla has none.
7. **Late move reduction at the root and the first ply.** Qapla does not reduce there.
8. **Size of the quiescence search.** 35-43 % of Qapla's nodes are quiescence nodes (Stockfish 21-27 % on the same
   bench): pruning of captures and evasions inside the quiescence search.
9. **Reverse futility pruning at larger depth.** Depth limit and margin per ply.
10. **Null move reduction and its conditions.** Growth of the reduction with depth, the precondition on the eval,
    the verification search.
11. **Stability of the pv and aspiration windows.** Qapla's pv nodes fail high far more often in normal iterations
    (45 % against 27 % on the bench); window size and widening.
12. **Transposition table cutoffs in pv nodes.** Qapla never cuts a pv node by the table.
13. **Negative singular extension and multi-cut.** Reducing or cutting nodes whose tt move is not singular.
14. **ProbCut.** Present in the code but switched off after its SPRTs; worth a new attempt with the other changes.
15. **Internal iterative reduction.** Minimum depth and size of the reduction.
16. **Singular extension margin and depth.** How often and how far moves are extended.

Lower in the list because measured as not different: move ordering at cut nodes (cutoff by the first move in about
91 % in both engines), reuse of the transposition table across searches, share of pv re-search nodes.
