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

## 2026-12-13 19:30 – SPRT 1.0-007 on the M4 started while the variant question is open

The SPRT of 1.0-006 ended at 19:04 (H1 for 1.0-004), the M4 was idle. Volker's order of ~18:45 is: store a searched
0 normally, let the TT cutoff react to it, store nothing only at the position of the draw by rule itself. Known: the
EPD success rate falls 42 % → 34 % with the cutoff on 0 (129411784 nodes without, 133394104 with); my explanation is
that the 0 of a node can depend on a repetition above it in the path. Unknown: whether that costs strength in games -
the EPD success rate does not decide, an SPRT does. I asked Volker whether to keep the cutoff exception; no answer yet.
Decision: test his order as given (1.0-007) instead of leaving the M4 idle - its result is needed whichever way he
decides, and if he chooses the variant without the cutoff on 0 the run is stopped and that one started.

## 2026-12-13 21:35 – M4 after the 1.0-007 SPRT: the same pair at tournament depth

1.0-007 got H0 for 1.0-004 at 3.2+0.01 (8501 games) - the fix stays. Its change works through the TT (a searched 0
is stored and cuts off), and what the TT holds depends on how deep the search goes; CLAUDE.md wants such changes
tested at tournament depth, which was skipped. The only other candidate for the M4, the TT draft (first root move
only as PV plus the replacement rule), waits for Volker's OK on its constants. Decision: SPRT 1.0-004 (challenger)
against 1.0-007 at the M4 tournament depth 19.5+0.1, 8 engines, srand 62287, maxgames 50000. Stopped at once when
Volker releases the TT draft.

## 2026-12-13 22:00 – SPRT 1.0-008 (TT draft) on the Studio at the depth of the Linux 5 min + 1 s tournament

Volker: the TT draft as an ordinary SPRT challenger, not as a bug fix, on the Studio with times matching the Linux
5 min + 1 s tournament. 1.0-008 = 1.0-007 + first root move only as pv at every depth + same position replacement
(exact over non exact, else depth + 2 for pv entries, slack 2). EPD 133394104 → 138479314, different.
Time: 340 s per side on Linux x 0.675 (Studio 12 engines against Linux 15, CLAUDE.md table) = 229.5 s
= 202.3 + 40 x 0.68. Hash 32 MB as in the Linux tournament, 12 games in parallel, srand 90431.
Bounds 0/+10 instead of the ini's -2/+3: at ~0.026 games/s the narrow bounds need days; the question is whether this
removes a large part of the long time weakness, which is a large effect. The M4 keeps its 1.0-007 depth SPRT, the
TT draft no longer needs it.

## 2026-12-14 ~09:30 – Studio idle after the repeated tt analysis

Volker stopped SPRT 1.0-008 and asked for the analysis behind A-D to be repeated from scratch. Repeated on the Studio
with Stockfish as an additional reference: Qapla's tt reuse after the expected reply is at least as good as
Stockfish's (48 positions, 32 MB: warm/cold 66 % at D−2, 89 % at D, against 85 % / 93 %); the gap to Viridithas comes
from its cutoffs in PV nodes (skill long-tc-weakness, correction 2026-12-14). Known: the premise of A-D is gone.
Unknown: which direction Volker wants next - the move-error analysis with Stockfish was called the wrong thing, and
any other run on the Studio would be my choice of a new question. Waiting costs about 12 engine hours per hour;
the Studio waits for his answer.

## 2026-12-14 ~21:30 – M4 and Studio idle until the Qapla tree counters can be built

Volker approved tree counters (nodes per ply and remaining depth, node type outcomes, first move cutoffs) in Qapla and
Stockfish, measured on the Studio bench. Stockfish is done (100 games, evaluated with tmp/long-tc/estat/tree.py).
Known: the Qapla counters belong on diag/state-recorder-007; the only working copy is clean on release1.0-d, held by
session qapla-86 (idle since 19:27, asked by message). Unknown: whether Volker accepts a git archive export into tmp/
as a second build place (CLAUDE.md: one working copy, one build directory) or wants the branch switched. No other run
answers the open question: more Stockfish games would not change the comparison, Qapla runs without the counters
repeat earlier bench runs. Waiting costs about 12 engine hours per hour on the Studio and 8 on the M4.
21:55: qapla-86 released the working copy. Counters built on the diag branch (05fd500), the working copy is back on
release1.0-d; the Qapla run (100 games, same seed as the Stockfish run) started on the Studio at 21:58.

## 2026-12-14 ~22:45 – Studio and M4 idle after the tree comparison

The tree counters are measured in both engines (skill long-tc-weakness, 2026-12-14 evening). The result reversed the
first reading: with the same node type rule Stockfish has more broken predictions and still explodes less often.
The next measurement (nodes a cut node spends after a failed first move) depends on that result, so it waits for
Volker (no chain behind a measurement). No other run is useful without his direction: more bench games with the
same counters would only narrow figures that are already far apart. Cost: about 12 engine hours per hour on the
Studio, 8 on the M4; the next run takes 10 minutes once he answers.

## 2026-12-15 ~03:00 – Studio and M4 stay idle: the explosion question is answered, the next direction is Volker's

Volker asked whether the explosion rate was measured absolutely or relatively. Against each engine's own median
growth per iteration, Qapla and Stockfish explode equally often (skill long-tc-weakness, correction 2026-12-15);
Qapla's ordinary step is larger (median 1.45 against 1.18). The withdrawn cost measurement built on the opposite.
Unknown: which question follows - every run now would be my choice of a new direction for the long time control
work. Cost: about 12 engine hours per hour on the Studio, 8 on the M4.

## 2026-12-15 ~10:00 – SPRT 1.0-009 (correction history fix) on the Studio at tournament depth

Volker: test the fix on the Studio. The correction history learns with a step that grows with the depth of the node
(CorrectionTable::update), so the change depends on the search depth indirectly: tournament depth, Studio 13.5+0.07,
12 games in parallel (CLAUDE.md table). Bug fix rule: the old version 1.0-008-22-g9316172 (release1.0 before the fix)
is the challenger against the fix, bounds −2/+3, maxgames 50000, srand 27193 (new). EPD wmtest depth 18 identical
(133394104 both), the set has no position where the fix acts; active in KRKR 4k3/7r/8/8/8/8/R7/4K3 w (depth 5: +55
before, 1 after).

## 2026-12-15 ~19:55 – M4: edge counts at four times the bench time control while topic 1 of the new list waits

Open: whether step 1 of the new topic 1 (reduction of moves 2 to 8 per node type) starts - Volker's answer. Idle
since 17:45. A run that does not depend on it: the LMR and move count pruning view by move number and node type was
measured only at 9.7+0.04; the long time control weakness is about larger depth. Repeating it at 38.8+0.16 (four
times, about two plies deeper) shows whether the gap of moves 2 to 8 stays, grows or closes with depth - needed for
the topic whatever is decided. Known: both diag builds count identically (Qapla 934854b, Stockfish sf-mcp-patch).
Unknown: the result. Cost: about 25 minutes per engine, 6 games in parallel on the M4.

