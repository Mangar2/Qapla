---
name: long-tc-weakness
description: Facts collected on the top-priority question (from 2026-12-10) - why Qapla HCE loses strength at long thinking times and what to do about it. Read before every report, proposal or run on this topic, and add each new essential fact here.
---

# Qapla's weakness at long thinking time

**The question (Volker, 2026-12-10):** why is the new Qapla version so much weaker at long thinking time than at
short, and what do we do about it? It is the only really relevant question for the coming weeks, and every other
topic should contribute to it.

Sub-questions of the Linux 5 min + 1.1 s tournament:
1. Is the problem new? Did it get better or worse with 1.0 compared with 0.5.0-001 (≈ release 04)?
2. What is the shortest time control at which fix ideas can be tested? Is the effect as strong at 5+1 as at the
   Studio time control, or weaker?

**Two candidate causes (Volker), possibly combined:**
1. **Search.** It was tuned at short time controls (that is a fact), so everything that depends on depth may be
   poorly tuned for deep searches. See the depth table at the end. **If it is search, Volker wants it fixed.**
2. **Positional eval.** The eval is weaker, and at short time Qapla wins more often through tactics. That would
   show as a shift between NNUE and HCE opponents. NNUE engines have a much better eval, so at equal strength they
   must have a weaker search. **If it is eval, Volker ignores it.** Qapla's own NNUE branch (not released) plays
   about 300-400 Elo stronger than HCE through the eval alone, so the switch to NNUE solves it.

**Rule (Volker):** if the whole field gains against Qapla at a longer time control, that is a problem of Qapla.
"The opponents scale better" is not an explanation.

Keep this file short: only facts that bear on the question. Elo always with ±.

## Status (read first): the weakness is fixed in 1.0-003/004 - do not reverse the fix

- **Fixed.** 1.0-004 on Linux (2026-12-15, 3345 games at 5 min + 1 s): +87 ±4 at 20 s + 0.1 s, +77 ±9 at 5 min,
  change over the field −10 ±10 (0.5.0-001: −59 ±17). Against the old Qapla 0.4.0-091 +252 at 20 s, +278 at 5 min.
  Focus group −49 ±23 (HCE 1.0 −76 ±25) - the difference to HCE 1.0 is not established.
- **What fixed it** (1.0-003, untuned "shots in the dark", judged only as a whole; 1.0-004 adds the eval of tuner
  run D):
  - 132: LMR depth curve 32 / 55 → 23 / 26 at depth 15 / 30 - late moves at large depth reduced far less (cut node,
    move 16, depth 30: 9.4 instead of 19.2 plies).
  - 129: null move only from eval >= beta − x·depth − y·improving + z.
  - 135: history updates capped at depth 10.
  - 138: null move verification fix.
- **Never propose reversing these.** The flat or falling reduction of late moves at levels 17-22 in the edge counts
  (section "The same at four times the time control") is 132 working, not a gap to close.
- The release 1.1 work (`plan/release-1.1-node-factor.md`) is about the node factor per iteration, not about this
  weakness. A finding there is not a fix for a weakness that no longer exists.

## Speed between the machines

- **Studio vs Linux:** Studio ≈ 1.8 × Linux nps per engine (Volker). Studio 10 min + 5 s is therefore
  ≈ 18 min + 9 s on Linux.
  - Qapla single-threaded on the Studio: 4.6–5.1 M nps.
  - Linux tournament reference: 2.7 M nps.
  - The CLAUDE.md depth table (12 engines on the Studio, 15 on Linux) gives 1.48 instead.
- **Opponents on the Studio:** they do not all gain the same speed as Qapla on the Studio. Measured 2026-12-09:
  single thread, 4 positions × 5 s, Studio and Linux at the same time, Linux under tournament load (that load is
  why Qapla shows 3.1 here and not 1.8).

  | engine | Studio/Linux | vs Qapla |
  |---|---|---|
  | Qapla 1.0 | ~3.1 | – |
  | Viridithas 5.1.0 | ~3.2 | same |
  | Vajolet2 2.8 | ~2.7 | ~11 % slower |
  | Carp 2.0.0 | ~2.2 | ~30 % slower (ARM NNUE with 128-bit vectors instead of AVX2), roughly 20–25 Elo |

  Studio binaries: native builds in `new-versions/` (Vajolet2 with LTO; Carp and Viridithas built from source).
  On the M4 use the `target-cpu=apple-m4` builds, the Studio ones crash there with SIGILL.

## The big tournament field (Linux, `~/chess/release05/tournaments/singe-core-05.qtour`)

The tournament runs at 20 s + 0.1 s, the "old" tournament depth at which Qapla still looks good. Every gauntlet
version plays 1000 games against each of 15 opponents.

| evaluation | engines |
|---|---|
| NNUE | Viridithas 5.1.0, Carp 2.0.0, Avalanche 1.3.0, Willow 3.0, Tcheran 7.0 |
| neural net, MCTS | Princhess 0.17.0 |
| HCE | Vajolet2 2.8, Lynx 1.7.0, Nalwald 17.1, Drofa 3.1.0, Simbelmyne 1.9.0, Amoeba 3.4, Counter 3.8, Minic 2.46, Qapla 0.4.0-091 |

Sources:
- NNUE: network symbols in the binaries; Carp also its README ("as of Carp 2.0").
- HCE: Lynx and Nalwald from their READMEs. Simbelmyne has only a tuner and no net code. For Drofa (175 KB),
  Amoeba, Counter and Minic there is no net in the binary and no NNUE option.

## Measurements

**0.5.0-001 at 20 s + 0.1 s against 5 min + 1.1 s** (5 min tournament on Linux, from 2026-12-10 07:55, pgn
`~/chess/release05/qapla050-test.pgn`; complete 2026-12-11 02:17, 100 games per opponent, 14 opponents):

