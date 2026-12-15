# Release 1.1: procedure for every topic of the node factor list

Every topic of `plan/release-1.1-node-factor.md` goes through the same steps, in this order. A step is done only when
its result is written down; the next step starts from that result, not from a plan made in advance.

## 1. Decide what exactly

Written to `plan/release-1.1-decisions.md` (explicit-decision skill) before any code - a file of its own, so that
bug fixes merged forward from release1.0 never collide with it:
- which moves or nodes the topic touches, with the code location of today's behaviour;
- how a change there could lower the node factor, in one sentence;
- whether the code depends on the search depth, directly or indirectly (CLAUDE.md) - this fixes the time control of
  every later run;
- the tunable group: an existing group flag in `search/search-config.h` when the values belong to a formula that
  group already tunes, otherwise a new group flag for the topic;
- the shape of the new values (CLAUDE.md "Shape of a tunable value"): own coefficients per case, room to move.

## 2. Measure the share before changing anything

Diagnostic counters on a diag branch of the current release 1.1 base, 100 games on the bench (Qapla against
Viridithas 5.1.0, bench time control of the machine): which share of all nodes lies below the moves or nodes the
topic touches, in normal iterations and in iterations growing by 2 or more. Evaluation script in `tmp/long-tc/estat/`.

The share is the upper bound of what the topic can save. A topic whose share is too small to move the factor is
closed here, with the numbers in the list.

## 3. Implement behind tunables, behaviour neutral at the defaults

On `release1.1`. The defaults reproduce today's behaviour exactly; a feature Qapla does not have yet starts with
coefficients that make it inert. Proof: EPD node count (CLAUDE.md) identical against the base, with the group flag
off and on. Commit without tag.

## 4. Branching measurement with bracketing values

Bench runs with a few hand-set values, the extreme first, then halving: does the node factor move, in which
direction, and how far before play visibly breaks. The result sets the CLOP ranges. Measured with
`tmp/long-tc/estat/tree.py` (median growth per iteration and its tail).

## 5. CLOP

Group flag on (not committed), normal `Release` build. Time control from step 1: tournament depth of the machine if
the code depends on the depth, otherwise the short time control (CLAUDE.md tables). All coefficients of the formula
together, at most 10 per run, no pair that cancels; samples about 2000 for one parameter, 5000 from five on; ranges
from step 4.

## 6. Values into the code, tag

CLOP values checked against the idea of the code and rounded; group flag back to false; commit, annotated tag
`1.1-NNN`, clean build, engine name checked. EPD node count must now differ.

## 7. SPRT

Against the current best release 1.1 version, never an older one. Time control from step 1, bounds −2/+3, a new
srand, own state file. H1: kept, pushed. H0: commit to `dead/<topic>`, reverted on `release1.1`. The version log
entry in a commit of its own.

## 8. Node factor after

Bench run of the kept version: median growth per iteration and its tail against the base. The result goes into the
list next to the topic.

## 9. After a series

More than two SPRTs on one topic: closing run of its final form against the version the topic started from. After
several kept topics: the release 1.1 candidate against HCE 1.0 at 5 min + 1 s against the focus group (the goal
measurement of the long time control work).
