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