| opponent | 20 s + 0.1 s (1000 games) | 5 min + 1.1 s (100 games) | difference |
|---|---|---|---|
| Drofa 3.1.0 | +16 ±17 | −38 ±55 | −54 ±57 |
| Amoeba 3.4 | −42 ±18 | −104 ±59 | −61 ±61 |
| Counter 3.8 | −2 ±18 | −96 ±52 | −94 ±55 |
| Simbelmyne 1.9.0 | −71 ±18 | −96 ±56 | −25 ±59 |
| Avalanche 1.3.0 | −5 ±19 | −135 ±59 | −130 ±62 |
| Minic 2.46 | −100 ±19 | −173 ±61 | −73 ±64 |
| Lynx 1.7.0 | −37 ±17 | −173 ±56 | −136 ±59 |
| Viridithas 5.1.0 | −173 ±20 | −191 ±70 | −18 ±73 |
| Princhess 0.17.0 | −181 ±21 | −151 ±68 | +29 ±71 |
| Carp 2.0.0 | −120 ±21 | −191 ±73 | −71 ±76 |
| Vajolet2 2.8 | −113 ±18 | −160 ±58 | −47 ±61 |
| Tcheran 7.0 | −247 ±22 | −269 ±74 | −22 ±77 |
| Nalwald 17.1 | −163 ±21 | −230 ±72 | −67 ±75 |
| Willow 3.0 | −198 ±21 | −252 ±66 | −54 ±69 |
| together | −98 ±5 | −157 ±16 | **−59 ±17** |

- **The problem already exists in 0.5.0-001**, so it is not new in 1.0.
- No NNUE/HCE split: mean difference against the 8 HCE opponents ≈ −70 ±21, against the 5 NNUE ones ≈ −59 ±31.
- Sub-question 1: from 2026-12-11 ~02:17 Qapla HCE 1.0 plays the same gauntlet at 5 min + 1.1 s
  (binary `~/chess/release05/versions/Qapla_HCE_1.0`). Its first opponent is Drofa.

**For comparison, 1.0-time at 20 s + 0.1 s** (same tournament): Amoeba +113, Counter +148, Drofa +186,
Simbelmyne +91, Vajolet2 +40, Carp +3, Viridithas −42, each ±17–21.

**Studio at 10 min + 5 s** (≈ 18 min + 9 s on Linux), against Vajolet2, Carp and Viridithas; only games from
no. 172 on (`tmp/release10/score-from.py <pgn> 171 "<engine>"`):
- 1.0: −80 ±33 (252 games).
- 1.0-time2: −66 ±32 (300 games).
- At 20 s + 0.1 s the same three opponents gave 1.0-time about 0 on average. This drop is the observation that
  started the question.