## 2026-12-15 ~21:00 – M4 stays idle: step 1 of the new topic 1 is Volker's answer

The edge counts at four times the bench time control are done (skill long-tc-weakness, 797fa6e): the gap of moves 2
to 8 holds and widens with depth. Open: whether step 1 of topic 1 (reduction of moves 2 to 8 per node type) starts -
it changes the engine, so it waits for Volker (no start while a question is open). Checked for a run that does not
depend on it: the depth question is answered; the baseline for step 1 (node counts of release1.1 on the fixed
wmtest positions up to depth 19) already exists from the lmrMinQuiet experiment; the two offered views (conditional
move count pruning, capture reduction) are small topics (4 of the list) and also unanswered. Cost: about 8 engine
hours per hour on the M4; step 1 can start minutes after the answer.

## 2026-12-16 ~06:30 – M4 idle until the MCP CLOP on the Studio ends (~14:00)

qapla-86's multi-thread SPRT on the M4 was stopped by Volker; the M4 is free. The next run of the release 1.1 work
is the SPRT of the CLOP values of the move count pruning spline against 63d4c9b - it needs the CLOP result. The only
run that does not need it, an SPRT of the separation with its start values (3bad5d8 against 63d4c9b), has been
offered to Volker since 22:55 and is unanswered; it is not part of the procedure (a reformulation that cannot
reproduce the old values starts tuning from fitted defaults), so it is not started without his answer. Cost: about 8
engine hours per hour on the M4 for about 7.5 hours.

## 2026-12-16 ~16:40 – Studio and M4 idle after the H0 of 1.1-001

1.1-001 (move count pruning separated from LMR, CLOP values) got H0 against 63d4c9b and is reverted. Open: what the
loss comes from - the separation itself (fitted start values plus the lower bound 1 of the reduced depth) or the CLOP
values. Proposed to Volker: SPRT of the start values (3bad5d8) on the Studio and of the lower bound alone on the M4,
each against 63d4c9b. The next step of the topic he directs (separate, then tune) is his to choose after an H0; any
other run would be my choice of a new direction. Cost: about 12 engine hours per hour on the Studio, 8 on the M4.

## 2026-12-18 02:25 — M4 idle until Volker sets the next step of the branching analysis

