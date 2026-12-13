# Decisions

Every decision made with the explicit-decision skill is written down here before it is acted on: the question, my
default, what was known, the decision, the check, and corrections. Newest last.

## 2026-12-05 — Time control of SPRTs and CLOPs (CLAUDE.md section "Short time control or tournament depth")

**Question.** Which time control does an SPRT or CLOP get, and what does CLAUDE.md say about it? The old section
required tournament depth for everything touching the history tables. Volker 2026-12-05: no reasoning that refers to
the history; the imbalance SPRTs had run at tournament depth only because the run before did.

**My default.** Copy the setting of the last run; when corrected, replace it with a fixed rule.

**What is known (documented in this project).**
- 0.5.0-036 won its SPRT at 2+0.004 and was worth nothing at tournament depth (2000 games, −3 ± 10 Elo); the 036
  chain gained its Elo in short self play and lost it in the tournament. So an effect *can* shift with depth.
- Cost: Linux plays ~0.41 games/s at 29+0.15 and ~2.9 games/s at 5+0.01 (SPRT 0.5.0-101, 2026-12-05).
- H1 results are rare, so confirming winners at tournament depth costs little in total.

**What is not known.** Which kinds of change shift with depth. Nothing in this project measures it for search
parameters, king attack, passed pawns or the imbalance; 036 (move ordering) is the only case.

**First decision (c89e417) — wrong.** I replaced the section with a two-step procedure *and* a fixed list of change
kinds that "run at tournament depth from the start" (search parameters, eval terms standing in for tactics). The list
was not backed by any measurement here, and a fixed list is again a rule that replaces weighing each case — the very
default the skill warns about.

**Corrected decision (proposed, waiting for Volker).** CLAUDE.md keeps only what is backed:
- before every SPRT/CLOP, weigh whether the effect of this change can shift with depth;
- screen at the ini's 5+0.01, confirm an H1 at tournament depth before it goes into the release branch; when the
  weighing says the short result cannot tell anything for this change, test at tournament depth directly;
- the 036 evidence and the cost figures.
The list of change kinds is removed.

**Check.** Does the corrected text still decide for me? No — it asks the question per change and states the evidence.
Will results soon change it? A short-TC H1 among 0.5.0-101/102/103 followed by its tournament-depth confirmation would
be the first measurement of a depth shift for an eval term; its outcome is to be added here.

**Final decision (Volker 2026-12-05).** My nine "criteria" for the time control were general considerations that decided
nothing, and the one that decides was missing. Volker: a change is tested at tournament depth when the code it touches
depends on the search depth - directly (depth, ply or remaining time in the formula, e.g. the null move R) or indirectly
(state built up by the search, e.g. the fill level and so the quality of the history tables). Everything else runs at the
ini's 5+0.01. The criterion is checked in the code, not guessed. CLAUDE.md section rewritten accordingly; the
two-step "screen short, confirm at tournament depth" and the list of change kinds are gone.

**How the nine "criteria" came about - no decision process at all.** Asked which criteria decide the time control, I
did not use the explicit-decision skill, did not look into the code and did not test a single candidate criterion
against a known case of this project. I listed what general knowledge offered (purpose of the run, tournament
conditions, effect size, games per hour, queue, CLOP depth, game quality, machine). Tested against two known cases -
the null move R (depth in the formula) and the history tables (filled by the search) - every one of the nine would have
failed to tell them apart from the imbalance, and the deciding criterion, dependence on the search depth, would have
shown at once.

**Lesson.** A candidate criterion is only written down after it has been tested against the known cases of the project:
does it put each of them on the side the measurements put it? A list that has not been through that test is not a
result of a decision, it is a guess.

## 2026-12-05 — What the two group 2 SPRTs (0.5.0-101, 0.5.0-102) mean (assumption: 102 also ends undecided)

**Question.** What follows from the method test on the endgame imbalance group 2 (own/opponent BN, RN, RB), and what
is the most efficient next step?

**My default.** Continue the pattern: the next planned run (a third CLOP with another seed, or the next group 3/4).

**What is known.**
- Narrow CLOP (code ±200, ~3500 samples): no estimate moved more than ~2.4 cp - stopped.
- Wide CLOP Linux (random opponent) and Studio (opponent 0), both −2000..2000: the results agree within 1-4 cp for
  OwnRN, OwnBN, OppBN, differ by 8 cp (OppRB), 24 cp (OppRN) and 35 cp (OwnRB).
- 0.5.0-101 (Linux values, 15-24 cp away from the code in four coefficients): undecided after 20000 games at 5+0.01,
  LLR +0.85, 50.2 %. 0.5.0-102 (Studio values, far from both the code and 101 in OwnRB/OppRN): at 16718 games LLR
  −0.94, 49.9 % - assumed undecided.
- For comparison, group 1 in the endgame (pieces against pawns): 0.5.0-097 H1 after 5776 games; 0.5.0-100 H0 after
  1542 games. There the values do matter.
- No earlier test of group 2 in the project.

**Conclusion.** Three value sets for group 2 - the code values and two CLOP results that differ from them and from
each other by 15-35 cp per pair - play equally strong within 20000 games each. Within this region playing strength
does not depend measurably on these six coefficients. That also explains the CLOPs: there is no optimum to find, so
where an estimate lands is not a statement about these values. Not the method failed, the parameters carry no
strength.

**Decision (proposal).**
- Group 2 in the endgame is finished: the code values stay, 101 and 102 are not merged (no gain, no reason to change)
  and go to `dead/` with this record.
- No third CLOP of group 2: it would cost ~15 h to locate an optimum that does not exist.
- The lesson for the remaining groups: before a CLOP, check whether the coefficients can carry strength at all. The
  cheap test for that is one SPRT with clearly shifted values (e.g. the group at 0 or at a far point) against the
  baseline - if even that is not distinguishable, the group is not tuned.

**Check.** Does it follow a default? It stops a pattern instead of continuing it. Will a result soon change it? 102
ending H0 would not (only says the Studio values are worse); 102 ending H1 would - then the decision is open again.
103 concerns group 1 in the midgame and does not touch this. CLAUDE.md: no rule broken.

**Revised (Volker 2026-12-05).** The conclusion "the parameters carry no strength" describes the observation, it does not
explain it - and without an explanation there is no idea how to gain strength. Expected was that three value sets
15-35 cp apart play differently; that this did not happen is the finding to be explained. Hypotheses, each testable:
1. the coefficients do not act as intended (a bug) - check: evaluate a few positions (R vs B+N, R+N vs R+B, B vs N)
   with the baseline, 101 and 102 and compare with the hand-computed difference; minutes;
2. the phase damps them - configurations with rooks and minors on both sides carry much material, so the endgame
   share of the phase is small - check: measure in the search with which endgame share these terms count;
3. they are rarely non-zero at the leaves of the search, as quiescence resolves exchanges - check: count in the eval
   how often the group 2 contribution is relevant at the leaves;
4. other terms (piece values, bishop pair, mobility) cover the same - follows if 1-3 explain nothing.
Next: 1 first (almost free, and a bug would invalidate everything else), then 2 and 3 with a counting build. Closing
group 2 is withdrawn until the cause is known.

**Check of hypothesis 1 (bug), 2026-12-05.** Imbalance part of the eval (xboard `eval`) of the baseline release0.5
(89cd626-equivalent binary) against 0.5.0-104 (group 2 at alternating ±300), endgame value, against the hand-computed
difference of the group 2 share (white minus black, /16):

| position | group 2 share | expected change | baseline eg | 104 eg | change |
|---|---|---|---|---|---|
| R vs B+N (`4k3/pp3ppp/2n1b3/8/8/8/PP3PPP/3R2K1 w`) | OppRN + OppRB − OwnBN | −12.2 | −62 | −74 | −12 |
| R+N vs R+B (`4k3/pp3ppp/2b1r3/8/8/2N5/PP3PPP/3R2K1 w`) | OwnRN − OwnRB − OppBN − OppRN + OppRB | −14.1 | 2 | −11 | −13 |
| N vs B (`4k3/pp3ppp/2b5/8/8/2N5/PP3PPP/6K1 w`) | −OppBN | −18.4 | 6 | −11 | −17 |
| R vs N (`4k3/pp3ppp/2n5/8/8/8/PP3PPP/3R2K1 w`) | OppRN | −17.6 | 0 | −17 | −17 |

The midgame values are unchanged, as they should be. The coefficients act as intended in the eval; hypothesis 1 is
excluded at the level of the evaluation. SPRT 0.5.0-104 (arbitrary ±300) runs on Linux for hypothesis 2/3.

**Volker's suspicion (2026-12-05) and the next test.** SPRT 104 (arbitrary ±300) shows after ~1500 games that nothing
broke badly - no loss of the order of 40 Elo. Suspicion: the range is still too small. ±2000 is at most ±125 cp per
pair and only with the endgame share of the phase; against passed pawns, attacks and the rest of the eval this may be
noise that does not change how the engine uses imbalances in real games. Test: a CLOP of the three opponent values only
(OppBN, OppRN, OppRB), the own values stay at the code, with ten times the last range: −20000..20000 (up to ±1250 cp per
pair). This excludes, if it finds a clear optimum, both a range problem and a damping by the combination of own and
opponent values. UCI limits widened to ±30000 (026b7c9). Machine: the Studio as soon as SPRT 102 ends (~10:10); time
control 5+0.01 (the imbalance does not depend on the search depth); opponent at the code values; 4000 samples (3
parameters).

**Result of SPRT 0.5.0-104 (arbitrary ±300), 2026-12-05.** H0 accepted after 4018 games (W 1004 D 1864 L 1150). The
two CLOP value sets (101, 102) were not separated from the baseline in ~20000 games each; the arbitrary set was
separated, towards H0, after 4018. So the coefficients of group 2 do act on the playing strength - arbitrary values
of this size are not as good as the baseline. Hypothesis 2 ("irrelevant") does not hold in this form: the CLOPs found
value sets that are not worse, but none that is shown to be better. Open: hypothesis 3 (CLOP cannot find an optimum
among the six), which the running CLOP of the three opponent values with ten times the range addresses.

**Result of the CLOP of the three opponent values with ten times the range (Studio, 2026-12-05 13:42).** −20000..20000,
own values at the code, opponent at the code values, 5+0.01, 4000 samples: OppBN 70, OppRN 20, OppRB −199 (code
5 / −18 / −47). Expected if the range had been the limit: estimates far outside ±2000. Observed: all three within
±200 of the code region, settled in the last hour (≤ 3 cp per hour).

The three CLOPs side by side (cp per pair = value / 16):

| | Linux (opp random, 6 values) | Studio (opp 0, 6 values) | Studio (opp code, 3 values, ×10) | code |
|---|---|---|---|---|
| OppBN | −47 | −114 | 70 | 5 |
| OppRN | 46 | −339 | 20 | −18 |
| OppRB | −309 | −181 | −199 | −47 |