- Per opponent, as of 2026-12-11 07:00 (all Studio games, all at 10 min + 5 s; 1.0: 570, 1.0-time2: 521),
  against 1.0-time at 20 s + 0.1 s on Linux:

  | opponent | 20 s + 0.1 s | 1.0 Studio | 1.0 difference | time2 Studio | time2 difference |
  |---|---|---|---|---|---|
  | Vajolet2 (HCE) | +40 ±17 | −91 ±36 | −131 ±40 | −71 ±38 | −111 ±42 |
  | Carp (NNUE) | +3 ±19 | −116 ±48 | −119 ±52 | −91 ±44 | −94 ±48 |
  | Viridithas (NNUE) | −42 ±19 | −55 ±37 | −13 ±42 | −51 ±44 | −9 ±48 |

  **Opponent-specific (Volker's reading, confirmed):** against Viridithas there is no drop in either variant, against
  Vajolet2 and Carp about −120 each. Viridithas against the other two differs by about 110 ±40. There is no clean
  NNUE/HCE split. On the Studio, Carp and Vajolet2 compute relatively slower than Qapla, which favours Qapla, so
  their drops are if anything understated.

**What the evidence says so far:** the drop shows against HCE opponents too (Linux: −59 ±30 against four HCE
engines; Studio: Vajolet2). That speaks against cause 2 alone.

**Cleanest separation:** compare Qapla 2.0.0-001 with 0.5.0-001.
- 2.0.0-001 is the NNUE branch: 100 % Qapla with release-04 search, only the eval call differs (Volker).
- 0.5.0-001 has the same search (≈ release 04), with HCE.
- If 2.0.0-001 drops by as much from 20 s to 5 min + 1.1 s, the cause is search.

Data for 2.0.0-001 at 20 s + 0.1 s already exists: 1000 games per opponent in
`~/chess/release05/tournaments/singe-core-05-and-nnue.qtour` (Linux; binary `~/chess/release20/engines/qapla2_001`).
- Against the HCE opponents: Amoeba +323, Counter +324, Drofa +354, Simbelmyne +272.
- Against the NNUE opponents: Avalanche +245, Carp +170, Viridithas +125, Willow +108, Tcheran +78.
- Each ±16–25.

Data at 5 min + 1.1 s is still missing.

**Windows, NNUE at long time (Volker 2026-12-11 ~13:50).** Question: does the weakening at longer time exist with
the NNUE eval as well? 2.0.0-006 (search as HCE 1.0, NNUE eval) replays its 20 s tournament at 5 min + 1 s.
- New pgn: `C:\chess\release20\qapla20-006-windows-5m1s.pgn`. Engine name "Qapla 2.0.0-006". Started 13:51 with
  Stockfish 8.
- 20 s + 0.1 s baseline, finished, 1000 games each, 15000 in total, −38 ±4. From `C:\chess\release20\qapla20-006-windows.pgn`:

  | Opponent | Elo at 20 s |
  |---|---|
  | Avalanche 2.1.0 | +73 ±17 |
  | Carp 3.0.0 | −104 ±18 |
  | Counter 5.5 | +125 ±17 |
  | Halogen 11 | +21 ±17 |
  | Koivisto 6.0 | −104 ±17 |
  | Leorik 3.2.1 | −108 ±16 |
  | Marvin 6.3.0 | −43 ±16 |
  | Minic 3.24 | −5 ±16 |
  | Renegade 1.0.0 | −70 ±17 |
  | Stockfish 8 | −6 ±15 |
  | Tcheran 10.0 | −233 ±19 |
  | Velvet 5.1.0 | −26 ±16 |
  | Viridithas 8.1.0 | −1 ±17 |
  | Weiawaga 6.0.0 | −28 ±17 |
  | akimbo 0.7.0 | −102 ±17 |

- Volker: compare this tournament only with the previous Windows tournament, never with Linux.
- Reading headers on Windows: `Select-String -Pattern '^\[(White|Black|Result|TimeControl) '` through
  `ssh mangar@ryzen9 'powershell -NoProfile -Command -'`.
- The GUI ini on Windows (`%LOCALAPPDATA%\qapla-chess-gui\qapla-chess-gui.ini`) is stale while the GUI runs. The remote
  control needs a token. So the time control comes from the pgn's TimeControl tag.

## Tools

The scripts are in `tmp/long-tc/`:
- `score-qtour.py <qtour> <engine...>`: per-opponent score from a qcg tournament file. Each round's `games=`
  string is read from engineA's view.
- `score-pgn.py <pgn> <engine>`: per-opponent score from a pgn.

## Candidate causes: search depth behaviour, Qapla against Stockfish

Things that behave differently as the depth grows:

| item | Qapla | Stockfish |
|---|---|---|
| reverse futility pruning | d < 12, margin 90·d + 84 cp | d < 19, ~15–29 cp per ply |
| move-loop futility | remaining depth < 7 | lmrDepth < 12 |
| LMP | up to about d 6–7 | up to about d 9–10 |
| null verification | from d ≥ 10, whole subtree without null move | from d ≥ 16, only ¾ of the plies |
| null precondition | eval ≥ beta | stricter at low depth, eases ~4.6 cp per ply |
| SE margin | 4·d cp | ~0.3·d cp |
| LMR at d 10/20/30 | 4.3/6.8/9.2 plies (d 30 value untuned) | 5.0/5.9/6.4 plies |

Qapla has no ProbCut, no history pruning, no multi-cut and no negative singular extension. Razoring was tested in
November and removed.

Running on it: a CLOP on the M4 at 19.5 s + 0.1 s for the null move margin, eval ≥ beta − x·d − y·improving + z.

## Opponent-specific performance against the CCRL Blitz list (2026-12-11)

Performance = CCRL Blitz rating (1 CPU, list of 2026-12-05) + Qapla's Elo against that opponent at 20 s + 0.1 s,
relative to the mean over the field. Always use the **Blitz** list for this, never 40/15: the question depends on
thinking time.

- **NNUE 2.0.0-005** (release 2.0 field, 1000 games each): spread about 43 Elo, noise alone about 12. Easiest:
  Avalanche 2.1.0 +90, Counter 5.5 +59, Halogen 11 +34, Minic 3.22/3.24 +34. Hardest: Tcheran 10.0 −69,
  akimbo 0.7.0 −55, Renegade 1.0.0 −30, Leorik 3.2 −27. Against 40/15 the spread was 60, so a third of it was
  the wrong list.
- **HCE 1.0-time** (release05 field): spread about 28, noise about 13. Tcheran 7.0 −35 is the hardest here too,
  Counter flips sign (only Counter 3.7 is in the Blitz list). Inheritance from HCE is only weakly visible.
- Black Marlin 7.0 is left out: 2.0.0-005 scores +234 ±23 against it, a performance of about 3700; something is
  wrong with that engine in the tournament.
- **Confirmed independently on Windows** (2.0.0-006, 700–800 games each, same field, same Blitz ratings): Tcheran
  −89 ±23, akimbo −37, Leorik −33, Koivisto −31; Counter +80, Avalanche +51, Minic +37, Halogen +36. Same order as
  2.0.0-005 on Linux. Neither binary build (only Counter lacks AVX2) nor release date (no correlation) explains it.
  Volker's conclusion: a specific weakness that some engines exploit, likely inherited by the NNUE from the HCE
  labels. Untested alternative on our side: tournament settings (hash 32 MB, 1 thread) may suit some engines less.

## Focus group (Volker 2026-12-11 ~21:10)

From now on the weakness is followed against three opponents only: **Lynx 1.7.0, Carp 2.0.0, Vajolet2 2.8**. Each
loses clearly in at least two independent measurements of the loss from 20 s + 0.1 s to the long time control:
- Lynx: HCE 1.0 −80 ±57, 0.5.0-001 −136 ±59 (Linux).
- Carp: −77 ±64 and −71 ±76 (Linux), Studio 10 min + 5 s about −125 (1.0) / −90 (1.0-time2).
- Vajolet2: −50 ±58 and −47 ±61 (Linux), Studio about −130 / −120.

On Linux HCE 1.0 shows no link between the opponent's strength at 20 s and the loss. The 7 easiest opponents lose
about −24, the 7 hardest about −20, each ±24. Drofa, the easiest, loses nothing.

Risk: a change found against three opponents can help against those only, so a candidate has to be confirmed against
the whole field or by SPRT.

## Candidate results against the focus group (2026-12-12)

The weakness is most likely several components together (Volker), so a candidate is judged by whether it
contributes, not whether it recovers all of it. Proposed rule: in when the lower bound of the recovered value is
above 0, out when the upper bound is below +10. Tournaments run on until a decision (no fixed game count). The
Linux baseline (HCE 1.0, 600 games) alone contributes ±23 to every recovered value.
- **129 null move margin: in** (Volker 15:10). Studio, no own baseline: expected HCE 1.0 there interpolated on log
  time between Linux 5 min (+ Studio speed advantage) and the Studio 10 min + 5 s anchor, Carp and Vajolet2 together:
  −66 ±21; 129 −22 ±22, so +44 ±30.
- 135 history cap at depth 10: +33 ±33 after 570 games (Linux), running on.
- 132 LMR curve: +11 ±32 after 614 games (Windows), running on.
- The final combination is tested as a whole on Linux.

## Observation: depth regained after an expected move (Volker 2026-12-11, for later)

After an expected reply Stockfish is back at its old depth (e.g. 18 of a former 20) with hardly any nodes. Qapla
visibly searches the old plies again. To be understood once the depth problem is solved. Possible link to it: what
the tt keeps across moves - SPRT 130 (exact entries of older searches replaceable) touches exactly that.

## Release goal: ship 1.0 now, full tuning later (Volker 2026-12-12)

The candidates (129 null move margin, 132 LMR depth curve, 135 history cap, plus the fix 138) are shots in the dark,
none tuned by CLOP. They go in together; the measure is the whole system: the depth dependence relevantly reduced
(5 min + 1 s, 15-engine tournament on Linux) without a noticeable loss at 20+0.1. That is enough to ship - the
version is already well over 100 Elo above the last release (0.5.0-001 ≈ 0.4), and Volker ships about every 100 Elo.
No statistically final decision per candidate is needed. The tuning groups in search/search-config.h prepare the
next version: all parameters re-tuned (they depend on each other, the eval changed a lot), CLOP at 5 min for the
long-TC groups - probably for the NNUE version rather than HCE.

## Analysis 2026-12-13 morning: why the depth changes show no effect (Volker)

- **Not the eval:** NNUE 2.0.0-006 (HCE 1.0 search) also loses at 5 min + 1 s, about −50 against the same six
  Windows opponents (542 games, `tmp/long-tc/win5m-nnue-final.score`, against its 20 s values).
- **Not the time use:** in the Linux 5 min games Qapla HCE 1.0 spends 8.4 / 6.4 / 3.2 / 1.4 s per move (moves
  1-20 / 21-40 / 41-60 / 61+), like Lynx, more than Carp and Vajolet2; 35 s left at the end
  (`tmp/long-tc/time-usage.py`).
- **Not the hash size at 5 min depth:** 8 game positions, 1.0 single thread, nodes to depth 24 at 32 MB and 512 MB
  equal (1.02); only from depth 26-28 (~100 M nodes per position) does 32 MB cost more (`tmp/long-tc/tt/`).
- **Qapla barely reuses its transposition table across searches.** The same position searched twice to depth 18
  (1 GB hash): Qapla's second search costs 31-63 % of the first, Viridithas's under 1 %. After the expected two plies
  of the pv, Viridithas reaches D−2 with a few hundred nodes, Qapla needs 30-90 % of a search without the
  previous one (`tmp/long-tc/tt/same.py`, `reuse.py`). This is Volker's observation of 2026-12-11, measured. Seen in
  the code: entries of a former search are overwritten by any new entry, and a hit never refreshes their age
  (`updateEntryAgeIndicator` is never called) - but that cannot explain the re-search of the same position with
  1 GB, so the main cause is still open.
- **Qapla's nominal depth grows faster with time than the opponents'.** Mean depth of moves 1-20 / 21-40, Linux pgns,
  20 s + 0.1 s (1.0-003/004) → 5 min + 1.1 s (1.0): Qapla 17.4 → 25.1 / 18.1 → 26.3, +7.7 / +8.2 plies for 14 × the
  time; Lynx +6.6 / +6.8, Carp +6.7 / +7.4, Vajolet2 +5.8 / +6.1, Viridithas +5.8 / +6.4, most others +5 to +7
  (only Simbelmyne more). Depth is engine specific, the gain per time is comparable: Qapla does not lack depth at
  long time, it gets each ply cheaper - selectivity that grows with depth. 135 at 5 min: 25.0 / 26.3 (as 1.0).
- Diagnostic build (not committed, `tmp/long-tc/tt/Qapla-diag`): in the repeated search of the same position
  (1 GB) 52 % of the non-pv tt probes miss (first search 71 %).
- **1.0-003 plays clearly differently from 1.0** (M4, single thread, 32 MB, 4.5 s ≈ Linux 5 min per move):
  - 48 game positions: other best move in 15 of 48. 1.0 with 6 s instead of 4.5 s changes it in only 2 of 48.
  - 1.4 plies shallower at the same time (25.0 against 26.4).
  - Counters in 1.0-003 (8 positions, 4.5 s):
    - 129 forbids 30 % of the null moves 1.0 makes (2.32 of 7.82 M), almost all at low remaining depth; the
      looser part below beta from depth 16 on hardly ever acts (2789).
    - 132 changes 1 % of the LMR reductions, by about one ply each.
    - 135 caps 0.9 % of the history updates.
  - So equal strength at 20 s (−1 ±8 against 1.0-time) is not "no effect" but other moves of equal value. At
    5 min + 1 s 1.0-003 has not been measured.

## Search depth dips (Volker 2026-12-13): state dependent, not reproducible with empty tables

- Carp 2.0.0 on Linux and on the Studio is the same program (identical node counts at depth 14, 3 positions).
- Mean depth (`tmp/long-tc/depth-dips.py`): Qapla searches 2-3 plies deeper than Carp up to move 40 at 20 s, 5 min and
  Studio 10+5 alike; from move 61 Carp goes much deeper everywhere (Studio 48 against 34). No reversal with time.
- Dips (own move >= 5 plies below the median of its 4+4 neighbouring own moves, normal time), per 100 moves: Qapla
  1.0 0.55 (20 s, 003/004) → 1.11 (5 min) → 1.86 (Studio 10+5); the old versions 0.23 (0.4.0-091, 20 s) and 0.58
  (0.5.0-001, 5 min) - 1.0 has twice the dips of the old versions at the same time. Vajolet2 0.50 → 1.28 → 1.68,
  Viridithas 0.20 → 0.37 → 0.50.
- The 10 largest middlegame dips of 1.0 on the Studio (>= 14 pieces, neighbours <= 40, >= 5 s), searched on the M4
  with empty tables for the game's time: mean depth 32.0 against 27.3 in the game; e.g. game 1240 36 instead of 23,
  1599 41 instead of 29, 1320 37 instead of 30. Control, 10 random normal moves: M4 29.3 against 31.3 in the game
  (the game's tables normally help). So the dips come from the state built up in the game (tt, history, correction
  history), not from the position - reproducing them needs that state (`tmp/long-tc/depth/`).

## Search state recorder (Volker 2026-12-13): dips reproducible node for node

- Branch `search-dump` from 1.0-004 (release1.0-d), not committed yet. `search/search-state-recorder.h`: before each
  game search the whole carried state (tt, butterfly board, continuation history, correction history, pawn tt of every
  thread) is copied into memory; written with the game as UCI position and the iterations (nodes, value, ms) when kept.
  UCI options `SearchStateDirectory` (empty = off), `SearchStateRecordAll`, `SearchStateLoad <file>`.
- Off: wmtest depth 18 identical (130440297), runtime +3.5 % (6.31/6.67 against 6.63/6.81 s).
- Proof: 70 of 70 recorded searches (self-play 20 s and 120+1 s, up to iteration 30) repeated node for node in a fresh
  process (`tmp/long-tc/state/replay.py`); without loading all 5 tested differ. One thread only.
- Dip criterion, causal with one move delay (`tmp/long-tc/depth/causal-dips.py`, Studio 10+5 pgn): last finished
  iteration >= 5 below the median of the last 4 searches of the game, >= half their median time, >= 14 pieces, the 4
  reference depths <= 40, and the next search back to >= median - 2. Studio: 257 in 1676 games (0.15 per game);
  without the recovery condition 923, most of them level changes, not dips.
- M4 tournament Carp 2.0 against 1.0-004 with recorder, 60+0.6, `test/log/dips/`, files in `test/log/dips/states/`.

## Dips are not ours alone; endgame phase and endgame depth (2026-12-13)

- Tunable sweep (`tmp/long-tc/state/tunable-sweep.py`): each of 57 search tunables ±15 %, the 13 recorded M4 dips repeated
  with the game's node budget. 8 dips survive 101-114 of 114 changes and stay with all tables cleared (position, not
  state); 5 are fragile (8-79 of 114). No tunable stands out. The 20 s pgns of 0.5.0-001 / 1.0-time were overwritten
  (`append=false`), only qtour results remain.