- Known: the per step tables (game positions and WM test, target / base / c53, with and without tt cutoffs, to
  depth 35) are complete except the base without tt cutoffs, which runs on the Studio (done about 05:00). Volker
  asked on 17.12. to decide together what is measured next ("Du weißt doch gar nicht, was wir jetzt sinnvoll laufen
  lassen sollten") and stopped a run I had started on my own.
- Unknown: which measurement follows the tables; only Volker can set it.
- Not useful without the answer: a third position set (both sets already agree), variant runs (stopped by Volker),
  splitting the Studio run (finishes at the same time).
- Cost: about 3 hours of M4 time overnight.

## 2026-12-18 17:17 — Studio and M4 idle until Volker reviews the tt replacement draft

- Known: both cheap runs Volker asked for are done (c53 4 MB old rule against depth rule: depth rule 0.71 of the
  nodes; target early exits after a hit counted). The next job he set is a test version with a new replacement
  strategy; the draft `plan/release-1.1-tt-replacement.md` waits for his review (rule: draft -> Volker -> code).
- Unknown: whether the draft holds (quiescence entries, weight, bucket variants A/B/C), which branch the code goes
  to, the hash size of the tournaments.
- Not useful without the answer: every variant run needs the new code; runs of the base were ruled out by Volker
  ("warum immer noch die Basis nutzen?"); repeating c53 measurements adds nothing.
- Cost: about 12 engine hours per hour on the Studio, 8 on the M4.

## 2026-12-19 18:20 — M4 idle until the SPRT of 1.1-004 decides

- Known: every measurable knob of the tt replacement is measured (layout, weights, age, quiescence entries, bucket
  size, all loads from 512 MB to 4 MB); C (1.1-004) uses fewer nodes than B at every overloaded load and as many at
  512 MB. The SPRT 1.1-004 against 1.1-003 at 13.5+0.07 runs on the Studio (LLR about −0.5 after 10400 games), the
  long SPRT of 1.1-003 on Linux.
- Unknown: whether C's smaller tree turns into strength; the next tt step depends on that.
- Not useful meanwhile: more weight variants (none had an effect), a second SPRT of 1.1-004 on the M4 at the same
  depth (duplicates the Studio), a long time control SPRT on the M4 (about 1000 games a day, cannot decide).
- Cost: about 8 engine hours per hour on the M4 until the Studio SPRT ends (at the latest 20.12. 01:35).

## 2026-12-20 02:50 — Linux and Studio idle until Volker sets the next topic of release 1.1

- Known: the tt topic is closed with 1.1-003 (H1 at 3.2+0.01, 13.5+0.07 and 3 min + 1.5 s); 1.1-004 reverted. Every
  replacement knob is measured; the M4 measures whether C costs time per node (explains 1.1-004 only).
- Unknown: the next topic of release 1.1 - the branching work (narrower tree, c53's options) or something else;
  Volker sets the topics.
- Not useful without the answer: more tt variants (none showed an effect), repeating SPRTs of decided versions.
- Cost: about 30 engine hours per hour on Linux and 12 on the Studio overnight.

## 2026-12-25 00:05 — night programme: SPRTs on Linux, Studio and Mac mini, chosen by me

- Order (Volker): use the night without asking, keep all three machines on SPRTs, look for a better version, write
  everything down with the score of every SPRT.
- Known: 1.1-015 (reverse futility 30 per ply + 20, up to depth 17) and 1.1-016 (015 plus eval-only tt entries) both run
  below 47 % after 740 to 840 games. Volker's hint: reverse futility and null move act on the same idea; the null move
  additionally lets the opponent answer, so the margins of the two must differ clearly. In 1.1-015 the reverse futility
  margin was below the null move margin at depth 1 (50 against 70 cp) and 15 cp above it at depth 2.
- Unknown: whether the loss of 015 comes from the small margins at low depth, from the deep part, or from cutting nodes
  that once were on the PV (the target does not cut those).
- Decision: three separate tests against 1.1-008 with the eval fix, one per possible cause: 1.1-017 (margin = null move
  margin + 100 + 50 per ply), 1.1-018 (tuned margin kept up to depth 4, flat above), 1.1-019 (no cut with the tt pv bit).
  015 and 016 run on until they are decided. No CLOP: a night holds one or two, and none can say which cause it is.
- Every next run is chosen when a machine gets free, with the results in by then.

## 2026-12-25 01:47 — Studio: 1.1-020 after the H0 of 1.1-017

- Known: 1.1-017 H0 (47.13 %); 1.1-019 at +1.01 after 1951 games; 1.1-018, which keeps the tuned margin at low depth, near
  50 %. Ready: 020 (move loop futility on the reduced depth), 021 (null move two plies shallower), 022 (inherited pv bit).
- Unknown: whether 019 wins. 022 acts on the same bit, so it is decided after 019.
- Decision: 020. It was only measured in nodes (c26, c56), never in games. 021 stands against a CLOP value (0.5.0-089) and
  comes later.

## 2026-12-25 02:47 — Mac mini: 1.1-018 stopped undecided, 1.1-021 started

- Known: 1.1-018 at LLR 0.23 after 3227 games, no direction for two hours; 1.1-019 0.52 after 3507, 1.1-020 0.40 after 1298.
- Decision: 018 would hold the machine for the rest of the night without an answer. 021 (null move two plies shallower) is
  a large step and answers quickly. Against it stands the CLOP value of 0.5.0-089, tuned before the node type fix and the
  repaired verification.

## 2026-12-25 03:47 — Linux: 1.1-019 stopped undecided, the combination 1.1-023 started

- Known: 019 at LLR 0.42 after 5060 games, 018 50.20 % after 3227, 020 0.69 after 2628; none decides alone.
- Decision: 023 = 018 + 019 + 020. They belong together: prune deeper, but protect nodes that once were on the PV. If each
  is worth a little, the sum decides sooner than any of them. The run answers only "the package, yes or no"; which part
  carries it stays open.

## 2026-12-25 05:17 — Mac mini: 1.1-021 stopped undecided, 1.1-022 started

- Known: 021 at LLR 0.35 after 3455 games without a direction; 023 on Linux at 1.54 after 2253, 020 on the Studio at 1.23
  after 4607. Both are near enough to a decision to keep them.
- Decision: 022 (inherited tt pv bit). It changes the reduction in many nodes, its effect is unknown in either direction,
  and it does not depend on the result of 023.

## 2026-12-25 06:17 — Studio: 1.1-020 stopped undecided, 1.1-024 started

- Known: 020 at 0.69 after 5981 games and falling; it is part of 023, which stands at 1.91 after 3790 games.
- Decision: 024 tests Volker's hint alone. The tuned margin of 1.1-008 stays, but never less than 100 cp above the margin
  the null move needs. Only the low depths change, above all when improving (depth 1: 52 against 50 cp today). 1.1-017
  mixed this with a flatter deep part, so its H0 does not answer the question.

## 2026-12-25 07:47 — 1.1-023 is the best version, three runs against it

- Known: 023 H1 (6065 games). 021 and 022 undecided against 008, 024 H0.
- Decision: every run now plays against 023. 022 against 008 is stopped. 025 repeats the shallower null move on the new base
  (50.29 % on the old one), 026 and 027 go one step further in the two directions of 023: a flatter deep margin and the move
  loop futility to a larger reduced depth. The low part of the reverse futility margin is left alone, both directions lost.

## 2026-12-25 08:28 — CLOP of the reverse futility margin on all three machines

- Order (Volker): margin as a monotone spline with three points, improving with a fixed and a depth dependent share, plus
  the correction value and "no tt hit", all in one CLOP; the three SPRTs against 1.1-023 stopped.
- Known: branch `rfp-spline`; with the old formula in the new code the node count is that of 1.1-023 (95100350), with the
  spline 102481378, with the UCI options on the same. Every one of the seven values changes the search.
- Decision: the same CLOP on Linux, Studio and Mac mini with different seeds (38917, 64403, 90217), 5000 samples each at
  tournament depth. Three independent estimates show which values are really determined. Ranges: depth 0 0..168, depth 4
  264..624, depth 17 664..1264, improving 0..244, improving per ply −15..35, no tt hit per ply −20..40, correction
  −256..1280 (of 1024). A factor instead of a divisor for the correction: a divisor cannot be switched off.

## 2026-12-25 23:15 — Mac mini idle after its CLOP until Volker has decided how to go on

- Known: the CLOP of the Mac mini ended at 22:50 with 5000 samples: rfpDepth0 66, rfpDepth4 465, rfpDepth17 983,
  rfpImproving 86, rfpImprovingDepth 9.1, rfpNoTTHitDepth 6.6, rfpCorrection 539. Linux and Studio are at sample ~4900.
- Order (Volker, 25.12. ~11:20): let the CLOPs run to the end, then first think about how to go on, no averaging of the sets.
- Decision: no run is started on the Mac mini. The open question, only Volker can answer it: which SPRTs follow, the
  proposal is each set as a whole against 1.1-023. The runs 1.1-025 to 1.1-027 were stopped by Volker and stay stopped.
  Cost: about 1390 games per hour on this machine.

## 2026-12-25 23:37 — the three CLOP sets of the reverse futility margin, each as a whole against 1.1-023

- Order (Volker): play the three SPRTs at once. The CLOPs of Linux (23:29) and the Studio (23:31) had ended by then.
- Known (final values, rounded): rfpDepth0 / 4 / 17 / improving / improving per ply / no tt hit per ply / correction
  Linux 87 / 434 / 1001 / 136 / 2 / 1 / 418, Studio 64 / 474 / 923 / 133 / 15 / −1 / 349,
  Mac mini 66 / 465 / 983 / 86 / 9 / 7 / 539. No value adjusted by hand, no mean of the sets: they may be separate optima.
- Decision: 1.1-028 (set of Linux), 1.1-029 (Studio), 1.1-030 (Mac mini), each on the machine that found it, because the
  values were tuned at the depth played there. Tournament depth, the Studio now at 11.6+0.06; new opening seeds 71843,
  26519, 48067. EPD 96057027, 101525347, 105278608 (1.1-023: 95100350).

## 2026-12-25 23:45 — order for the night until 07:00 (Volker)

- When an SPRT ends before 07:00, a new one starts on that machine at once. Which one is decided then, with the results at
  hand, not in advance.

## 2026-12-26 05:40 — Mac mini: 1.1-031 after the H0 of 1.1-030

- Known: 030 (set of the Mac mini) H0 after 8381 games, 49.28 %. 028 (Linux) at LLR −2.05 after 9229 games, 49.56 %;
  029 (Studio) at 1.10 after 9261 games, 50.30 %. What the margin loses when improving, at depth 4 and 10 (1.1-023: 122 and
  122): Studio 193 and 283, Linux 144 and 156, Mac mini 122 and 176. The only set above 50 % is the one that lowers it most.
- Not known: whether that share is what separates the Studio set, the sets differ in other values too.
- Bias checked: another whole set or the Studio set again would be the obvious next run, but shows only once more whether the
  set is good, not why.
- Decision: 1.1-031 = 1.1-023 with one change, 10 per ply more off the margin when improving. It is Volker's question
  "improving per ply 0 against 10", against the best version, so an H1 can be taken over as it is. rfpImproving stays at 122:
  with the total held at a middle depth (82 + 10 per ply) it would nearly be the improving part of the Mac mini set, which
  lost. So the run does not separate "depends on the depth" from "more when improving".

## 2026-12-26 07:28 — Linux idle after the H0 of 1.1-028 until Volker has decided

- Known: 028 (set of Linux) H0 after 12045 games, 49.51 %. 029 (Studio) at LLR 0.35 after 12092 games, 031 at 0.71 after 2523.
- Order (Volker): the order to start runs unasked ended at 07:00. The next run was proposed to him at 07:15: the set of the
  Studio with rfpCorrection 0 instead of 349, against 1.1-023.
- Decision: nothing is started, only Volker can release the next run. Cost: about 1540 games per hour.

## 2026-12-26 12:31 — 1.1-031 H1, not merged before Volker has decided; Mac mini idle

- Known: 031 H1 after 9502 games, 50.71 %. It is one of about a dozen versions around the reverse futility margin, which
  play about equally well; Volker pointed out on 26.12. that among many equal versions one wins by chance.
- Decision: the rule "H1 is merged at once" is suspended for this one until Volker says whether a confirmation comes first.
  Proposed: 031 against 1.1-023 again, new seed, on the Mac mini and the Studio. Nothing is started without him.

## 2026-12-26 12:35 — Studio idle after 1.1-029

- Known: 029 undecided after 20000 games, 50.09 %. With it all three CLOP sets are through: two H0, one undecided.
- Decision: the spline with the correction value and "no tt hit" is not taken over. Studio and Mac mini wait for Volker's
  answer on the confirmation of 1.1-031.

## 2026-12-26 15:30 — 1.1-031 plays its confirmation runs on the Mac mini and the Studio (approved by Volker)

- Known: 031 H1 after 9502 games, 50.71 %, one of about a dozen similar versions around the reverse futility margin.
- Decision: two separate SPRTs of 031 against 1.1-023 with new opening seeds, Mac mini 58213 and Studio 36947, own state
  files, tournament depth of the machine, bounds −2/+3, 20000 games. The games of the first run are not counted in, it was
  selected because it won.
- What the results mean for the merge is decided when they are in.

## 2026-12-26 18:15 — Linux idle after the tournament of 1.1-023

- Known: tournament finished at 18:00, 14000 games at 30+0.15, 40.7 %. Mean over the 13 foreign opponents 39.7 %, HCE 1.0 at
  the same time control 37.6 %; head to head against 1.0 54.2 %.
- Volker: the tournament is the closing run of the margin series, no SPRT against 1.1-008 any more; one confirmation of an H1
  is enough, so a third machine on 1.1-031 brings nothing.
- Decision: Linux waits. No tested idea is ready, and nothing is started without Volker. The next step proposed to him is the
  evaluation of LMR and move count pruning for the moves 2 to 8 from existing measurements. Cost: about 1540 games per hour.

## 2026-12-26 21:55 — what the confirmation runs mean for 1.1-031 (Volker)

- Studio H1 and Mac mini undecided: 1.1-031 is taken over into release1.1.
- Mac mini H0: not taken over before it has been discussed with Volker again.
- Not covered by his answer, so reported and asked: the Studio ends without H1 while the Mac mini does not end with H0.
- State: Studio 9750 games, 50.38 %, LLR 1.50; Mac mini 8795 games, 49.77 %, LLR −1.13.

## 2026-12-26 22:45 — Linux: CLOP of the history term of the late move reduction (ordered by Volker)

- Base: 1.1-023 with the move count pruning on values of its own (node-identical). Branch `lmr-history-term`: the reduction
  adds (shift - history) / divisor; the history is the weighted mean of the butterfly and both continuation histories, as in
  the move ordering. One shift each for cut, all and PV nodes, tt pv nodes use the shift of cut or all, one common divisor.
  The divisor of the node type is applied afterwards, so the term counts about 0.4 times as much in PV nodes. A quiet move is
  no longer reduced into the quiescence search.
- Known: 1.1-011 (more reduction of the early moves alone) H0, 0.5.0-044 (common history alone, not tuned) H0. Not known:
  whether both together pay, which is the reason for the run.
- Values: shift cut -6000..22000, all -8000..16000, PV -16000..4000, divisor 300..1700; opponent is the same binary with
  shift 0 and divisor 1260 (today's strength). EPD wmtest depth 18 at these defaults 109454418 (1.1-023: 95100350), flag on
  or off identical; without the floor above the quiescence 100809428.
- Tournament depth, because the history depends on the size of the search: 30 engines, 29+0.15, 5000 samples, srand and
  seed 40823, about 13 hours.
- Before the SPRT against 1.1-023 the values are checked: the shift of PV nodes must not exceed the one of cut and all
  nodes, otherwise PV moves could be reduced more than the same moves elsewhere.

## 2026-12-26 23:04 — Linux: the CLOP of the history term restarted with 12 open samples (approved by Volker)

- Known: with 8 open samples of 4 games each Linux was loaded with 75 to 90 % only, the last games of a sample leave slots
  empty. The first run was ended after 175 samples (still random warmup), about 310 samples per hour.
- Decision: the same run with `activepairs=12`, everything else unchanged (same binary, ranges, srand and seed 40823).
  Measured after the restart: load 93 %. Log directory `test/log/clop-lmr-history-12/`.

## 2026-12-27 03:16 — 1.1-031 dropped, Studio plays the CLOP of the history term a second time (ordered by Volker)

- Known: both confirmation runs of 1.1-031 far from H1 near their game limit, Studio 18220 games, LLR 0.41, Mac mini 16451
  games, LLR -1.77.
- Decision: 1.1-031 is not taken over. The run on the Studio is ended, the one on the Mac mini goes on, nothing else is
  ordered for that machine.
- Studio: the same CLOP as on Linux as a second, independent run, to see how far two runs of one question differ. Same source
  (90e292f), ranges, 5000 samples and start values; srand and seed 67291 of its own; 12 engines, 11.6+0.06, which is the same
  depth as 29+0.15 on Linux; `activepairs=5`, the same ratio to the engines as 12 on Linux. EPD wmtest depth 18: 109454418,
  as on Linux. Log directory `test/log/clop-lmr-history-studio/`.

## 2026-12-27 05:52 — Mac mini idle after the confirmation run of 1.1-031

- Known: the run ended undecided after 20000 games, LLR -2.73. 1.1-031 was already dropped, so nothing depends on it.
- Decision: the Mac mini waits. The most useful run is a third independent run of the CLOP of the history term; it has been
  proposed to Volker and not been answered yet, and nothing is started without him. Cost: about 1390 games per hour.

## 2026-12-27 07:00 — Mac mini: third CLOP of the history term, divisor fixed, equal ranges (ordered by Volker)

- Known: Linux (2975 samples) and Studio (1375 samples) both have the shift of PV clearly below cut and all, but differ in
  the order of cut and all. Their ranges are not symmetric, and without a signal an estimate ends near the middle of its range.
- Decision: divisor fixed at 1200, only the three shifts are tuned, all with the range -10000..10000. Without a signal all
  three would end near 0, so a difference between them does not come from the ranges.
- Same source (90e292f), start values 0, 5000 samples; srand and seed 81953; 10 engines, 11.2+0.05, `activepairs=4`. The
  opponent plays with divisor 1200 as well. EPD wmtest depth 18: 112539042, with divisor 1260 109454418 as on the other two.
  Log directory `test/log/clop-lmr-history-mini/`.

## 2026-12-27 12:15 — Linux: SPRT of 1.1-032, the values of the CLOP of the history term

- Known: the CLOP on Linux ended after 5000 samples: shift cut 1671 (relevant), all 4048 (relevant), PV -4248 (likely
  relevant), divisor 1377 (relevant). The runs on the Studio and the Mac mini still go on and are not needed for this step:
  a set is tested as a whole, not mixed with the ones of other runs.
- Checked against the idea: the shift of PV is below cut and all, and over depth 1-30, moves 2-40, improving or not and the
  whole range of the history no move is reduced more in a PV node than in a cut, all or tt pv node.
- Decision: 1.1-032 = these values, only rounded (1670, 4050, -4250, 1380), release1.1 merged in before. SPRT against 1.1-023,
  the best version, 30 engines, 29+0.15, bounds -2/+3, 20000 games, srand 60427. Tournament depth, because the history
  depends on the size of the search. EPD wmtest depth 18: 84484782 (1.1-023: 95100350).

## 2026-12-27 15:20 — Linux idle after the H0 of 1.1-032

- Known: H0 after 4813 games. The CLOP compared the values with shift 0 and divisor 1260 in the same code only; whether that
  code at its starting values is as strong as 1.1-023 is not known. The CLOPs on the Studio (until about 16:20) and the Mac
  mini (until about 21:35) tune the same code and share this gap.
- Decision: nothing new is started without Volker. Proposed: the starting form (shift 0, divisor 1260, floor) against 1.1-023,
  because it tells whether the code or the tuned values lose. Cost of waiting: about 1540 games per hour.

## 2026-12-27 16:18 — Studio: SPRT of 1.1-033, the values of its CLOP of the history term

- Known: the CLOP on the Studio ended after 5000 samples: shift cut 2369 (99 %), all 2852 (99 %), PV -3885 (88 %), divisor
  1004 (99 %). The set of Linux (1.1-032: 1670, 4050, -4250, 1380) got H0 after 4813 games. The two sets agree in direction,
  the main difference is the divisor. The starting form of the code has not been measured against 1.1-023.
- Checked as for 1.1-032: the shift of PV is below cut and all, no move is reduced more in a PV node than elsewhere.
- Decision: 1.1-033 = these values, only rounded (2370, 2850, -3890, 1000), same code as 1.1-032. SPRT against 1.1-023 on the
  Studio, the run that belongs to the CLOP. 12 engines, 11.6+0.06, bounds -2/+3, 20000 games, srand 74819.
  EPD wmtest depth 18: 89552333 (1.1-023: 95100350).

## 2026-12-27 20:05 — Linux and Mac mini: CLOPs of an own reduction for cut nodes

- Order (Volker): cut nodes get a reduction of their own without the exceptions (first moves, good and losing captures,
  checks), PV and all nodes stay as they are. Two parameters, history shift and divisor, with middle values that give the cut
  behaviour of the reference. Both variants at once: moves may go straight into the quiescence (Linux, branch lmr-cut-nodes),
  or a search of depth 0 remains (Mac mini, branch lmr-cut-nodes-floor). The third CLOP of the old term on the Mac mini was
  ended for it at 4450 of 5000 samples (cut 464, all 3714, PV 2647).
- Measured before (100 positions, depth 18, level 4 and up, weighted by the moves of the reference), mean reduction in plies at
  shift 10000 and divisor 500, reference in brackets: quiet 8.3 (8.5), captures 6.2 (7.4), checks 7.5 (8.0); tt pv 4.9 (4.4),
  3.6 (3.4), 4.6 (3.8). The curve over the moves is steeper: move 2 about 4.8 (6.2), from move 11 on 11 to 13 (10 to 11).
- Also measured: the nodes of wmtest depth 18 are 233303561 (straight) and 227534369 (floor) against 95100350 of 1.1-023.
  Whether that costs strength is not known.
- Not changed: futility and SEE pruning read the common reduction; tt pv cut nodes keep their divisor 432. Captures have no
  history and count as 0.
- Decision: ranges around the middle values, shift -4000..24000, divisor 200..800, 5000 samples, tournament depth (the history
  depends on it). Opponent 1.1-023 instead of the same code at its defaults, because the defaults are not known to be as
  strong as 1.1-023. Linux 30 engines, 29+0.15, seed 90417; Mac mini 10 engines, 11.2+0.05, seed 35729.

## 2026-12-27 20:52 — Studio: 1.1-033 ended, SPRT of 1.1-034, the cut node reduction at its middle values

- Order (Volker): end the SPRT of 1.1-033 and play the new code with the middle values. The new code needs many more nodes for
  the same depth; if it loses quickly, the idea is probably wrong and the run can be ended.
- State of 1.1-033 at its end: 7052 games, 1458/4110/1483, LLR -0.71, no result.
- Decision: 1.1-034 = branch lmr-cut-nodes-floor, shift 10000, divisor 500. The variant in which a search of depth 0 remains,
  because the reference has this lower bound too and the middle values are taken from it. Against 1.1-023, 12 engines,
  11.6+0.06, bounds -2/+3, 20000 games, srand 52963. EPD wmtest depth 18: 227534369 (1.1-023: 95100350).

## 2026-12-27 21:32 — Studio idle after the H0 of 1.1-034

- Known: H0 after 1008 games. Both CLOPs move the shift down from the middle value. Not known: which of the removed exceptions
  (early moves, good captures, losing captures, checks) or the history term itself makes the tree larger.
- Decision: no new run without Volker, whose answer decides whether the way is continued at all. Proposed: count the nodes on
  the Studio with each exception put back on its own, a matter of minutes. Cost of waiting: about 1500 games per hour.

## 2026-12-28 00:05 — Which removed exception makes the tree larger (node count on the Studio, order of Volker)

- Nodes relative to 1.1-023, geometric mean over the 100 positions of wmtest, 95 % interval, 1.1-034 (shift 10000, divisor 500):

| variant | depth 14 | depth 18 | depth 21 |
|---|---|---|---|
| every later move of a cut node | 1.43 (1.32-1.55) | 1.60 (1.45-1.77) | 1.87 (1.66-2.10) |
| only quiet moves | 1.32 (1.23-1.43) | 1.39 (1.26-1.53) | 1.69 (1.52-1.88) |
| only moves 2 and 3, every kind | 1.26 (1.17-1.35) | 1.25 (1.15-1.36) | 1.27 (1.17-1.38) |
| only good captures | 1.01 (0.95-1.07) | 0.98 (0.91-1.06) | 1.04 (0.96-1.12) |
| only losing captures | 1.01 (0.95-1.07) | 0.96 (0.90-1.03) | 0.95 (0.88-1.03) |
| only checks | 1.03 (0.96-1.10) | 1.01 (0.94-1.08) | 1.03 (0.94-1.12) |
| every kind but quiet | 1.07 (1.00-1.14) | 1.13 (1.04-1.22) | 1.12 (1.03-1.22) |
| every later move, shift 400, divisor 490 | 1.02 (0.95-1.09) | 0.93 (0.86-1.01) | 1.01 (0.93-1.11) |

- The growth comes from the quiet moves. Node counts say nothing about strength.
- Studio idle: proposed to Volker a CLOP of the reduction of captures and checks in cut nodes, quiet moves as in 1.1-023.
  It changes the behaviour, so it needs an agreement first.

## 2026-12-28 02:56 — Linux: CLOP of the cut node reduction ended, SPRT of 1.1-035 with its values

- Order (Volker): stop one of the two CLOPs, a benefit of either is unlikely, and use that machine for the test.
- State of the CLOP on Linux at its end: 2625 of 5000 samples, shift -497 (99 %), divisor 516 (67 %). The Mac mini (a search of
  depth 0 remains) runs on; at 02:52 it was at shift -288 (99 %), divisor 510 (17 %).
- Linux was taken because it is the faster machine and because the test had been proposed with its values.
- Decision: 1.1-035 = branch lmr-cut-nodes, only rounded: shift -500, divisor 520, moves may go straight into the quiescence. SPRT
  against 1.1-023, 30 engines, 29+0.15, bounds -2/+3, 20000 games, srand 31847. EPD wmtest depth 18: 96994339 (1.1-023:
  95100350).
- Checked against the idea: with a very good history a move is reduced up to 2 plies more in a PV node than in a cut node, because
  the common reduction reads the history much more weakly.
- The proposed CLOP for captures and checks only is dropped: both together make the tree larger as well (1.12, 1.03-1.22).

## 2026-12-28 10:36 — Mac mini: SPRT of 1.1-036 with the values of the finished CLOP

- Known: the CLOP of the variant in which a search of depth 0 remains ended with 5000 samples: shift -100 (99 %), divisor 529
  (20 %). Over the last 1500 samples the shift rose from -510 to -100, the divisor stayed between 519 and 543.
- Known: 1.1-035 (shift -500, divisor 520, moves may go straight into the quiescence) stands at 50.3 % after 11329 games, LLR 1.25,
  undecided. The CLOP on Linux had ended close to these values as well.
- Not known: whether the lower bound of depth 0 is worth anything. The two versions differ by this bound and by about 0.2 plies
  of reduction.
- Decision: 1.1-036 = branch lmr-cut-nodes-floor, only rounded: shift -100, divisor 530. SPRT against 1.1-023, the best version, on
  the machine of the CLOP, 10 engines, 11.2+0.05, bounds -2/+3, 20000 games, srand 63841.
- Checked against the idea: a neutral history leaves the reduction of the base table, a good one lowers it, a bad one raises it.
  As in 1.1-035 a move with a very good history is reduced more in a PV node than in a cut node.

## 2026-12-28 11:35 — Studio: is the exception for checking moves in the LMR needed? 1.1-037

- Order (Volker): on the best version remove three limits of the LMR, one per SPRT: the first three moves, checks, captures. The
  question is whether the limit is needed, so the old version is the challenger; only its H1 keeps the limit.
- Known: 1.1-023 never reduces a later checking move. On an older base the reduction of checks lowered the nodes at every depth
  alike and left the growth unchanged (`plan/release-1.1-decisions.md`, topic 1); that was no SPRT of this change.
- 1.1-037 = branch lmr-checks: the special case is deleted. A quiet check gets the common reduction, a checking capture the rule of
  the captures (losing ones 1 ply from the fourth move on). Move count, futility and SEE pruning of checks do not read the
  reduction and are unchanged.
- Checks come first because the change is unambiguous in the code. The limit of the first three moves is not a condition for quiet
  moves in the current code (the reduction starts at move 2, the base values there are about 0), so its meaning is asked first.
- Decision: SPRT of 1.1-023 as challenger against 1.1-037 on the free Studio, 12 engines, 11.6+0.06 (the reduction depends on the
  depth: tournament depth), bounds -2/+3, 20000 games, srand 58213.

## 2026-12-28 — No test for the limit of the first three moves (Volker)

- Quiet moves have no such limit any more: the reduction starts at move 2 since the spline base, only the base values of moves 2
  and 3 are about 0. Nothing is left to remove, the code stays as it is.
- The last "from the fourth move on" in the LMR is the one of the losing captures; it goes with the test of the captures.

## 2026-12-28 13:03 — Linux: is the exception for captures in the LMR needed? 1.1-038

- Order (Volker): on the best version the limit of the captures is removed, the old version is the challenger.
- Known: 1.1-035 won against 1.1-023 at 13:01 and is the best version. In cut nodes it already reduces captures and checks without
  an exception, so the limit is left in PV and all nodes only (and in the reduction the futility pruning reads).
- Known: 1.1-012 (losing captures like quiet moves less 0.2 plies per 100 cp, at least 1 ply, good ones never): H0. It was tested
  as the challenger and never reduced good captures, so it does not answer this question.
- 1.1-038 = branch lmr-captures on 1.1-035: the rule for captures is deleted. A capture has no history, it counts as 0, as in
  the cut nodes of 1.1-035. The futility pruning reads the larger reduction and skips more captures.
- Decision: SPRT of 1.1-035 as challenger against 1.1-038 on Linux, 30 engines, 29+0.15, bounds -2/+3, 20000 games, srand 90437.

## 2026-12-28 15:07 — 1.1-035 is not taken over, its idea goes into the common reduction later (Volker)

- The computation of cut nodes in a function of its own was made for the tests, never for the release. 1.1-035 is reverted on
  release1.1, 1.1-023 is the best version again.
- Order: first the two running tests of the limits (checks on the Studio, captures on Linux); what they show as unneeded is removed.
  Then the change for cut nodes is integrated into the existing code and has to get an H1 again.
- To be minded: 1.1-038 on Linux stands on 1.1-035, whose cut nodes reduce captures already. Its result covers PV and all nodes, not
  the cut nodes of 1.1-023.

## 2026-12-28 15:11 — Mac mini: both limits removed together against 1.1-023, 1.1-039

- Order (Volker): one version with both changes, captures reduced like quiet moves and checks like other moves, on the Mac mini as
  the challenger against the best version 1.1-023.
- 1.1-039 = branch lmr-checks-captures: the changes of 1.1-037 and 1.1-038 on the code of 1.1-023, here in cut nodes too. A capture
  has no history, it counts as 0; the futility pruning reads the larger reduction of captures.
- SPRT 11.2+0.05, 10 engines, bounds -2/+3, 20000 games, srand 27743.

## 2026-12-28 17:59 — Linux: the idea for cut nodes in the common reduction, 1.1-040 against 1.1-039

- Order (Volker): when Linux ends with H0, build the idea for cut nodes into the code of 1.1-039 without separate code and play it
  as the challenger against 1.1-039. The condition is met: 1.1-038, H0 at 17:58 after 7584 games.
- 1.1-040 = branch lmr-cut-common: in cut nodes the history term reads the history of the move ordering (weighted mean of all three)
  with the factor 126 instead of 52 and a shift of -500, the values of 1.1-035 converted. There is one reduction only: unlike in
  1.1-035 the futility and the SEE pruning read it too.
- Known: 1.1-039 stands at 49.5 % against 1.1-023 after 3855 games on the Mac mini, undecided. A win of 1.1-040 against 1.1-039 is
  therefore not yet one against the best version.
- SPRT 29+0.15, 30 engines, bounds -2/+3, 20000 games, srand 36191.

## 2026-12-28 21:57 — 1.1-039 becomes the new version if its SPRT stays even (Volker)

- State: Mac mini 9090 games, 49.99 % for 1.1-039 against 1.1-023; Studio 15880 games, 50.20 % for the version with the limit of
  the checks. Both undecided.
- Order: if it ends as it looks now, both limits (checks, captures) are taken out. An exception that is worth nothing only gets
  in the way of later tuning; without it the reduction is one rule for every move.
- So: Mac mini undecided or H1 -> merge 1.1-039 into release1.1, it is the base from then on. H0 -> ask first.

## 2026-12-29 05:40 — Mac mini: 1.1-039 taken over, the machine waits for Volker

- Result: SPRT of 1.1-039 against 1.1-023 undecided after 20000 games. By the order of 2026-12-28 21:57 it is merged; the code of
  release1.1 is identical to the tag 1.1-039.
- No run is prepared or ordered for the Mac mini. What comes next in the search depends on 1.1-040 on Linux (end about 07:05) and
  is Volker's choice; a repetition of a finished SPRT would not change a next step.
- Cost of waiting: about 1390 games per hour.

## 2026-12-29 — Mac mini: 1.1-041, checking moves are the exception again, captures stay reduced (Volker)

- Order (Volker): a version that keeps the exception for moves that give check and reduces the winning captures.
- Known: the exception for checks was slightly ahead in the only SPRT about it alone (1.1-023 against 1.1-037, undecided, LLR 1.31
  for the exception); 1.1-039 without both exceptions ended undecided near H0 against 1.1-023 (LLR -2.29); reducing captures won on
  the base of 1.1-035 (1.1-038). Captures alone were never tested on the common reduction.
- 1.1-041 = branch lmr-captures-only: 1.1-039 plus "a move that gives check, captures included, is not reduced".
- Opponent 1.1-039, the best version. SPRT 11.2+0.05 (the reduction depends on the depth: tournament depth), 10 engines, bounds
  -2/+3, 20000 games, srand 74521.

## 2026-12-29 23:30 — 1.1-041 is the best version from here on (Volker)

- Result: SPRT against 1.1-039 undecided after 20000 games (LLR 0.51).
- Decision (Volker): 1.1-041 is taken as the best version, further work starts from it. Merged into release1.1.
- Next step named by Volker: a history table for captures. The design goes to Volker before anything is built.

## 2026-12-29 23:58 — Mac mini: CLOP of the capture history weight (Volker)

- Order (Volker): capture history as designed, one change at a time: table, learning and the ordering of the captures, the same in
  the main search and in the quiescence; the late move reduction stays unchanged. Tuned and tested on the Mac mini.
- Known (branch capture-history, 84e5176, on 1.1-041): with weight 0 the node count is identical to 1.1-041 (100544214, EPD wmtest
  depth 18). With weight 32 another capture comes first in 23 % of the lists with two or more captures in the main search, 22 % in
  the quiescence (34 positions, depth 20); 83 % of these changes keep the captured piece.
- Unknown: the best weight. Start value 32 (own estimate: a saturated entry counts a little over four pawns).
- CLOP of captureHistoryWeight alone, 4..100, 2000 samples of 4 games, 11.2+0.05 (the table depends on the depth: tournament
  depth), 10 engines, seed 48317, opening srand 90173. The tester has the corrected relevance (0.7.0 of 2026-12-29).
- Next: SPRT of the value found against 1.1-041 on the same machine, after checking the value.

## 2026-12-30 02:24 — Studio: training of the first NNUE experiment (Volker 2026-12-28)

- The new quarter 1 (HCE 1.1-039 against itself, depth 9) is complete: 2252716 games, the same 2252716 start positions as the old
  quarter, every game with values and a result; draws 22.61 % (old 23.26 %), 135.8 plies a game (old 140.5).
- Training q1hce11039-q234-02abcd-03ab-l16-no16-b75: data, trainer 6.1.1 and command of the best net; the one factor is this
  quarter, and with it the results in the book file.
- Next: the net in the search of 2.0.0-007 in the same tournament on Linux.

## 2026-12-30 05:45 — Mac mini: SPRT of 1.1-042, capture history (Volker 2026-12-29)

- CLOP of captureHistoryWeight finished: 2000 samples, estimate 50.7, relevance 1 %: between 4 and 100 the weight has no measurable
  influence; the estimate stayed between 46 and 51 from sample 600 on, close to the middle of the range (52).
- Check of the value: positive, as the idea asks; a saturated entry counts about seven pawns. Taken unchanged: 51.
- What the CLOP does not tell: whether the table is worth anything at all, both sides played with it. That is this SPRT.
- 1.1-042 = 1.1-041 plus the capture history with weight 51 in the ordering of the captures, main search and quiescence.
  SPRT against 1.1-041, 11.2+0.05 (tournament depth, the table depends on the depth), 10 engines, bounds -2/+3, 20000 games,
  srand 61847.

## 2026-12-30 07:06 — Studio: games of the second NNUE experiment, asymmetric Chess960 (Volker)

- Order (Volker): the games for experiment 2 may start before experiment 1 is measured; nothing in them depends on its result.
- Start positions: every pair of Chess960 set-ups with the kings on different files (758592), each two or three times (735532 of
  them three times), every time after another random legal move of White and of Black; 2252716 positions, all different, shuffled,
  seed 96023. The number is that of the first quarter, so that only the start positions differ from experiment 1.
- Play as in experiment 1: HCE 1.1-039 against itself, depth 9, 12 engines, the values and results kept.
- Checks: perft 3 of 600 positions of such games identical to python-chess; 4000 trial games replayed there without an illegal
  move, 5570 castles; results 38.2 / 32.7 / 29.1 %, median |value| 1.31.
- Still to do: the game file and the trainer know no start position, games from a fen are skipped so far.

## 2026-12-30 07:10 — Linux: tournament of the net of the first NNUE experiment (Volker 2026-12-28)

- Training finished 07:07 without interruption (800 epochs, trainer 6.1.1), net md5 3a98e034.
- The program is the binary of 2.0.0-007 itself, the net is given by the option NnueFile: the only difference to the reference is
  the net. Checked: the old net given as a file searches the same nodes as the embedded one; EPD wmtest depth 18 with the new net
  95569132, 53 %, with the embedded one 83643375, 59 %.
- Settings of the reference run, the same openings (srand 61803) included, so that both nets play the same positions against the
  same opponents: 16 opponents, 16000 games, 30+0.15, 30 engines. Reference 47.81 %, 2585 +- 4.

## 2026-12-30 07:20 — Linux: one tournament for all nets, without Black Marlin (Volker)

- Order (Volker): the new net joins the tournament of 2.0.0-007 as a further engine with the gauntlet flag, no tournament of its
  own. The separate run started at 07:09 was stopped after 111 games and removed.
- Order (Volker): engines that lose on time falsify the result. Black Marlin 7.0 lost 654, 615 and 692 of 1000 games on time
  against 2.0.0-001, -004 and -005 (20+0.1) and 537 of 1000 against 2.0.0-007 (30+0.15); it is out of the tournament.
- The reference is now the score against the other 15 opponents: 2.0.0-007 45.98 % of 15000 games (with Black Marlin 47.81 %).
  At 20+0.1, also without it: 2.0.0-001 26.17 %, -004 27.89 %, -005 30.25 %.
- Others with losses on time against 2.0.0-005 at 20+0.1, of 1000: Minic 49, Marvin 34, Avalanche 30, Halogen 29, Stockfish 8 13,
  Velvet 11; at 30+0.15 against 2.0.0-007 only Avalanche 10 and Renegade 2.

## 2026-12-30 08:50 — 1.1-042 is the best version, merged into release1.1

- H1 against 1.1-041, the best version so far (4269 games, bounds −2/+3): merged by the standing rule.
- The next single step, the capture history in LMR in place of the history 0, is Volker's to release: agreed was to decide on it
  only with this result. No run is started on the Mac mini before that; the change is not built yet.

## 2026-12-30 09:10 — Mac mini: CLOP of the capture history factor in LMR (Volker released the step)

- Change on 1.1-042: a capture enters LMR with its capture history value instead of 0, with a factor of its own; nothing else.
  Factor 0 gives identical nodes (99446778).
- Reach (wmtest, depth 18 and 22 agree): 69 % of the later captures have a negative value, 4.5 to 4.8 % are reduced without the
  factor. Changed reductions: factor 13 4 %, 26 14 %, 52 26 %, 104 37 %, 160 44 %, nearly all of them upwards. The factor mainly
  makes bad captures be reduced; it hardly ever takes a reduction away from a good one.
- Range 4..120: from hardly any effect to twice the factor of the quiet moves (52). Wide, because the value was never tuned.
- Tournament depth (11.2+0.05, 10 engines), because the history values depend on the size of the search. 2000 samples, one value.
- Afterwards the SPRT of the tuned value against 1.1-042, released together with the CLOP.

## 2026-12-30 15:00 — Mac mini: SPRT 1.1-043 against 1.1-042 (released by Volker together with the CLOP)

- CLOP lmrCaptureHistoryFactor 4..120, 2000 samples (09:10 – 14:55): 55.4 → 55, relevance 2 %, no measurable influence of the
  exact value inside the range. Whether the step from 0 helps is open; that is what the SPRT asks.
- Checked against the idea: positive, near the factor of the quiet moves (52), both tables have the same scale. Taken unchanged.
- Settings: opponent the best version 1.1-042, 11.2+0.05 with 10 engines (history values depend on the depth), bounds −2/+3, 20000
  games at most, new openings (srand 35927).

## 2026-12-31 05:20 — Mac mini: SPRT 1.1-043 continued to 30000 games

- Undecided after 20000 games against 1.1-042 (50.27 %, W 4229 D 11650 L 4121, LLR +2.12, bounds ±2.94, −2/+3).
- CLAUDE.md: an LLR still close to a bound is continued with a raised limit and the same state file. It has been above +2.0 for
  most of the last 3500 games.
- No other released run waits for the Mac mini, so continuing costs nothing. It decides nothing in advance: Volker may stop it
  and settle 1.1-043 as undecided at any time.
- Command unchanged but for maxgames=30000; 10000 games take about 7 h, end at the latest about 12:35.

## 2026-12-31 06:35 — 1.1-043 is the best version, merged into release1.1

- H1 against 1.1-042, the best version so far (21676 games, bounds −2/+3): merged by the standing rule.
- The Mac mini has no released next run; the next change of the search is Volker's to agree on first.

## 2027-01-01 10:17 — 1.1-044 not taken over, the Mac mini evaluates the book for net 2.1

- SPRT 1.1-044 against 1.1-043 undecided after 20000 games (49.84 %, LLR −1.88). Not continued to 30000 games: the version shows no
  sign of a gain, and Volker assigned the Mac mini to the evaluation of the book as soon as it is free (2027-01-01).
- The evaluation: `100m-pruned-dead50.bok`, 153,921,422 positions, from scratch, Qapla 2.0.0-007 with the net of the corrected target
  (q1234-02abcd-03ab-l16-no16-b75-rs135), depth 9, 10 engines, `tmp/book21/eval.sh` on the Mac mini, resumable. Started before the
  tournament of the net ends: after 3446 games it is ahead of the best net against all 15 opponents (49.4 % against 46.8 %), outside
  the error of both.
- 811 positions a second after the first minute, about 53 hours, end about 2027-01-03 15:00.

## 2027-01-01 11:57 — the Studio takes a share of the book evaluation

- The Studio was free after the last training with the old books (11:51); new trainings need the evaluated book, so nothing else was
  waiting. Volker's order is the evaluation itself; sharing it changes only when it is done. It can be stopped at any time.
- Every position is searched from a cold engine, its score depends neither on the order nor on the machine. Checked: 40,000 positions
  the Mac mini had searched, searched again on the Studio, all 40,000 scores identical.
- Shares by speed (Mac mini 810, Studio 1157 positions a second): nodes before 66,100,000 on the Mac mini (61,375,117 open), the others on
  the Studio (87,821,421), 12 engines. `tmp/keep/book-split.py` (M4) marks the nodes of the other machine with a placeholder and joins
  both parts at the end; the join refuses a book with an open node or a placeholder left.
- Expected end about 2027-01-02 09:00 instead of 2027-01-03 15:00.