- The range was not the limit: with ±20000 available, the estimates stay near the code values.
- OppRB lands in all three runs at −180..−310, i.e. 8-16 cp below the code - the one value the runs agree on.
- OppBN spreads over 184 points (11 cp), OppRN over 385 points (24 cp), the latter only through the Studio 6-value run.

## 2026-12-05 ~14:45 — Idle machines after the group 2 results

**Question.** Linux and the M4 are idle; Volker has not yet decided on group 2. Wait, or run something?

**My default.** Wait for Volker ("nothing without him") - carried over from an instruction for another situation.

**Known.** Volker 2026-12-04 asked for the same CLOP to be repeated with another seed to see whether the same comes
out. The opponent-only CLOP with ten times the range (Studio, seed 113061) is finished, its SPRT 0.5.0-105 runs on the
Studio. A repetition with another seed tells whether its estimates reproduce - useful whatever Volker decides and
whatever 105 shows. Idle time is a loss (CLAUDE.md, Volker 2026-12-05). The M4 is excluded from imbalance work by
Volker (too slow), apart from runs he names.

**Decision.** Linux: repeat the opponent-only CLOP ×10 with seed 113081, otherwise identical (5+0.01, 30 engines,
4000 samples). M4: stays idle - the only reason is Volker's standing exclusion from imbalance work; nothing else
independent of the open answer is pending for it.

**Check.** Not chained behind a measurement: the repetition does not depend on the result of 105. Its SPRT follows
on Linux as soon as it ends.

**Repetition of the opponent-only CLOP ×10 with another seed (Linux, seed 113081, 2026-12-05 16:23).** OppBN 148,
OppRN −26, OppRB −11. Against the Studio run (seed 113061: 70 / 20 / −199): BN 5 cp apart, RN 3 cp, RB 12 cp. Both
far inside ±20000 and near the code region. OppRB, the value the three six-value and ten-times runs had agreed on
(−180..−310), lands at −11 here. SPRT 0.5.0-106 with these values runs on Linux.

**Volker 2026-12-05 ~17:10 - confirmation of a possible H1.** After so many tries one of them can end positive by
chance. If SPRT 0.5.0-106 (Linux, 5+0.01) ends with H1, the same values are tested again on the Studio with the
Studio-scaled time control 2.3+0.005, 12 engines, a new seed. If that also ends with H1, the conclusion is that CLOP
is not able to find the optimum of these material relations among the six values together - probably because too
much depends on each other. The confirmation starts when the Studio is free (SPRT 105 ends at ~19:20 at the latest).
Changed (Volker): the confirmation on the Studio runs at the same unscaled 5+0.01 as 105, on purpose - it also checks
whether the double node rate of the Studio at the same time control changes anything (Volker expects it does not).

**SPRT 0.5.0-105 (Studio CLOP ×10 values 70/20/−199): H0 accepted after 12283 games** (2026-12-05 ~17:35).

**Studio free while SPRT 106 (Linux) still runs - decision.** Default: wait for 106 (~45 min), since the confirmation
is ordered only for an H1. Against it: waiting costs those 45 min for sure. Starting the confirmation run of 106 on the
Studio now costs the same 45 min at most if 106 does not end with H1 (then it is stopped), and saves 45 min if it does.
Decision: build 0.5.0-106 on the Studio and start its confirmation now (unscaled 5+0.01, as ordered); stop it if 106
on Linux ends without H1.

**2026-12-05 ~18:00 - 106 on Linux cannot reach H1 any more** (LLR +0.74 at 16297 of 20000 games, Volker: "das ist
durch"). The confirmation on the Studio is stopped at 2047 games (LLR −0.41), as planned. Linux plays 106 to maxgames
(~20 min) for a clean final result.

**Studio idle - decision.** Default: start the next imbalance step. Against it: every candidate (next group,
another CLOP setup, closing group 2) depends on what Volker concludes from the group 2 series - that is the open
question, and it is his. No CLOP waits for its SPRT, no confirmation is pending, and nothing else is queued that does
not depend on that answer. Decision: the Studio waits for Volker; reason stated in the report.

## 2026-12-05 ~18:10 — Imbalance tuning ends (Volker)

Volker: the one success (0.5.0-097, endgame pawn coefficients of knight, bishop and rook) fixed a weakness he had seen
in games - Qapla felt comfortable with extra pawns for a piece and then lost them one by one to the two pieces. All
further tuning (group 1 midgame 103; group 2 endgame 101, 102, 105, 106 from four CLOPs with different ranges,
opponents and seeds) found value sets that are not worse but none that is better; only clearly wrong values (104)
are worse. The imbalance is good enough as it is; further optimising it is given up.

My addition: the success started from an observed misjudgement (games, then test/eval-weakness/piece-vs-pawns.py),
the failures from tuning groups on suspicion. If the imbalance is touched again, then only where a concrete
misjudgement is visible in games - this also holds for the never tested groups 3 (queen) and 4 (diagonal).
Branches 101-106 stay until Volker decides whether they go to dead/.

## 2026-12-05 ~18:30 — Passed pawn terms from Spike (Volker)

Volker saw Qapla misjudge a game where the opponent had passed pawns on both wings, without pieces or with a knight.
Qapla has a distant passed pawn bonus (pawn endgames only), the pawn race (pawn endgames only) and kingNearPassedPawn
(king distance only up to 3 squares). Missing: (A) two passed pawns far apart in pawn endgames, (B) an outside passed
pawn term that also works with pieces and grows with the distance of the opponent king. Volker: no measurement in game
files first - build both, SPRT, maybe CLOP. One factor per comparison: two versions.
- 0.5.0-107 = A (gap value 30, race value 100), SPRT on Linux at 5+0.01, EPD 119119742.
- 0.5.0-108 = B (piece / file / rank factors as products), SPRT on the Studio at the scaled short time control. qet
  rounds the increment to 10 ms, so it runs at 2.3+0.01 instead of 2.3+0.005 (about 7 % more time per game than the
  Linux equivalent); CLAUDE.md now gives 2.1+0.01 for the Studio. EPD 115111242.

**2026-12-05 ~20:10 - 107 H0; Linux free -> CLOP of the reformulated outside passer (109).** 0.5.0-107 (separated
passers in pawn endgames): H0 after 17613 games, moved to dead/. Linux free while 108 still runs on the Studio.
Default: wait for 108. Against it: Volker's reformulation of the outside passer (material factor out, endgame only,
monotone splines through 0 / index 4 / last index, file value at 7 fixed because the product would let file and rank
scale against each other) is what he wants to tune whatever 108 shows; its CLOP does not depend on 108's outcome.
Decision: 0.5.0-109 = release0.5 + the spline form, fitted as close as possible to 108 for a knight on the board (the
material factor 5 folded into the file value): deviations up to ~18 cp (a6 with the king seven files away: 142
instead of 160). EPD 118021429. CLOP on Linux of file P4 (10, 0..40), rank P4 (32, 0..160), rank P6 (96, 0..400),
5+0.01, 30 engines, 3000 samples, seed 113131; its SPRT against release0.5 follows on Linux.

**2026-12-05 ~20:30 - SPRT 108 undecided at 20000 games, LLR +2.01.** CLAUDE.md: when the LLR is still close to a bound
at the ini's 20000 games, continue with a raised limit and the same state file. Continued on the Studio to 30000
(same call, same time control 2.3+0.01). The Studio stays on it; no other run waits for it.

**CLOP 109 result (2026-12-05 21:22):** file at 4 = 10.5, rank at index 4 = 26.7, rank at index 6 = 168.7 (start
10 / 32 / 96). Settled in the last half hour. A pawn on the 7th rank seven files from the opponent king now gets
40 × 169 / 16 = 422 cp (start 240). Check against the idea: an outside passer on the 7th rank far from the king is
close to queening - a large value fits. 0.5.0-110 = 109 with 10 / 27 / 169, EPD 116022448; SPRT on Linux against
release0.5 at 5+0.01, seed 113141.

**2026-12-05 ~21:40 - 108 stopped (Volker): the continuation to 30000 was wrong.** I applied the CLAUDE.md sentence
"continue with a raised limit when the LLR is close to a bound" without weighing it: at LLR +2.01 a decision was not
near, and above all its answer no longer decided anything - 110, the reformulated and tuned form of the same idea, was
already running. Stopped at 29156 games, LLR −1.12, recorded as no H1, moved to dead/.

**Studio idle - decision.** Every next passed pawn step (merge, further tuning, a combined test) depends on SPRT 110;
no CLOP waits for its SPRT and no confirmation is pending. The Studio waits for 110 or for Volker.

## 2026-12-05 ~22:00 — Correction history (Volker, idea 19)

Built as 0.5.0-111 (branch `correction-history`): a table of 2 × 16384 int16 per search thread, indexed by side to
move and the low bits of the pawn hash, cleared only for a new game. The static eval of a node in the search
(adjustedEval, before a TT value replaces it) and the stand-pat value of quiescence are corrected by entry / chGrain
(16). At the end of a node the difference best value − corrected static eval is learned (bonus = difference × depth /
chDepthDivisor (8), limited to ±256; entry += bonus − entry × |bonus| / 1024), not in check, not after a capture or
promotion as best move, not for mate values, and only when the bound allows it. Both values are tunable in the new
group SearchConfig::optimizeCorrectionHistory. No non-pawn hashes (Qapla has none). EPD 113052993 (release0.5
118765927), identical on M4 and Studio. Time control: tournament depth - the table is filled by the search, so it
depends on the search depth. SPRT on the Studio at 13.5+0.07, 12 engines, seed 113151.