- Carp 2.0 has as many or more dips: Studio 0.62 against Qapla 0.35 per 100 moves (causal criterion with recovery),
  >= 7 plies 0.06 against 0.01; M4 60+0.6 equal (0.12 / 0.13).
- Depth by pieces (Studio, no mate scores): Carp 2.5 plies shallower than Qapla with 21-32 pieces, equal at 11-15, far
  deeper at 7-10 (45.9 / 35.8). Growth 26-32 → 7-10: Carp +20, Vajolet2 +9, Qapla +7.5, Viridithas +4.
- Phase of decision (`tmp/long-tc/endgame/phases.py`, Qapla's own score beyond ±2 until the end; endgame = <= 4
  non-pawn pieces): 1.0 at 5 min against 1.0-003/004 at 20 s: decided in the middlegame 49.7 / 49.3 %, in the endgame
  20.2 / 22.0 %, balanced endgame entries 29.7 / 28.1 %. Long time does not move decisions into the endgame. The drop
  is the same in both phases: share won of decided games middlegame 55 / 68 %, endgame 42 / 54 %.
- 14 opponents at 5 min (`tmp/long-tc/endgame/opp-correlation.py`): correlation of the opponent's endgame depth growth
  with HCE 1.0's loss 20 s → 5 min −0.59 (permutation p 0.014), but carried by Princhess (MCTS-like, depth −2.2, +42)
  and Simbelmyne (−1.0, +36); without both −0.21. Lynx loses −80 ±41 with growth +1.4. Weak hint at most.

## Qapla destroys its own deep TT entries (found 2026-12-13)

Same position searched twice to depth 20 in one process (`tmp/long-tc/tt/twice.py`, 8 positions): Qapla 1.0-005's
second search costs 70-92 % of the first, Viridithas's 6 %. Not the table size: Viridithas has the same 32 MB.
Mechanism, from single probe records (`tmp/long-tc/tt/recs.py`, diag build `Qapla-005-ABrec`):
1. Iteration 1 searches every root move as a PV node (`pvSearch = depth <= 1 || ...` in negaMaxRoot), and PV nodes
   never take a TT value - the root score of iteration 1 is a depth 1 score (236) although the TT holds the exact
   depth 18 value (279). Viridithas reports the deep score already at depth 1 after 49 nodes.
2. Against that wrong alpha the deep bounds of the other root moves do not cut; their depth 0 results replace the
   depth 18 entries of the same positions: a non-PV store with the same hash always overwrites (`if (sameHash) return
   true` in isNewBetterForPrimary), a PV store overwrites any non-exact entry.
3. From then on every root move runs through its whole iterative deepening again (`have = need - 1` each iteration).
Diag variants on 1.0-005 (not committed, binaries in `tmp/long-tc/tt/`): A = depth 1 null window for non-first root
moves, B = PV store keeps a deeper entry of the same position, C = same for non-PV, D = PV nodes cut on an exact
entry of sufficient depth. A+B+C+D: second search 1.5 % (1 GB) / 3.6 % (32 MB), same scores and moves. After the
expected two plies (`reuse2.py`, 256 MB): warm/cold at D-2 7.7 % (1.0-005: 52 %, Viridithas 0.4 %), at D 61.5 %
(1.0-005: 69 %, Viridithas 123 %). Not yet measured in games.

## Correction 2026-12-14: tt reuse is not a Qapla weakness - the two sections above measured against the wrong reference

Viridithas 5.1.0 takes tt cutoffs in PV nodes too (only the root is excluded, `tt_probe` in its `alpha_beta`); that
alone makes its repeated search cheap. Stockfish, which never cuts in PV nodes, measured the same way on the Studio
(single thread, `tmp/analysis/ttre/` there, scripts `tmp/long-tc/tt/twice.py`, `reuse2.py`):
- Same position twice to depth 20, 8 positions: second search Qapla 1.0-007 58 % (32 MB) / 60 % (1 GB) of the first,
  Stockfish 114 % / 99 %, Viridithas 6 % / 0.5 %.