**SPRT 0.5.0-111: H1 after 988 games** (22:47, within Volker's condition of ~23:00). The second SPRT of the same pairing
with bounds 23/28 started on the Studio at once (seed 113161, 13.5+0.07, 12 engines). Merge only with Volker's OK.

**Merge (Volker, ~23:00):** 111 merged into release0.5 (d867426). If the 23/28 SPRT also reaches H1, the merged
version plays a test in the big qcg tournament on Linux, started there as the next run once Linux is free.

## 2026-12-05 ~23:30 — Linux after SPRT 110: CLOP of the correction history

SPRT 110 (outside passer, CLOP values) ended undecided at 20000 games; Linux was free.

- **My default:** the next passed pawn step, or waiting for the 23/28 result on the Studio. Every passed pawn step
  depends on 110, which decided nothing; waiting costs ~0.4 games/s × hours at tournament depth.
- **What does not depend on the open answer:** 111 is merged, so its two values chGrain (16) and chDepthDivisor (8)
  are in release0.5 whatever 23/28 shows. They were set by hand, never tuned. A CLOP of them is useful either way.
- **Time control:** tournament depth 29+0.15, 30 engines. The table is filled by the search (bonus ∝ depth, fill level
  grows with the size of the search), so the values depend on the search depth indirectly and directly.
- **Setup:** binary new-versions/Qapla-corrhist-clop (release0.5 35a2a3c with optimizeCorrectionHistory = true, not
  committed; EPD at defaults 113052993 = release0.5). Ranges chGrain 4..40, chDepthDivisor 2..20 (wide: never tuned),
  2000 samples (two parameters), seed 113171. Not a pair that cancels: chGrain scales how the table is read,
  chDepthDivisor how fast it learns and how close it gets to the limit.
- **Conflict:** if 23/28 reaches H1, the tournament takes Linux; the CLOP is then stopped or
  the tournament waits — decided when the result is in.

## 2026-12-06 00:10 — SPRT 111 bounds 23/28: H1 after 1693 games; Linux CLOP against the tournament

0.5.0-112 = release0.5 with 111 (EPD 113052993, identical), built on Linux with NATIVE=1 and copied to
~/chess/release05/versions/Qapla_0.5.0-112. Volker's order: it plays in the big qcg tournament on Linux next.

- **Conflict:** Linux runs the correction history CLOP (175/2000 samples at 23:52, ~03:45 to go).
- **My default:** stop my run at once, because the order says "next".
- **Against it:** the tournament runs in Volker's qcg, whose remote control does not answer. It starts only when
  Volker starts it. Stopping the CLOP now would leave Linux idle until then and throw away the samples so far.
- **Decision:** the CLOP keeps running. When Volker starts the tournament, the CLOP is stopped at the same moment, so
  the tournament still comes next and gets the whole machine.

## 2026-12-06 00:20 — Studio after 111/23-28: correction history by material (0.5.0-113)

- **My default:** "M4/Studio free - no independent run open", as written for the M4 before.
- **Against it:** idea 19 (Volker's order) names three indices - pawn key, material, move continuation; 111 built only
  the pawn key. The other two are the rest of the same order, and they do not depend on the Linux CLOP: they can be
  measured against 0.5.0-112 with the pawn table at its defaults.
- **Which first:** material. The board carries a material signature already, so search and quiescence get it the same
  way as the pawn hash. Continuation needs the moves of the stack, which quiescence does not have at hand.
- **Proof of the wiring:** with the material update disabled the node count is identical to release0.5 (113052993),
  active 123340983. The first two M4 checks were invalid: tmp/make-hce.sh without arguments builds Debug, the Release
  binary was the old one; repeated with `Release -j`.
- **Settings:** tournament depth 13.5+0.07 (the table is filled by the search), 12 engines, bounds -2/+3, seed 113181,
  against 0.5.0-112. chMatGrain and chMatDepthDivisor start at the pawn values (16 / 8), untuned.
- **Coupling with the Linux CLOP:** both tables add to the same corrected eval, so the CLOP values (tuned without the
  material table) apply to 112 and the combination has to be measured once both results are in.

## 2026-12-06 ~00:30 — M4: correction history by previous move (0.5.0-114)

- **My default:** M4 idle ("no independent run open").
- **Against it:** the third index of idea 19, the move continuation, is independent of both running results and can be
  measured against 0.5.0-112 like 113. Idle time is a loss.
- **Form:** one table by side to move and moving piece + target square of the previous move (root, null move: slot 0).
  Only the previous move: quiescence has it at hand (lastMove), the move before it not. Own grain/divisor
  chContGrain 16, chContDepthDivisor 8, untuned. Built on 112 without the material table - one factor per test.
- **Proof of the wiring:** continuation update disabled → 113052993 (identical to 112), active → 114629159.
- **Settings:** tournament depth for the M4, 19.5+0.1, 8 engines, bounds -2/+3, seed 113191, against 0.5.0-112.

## 2026-12-06 02:45 — SPRT 113 (material table): H1 after 3170 games; Studio: CLOP of the material values

- **Result vs. expectation:** expected a smaller effect than the pawn table (material changes rarely inside a search),
  so a long run or H0. H1 came after 3170 games, slower than 111 (988) - consistent with that, not a finding.
- **My default:** wait for 114 and test the combination of all three tables at once.
- **Against it:** that depends on the open 114 result (~03:45) and would leave the Studio idle for an hour; and the
  combination is a run for the M4 or whichever machine is free when 114 ends.
- **Decision:** CLOP of chMatGrain (16, range 4..40) and chMatDepthDivisor (8, range 2..20) on the base 113 (pawn table at
  its defaults), the CLAUDE.md step after an H1 with untuned values. Independent of 114; coupled with the Linux CLOP of
  the pawn values (same corrected eval) - the combination of both results is measured afterwards.
- **Settings:** tournament depth 13.5+0.07 (the table is filled by the search), 12 engines, 2000 samples, seed 113201,
  binary new-versions/Qapla-113-corrhist-material-clop (EPD at defaults 123340983 = 113). ~8000 games at 0.36/s ≈ 6 h.
- Merge of 113 into release0.5 only with Volker's OK.

## 2026-12-06 03:50 — SPRT 114 (previous move table): H1 after 2080 games; M4: the combination (0.5.0-115)

- **Result vs. expectation:** expected about as likely as 113; H1 after 2080 games against 112. Both extra tables now
  have H1 against 112, each alone.
- **My default:** a CLOP of the two previous move values, as for 113.
- **Against it:** whether 113 and 114 add up is unknown - both correct the same eval and may learn the same errors. If
  they do not add up, the CLOP of the previous move values on its own base is spent on a table that will not be kept.
  The combination answers that first; the two CLOPs running for pawn and material do not depend on it.
- **Decision:** 0.5.0-115 = 113 + the previous move table of 114 (all values at their start), SPRT against 113 - one
  factor: the previous move table on top of the material table. EPD 115 123715372 (113 123340983).
- **Settings:** M4 tournament depth 19.5+0.1 (the tables are filled by the search), 8 engines, bounds -2/+3, seed 113211.

## 2026-12-06 04:55 — Linux: tournament started by Volker, pawn table CLOP stopped

As decided at 00:10: the CLOP of chGrain / chDepthDivisor (base 112, 29+0.15) was stopped the moment Volker reported
the tournament running. Last estimate at 1825/2000 samples: **chGrain 20.4, chDepthDivisor 10.4** (start 16 / 8). Over
the last two hours chGrain moved 22.2 → 20.4, chDepthDivisor stayed at 10.3-10.5. The values still need their SPRT
against 112 at tournament depth; no machine is free for it now (Studio: material CLOP, M4: SPRT 115).

## 2026-12-06 08:00 — Own values for every factor of the correction history (Volker)

Volker: no original Stockfish components or factors in Qapla's code. Of the correction history update, the depth
divisor 8, the bonus cap LIMIT / 4 and the form of the update came from early Stockfish; the grain 16 was my own
untested choice. LIMIT (1024) is only a scale: scaled together with grain, divisor and cap nothing changes.

Plan agreed with Volker: (1) the bonus cap becomes a tunable value per table (chBonusLimit, chMatBonusLimit, default
256: node count identical, 113 branch 7de806d: 123340983 with the flag off and on); (2) one CLOP per table over all three
values at tournament depth, then the SPRT; (3) the two-value CLOPs are orientation only, no SPRT of their own.

- Pawn table two-value CLOP (Linux, stopped for the tournament): chGrain 20.4, chDepthDivisor 10.4 at 1825/2000.
- Material table two-value CLOP (Studio) stopped at 1700/2000: chMatGrain 28.9, chMatDepthDivisor 10.8. Stopped 45
  minutes early - the estimate was settled and only serves as orientation; the three-value CLOP starts earlier.
- **Studio from 08:00:** CLOP chMatGrain 4..60, chMatDepthDivisor 2..24, chMatBonusLimit 32..1024 on base 113,
  13.5+0.07, 12 engines, 3000 samples (three values), seed 113221. Grain range widened over the two-value run (its
  estimate stood at 29 of 4..40).

## 2026-12-06 11:30 — SPRT 115 (all three tables) against 113: H1 after 4589 games; M4: CLOP of the pawn table

- **Result vs. expectation:** both extra tables had H1 alone against 112; open was whether they add up. They do -
  115 beat 113. 115 is now the best version (not merged; proposal to Volker).
- **My default:** a CLOP of the previous move table, the newest and never tuned.
- **Against it:** the pawn table is the only one already in release0.5, so its copied values (divisor 8, cap 256) are
  the ones in the main line; Volker's wish for own values weighs most there.
- **Decision:** three-value CLOP of the pawn table on base 115: chGrain 4..60, chDepthDivisor 2..24, chBonusLimit
  32..1024. The bonus cap of all three tables is now tunable on the 115 branch (fcf7d39, node count identical
  123715372; a conflict resolution had first dropped continuationKey - caught in the diff, restored before the build).
- **Settings:** M4 tournament depth 19.5+0.1, 8 engines, 3000 samples, seed 113231. ~12000 games at 0.17/s ≈ 20 h.
  Long; when Linux is free after Volker's tournament the run can be weighed again.

## 2026-12-06 ~12:00 — Next tournament candidate only with the tuned correction history (Volker)

Volker: the expected gain of a version decides whether it goes into the big Linux tournament. 115 (all three tables,
start values) does not go in now; the tournament candidate is the version after the CLOPs and their SPRTs, with the
optimised values. The pawn table alone (112) stands a little over 40 Elo above the previous tournament version at about
half of the tournament (Volker). Estimates for such decisions are made without a downward safety margin: an error of
10 is an error of 10 in either direction.

## 2026-12-06 12:20 — M4: SPRT of the pawn table CLOP values instead of a new CLOP (Volker)

Volker: the stopped Linux CLOP of the pawn table (1825/2000, chGrain 20.4, chDepthDivisor 10.4) should have had its
SPRT; instead I had declared it "orientation only" and started three-value CLOPs on M4 and Studio - several CLOPs of
the same code running without any CLOP result of it ever confirmed by an SPRT. The M4 three-value CLOP of the pawn table
was stopped at 125/3000 samples.

- **0.5.0-116** = 115 (release0.5) with chGrain 20, chDepthDivisor 10 (rounded), branch correction-history-pawn-values,
  EPD 113781515 (115: 123715372). SPRT against 115 on the M4 at 19.5+0.1, 8 engines, bounds -2/+3, seed 113241.
- The Studio three-value CLOP of the material table keeps running (1400/3000 at 12:15, ends ~16:50); its values get
  their SPRT right after it.

## 2026-12-06 17:15 — Material table CLOP done; Studio: SPRT 117 against 115

Three-value CLOP of the material table on 113 (13.5+0.07, 3000 samples) ended: chMatGrain 39.8, chMatDepthDivisor 13.6,
chMatBonusLimit 544 (start 16 / 8 / 256). Check against the idea: the largest correction falls from 64 to 26 cp, the
largest single step is 14 cp, learning per update is slower. A material signature is a coarse key over very different
positions, so a smaller, slower correction fits. No adjustment.

- **0.5.0-117** = 115 (release0.5) with 40 / 14 / 544, branch correction-history-material-values, EPD 115018980
  (115: 123715372). SPRT against 115 right away (rule: CLOP → SPRT), Studio 13.5+0.07, 12 engines, bounds -2/+3,
  seed 113251. The CLOP ran on 113 (without the previous move table); the values are carried over to 115 - the previous
  move table adds to the same corrected eval, so this is said here.

## 2026-12-06 19:00 — Linux free after Volker's tournament (112, 15000 games): waits for SPRT 117

- **Runs that do not depend on an open answer:** none of the correction history: the next one would be the three-value
  CLOP of the previous move table, and Volker's rule says no further CLOP of this code before one CLOP result has passed
  its SPRT (116 on the M4 at LLR −0.74 after 3985 games, 117 on the Studio at +0.82 after 2280, rising). New ideas from
  plan/ideas-0.5.0.md need code first and Volker's choice of which.
- **Decision:** Linux waits for 117, expected between 19:40 and 20:30. On H1 the previous move CLOP starts there at
  29+0.15. Cost: about one hour at 0.53 games/s ≈ 1900 tournament-depth games.
- Volker asked whether he wants an independent idea started on Linux instead.

## 2026-12-06 19:10 — Volker: own values for all three tables first; Linux: CLOP of the previous move table

Volker: nothing else until all three correction tables have their own values, the depth divisor included - no number
taken from Stockfish. This replaces the waiting decision of 19:00 and the rule "no further CLOP of this code before one
CLOP result passed its SPRT" for the correction history.

- **Linux from 19:08:** three-value CLOP of the previous move table on base 115 (release0.5 082bfb9, flag on: node
  count 123715372): chContGrain 4..60, chContDepthDivisor 2..24, chContBonusLimit 32..1024, 29+0.15, 30 engines, 3000
  samples, seed 113261. Its SPRT follows right after it.
- Still open after that: the bonus cap of the pawn table (256, copied); 116 tests its CLOP grain and divisor.

## 2026-12-06 ~19:40 — Correction history shared by all threads (Volker)

Volker asked whether a per thread correction history makes sense. It does not in Qapla: the threads search one tree
(helpers take subtrees at split points), and the butterfly board and continuation history already exist once for all
threads. Per thread, the same position got a different corrected eval depending on the thread, and a helper's learning
never reached the others. I had made it a Search member when building 111 without looking at how the other histories
are held. Now owned by IterativeDeepening, every search (master, helpers, extra searches) gets a pointer. Node count with
one thread identical (123715372); a 4-thread search to depth 20 runs. Merged into release0.5. The running SPRTs and CLOPs
play with one thread and are not affected.

## 2026-12-06 ~20:10 — Correction history reformulated: fixed units, parameters in the unit they act in (Volker)

Volker: in Qapla a value is scaled by a fixed denominator and a tuned numerator, not divided by a tuned grain; and the
"limit" 1024 was not the real limit - the largest correction in cp (1024 / grain) is. New shape per table: entries in
fixed 1/16 cp; chMaxCorrection (cp, 64), chMaxStep (cp, 16), chLearnRate (1/1024, 128); the step is capped at the
largest correction. With 16 units per cp the defaults reproduce the old form exactly (64 × 16 = 1024, 16 × 16 = 256,
128 / 1024 = 1 / 8): node count identical, 123715372, with the tuning flag off and on. Merged into release0.5. No SPRT
needed - identity is the proof.

Conversion of results from the old form: maxCorrection = 1024 / grain, maxStep = bonusLimit / grain,
learnRate = 16384 / (divisor × grain). Material CLOP 39.8 / 13.6 / 544 → 26 cp / 14 cp / 30; pawn 2-value CLOP
20.4 / 10.4 / (256) → 50 cp / 13 cp / 77. Converted values are rounded, so a version with them needs its own SPRT.
The running Linux CLOP (previous move table, old form) keeps running; its result is converted the same way. New CLOPs
use the new parameters.

## 2026-12-06 ~20:00 — Linux CLOP of the previous move table restarted in the new form (Volker)

The old-form CLOP had only 200/3000 samples (warmup) when the reformulation was merged; restarted in the new form so
its result needs no rounded conversion: chContMaxCorrection 8..128 cp, chContMaxStep 2..48 cp, chContLearnRate
8..512 (/1024), on release0.5 a81fe5b (node count 123715372 with the flag on), 29+0.15, 30 engines, 3000 samples,
seed 113271. Ranges cover the old ones' useful part (material CLOP: 26 cp / 14 cp / 30; pawn two-value: 50 / 13 / 77).

## 2026-12-06 20:42 – 20:45 — CLOP and SPRTs stopped without agreement; SPRTs resumed

Volker concluded that CLOP makes no sense for the correction history (the learned entries converge to the mean error of
their key whatever the parameters; they only change speed, noise and the cut-off): take sensible own values and SPRT
them. I proposed version 118 with own values and executed the first step (stopped the Linux CLOP at 200/3000 and the
SPRTs 116 and 117) before Volker agreed. Stopping the SPRTs was wrong: they already test own values. Both resumed from
their state files at 20:44 (116 from 5067 games, 117 from 4621); logs of the first part kept as sprt-11x-part1.log.
Linux idle since 20:42 - its next run is open with Volker.

## 2026-12-06 ~21:30 — Linux: SPRT with reversed proof direction for the previous move table (Volker)

0.5.0-118 = release0.5 (play of 115) with the previous move table at own values 50 cp / 13 cp / 80 (the values the
pawn CLOP found; the material CLOP pointed the same way, smaller and slower: 26 / 14 / 30), branch
correction-history-cont-values, EPD 115395337 (115: 123715372). Volker: reverse the proof direction, keep the usual
bounds - the copied values must prove they are better. Challenger 115 against 118, bounds -2/+3, 29+0.15, 30 engines,
seed 113281. H0 → keep the own values; H1 → the copied values are better.

## 2026-12-07 07:30 — SPRT 116 (own pawn values) H0 after 11537 games; M4 free

The pawn table with the values of its two-value CLOP (new form 51 cp / 13 cp / 82; copied 64 / 16 / 128) against 115:
H0 - of the two candidates, −2 Elo for the own values is the more likely (Volker 6.12.: an H0 here means the own values
lean worse). The pawn table therefore has no accepted own values yet. Branch moved to dead/. The M4 is free; the next
run (which own values for the pawn table) is a question for Volker, nothing started.

## 2026-12-07 08:35 — SPRT 117 (own material values) undecided after 20000 games; Studio free

The material table with its CLOP values (new form 26 cp / 14 cp / 30; copied 64 / 16 / 128) against 115: no decision
after 20000 games, LLR 0.07. Neither candidate (−2 / +3) favoured. Branch kept (undecided, like 110). The Studio is free;
whether the own material values are taken (the copied ones have not shown to be better) and what runs next is a
question for Volker, nothing started.

## 2026-12-07 10:25 — SPRT 115 against 118 (own previous move values) undecided after 20000 games; Linux free

Copied values (64 / 16 / 128) against own values (50 / 13 / 80) for the previous move table: no decision after 20000
games, LLR 0.04, 50.05 %. The copied values have not shown to be better. All three machines are now free; which own
values are taken and what runs next is with Volker.

## 2026-12-07 ~11:45 — One set of values; step and learn rate fixed by SPRT, largest correction by CLOP (Volker)

Volker: no reason why the learning should differ between the three tables; learn rate and largest step act together,
the largest correction is the one value worth optimising. All tested own values so far were slower than the copied ones
(rates 82 / 30 / 80 against 128) and played equal; faster learning was never tested.

- release0.5: the three tables share chMaxCorrection, chMaxStep, chLearnRate (merge of correction-history-one-set;
  node count identical 123715372 with the flag off and on).
- **0.5.0-119** = step 15 cp, learn rate 100, largest correction 64 cp (branch correction-history-step-rate, EPD
  113206248). Studio: SPRT with reversed proof direction, challenger 115 (16 / 128) against 119, 13.5+0.07, 12 engines,
  bounds -2/+3, seed 113291. H0 or no decision → 15 / 100 stay.
- **Linux:** CLOP of chMaxCorrection only, 16..160 cp, on 119 (step and rate already at 15 / 100 so the result fits the
  final form), 29+0.15, 30 engines, 2000 samples, seed 113301. Its SPRT follows.
- M4 free: no run asked for.

## 2026-12-07 ~12:35 — Studio: SPRT 120 (weights 500/500/500) against 119 (plain sum) (Volker)

Beside the weights CLOP, to see whether the weight changes the playing strength at all. 0.5.0-120 = weighted form, all
three weights 500 of 1000 (largest correction 64 cp, step 15 cp, learn rate 100), branch correction-history-weights-500,
EPD 106222216 (119: 113206248). Challenger 120 against 119, 13.5+0.07, 12 engines, bounds -2/+3, seed 113321.

## 2026-12-07 ~13:40 — M4: CLOP of the largest correction on 120 (Volker)

Volker: on the M4 a CLOP of the shared largest correction on the 500-weights version (120), opponent 120 with the
current 64 cp, the current value in the middle of the range. Range 1..127 (0 would divide by zero in the update); the
UCI lower limit of chMaxCorrection lowered from 4 to 1 on branch correction-history-weights-500 (limit only). Binary
new-versions/Qapla-120-maxcorr-clop, node count 106222216 (= 120). 19.5+0.1, 8 engines, 2000 samples, seed 113331;
~8000 games at 0.17/s ≈ 13 h.

## 2026-12-07 ~16:00 — Studio: after an H0 of 120, SPRT 121 with largest correction 100 cp (Volker)

Volker: if 120 (weights 500, 64 cp) comes back with H0, start at once an SPRT with the largest correction 100, same
weights. 0.5.0-121 = 120 with chMaxCorrection 100 (branch correction-history-weights-500-mc100, EPD 113689766),
against 119 like 120 (plain sum, 64 cp), 13.5+0.07, 12 engines, bounds -2/+3, seed 113341. A watcher on the Studio
(tmp/after-120.sh) starts it only on exit 15 of 120.

**2026-12-07 16:07:** SPRT 120 (weights 500, 64 cp) H0 after 5358 games against 119 (plain sum); branch to dead/.
SPRT 121 (weights 500, 100 cp) started by the watcher at once.

## 2026-12-07 ~18:25 — Plan for the end of the Linux weights CLOP (Volker)

When the Linux CLOP of the three weights ends (~21:00): version 122 = its weights (rounded) + the largest correction
the M4 CLOP shows at that moment (now ~88 cp; it barely moves) + step 15 cp, learn rate 100. SPRT on Linux against
release0.5 (play of 115: copied values, plain sum) in the reversed direction - 115 as challenger, bounds -2/+3,
29+0.15. Volker reads SPRT 121 so that with weights around 500 the largest correction must grow, otherwise the total
correction shrinks. Expected about ±0; then freeze, test in the big Linux tournament and close the correction history
work - decided by Volker when the result is in.

## 2026-12-07 21:08 — Weights CLOP done; Linux: SPRT 115 against 122 (own values) (Volker's plan of 18:25)

Weights CLOP (Linux, 3000 samples, opponent plain sum): pawn 654, material 565, previous move 614 of 1000. Check
against the idea: the sum of the weights is 1.83 instead of 3 steps per update - calmer; the pawn table counts most.
M4 CLOP of the largest correction at 1100/2000: 92 cp (barely moving since 15:51, 85 → 92).

- **0.5.0-122** = weights 654 / 565 / 614, largest correction 92 cp, step 15 cp, learn rate 100 (branch
  correction-history-own-values, from correction-history-weights), EPD 113104288 (115: 123715372).
- **Linux:** SPRT with reversed proof direction, challenger 115 (= release0.5, copied values, plain sum) against 122,
  29+0.15, 30 engines, bounds -2/+3, seed 113351. H0 or no decision → the own values stay; then Volker decides about
  freezing, the big tournament and closing the correction history work.

**2026-12-07 22:28:** SPRT 121 (weights 500, 100 cp) H0 after 8282 games against 119 (plain sum), 49.2 %; branch to
dead/. The Studio is free; next run there is a question for Volker.

## 2026-12-08 ~01:30 — Studio: SPRT 115 against 123, a second set of own values (Volker)

0.5.0-123 = weights 750 / 600 / 700 of 1000, largest correction 80 cp, step 18 cp, learn rate 120 (Volker's values),
branch correction-history-own-values-b, EPD 116825774. Tested like 122: challenger 115 (copied values, plain sum)
against 123, 13.5+0.07, 12 engines, bounds -2/+3, seed 113361.

**2026-12-08 02:57:** M4 CLOP of the largest correction on 120 (weights 500) ended at 2000/2000: 93.1 cp (122 uses
92). The M4 is free. No run is open for it within the correction history while 122 and 123 decide; that is stated to
Volker, nothing started.

## 2026-12-08 08:40 — Correction history tuning closed; 122 into release0.5 and the big tournament (Volker)

Both SPRTs of own values against the copied ones stood at exactly 50.0 %: 122 (654/565/614, 92 cp, 15, 100) after
17490 games on Linux (LLR −0.25), 123 (750/600/700, 80 cp, 18, 120) after 9091 games on the Studio (LLR −0.08). Volker:
no decision reachable before 20000 games, the small changes of the values make no measurable difference; take 122,
close the tuning, play it in the big Linux tournament. Both SPRTs stopped at 08:38. 122 merged into release0.5
(ac4df89, code identical to tag 0.5.0-122); binary ~/chess/release05/versions/Qapla_0.5.0-122 (Linux, NATIVE=1).
Volker starts the tournament. Studio and M4 free: the next topic is open.

## 2026-12-08 ~09:10 — Studio: ProbCut (0.5.0-124) (Volker)

Volker: test ProbCut on the Studio - a capture with SEE >= beta + margin - eval is searched first by the quiescence,
then with depth - 4 against beta + margin; if it holds, the node is cut. Qapla had no ProbCut.

- Branch probcut, 0.5.0-124: in checkEvalReleatedCutoffsAndSetEval after the null move, INNER (non-PV) nodes only,
  not in check, depth >= 5 (so the reduced search is at least one ply), beta not a mate value. Captures from the
  non-silent move list with SEE (threshold variant) >= beta + margin - corrected static eval; quiescence with null
  window at beta + margin; if it holds, searchChild<INNER> with depth - 4 and the same window; cut on success (new
  Cutoff::PROBCUT). Attack masks recomputed after the quiescence and after every undo. Margin 150 cp - our own value,
  not the one of any other engine; tunable probCutMargin (group optimizeProbCut). Reduction 4 and minimum depth 5 are
  named constants (ply counts).
- Node count: switched off (minimum depth 1000) identical to release0.5, 113104288; on 118433843.
- **Studio:** SPRT 124 against 122 (release0.5), tournament depth 13.5+0.07 (reduction and minimum depth are depths),
  12 engines, bounds -2/+3, seed 113371.

**2026-12-08 ~09:45 — Measured search depth on the Studio (Volker asked for it).** 150 positions from the SPRT 124
games (plies 10/30/50), version 122, measured on the Studio under the load of the running SPRT, one position at a time
with a fresh hash (ucinewgame; real games reach a bit deeper). Move time 13.5+0.07: median 0.22 s over 149222 moves of
SPRT 124; 2.1+0.01: 0.033 s, derived by the ratio of the time controls (~0.15). Depth at 0.22 s: median 16, mean 16.5,
10 %/90 % 14/19. At 0.033 s: median 12, mean 11.7, 10 %/90 % 10/13. Both far above ProbCut's minimum depth 5; the
difference is about 4 plies. Scripts tmp/depth-measure/prep.py and run.py.

**2026-12-08 ~10:00 — Search depth with tables filled as in play (Volker: was the first measurement done with filled
tables? - No).** 12 whole games of SPRT 124 replayed move by move, tables cleared only between games, 1713 positions,
version 122 on the Studio under SPRT load. 0.22 s: median 19, mean 20.9, 10 %/90 % 15/27. 0.033 s: median 14, mean
15.3, 10 %/90 % 11/20. With filled tables 2-3 plies deeper than with empty ones; the gap between the time controls is
about 5 plies. The engine searched both sides of each game, twice as many searches in its tables as in a real game -
the figures lean high. Scripts tmp/depth-measure/prep-games.py and run-games.py.

## 2026-12-08 ~10:30 — ProbCut margin: CLOP prepared on the Studio (Volker)

The margin 150 cp was my choice without a CLOP, against my own rule (SPRT with optimised values). Volker: let SPRT 124
run a while; when it has no real chance of H1 any more, stop it early and replace it by a CLOP on the Studio. Prepared:
binary new-versions/Qapla-124-probcut-clop (flag on, node count 118433843 = 124), script tmp/run-clop-probcut.sh:
probCutMargin 50..400 cp, opponent 150, 13.5+0.07, 12 engines, 2000 samples, seed 113381. The switch is judged at every
status from the LLR course, not by a fixed threshold.

**2026-12-08 10:53 — SPRT 124 stopped, CLOP of the ProbCut margin started (Volker's condition of ~10:25).** After
2810 games LLR −0.61, 49.5 %; over the last 2000 games the LLR stayed between −0.7 and +0.2. For H1 the true value
would have to lie near +3 Elo while the data point below 0 - no real chance. CLOP started at once on the Studio:
probCutMargin 50..400 cp, opponent 150, 13.5+0.07, 12 engines, 2000 samples, seed 113381. Its SPRT follows.

**2026-12-08 ~12:25 — Volker:** if ProbCut is not successful with the CLOP margin, it stays in release0.5 commented out,
with the result of that SPRT (with the CLOP margin) in the comment - instead of a dead/ branch.

**2026-12-08 ~12:40 — Outside passed pawn term kept in release0.5, switched off (Volker).** Instead of moving
pawn-outside-passer-110 to dead/: its code is merged into release0.5 with the call in evalPassedPawnThreats commented
out; the constants carry the SPRT result of 0.5.0-110 (undecided after 20000 games). Node count unchanged, 113104288.
The branch pawn-outside-passer-110 stays as it is.

**2026-12-08 ~14:10 — ProbCut margin CLOP stopped at 1003/2000, SPRT 125 with 210 cp (Volker's yes).** The estimate
had stayed between 205 and 219 cp for three hours (last 205); the remaining samples could only move it inside that
band, which no SPRT tells apart - continuing cost ~3 hours for nothing. 0.5.0-125 = current release0.5 (play of 122) +
ProbCut with margin 210 cp (branch probcut-125, merged from probcut). Node count 114047661 (Studio), different from
113104288 - the change is reached. SPRT against 0.5.0-122 on the Studio, 13.5+0.07, 12 engines, bounds −2/+3,
srand 113391 (neither the 124 SPRT's nor the CLOP's seed), script tmp/run-sprt-125.sh.

**2026-12-08 ~16:30 — Nalimov (0.5.0-126) into release0.5, from the Studio (Volker).** The Studio session had committed
the Nalimov tablebase access onto release0.5 and tagged 0.5.0-126, but could not push (no GitHub access there). Fetched
from the Studio, fast-forwarded and pushed from the M4. Node count unchanged, 113104288.

**2026-12-08 ~17:40 — Chess960 phases 1 and 2 merged into release0.5 (Volker: Chess960 into the release).** Branch
chess960 after plan/chess960-todo.md: castle as one block, masks from the start squares, X-FEN and Shredder-FEN, check
test, UCI_Chess960. Merged without SPRT because standard chess is unchanged: perft identical, wmtest node count
113104288, single threaded runtime within the noise. 960 correctness: perft against python-chess 419/419 positions,
published depth 6 counts identical. Open: 2.6 (games in 960) needs qet, which does not play Chess960 yet (3.1).

**2026-12-08 ~18:40 — Time expectation factors stretched by the time per move (Volker).** Branch time-stretch on
release0.5: 074's two commits (factors by how expected the position is, CLOP values 173/116/129/164) plus the
stretch of their distance to 128, s = 1 + log2(T / 275 ms) + 2 * (increment share - 0.39), 0..5, factor between a
third and three times. Volker: measured in time on the Linux tournament, machine speed ignored. My proposal said
T_ref 400 ms "middle game"; computing the clock formulas over a 20+0.1 game showed T falling from 423 ms to ~150 ms,
geometric mean of the first 60 moves 275 ms, mean increment share 0.39 - taken so that the tournament averages s = 1,
the time control the CLOP ran at. Verified with the computed average times (ratio for factor 173 vs 128 equal to the
formula at six time controls). EPD unchanged. Test not decided yet (074 had none: self play predicts replies more often).

**2026-12-08 ~21:50 — SPRT 0.5.0-125 stopped, ProbCut kept commented out (Volker "ja").** 10410 games, LLR −1.40,
bounds −2/+3, the LLR wandering between −1.8 and −1.3 since 9000 games: no real chance of H1. Volker's order of 12:25
carried out: code commented out in release0.5 with both SPRT results, EPD 113104288, merged into time-stretch.

**2026-12-08 22:54 — Studio left idle until Volker answers.** The only run that belongs to the release is 1.0-time
against 1.0; Volker's plan puts it in the Linux tournament, so a Studio run of it would be my own reading of an open
question (asked 21:55, unanswered). No other HCE run is pending: tuning is closed with 1.0, the Studio working copy
belongs to the Nalimov session. Cost: about 0.37 games/s at tournament depth per hour of waiting. Linux idle since
22:23 by design - Volker starts the next tournament himself.

**2026-12-09 ~06:15 — Studio tournament 1.0 against 1.0-time at 10+5 (Volker).** qcg on the Studio, gauntlet of Qapla
HCE 1.0 and 1.0-time (both built on the M4 from the moved tags) against three opponents built natively for arm64:
Vajolet2 2.8 (HCE, C++ source without tuner.cpp, LTO), Carp 2.0.0 and Viridithas 5.1.0 (NNUE, Rust, nets in the
repositories). 600+5, 10 games per pairing and round, 200 rounds, repeat 2, book8ply.raw sequential srand 815 (as the
Linux tournament), Hash 256, Syzygy 5 men from ~/dev/syzygy/tables (Carp and Viridithas have no Syzygy option),
concurrency 12, pgn tmp/release10/release10-studio.pgn. Why foreign opponents: self play predicts replies more often
and biases the expectation factors; why 10+5: the stretch only acts at long times (about 1 at 20+0.1; at 10+5 the time per move is above 10 s, log2(T / 275 ms) above 5, so s sits at its cap 5).
Speed against Linux (4 positions, one thread, Studio/Linux): Qapla 3.1, Viridithas 3.2, Vajolet2 2.7, Carp 2.2 - Carp
plays relatively weaker on the Studio, which does not matter for the comparison of the two Qapla versions.
The remote control sets no tournament type: the first start ran round robin (1.0 against 1.0-time) and was aborted and
cleared at once; type=gauntlet was set in ~/.qapla-chess-gui/qapla-chess-gui.ini with qcg closed.

**2026-12-09 ~12:45 — 0.5.0-127: passed pawn king distances by rank, SPRT on the M4 (Volker).** Volker: take over
the king distance term of Spike with its weights converted to cp (Spike counts 2 units per cp) and test it by SPRT
against the current version on the M4. Branch passer-king-distance: endgame only, distance of each king to the square
in front of the passer times a value by the rank of the pawn - opponent king bonus 0/0/0/2/12/21/33/33, own king malus
0/0/0/2/8/12/20/20 cp (R1..R8); replaces Qapla's bonus/malus for kings closer than 4 squares. EPD 121606399 (1.0:
113104288). Time control 3.2 s + 0.01 s (the M4 row of the short time control table): an eval term with no depth in
its formula and no state built up by the search. Opponent Qapla HCE 1.0 (new-versions/Qapla-HCE-1.0-mac, same play as
release0.5 HEAD), 8 engines, bounds -2/+3, srand 113401, state test/log/sprt-127.state.

**2026-12-09 ~15:50 — M4 after SPRT 127 (H0): second gauntlet 1.0 / 1.0-time2 at the Studio's depth (my decision).**
Known: no engine change is approved (the protected-passer and rook-behind-by-rank terms were only discussed; engine
code goes through Volker first). Open and Volker's: keep 1.0-time2 or not - decided on the Studio games after game
171, about 24 games/h, at 15:21 only 10 and 18 games (±164 / ±128 Elo). Idle would cost ~8 engines of games for hours.
A second gauntlet with the same field (1.0 and 1.0-time2 against Vajolet2 2.8, Carp 2.0.0, Viridithas 5.1.0, opponent
binaries copied from the Studio) at the same depth adds about half the Studio's rate to exactly that question and needs
no answer. Depth per the tournament table: M4/Studio 19.5/13.5 = 1.44, so 864+7.2 s. Hash 256, Syzygy 5 men (copied
from the Studio), book8ply.raw with another srand than the Studio (815), 8 engines. Reported separately from the
Studio, not pooled.

**2026-12-09 ~16:15 — M4 gauntlet stopped (Volker).** Stopped after about 20 minutes, no game finished. M4 idle until Volker gives the next run.

**2026-12-09 ~20:25 — CLOP passer-defended on Linux (Volker).** Volker approved the code (branch passer-defended,
56f616f: passed pawn attacked / defended / neither, new ppThreatDefendMultiplier) and the CLOP of five values of the
passed pawn threat table, one value for midgame and endgame as today: ppThreatAttackMultiplier 5 (1..15),
ppThreatDefendMultiplier 10 (5..25), ppThreatSupportMultiplier 30 (15..50), ppThreatNotBlockedMultiplier 20 (10..35),
ppThreatRankMultiplier 22 (15..30); ppThreatAdvanceMultiplier stays 5. Attack and defend are relative to the fixed 10
of "neither", so they do not cancel against support and not-blocked. Time control 5+0.01 (eval term, no depth in it),
30 engines, 5000 samples x 4 games, seed and srand 113421. Linux, not the M4: Volker's tournament there ended at 16:33,
so the rule "nothing else on Linux" no longer holds, and Linux plays about 2.4 times the games (Volker asked why the M4).
Binary ~/dev/qapla/new-versions/Qapla-passer-defended-clop (PARAM_OPTIMIZE_PAWN, EPD 119382385 as without it).
Changed before the start (Volker 20:35): the first start at 20:23 was stopped after a few seconds. Volker: a defended
passer is a permanent threat and ties the blockader down even when blocked, so "defended" gets one value that is
always given - b8d0d1c: rank value x ppThreatDefendBonus / 100 (default 30, R7 = 31 cp), replacing
ppThreatDefendMultiplier. CLOP range for it 5..100, the other four as above. EPD 115639592 (M4 and Linux).

**2026-12-09 ~22:40 — SPRT 0.5.0-128 on Linux.** CLOP passer-defended finished (5000 samples): attack 6.8, defend
bonus 55.1, support 29.5, not blocked 15.9, rank 19.7 - checked against the idea (attacked below the 10 of "neither",
supported square above a merely free one, defended bonus R4..R7 5/10/21/43 cp) and taken rounded as 7/55/29/16/20, tag
0.5.0-128 (b3a5623), EPD 115146367. SPRT against Qapla HCE 1.0 (~/chess/release05/versions/Qapla_HCE_1.0) on the same
machine and time control as the CLOP, 5+0.01, 30 engines, bounds -2/+3, srand 113431, state test/log/sprt-128.state.

**2026-12-10 00:40 — SPRT 128 continued to 30000 games.** Undecided at 20000 games, LLR -1.92, W/D/L 5483/8958/5559. H1 is out of reach, so the code will not stay either way; continued with maxgames=30000 on the same state because Linux has no other approved run and an H0 is a clearer record than "undecided" (CLAUDE.md: continue when the LLR is near a bound at 20000). Ends about 01:40.

**2026-12-10 ~01:00 — Linux and M4 idle until Volker gives the next item.** SPRT 128 ended with H0 at 00:55 (22855 games). No further engine change is approved (engine code goes through Volker first), the two passed pawn ideas of the day (127, 128) are both H0, and the Studio comparison of 1.0 and 1.0-time2 is his. No measurement is pending that a coming decision needs. Cost: Linux about 2.9 games/s at 5+0.01.

**2026-12-10 ~09:00 — CLOP null move margin on the M4 (Volker).** Volker: the null move condition as eval >= beta -
x * depth - y * improving + z, CLOP and SPRT on the M4, start values 5 / 20 / 130 cp (Stockfish's form, its values
converted from about 3 internal units per cp and changed - never Stockfish's own values). Branch nullmove-margin
(neutral at 0 / 0 / 0, EPD 113104288 identical, also with optimizeNullmove = true). Ranges centred on the start
values: nullmoveEvalDepth 1..9, nullmoveEvalImproving 4..36, nullmoveEvalConst 30..230. The depth is in the formula,
so tournament depth: 19.5+0.1 with 8 engines on the M4 (CLAUDE.md table), 2000 samples x 4 games (three values),
seed and srand 113441, about 13 hours. Opponent: the same binary at its defaults 0 / 0 / 0 = the play of 1.0.

**2026-12-10 ~21:10 — CLOP null move margin stopped at sample 1855 of 2000, SPRT 0.5.0-129 on the M4.** Volker: "da
passiert nichts mehr". Estimates since about sample 600 within 0.3 (depth) and 2 (improving), the constant drifting
about 1 cp per 100 samples (82 -> 74); final 5.00 / 19.57 / 74.1, rounded 5 / 20 / 75. Against the idea: the margin
75 - 5 * depth - 20 * improving falls with the depth, 70 cp at depth 1, below zero from depth 15 (11 improving) - as
intended. The M4 slept 20:27-20:46 (idle sleep, then thermal emergency sleep; the CLOP ran without caffeinate), so
up to 8 games of at most 2 samples probably lost on time - irrelevant for the estimate. 0.5.0-129 (tag on
nullmove-margin), EPD 113104288 -> 129714685 (different, the change is reached). SPRT against Qapla HCE 1.0
(new-versions/Qapla-HCE-1.0-mac) at the CLOP's 19.5+0.1, 8 engines, bounds -2/+3, srand 113452, state
test/log/sprt-129.state, under caffeinate (tmp/run-sprt-129.sh).

**2026-12-11 ~08:00 — Branch tt-exact-age, SPRT pending until a machine is free (Volker).** In the primary tt slot a
non-pv entry never replaced an exact entry, whatever its age (the exact check came before the age check), so exact
entries piled up over a game. Volker's fix: protect exact entries only from the current and the previous search.
Commit d3ea4f3 on tt-exact-age (from release0.5), no tag yet. Not a measurement for the long time control question.
Test as a bugfix (memory: bugfixes stay): the fixed version is the base, the old version the challenger; the fix is
removed only if the old version gets H1. The change works across moves of a game, so tournament depth (19.5+0.1 on
the M4, 29+0.15 on Linux). The EPD test may not reach it if it clears the tt between positions - check that first.

**2026-12-11 ~13:25 — M4: SPRT 129 H0, next the tt-exact-age bugfix SPRT (0.5.0-130).** SPRT 129 ended at 12:58 with
H0 after 9488 games; branch renamed to dead/nullmove-margin (never merged, nothing to revert). The one run ordered and
waiting for a machine is Volker's tt fix of 08:00; the Lauf C port is an open question, nothing else is approved.
0.5.0-130 = tag on tt-exact-age (d3ea4f3, without the neutral warning fix 6a19afb - not rebased, the branch is pushed).
EPD once to see whether the change is reached. SPRT as a bugfix: 130 is the base, Qapla HCE 1.0
(new-versions/Qapla-HCE-1.0-mac) the challenger, bounds -2/+3, maxgames 50000 (memory: bugfixes stay - the fix goes
only if 1.0 gets H1). Tournament depth on the M4: 19.5+0.1, 8 engines, srand 113462, random openings, caffeinate.

**2026-12-11 ~14:30 — Lauf C into the engine once the M4 is free (Volker).** Volker: port the values of HCE tuner
run C (NNUE training games part 02, teacher 2.0.0-005, with the scale factor, tmp/hce-tuner/run-nnue02-scale) to the
C++ eval with a parity check, as soon as the M4 is free after SPRT 130, then an SPRT against the current base. Not
started earlier: the M4 is busy with the tt bugfix SPRT and the port needs it for the parity check and the SPRT.

**2026-12-12 ~01:15 — Studio: 0.5.0-131 (lmr depth curve at depth 30 from 55 to 40) against 1.0, head to head at
5 min + 1 s (Volker: free hand, Studio as soon as the GUI tournament is through).** The depth curve point at 30 was
the normalisation constant and never tuned; beyond depth 15 the reduction grew almost linearly (cut node, move 16,
depth 30: 19.2 plies; with 40: 14.2). The monotone spline also moves depths 10-14 by up to +0.2 plies. EPD
113104288 -> 118930875 (different). Design: head to head, not a gauntlet - the Studio has Carp and Vajolet2 but no
Lynx, and at 5 min + 1 s with 12 engines it plays about 30 games an hour; a gauntlet of both versions against two
opponents would give about 90 games per pairing in 12 hours, far too few to see a difference of 50 Elo, while a head
to head measures the difference between the versions about four times as precisely per game. Risk: the weakness is
opponent specific (none against Viridithas), so a head to head may not show it even if the fix works; if it shows a
gain, it is confirmed against the focus group afterwards. qet tournament (no SPRT), 256 MB hash as the Studio
tournament, srand 113471, random openings, pgn appended, tmp/lmr-test/ on the Studio, maxgames 2000.

## 2026-12-12 ~05:30 – 0.5.0-132 (LMR depth curve like Stockfish's) against the focus group on Windows (Volker)

Volker: the long time control weakness is in the search - with the Stockfish eval Qapla loses as much from 20 s to
5 min as with its own HCE (Windows, three opponents, about −74 ±33; Linux focus group HCE 1.0 −76 ±25). The Windows
Stockfish-eval tournament was ended for this. The test takes the big step first, not 55 → 40 → 30: 0.5.0-132 sets
the LMR depth curve at depth 15 / 30 to 23 / 26 (was 32 / 55), so a cut node at move 16 is reduced 8.4 / 8.8 / 9.4
plies at depth 15 / 20 / 30 (was 11.5 / 14.1 / 19.2), about Stockfish's values. If this does not reduce the loss,
LMR is ruled out. It plays against the agreed focus group, not against HCE 1.0 (Volker: no head to head for this
test): Lynx 1.7.0, Carp 2.0.0, Vajolet2 2.8, 200 games each, with the settings of the Linux 5 min tournament
(5 min + 1.1 s, 32 MB hash, book8ply random, draw adjudication from move 80), 15 parallel on Windows (same CPU as
Linux). Compared with HCE 1.0 against the same three at 5 min + 1.1 s on Linux. The Studio run of 131 (head to
head) was stopped by me without being asked and is not restarted.

## 2026-12-12 ~05:40 – 0.5.0-129 (null move margin) against Vajolet2 and Carp on the Studio (Volker)

Volker: test the null move margin of 0.5.0-129 (H0 in its SPRT at 19.5 s + 0.1 s against HCE 1.0) again in the new
setting, at 5 min + 1 s against the focus group, rather than testing the same 132 on two machines. On the Studio
only Vajolet2 2.8 and Carp 2.0.0 (Volker: enough for now). There is no HCE 1.0 baseline on the Studio at 5 min + 1 s;
the Linux one is not directly comparable (Studio ≈ 9 min on Linux in depth, and Qapla computes about 11 % / 30 %
faster relative to Vajolet2 / Carp there than on Linux, roughly 20–25 Elo against Carp). Volker: we are looking for
large changes, not small ones, so this is accepted. qet gauntlet, 12 parallel, 256 MB hash, Syzygy for Qapla and
Vajolet2 as in the Studio tournament, random openings srand 113473, pgn appended, tmp/nullmove-test/ on the Studio.

## 2026-12-12 ~05:45 – 0.5.0-133 (SE margin 1 cp per ply) against the focus group on Linux (Volker)

Third depth dependent term next to LMR (132, Windows) and the null move margin (129, Studio): the singular extension
margin grows with 4 cp per ply (80 cp at depth 20), far more than the deep searches of other engines use, so the
deeper Qapla searches the less often it extends. Big step: 1 cp per ply in PV and non PV nodes. Volker stopped the
qcg tournament on Linux gracefully; qet starts once its last games are over (script waits for the engines). Same
settings as the Linux 5 min tournament: Lynx 1.7.0, Carp 2.0.0, Vajolet2 2.8, 200 games each, 5 min + 1.1 s, 32 MB
hash, 15 parallel, random openings srand 113474, pgn appended, test/log/focus-133/ on Linux. Binary built on Linux
with NATIVE=1 from tag 0.5.0-133. Compared with HCE 1.0 against the same three at 5 min + 1.1 s on Linux.

## 2026-12-12 ~06:40 – SPRT 130 done, 0.5.0-134 (HCE tuner run C) SPRT on the M4 (Volker)

SPRT 130 (tt fix as base, the old rule as challenger) ended with H0 after 10234 games, bounds −2/+3: the fix stays,
merged into release0.5, which is now the newest best version. As ordered on 2026-12-11 for the free M4 (confirmed by
Volker today): the values of HCE tuner run C (run-nnue02-scale, fitted with a free scale; the scale itself is not
ported) went into the C++ eval, 706 values in 12 files, branch lauf-c, tag 0.5.0-134. Parity with the Python port:
identical on 41632 + 390797 positions with the tuned values (and with the defaults before). EPD 111680990 (release0.5:
113104288). The new material values also reach the null move material condition (PAWN_VALUE_MG 80 → 90) and
TB_CURSED_BONUS (PAWN_VALUE_EG 95 → 119), both in the eval scale, left as they are. SPRT 134 against 130 (the binary of
release0.5's code), 19.5 s + 0.1 s as confirmed by Volker, 8 engines, bounds −2/+3, srand 113475.

## 2026-12-12 ~07:15 – Linux: 133 (SE margin) stopped, 0.5.0-135 (history bonus cap at depth 10) instead (Volker)

133 stood at −70 ±81 against HCE 1.0 after 73 games (−42 ±69 at the stop, 88 games): even the upper end stays far
below the +76 of the weakness, so the SE margin is not a large cause. Candidates considered for the next one: null
move verification (rejected by Volker, interacts with the null move margin test 129), hash size (excluded with
existing data, Volker: the Studio 10 min + 5 s tournament had 256 MB, relatively far more room than 32 MB at
5 min on Linux, and the weakness was larger there). Chosen: the history update at depth - the bonus 128·depth is
capped at depth 20 only (about 2400 against a gravity of 14000, an update of a deep search moves an entry up to 17 %);
big step: cap at depth 10. Branched from 1.0 (d42d971, before the tt fix merge) so it differs from the HCE 1.0
baseline in this one point, like 132 and 133. Linux, same settings as 133, srand 113476, test/log/focus-135/.
EPD for 135 still to do once a machine is free.

## 2026-12-12 ~07:40 – SPRT 134 continued with bounds 30/40 (Volker)

SPRT 134 (tuner run C against 130) stood at LLR 1.89 of ±2.94 with bounds −2/+3 after 506 games, a score of about
60 %. Volker: continue the same run with H0 30 / H1 40 instead, so that the decision also says something about the
size, before run D (trainer with fixed zero points) is built; D then has to win against C. The state file keeps the
games; bounds changed in it and on the command line. Model switched from normalized to logistic so that 30/40 are
the Elo Volker reasoned in (60 % ≈ +70). Resumed with the 506 games: LLR 2.75 at once.

## 2026-12-12 ~08:40 – 0.5.0-136 (HCE tuner run D) against 134 as a bugfix SPRT on the M4 (Volker)

Run D: train.py with one reference entry of every table whose constant shift is undetermined pinned at its default
(trainer commit c90b969), otherwise the command of run C; loss −25.2 % against the scaled defaults (C: −25.9 %). The
king attack artefact of C (index 0 at −50) is gone. Volker approved smoothing the remaining non-monotone entries
shown to him (knight/bishop/rook/queen mobility, connected pawn rank 6/7), each pooled to its rounded mean. Branch
lauf-d from release0.5, tag 0.5.0-136, 586 literals. Parity identical on 41632 + 390797 positions. EPD 110357002
(134: 111680990). As ordered, D is treated like a bugfix: D is the base, C (134) the gauntlet challenger, so D is
only rejected if C reaches H1. Bounds −2/+3 (the standard ini, normalized), maxgames 50000, 19.5 s + 0.1 s and 8
engines like SPRT 134, srand 113477.

## 2026-12-12 ~09:18 – SPRT 136 stopped, 0.5.0-137 against 134 instead (Volker)

Run D had weakened the endgame penalties of bishops and rooks with 0..3 squares (bishop −72/−36/−17/−8 → −41/−15/−6/2,
rook → −52/−15/−12/−3; queen and knight unchanged). Volker: restore them without an SPRT of their own - rare
positions, an effect too small to measure, important where they occur. 0.5.0-137 = 136 with the 052 values for these
eight entries. EPD 111564863 (136: 110357002). SPRT 136 stopped at 376 games (LLR −0.27), restarted as 137 against 134
with the same settings (D as base, C as gauntlet challenger, −2/+3, maxgames 50000, 19.5 s + 0.1 s, 8 engines),
srand 113478. Version log: 136 stopped, replaced by 137.

## 2026-12-12 ~12:00 – Studio: null move margin 129 continues past 400 games (Volker)

129 reached the planned 400 games at +39 ±39 (Carp +58 ±58, Vajolet2 +19 ±51; Studio, not directly comparable to the
Linux baseline). Volker: continue, it is the most promising candidate, so more games there are worth the most. The
tournament is set to 1000 rounds and keeps running unchanged; next look at 800 games (error about ±28, ~18:15).

## 2026-12-12 ~12:10 – HCE tuner run E: run D on positions without a pending tactic (Volker)

The positions with the largest relative deviation between D and the NNUE (|scale·HCE − NNUE| / max(1, |NNUE|/100),
one per game) were all a queen up for one side with the NNUE near 0; the three drawn games showed why: the next move
was a checking fork that won the queen back (Nc7+, Ne6+, Re7+). The dataset filter (side to move in check, move
played a capture) lets such positions through. Volker: drop every position whose HCE search value in the game (the
comment of the move played, depth 9) differs from the static HCE evaluation (default parameters) by more than 2
pawns - below a piece. Book positions without a search value stay. 625099 of 4415784 positions dropped, 3790685
kept (nnue02-gap200.npz). Run E = command of D (trainer c90b969, --fit-scale, 1000 steps) on that set. On the M4
beside SPRT 137 with nice and 2 threads (D took 13 minutes); both SPRT engines are slowed alike.

## 2026-12-12 ~13:30 – Windows idle after 132 (600 games), waiting for Volker

132 (LMR curve like Stockfish) ended at 600 games: +12 ±32 of the +76 (Lynx +3 ±54, Carp +44 ±59, Vajolet2 −11 ±53).
Next proposed at 12:56: 138 = reverse futility pruning like Stockfish (to depth 19 instead of 12, about 25 cp per ply
instead of 90·d + 84), not yet answered. A new search candidate is engine code Volker decides on. No independent run
found: continuing 132 cannot move a mean of +12 near +76; run E (tuner on positions without pending tactics) needs
its artefact review with Volker before a version exists. Cost: ~0.022 games/s of focus games per waiting hour.
EPD for 135 done on the M4 meanwhile: 109160898 (1.0: 113104288), different - the change is active.

## 2026-12-12 ~14:30 – Windows: 132 continues past 600 games (Volker)

132 (LMR curve like Stockfish) stood at +12 ±32 after 600 games - it can contribute or harm, the data cannot tell.
Volker: the weakness is likely a combination of several components, so the only logical decision is to keep it
running until we know. Same state file, rounds raised to 1000 (run-focus-132b.cmd, log appended). 0.5.0-138 (the
combination of 129, 132 and 135 on 1.0, branch combo-129-132-135) was created on a misread instruction and deleted
again, branch and tag, local and on GitHub (Volker: no combination before the single tests are done). The number
0.5.0-138 is free again.

## 2026-12-12 ~14:40 – Tournaments run on until there is a decision (Volker)

Volker: the 600 games per candidate were an arbitrary choice of mine and grossly wrong - the tournaments run on until
there is a decision. Linux 135: a waiting script (run-focus-135b.sh) continues the same state file with rounds=1000
as soon as the first run (rounds=100) ends, log appended. Windows 132 already continues with rounds=1000, Studio 129
was started with rounds=1000.

## 2026-12-12 ~15:10 – 129 (null move margin) counts as positive and goes into the final version (Volker)

The Studio run (5 min + 1 s, 12 engines, 256 MB hash, Syzygy, no draw adjudication - the settings of the Studio
10 min + 5 s tournament, not those of the Linux focus runs) has no own HCE 1.0 baseline. Expected HCE 1.0 result
there, Carp and Vajolet2 together, interpolated on a log time scale (time per game in Linux seconds, Studio = 1.8 ×
Linux) between Linux 5 min + 1.1 s plus the Studio speed advantage (−56 ±28 + 13 = −43 ±28, 366 s) and the Studio
10 min + 5 s anchor (−103 ±30, 1620 s): −66 ±21 at 648 s. 129 measured −22 ±22 (569 games), so it recovers +44 ±30
(with factor 1.48 instead of 1.8: +39 ±30). The interpolation adds an uncertainty of its own; Volker considers −66
conservative. Decision: 129 counts as positive and goes into the final combination, which is tested as a whole on
Linux.

## 2026-12-12 ~15:55 – Studio: 129 stopped, bug fix SPRT 0.5.0-138 started (Volker)

129 is decided (see above), further games on the Studio only refine a figure that is not needed. Volker: stop it and
use the Studio for the null move verification fix. 129 stopped after 656 games at round 168 (state file kept).
0.5.0-138 (branch nullmove-verify-next-move, on release0.5 5bce6c1): the verification no longer forbids null moves in
its whole subtree, only its own first move is a real one - the same behaviour as 0.5.0-092 before 094 (in the 094 bug
fix SPRT the old 092 got H1 after 30918 games; Volker now considers the subtree-wide ban the bug). EPD wmtest depth
18: release0.5 111680990 → 138 106622490 nodes. Bug fix SPRT at tournament depth: 138 base, release0.5 challenger
(gauntlet), 13.5+0.07, 12 engines, bounds −2/+3, maxgames 50000, opening seed 113491, tmp/nm-138/ on the Studio.
Decision criterion: the fix stays unless release0.5 gets H1.

## 2026-12-12 ~16:20 – Plan to the release 1.0 (Volker, may change with new results)

- The time stretch (1.0-time, 1.0-time2) is out: on the Studio it showed no advantage at long time controls either.
- 1.0-002, when the SPRTs on the Studio (138) and the M4 (137) are done or decided early: 1.0 plus the decided fixes,
  plus 135 (history cap depth 10), 132 (LMR depth curve) and 129 (null move margin 5/20/75) - none of the three
  finally decided, all three with a positive tendency. No new eval values. Open: which base (1.0 or release0.5 with
  tuner run C and the tt fix 130) and which SPRT-decided changes are meant.
- On Linux: first the 15-engine tournament at 20+0.1 against the previous version. If it is not clearly worse (about
  10-20 Elo), the same 15 engines at 5 min + 1 s; expected: the depth dependence at least partly reduced.
- 1.0-003: 1.0-002 plus the eval of tuner run D (if it wins SPRT 137), again the 20+0.1 tournament. This is the
  version to ship.
- Release checks of 1.0-003: runs cleanly on Windows, Linux and the Studio; three PGO builds; final tournaments with
  the usual opponents on Windows and Linux, a reduced one on the Studio (maybe a longer time control); a qet test run.
- Not to forget: with Nalimov tables available, a 5-piece position must show the Nalimov mate (at the root or in the
  search), not a search without a mate score. Check whether Nalimov tables were ever installed in the tests.

## 2026-12-12 ~22:40 – 1.0-003 and 1.0-004 built for Linux (Volker)

Volker starts them on Linux himself before the night, although no result is final yet.
- 1.0-003 (branch release1.0): the base the focus candidates were measured on (1.0 plus behaviour-neutral commits,
  d5fc08b) plus 135 (history cap depth 10), 132 (LMR depth curve), 129 (null move margin 5/20/75, active again) and
  the 138 null move verification fix. No eval change, no tt fix 130, no time stretch.
- 1.0-004 (branch release1.0-d): 1.0-003 plus the eval files of 0.5.0-137 (tuner run D, smoothed, endgame
  penalties 0..3 squares restored).
- EPD wmtest depth 18 on Linux: 1.0 113104288, 1.0-003 136489388, 1.0-004 130440297 nodes.
- Binaries: ~/chess/release05/versions/Qapla_HCE_1.0-003 and Qapla_HCE_1.0-004 on Linux.

## 2026-12-12 ~22:30 – Linux and Windows tonight (Volker)

The focus runs 135 (Linux, 1153 games, +10 ±28 recovered) and 132 (Windows, 1216 games, +16 ±28) stopped, state
files kept. Linux: Volker installs the pending software updates, reboots and then starts the tournaments with 1.0-003
and 1.0-004 himself. Windows belongs tonight to a parallel session that brings qet and the Qapla Chess GUI up to date
and runs all integration tests - no runs of mine there.

## 2026-12-12 ~22:50 – Night watch on the Linux 20+0.1 tournament (Volker)

Volker started the 15-engine tournament at 20+0.1 with 1.0-003 and 1.0-004 on Linux. Expectation against 1.0
(mine, asked by Volker): 1.0-003 about −3 (−10 … +5), 1.0-004 about +30 (+20 … +40). Reference available in the old
tournament: Qapla HCE 1.0-time (singe-core-05.qtour, 1000 games per opponent); tmp/long-tc/tour-check.py compares the
new games opponent by opponent with it. If a version plays clearly worse - at least 20 Elo below its expectation and
the upper end of its ± below the expectation - I start the analysis on my own: check the composition (diffs, values,
binaries), measure the single contributions on the Studio at tournament depth (once SPRT 138 is over, the Linux
tournament keeps running), and leave Volker a full analysis with a proposal for the morning.

## 2026-12-12 ~23:00 – M4 free tonight (Volker)

SPRT 137 stopped (D accepted by Volker, see the version log). My proposal, 1.0-003 against 1.0 at 19.5+0.1 on the M4
as a second measurement for the night watch, declined: the M4 stays free tonight.

## 2026-12-12 ~23:00 – SPRT 138 decided, Studio free

Bug fix SPRT 138: H0 for the old rule after 8899 games - the fix stays, merged into release0.5 (it is already in
1.0-003/004). The Studio is free; it stays reserved for the night watch analysis (Volker: use the Studio if the Linux
tournament shows a clear problem). No other run there - nothing is open that a run could answer before the tournament
results are in.

## 2026-12-13 ~01:30 – Release 1.0 HCE test set on Windows, tournament with the PGO build (Volker)

Volker: the HCE test set of the Linux tournament also on Windows, laid out like the release 2 set
(C:\chess\release10\{engines,versions,tournaments}, book8ply.raw, tour.bat), and the same tournament there (20+0.1,
Hash 32, gauntlet, games=100, rounds=10, repeat=2, book8ply random srand=815, no adjudication, 15 parallel) with only
the strongest version, 1.0-004, as the PGO build that reports itself as "Qapla HCE 1.0" - the version to ship if all
tests pass. Start once the GUI integration test of the parallel session is over.
- Opponents: Windows binaries from the official GitHub releases of the same versions (Counter 3.8 = CounterGo
  v1.38.0; x86-64-v3/AVX2 variants where there is a choice: Simbelmyne v3, Avalanche haswell, Nalwald modern,
  Tcheran v3, Viridithas avx2, Minic skylake, Amoeba x64), Lynx/Carp/Vajolet2 from C:\chess\focus, Qapla 0.4.0 the
  shipped Windows build (C:\chess\delivery). All answer uci with the expected name.
- Qapla: make ReleasePGO on tag 1.0-004 in c:\development\qapla2 (QAPLA_RELEASE 1.0), id "Qapla HCE 1.0", EPD wmtest
  depth 18 130440297 - identical to 1.0-004 on Linux. C:\chess\release10\versions\qapla-hce-1.0.exe.
- tmp/release10-engines/wait-and-start.sh waits for three quiet checks 5 minutes apart, then starts tour.bat once.
- 01:57: tournament started by hand - the waiting script compared the Windows answer with its trailing carriage
  return and never counted a quiet check; Windows had been quiet since 01:42. Running: 15 games in parallel, 20.0+0.10.

## 2026-12-13 ~05:00 – Studio: the 10+5 tournament continues with the PGO build instead of 1.0-time2 (Volker)

PGO build of 1.0-004 for macOS: make ReleasePGO on tag 1.0-004 on the M4 (PROFDATA = xcrun llvm-profdata), id
"Qapla HCE 1.0", EPD 130440297 (identical to 1.0-004), new-versions/Qapla-HCE-1.0-pgo-mac on the M4 and the Studio.
The Studio 10+5 tournament (test/tour-10m+5s.qtour: Qapla HCE 1.0 and 1.0-time2 against Vajolet2, Carp, Viridithas)
copied to test/tour-10m+5s-pgo.qtour without 1.0-time2 and its 72 rounds, with "Qapla HCE 1.0 PGO" added; the
original file and a save of the GUI state (tour-10m+5s-gui-2026-12-13.qtour, both 733/720 games) are kept. Loaded
and started in the Studio GUI (started with --remote-control), concurrency 12; the PGO build plays first until it
has as many games as 1.0.