- After the two expected plies of the pv, warm/cold nodes, 48 game positions, 32 MB: Qapla 66 % at D−2, 89 % at D;
  Stockfish 85 % / 93 %. (8 positions, 1 GB: Qapla 40 % / 61 %, Stockfish 76 % / 75 %, Viridithas 0.6 % / 30 %.)
Qapla reuses its tt after the expected reply at least as well as Stockfish. Points A-D and 1.0-008 addressed a
difference to Viridithas, not a weakness; Volker's observation of 2026-12-11 ("Stockfish back at its old depth with
hardly any nodes") is not reproduced by this measurement.
- Stockfish self-play on the Studio (6 games, 202.3+0.68 = Linux 5 min + 1 s, 1 thread, 32 MB, engine logs in
  `tmp/analysis/sfself/` there): nodes until the previous depth D−2 is completed, as share of the whole search: after
  the expected reply median 64 % (504 searches), after an unexpected one 60 % (149). Stockfish does not reuse the
  previous search in games either. Volker 2026-12-14: Qapla is no worse here than Stockfish, topic closed.
- Node accounting of Qapla's repeated search (diag branch `diag/tt-accounting`, 8 positions, 32 MB, as share of the
  first search): position not in the tt 19.5 %, entry too shallow 13.7 %, lower bound below beta 13.7 %, overwritten
  by the same position in this search 8.4 %, displaced by other positions 0 %, pv path 2.2 %.
- Stockfish deliberately treats entries of a former search as replaceable (any write overwrites them, `relative_age`
  in `TTWriter::write`; `penalize` when a deep bound points the wrong way). Without the age rule its repeated search
  costs 80 % / 112 % (32 MB / 1 GB) instead of 114 % / 99 %.

## Node explosions come with pv changes; Qapla's pv changes far more often than Stockfish's (2026-12-14)

Explosion: depth n needs more than twice the cumulative nodes of n−1. 6 games each against Viridithas 5.1.0 on the
Studio, 202.3+0.68, 1 thread, 32 MB (`tmp/analysis/qvv/`, `svv/` there; scripts in `tmp/long-tc/state/`:
`explosions.py`, `failhl.py`, `pvchange.py`, `sfpvchange.py`, `pvprefix.py`, `replay-log.py`).
- Share of exploding iterations (last two finished, n−1 at least 100 000 nodes): Qapla 1.0-007 15 % (107 of 701),
  Stockfish 4 % (36 of 914). In 68 of 362 Qapla searches the clock stopped an iteration that had already doubled.
- Qapla's explosions: fail high/low at the root in about half (fail low three times as often as fail high), the other
  half has none.
- Diagnostic `PV_CHANGE_DIAG` (branch `diag/state-recorder-007`, b4bef6e; the same print patched into a Stockfish copy,
  `sf-pvdiag-patch.py`): a move other than the first raising alpha in a pv node, remaining depth ≥ 4. Iterations
  without fail high/low at the root, node share inside the subtrees of such new best moves: Qapla 21 % normal / 60 %
  exploding, Stockfish 2 % / 48 %. A change in ply 0-3: Qapla 30 % / 73 %, Stockfish 8 % / 27 %.
- Independent of the diagnostic, from the plain UCI pv at the end of each finished iteration against the one before,
  depths 12-26, no fail high/low: pv differs within ply 0-3 Qapla 25 %, Stockfish 13 %; within ply 0-7 49 % / 28 %;
  best move 6 % / 2 %. Stockfish does not hide the changes; its pv is really more stable.
- So Stockfish has the explosions less because its pv changes less, not because it catches up faster after a change.
  Open: why Qapla's pv changes so much more often.
- Qapla 1.0-007 with Stockfish's eval (branch `diag/sf-eval-pvdiag`, ~350 k nodes/s) against Viridithas 12.0.0
  (built from tag v12.0.0 with net signalis-qa255), same conditions, 6 games (`tmp/analysis/qsfv/` on the Studio):
  exploding iterations 12 % (154 of 1237; HCE 15 %, Stockfish 4 %); normal iterations without fail high/low: change
  in ply 0-3 15 % (HCE 30 %, Stockfish 8 %), node share in new subtrees 10 % (21 % / 2 %); plain UCI pv, depths
  12-26: differs within ply 0-3 13 % (HCE 25 %, Stockfish 13 %), within ply 0-7 26 % (49 % / 28 %). The better eval
  makes the pv at the end of an iteration as stable as Stockfish's, but the explosions stay almost as frequent.
- Node sources (diagnostic `SEARCH_DIAG`, branch `diag/state-recorder-007`, replay of the 382 recorded HCE searches,
  `sdiag.py`, `research-margins.py`): in exploding iterations without root fail high/low the node share inside pv
  re-searches (later move in a pv node, null window above alpha, searched again with the full window) doubles,
  35 % → 71 % (normal iterations 39 % → 36 %); confirmed 6 % → 30 %, refuted 13 % → 35 %. LMR re-searches 17 → 24 %,
  null move, qsearch, se unchanged. Stockfish (same games setup, `sf-research-patch.py`): pv re-searches take 3 % of
  the nodes of normal iterations (Qapla 22 %).
- 51 % of all pv re-search nodes: null window exactly alpha+1, full window exactly alpha - near ties within 1 cp,
  58 % of them at ply ≤ 2, alpha mostly far from 0 (no draw effect).
- Tried on the recorded states (explosion rate in the last two depths, original 15.3 %): check extension nowhere
  12.4 %, everywhere 17.4 % (nodes ×2.4); re-search only when the null window beats alpha by more than 2 cp: 16.0 %,
  by more than 5 cp: 13.6 %. Neither removes the explosions: the near-tie moves are expensive in either window.

## Test bench and tree shape of explosions, Qapla against Stockfish (2026-12-14 evening)

- Bench (Volker): games on the Studio against Viridithas 5.1.0 at tc6 = 6.7+0.03, 6 in parallel, book8ply random,
  Hash 32 (`tmp/long-tc/estat/run-estat.sh`, `estat.py`). Metric: share of iteration steps N(d)/N(d-1) ≥ 2.0 with
  N(d-1) ≥ 100000, by game phase; middlegame 13.75 ±0.34 % at 600 games, 400 games give ±0.42 per run.
- Correction to the section above: "pv re-searches take 3 % of Stockfish's nodes against Qapla's 22 %" was a median
  per iteration. Summed over the nodes it is 37 % (Stockfish) against 41 % (Qapla); Stockfish confirms more
  re-searches (114 against 37 per 1000 pv nodes) and refutes fewer (32 % against 47 %). Pv re-searches are not what
  sets Qapla apart.
- Tree counters (nodes per ply and per remaining depth, move loop outcomes by node type and remaining depth;
  Qapla `SearchDiag` on `diag/state-recorder-007` a9739ef, Stockfish `tmp/long-tc/state/sf-tree*-patch.py`,
  evaluation `tmp/long-tc/estat/tree.py`), 100 games each, same openings. Steps ≥ 2.0: Qapla 9.5 %, Stockfish 3.5-4 %.
- In both engines an explosion looks the same: the pv fails high more often (Qapla 45 → 58 %, Stockfish 27 → 41 %)
  and the node type predictions at large remaining depth break (structural types, Qapla's rule for both: all below
  cut, cut otherwise). Remaining depth 13+, all nodes failing high: Qapla 5 → 29 %, Stockfish 34 → 44 %; cut nodes
  cutting: Qapla 99 → 94 %, Stockfish 83 → 67 %.
- Stockfish's normal tree has far more broken predictions than Qapla's at every large remaining depth and still
  explodes less than half as often. The number of broken predictions is not the cause; open is what a broken one
  costs in each engine.
- Stockfish's extra nodes spread over all remaining depths and reach ply 20-60; Qapla's sit at ply 8-15 and
  remaining depth 1-5 (Qapla is shallower at the same time control).
- **Correction 2026-12-15 (Volker's question): the explosion rate was measured against a fixed threshold, and that
  makes Stockfish look better.** Growth N(d)/N(d-1) in the same runs (treesf3, treeq2): median Stockfish 1.18,
  Qapla 1.45 (p90 1.68 / 2.04, p99 2.52 / 3.13). Against each engine's own median the tail is the same:
  ≥ 1.5 × median 7.8 % / 7.2 %, ≥ 2 × median 1.4 % / 1.4 %. Qapla does not explode more often than Stockfish; its
  ordinary step is larger. Stockfish's iteration depth is not Qapla's, so the medians compare growth per iteration,
  not strength per depth.

## Branching per remaining depth: Stockfish rises with depth, Qapla does not (2026-12-15)

Measured on the tree runs of 2026-12-14 (Studio, 100 games each against Viridithas at 6.7+0.03, `treeq2` and
`treesf3`), `tmp/long-tc/estat/rdbranch.py`: every call of the main search (quiescence left out) counts in the class
of its remaining depth at entry; per finished iteration the counts of the previous one are subtracted; summed over all
steps with N(d-1) >= 100000, d <= 50. The figure is N(r)/N(r+1), a ratio of levels (a reduced child lands two or more
levels lower), not children per node.

| r | 2 | 3 | 4 | 5 | 6-8 | 9-12 | 13-16 | 17-19 |
|---|---|---|---|---|---|---|---|---|
| Qapla | 1.54 | 1.32 | **2.10** | 1.31 | 1.37-1.44 | 1.41-1.47 | 1.29-1.36 | 1.21-1.25 |
| Stockfish | 1.10 | 1.18 | 1.26 | 1.27 | 1.21-1.23 | 1.23-1.28 | 1.30-1.37 | 1.34-1.37 |

Volker: Stockfish does it right - the larger the remaining depth, the higher the branching. Qapla branches most at
small and middle remaining depth, where most nodes are, and has a spike at r = 4: some mechanism puts many nodes
exactly on remaining depth 4.

Topic 1 of the release 1.1 list (reducing checks) was ranked first by the share of nodes below unreduced checks. Its
extreme value (offset 0, divisor 133) saved only 8 % of the nodes at depth 19 on the wmtest positions
(`fixed-growth.py`). A share of nodes says nothing about the lever; rank topics by measured branching, not by shares.

## Edges of the tree, Qapla against Stockfish (2026-12-15)

Every main search call counted by kind, parent level p (Qapla depth + 1 = Stockfish depth) and depth drop (parent -
child, capped 7): Qapla diag/release1.1 f78ebbd (`SearchEdges`), Stockfish `tmp/long-tc/state/sf-edges-patch.py` on
sf-tree3; both 100 games against Viridithas on the M4 at 9.7+0.04 (`run-tree-bench.sh`, dirs `treeq-edges2`,
`treesf-edges`), evaluated by `tmp/long-tc/estat/edges.py`.

Children per node searched at full depth or extended (drop 0 + drop 1):

| p | 8 | 10 | 12 | 14 | 16 |
|---|---|---|---|---|---|
| Qapla | 0.98 | 1.03 | 1.07 | 1.07 | 1.01 |
| of it later quiet moves with reduction 0 | 0.40 | 0.41 | 0.45 | 0.46 | 0.46 |
| Stockfish | 0.51 | 0.53 | 0.62 | 0.68 | 0.74 |

Qapla's later checks (0.07-0.09 per node) and later non-losing captures (0.02-0.07) are small; the unreduced later
quiet moves (moves 2 to about 5, where the base table gives a numerator below the divisor) are the bulk. Stockfish
reduces nearly every later move, and the more the deeper: per node at drop >= 7, p 12 / 16: Stockfish 0.80 / 1.22,
Qapla 0.42 / 0.14. Re-searches after a reduced search are rare in both (Qapla 0.006 per node).

Experiment lmrMinQuiet = 1 (every later quiet move reduced by at least one ply, diag 6e9a9c0; fixed wmtest positions):
nodes x0.84 at depth 8-10, x0.78 at 13-15, x0.72-0.75 at 17-19 - the saving grows with depth, the growth per
iteration falls by about 1.5 % per ply. lmrMinQuiet = 2: x0.67 at depth 8, x0.64 at 10-12, x0.57-0.59 at 14-16, x0.51 at 18-19 (about 2.5 % less growth per ply). Neither closes the gap alone.

## Later moves by move number, Qapla against Stockfish (2026-12-15)

Same bench, Qapla diag caf8d8e, Stockfish `sf-edges2-patch.py`, `tmp/long-tc/estat/movebands.py`. Mean depth drop of
later moves (1 = full depth, so reduction = drop - 1), parent levels 8-11 / 12-16:

| move | 2 | 3 | 4 | 5 | 6-8 | 9-15 | 16+ |
|---|---|---|---|---|---|---|---|
| Qapla | 1.0 / 1.0 | 1.0 / 1.0 | 1.2 / 1.1 | 1.2 / 1.2 | 2.5 / 2.3 | 4.8 / 4.6 | 5.7 / 5.4 |
| Stockfish | 2.9 / 2.6 | 3.9 / 3.6 | 4.5 / 4.3 | 4.9 / 4.7 | 5.3 / 5.1 | 5.7 / 5.6 | 5.8 / 5.8 |

Searches per node per band are about the same in both engines. Qapla searches moves 2 and 3 always at full depth
(99-100 %), 4 and 5 at 77-86 %; Stockfish searches move 2 at full depth in 33-41 %, moves 3-5 in 11-25 %. The node
factor gap is the reduction of moves 2 to 8, not the number of moves searched and not the late moves.

## Later moves by node type (2026-12-15, Volker asked for the LMR view per node type)

Qapla diag 949862e, Stockfish `sf-edges3-patch.py`, `tmp/long-tc/estat/movetypes.py`. Mean depth drop (1 + reduction;
below 1 = searched deeper), parent levels 8-11 (12-16 alike):

| type | engine | 2 | 3 | 4 | 5 | 6-8 | 9-15 | 16+ | share of later moves |
|---|---|---|---|---|---|---|---|---|---|
| PV | Qapla | 1.0 | 1.0 | 1.2 | 1.1 | 1.3 | 2.6 | 3.1 | 8 % |
| PV | Stockfish | 0.2 | 0.2 | 0.2 | 0.3 | 0.4 | 0.7 | 1.1 | 7 % |
| cut | Qapla | 1.0 | 1.0 | 1.3 | 1.6 | 2.9 | 5.2 | 5.5 | 24 % |
| cut | Stockfish | 4.5 | 5.4 | 5.9 | 6.2 | 6.4 | 6.6 | 6.8 | 35 % |
| all | Qapla | 1.0 | 1.0 | 1.2 | 1.2 | 2.5 | 5.0 | 6.1 | 68 % |
| all | Stockfish | 2.4 | 3.5 | 4.3 | 4.7 | 5.2 | 5.7 | 6.0 | 58 % |

Stockfish's reduction depends strongly on the node type: in cut nodes even move 2 loses about 3.5 plies; in PV nodes
later moves are searched about one ply deeper than normal and hardly reduced. Qapla reduces moves 2 to 5 practically
not at all in any node type and reduces late PV moves more than Stockfish.

## Move count pruning by node type (2026-12-15)

Qapla diag 934854b, Stockfish `sf-mcp-patch.py`, `movetypes.py` (dirs `treeq-edges5`, `treesf-edges4`). Share of all
move loop nodes (cut nodes that fail high early included) in which move count pruning has started by move 4-5 / by
6-8 / by 16+:

| level | type | Qapla | Stockfish |
|---|---|---|---|
| 2-4 | PV | 0 / 0 / 9 % | 14 / 39 / 59 % |
| 2-4 | cut | 0 / 5 / 13 % | 8 / 15 / 24 % |
| 2-4 | all | 0 / 2 / 24 % | 18 / 41 / 65 % |
| 5-7 | PV | 0 / 0 / 0 % | 0 / 0 / 27 % |
| 5-7 | cut | 0 / 0 / 8 % | 0 / 0 / 10 % |
| 5-7 | all | 0 / 0 / 25 % | 0 / 0 / 45 % |
| 8-11 | all | 0 / 0 / 9 % | 0 / 0 / 10 % |

Stockfish's move count pruning depends on move count and depth only, starts from move 4 at levels 2-4 and in PV nodes
too, and fades out above level 8. Qapla's is coupled to the reduction (lmr > depth), so it never starts before move
9 at any level, never in PV nodes above level 4, and reaches about the same share as Stockfish only at levels 8-11.

## The same at four times the time control (2026-12-15 evening)

Same builds and bench at 38.8+0.16 (dirs `treeq-edges5-tc4`, `treesf-edges4-tc4`), levels now up to 22. Patterns
unchanged at levels 2-16; at levels 17-22, mean drop for moves 2 / 3 / 6-8 / 9-15 / 16+:

| type | Qapla | Stockfish |
|---|---|---|
| cut | 1.0 / 1.0 / 2.8 / 5.0 / 5.4 | 4.2 / 5.3 / 6.6 / 6.9 / 7.0 |
| all | 1.0 / 1.0 / 2.5 / 4.9 / 6.0 | 2.7 / 4.0 / 5.6 / 6.1 / 6.5 |
| PV | 1.0 / 1.0 / 1.3 / 2.5 / 2.8 | 0.2 / 0.5 / 1.6 / 2.7 / 3.3 |

Stockfish's reduction of later moves keeps rising with the remaining depth (all nodes move 3: 3.0 / 3.6 / 4.0 at
levels 5-7 / 8-11 / 17-22, PV nodes too); Qapla's stays flat and at levels 17-22 even falls below its value at 12-16
(cut nodes, moves 6-8: 3.0 -> 2.8, 9-15: 5.6 -> 5.0, 16+: 6.2 -> 5.4). Move count pruning: the same picture as at
the bench time control in both engines. The flat late move reduction at large depth is the
intended effect of 132 (see Status) - not a topic. Median growth per iteration on these games: Qapla 1.43 (1.45 at 9.7 s).
