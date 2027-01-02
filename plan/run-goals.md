# Runs and their goals

Every run that is going, paused or planned, with the goal it serves. The goal decides the follow-up, see
`.claude/skills/run-supervision/SKILL.md`. Updated when a run starts, ends or changes its goal.

Overall goal: Qapla's own net, at the level of the Stockfish net in Qapla - about 500-600 Elo over the
hand written evaluation.

## Release 2.0 and net 2.1 (Volker, 2027-01-01) - the plan

1. **The experiments already agreed are finished with the old books:** the corrected target (in the tournament) and the Chess960
   quarter (in training).
2. **Release 2.0:** if the net with the corrected target proves better than the best net (45.98 %) in the tournament, it becomes the
   official release 2.0, which is shipped. Candidate (Volker 2027-01-01): **2.0.0-008**, this net with the
   search of 1.1-043.
3. **Net 2.1 - only the book without the massively lost positions from here on:** `100m-pruned-dead50.bok` (87,655,180 leaves,
   153,921,422 positions, `src/nnue-data/generated-data.md`, "The big book thinned"). It is evaluated from scratch by the net of release
   2.0, depth 9, on the Mac mini as soon as that is free (`tmp/book21/eval.sh` there, 10 engines, resumable). Shared with
   the Studio since 2027-01-01 11:59, searched by 2.0.0-007 with the new net (Volker: goes on as it is). The evaluation by
   2.0.0-003, a third done, is not continued. The ten part books and the full 100 M book are no longer used for new trainings.

4. **Games of generation 2 (Volker 2027-01-02):** the evaluation is done (2027-01-02 11:59). Since then Qapla NNUE 2.0 plays itself at depth 9 from two
   quarters of part 3 - the original part 3 without the lost positions -, Mac mini and Studio, 2,191,257 games each, until about 2027-01-04. Goal: training data for net 2.1.
   The final 2.0 (2.0.0-009) plays the 15 opponents on Linux meanwhile.

**The quarters of a part are no cross-section of it.** The split into ten parts takes every tenth leaf, but the quarters were cut
one after the other from a book sorted by the first move. Counted in all games of the parts 01 to 03: quarter 1 holds a3 b3 c3 d3 e3,
quarter 2 f3 g3 h3 a4 b4, quarter 3 c4 d4 e4 f4 g4, quarter 4 Nc3 Nh3 Na3 Nf3 h4. So the best net saw games against Spike (03a, 03b)
from ten first moves only, and a replaced quarter 1 replaces games with a3 to e3 only. A section of the next book has to be spread
over the whole book.

## Training experiments on the best net (Volker, 2026-12-28) - current order

Base of all: the best net q1234-02abcd-03ab-l16-no16-b75 (2.0.0-005), its data, trainer and command; each experiment
changes one factor. Every net is measured in one tournament on Linux: against the 16 opponents of release20, 30+0.15, 30 engines in
parallel, 100 games x 10 rounds per opponent, `tmp/r20-tournament/`. First run there: **Qapla 2.0.0-007**, the search of 1.1-039
with the best net - the reference for the nets.

**Reference value: Qapla 2.0.0-007 47.81 %, 2585 +- 4** (finished 2026-12-29 18:35, 16000 games, 42.5 % draws, no loss on time).

| opponent | Elo | score of the opponent |
|---|---|---|
| Tcheran 10.0 | 2813 +- 19 | 78.80 % |
| akimbo 0.7.0 | 2687 +- 17 | 64.25 % |
| Carp 3.0.0 | 2683 +- 17 | 63.65 % |
| Koivisto 6.0 | 2660 +- 16 | 60.60 % |
| Leorik 3.2.1 | 2656 +- 15 | 60.00 % |
| Marvin 6.3.0 | 2641 +- 15 | 58.00 % |
| Renegade 1.0.0 | 2640 +- 16 | 57.85 % |
| Minic 3.24 | 2603 +- 16 | 52.60 % |
| Weiawaga 6.0.0 | 2598 +- 16 | 51.85 % |
| Halogen 11 | 2597 +- 16 | 51.75 % |
| Velvet 5.1.0 | 2595 +- 16 | 51.35 % |
| Stockfish 8 | 2569 +- 16 | 47.60 % |
| Viridithas 8.1.0 | 2562 +- 17 | 46.65 % |
| Avalanche 2.1.0 | 2466 +- 17 | 33.45 % |
| Counter 5.5 | 2454 +- 17 | 31.95 % |
| Black Marlin 7.0 | 2392 +- 20 | 24.70 % |

Black Marlin lost 537 of its 1000 games on time, Avalanche 10, Renegade 2. The nets to come play under the same conditions, so
the comparison between them stands; the absolute score of Qapla is a little too high through Black Marlin (45.98 % without it).

**From 2026-12-30 on (Volker): all nets play in this one tournament**, each as a further engine with the gauntlet flag, the binary of
2.0.0-007 with the option `NnueFile`, and without Black Marlin. The reference is therefore **45.98 % of 15000 games, 2574 +- 4**.

| net | score, 15000 games | Elo | time losses of the opponents |
|---|---|---|---|
| 2.0.0-007, the best net | 45.98 % | 2574 +- 4 | |
| experiment 1, quarter 1 by HCE 1.1-039 (md5 3a98e034) | 45.76 % | 2572.4 +- 4 | Avalanche 5, Renegade 1 |
| **corrected target, 03ab-l16-no16-b75-rs135 (md5 8f6d1267)** | **49.09 %** | | Avalanche 7, others 3 |
| experiment 2, quarter 1 by Chess960 games (md5 ab04e5a1), 11843 games | 46.55 %, the same mix for 2.0.0-007 45.95 % | | Avalanche 10, Renegade 1 |

1. **New HCE for a quarter:** quarter 1 of part 01 (2,252,716 games) is played anew by Qapla HCE 1.1-039 against itself, depth 9,
   and replaces the same quarter of the old HCE (53f972f). New games, not only new values, so that the WDL is new too - in the
   games and in the book file. Playing on the Studio since 2026-12-28 22:58, see `src/nnue-data/generated-data.md`.
   **Result 2026-12-30 18:06: no measurable difference**, the two nets lie within their error. The quarter is 6 % of the data.
2. **Asymmetric Chess960:** an equal amount of games with 1.1-039 from Chess960 start positions in which the two sides differ and
   the kings do not stand opposite each other, for chaotic games. Replaces a quarter in the same way.
They are done in this order.

**Failed, 2026-12-31: the loss at value scale 120.** +400 scores 97 % in our games, not the 73 % of sigmoid(value / 400), so the best
net was trained anew with `--value-scale 120`, everything else unchanged. The mistake: at 120 the values of a decided position are
all close to one, the loss no longer tells them apart (700 for 1100 costs 5000 times less than at 400) and the net loses the values
of the pieces: a missing queen 607 instead of 1104, queen and rook 671 instead of 1356. In the tournament clearly weaker than the best net,
about 19 Elo (+-7): 43.4 % against 46.0 % after 9750 games, then stopped (Volker). It could have been worked out beforehand: the output with the
smallest loss for a value of 1100 is 784 at scale 120 and 1208 at 400. The branch `value-scale` stays unmerged.

**Result 2027-01-01, comparison only: our best net as the start, trained on with Lc0 games alone (Volker's idea).** 800 further epochs
from the best net (`--start-from`, trainer 6.4.0, lr 4.375e-4, gamma 0.995) on the Lc0 games of `docs/nnue-training.md`. Stopped
after 5810 games, when the next net was ready: 60.2 %, against the same mix of opponents 57.7 % for the net trained on the Lc0 games
only and 45.9 % for the best net - about 18 Elo (+-9) before the first and about 100 before the second. So a start from our own
games helps the net with the foreign ones. It learned from foreign evaluations and is never part of Qapla.

**The corrected target (Volker), trained 2027-01-01 03:36 to 07:44, in the tournament since 07:46.** The result of a game counts only by what
it differs from the usual result of the value, so that it does not pull every advantage up any more. "Usual" is measured by the
static evaluation of the HCE in its own games, sigmoid(value / 135): +400 scores 94.7 %. Worked out beforehand with the code of the
trainer on real positions: 100 is learned as 104 instead of 148, 400 as 392 instead of 512, 1100 as 1096 instead of 1216. The best net
is trained anew with `--result-scale 135` (trainer 6.5.0, branch `result-scale`) and the book file mixed on the same curve, nothing
else changed. Goal: does the net get stronger when value and result no longer contradict each other?
Held back 0.001488. Piece values of the finished net: pawn 131, knight 450, bishop 480, rook 549, queen 995, queen and rook 1069.
**Result 2027-01-01 18:31: clearly stronger, 49.09 % against 45.98 % of the best net**, 15000 games each, about 22 Elo (+-6), ahead
against all 15 opponents. It is the new best net and the net of release 2.0 (2.0.0-008). The Chess960 net plays since 18:32,
2.0.0-008 after it (Volker).

**Both changes together (Volker 2027-01-01):** q1c960-q234-02abcd-03ab-l16-no16-b75-rs135, the corrected target and the Chess960 quarter,
still on the old books, trained on the Studio 2027-01-01 21:55 to 2027-01-02 03:04 (held back 0.001565; pawn 131, knight 451, bishop 498, rook
564, queen 999). In the tournament since 03:06, the first one played in the GUI by remote control (`tmp/keep/gui/nettour.py`). When it is done the tournament on Linux changes to
it at once, even if the Chess960 net has not played all its games. Compares with 49.09 %: does the quarter still help with the corrected
target? **Stopped by Volker 2027-01-02 09:43 after 9188 games: no gain**, 48.33 % against 49.35 % of the net without the
quarter, about 7 Elo behind (+-7). The Chess960 games are not used any further; the net of release 2.0 stays the one of 2.0.0-008.

**The Chess960 quarter alone, stopped 2027-01-02 03:05 after 11843 games:** 0.6 points ahead of the net without it, about 4 Elo (+-6). No
proven gain; a loss of any size is unlikely.

**Dropped (Volker 2026-12-31): leaving out positions with tactics**, that is positions whose own evaluation differs by more than
300 cp from the depth 9 value, so that the net does not learn a forced win of material. The static values of the best net and of the
HCE that played the games were compared on 15.1 M positions of the training games. Read by hand, the outliers are not single
combinations the net foresees but values the HCE lacks: passed pawns before promotion and against a minor piece, won endgames, and
with many pieces the sum of threats, pins and king attack. The filter would remove just what the net knows better than the HCE, and
no rule was found that separates tactics from it. The examples are a list of gaps in the HCE.

## The strategy (Volker 2026-10-18): all methodology with HCE first, then generation 2

Generation 2 (games and labels from the best net) is the larger lever, but it is planned only once everything is
known that can be learned faster with HCE data: how much data pays, how to train it (epoch size, length, blend and
its distribution, book), with which parameters. With HCE the sets are fastest to make; generation 2 should then need
only fine adjustment. Open with HCE, among others: the data quantity curve (a second and further 10 M sets from the
100 M book), training length against data size, the WDL weight by bucket.
**More data (Volker 2026-10-20):** the 100 M book is evaluated (2026-10-20 18:32) and split into 10 parts; part 01 is
played on the Mac Studio since 18:45 (12 games, depth 9, HCE, labels and results as the 10 M set) - the second
10 M set. Then the data quantity curve and the blend again with more data.
**The data quantity curve, step by step (Volker 2026-10-21):** whenever another quarter of a 10 M part book is played
(2.5 M games), the Mac Studio trains a net exactly as the current best (final1, Qapla 2.0.0-001: its data, its
options, 40 M per epoch) plus the data of all quarters finished so far - the data grows step by step, in the
expectation that every step brings more Elo. Each net then plays a tournament of 20000 games against 2.0.0-001 with
the settings of the 10000-game reference tournament (`test/tournament/strength-reference.ini`, 10+0.05) - always on Linux, so that the M4 and the Studio keep playing games until no more gain is seen.
2.0.0-001 stays the fixed opponent of every step. This goes on through the quarters of part 01 and further parts of
the 100 M book until **two versions in a row fail to reach 5 Elo more than the best version so far** - the 5 Elo
count absolutely, the error bars are ignored for this rule. Quarter 1 of part 01 = openings 1-2.5 M (Studio, about
2026-10-23 02:00), quarter 4 = openings 7.5-10 M (M4, about 2026-10-25 06:30).
**Step 1, q1** (2026-10-22): final1's data with the 100 M book instead of the 10 M book (Volker 2026-10-22) plus quarter 1
(2,252,716 games), `tmp/book100m-d9/train-curve.sh q1 ...` on the Mac Studio from 23:17 (trainer 3.3.0, the train.py call
of final1 character for character), net `test/nnue/nets-q1-40m-v3.3.0/`; then 20000 games against 2.0.0-001 on Linux
(`tmp/curve/tournament.sh`). **Result (2026-10-23 13:10): q1 2604.8 +/-3, 2.0.0-001 2595.2 +/-3, 20000 games, q1 51.38 %, draws 57.2 %
- q1 is 9.6 Elo ahead, more than 5: the best version so far.** The next step has to reach 5 more than q1, i.e. at least
+14.6 against 2.0.0-001.
**Do the old sets 1-6 still help once there is enough new data? (Volker 2026-10-23)** They may help now only because
the depth-9 WDL data is still small; with "enough" of it they may help, be neutral or even hurt. First point: q1-no16,
q1 without sets 1-6 (`tmp/book100m-d9/train-curve-no16.sh`, Studio from 09:58), into the same gauntlet against
2.0.0-001. One comparison says how it is now; the trend over the steps of the curve answers the question. **Every step of the curve is trained twice** (Volker 2026-10-23): with and without sets 1-6, both into the
gauntlet against 2.0.0-001; once the lead of the old sets is gone or turns, they are left out. **Step 1 (2026-10-23 23:45, gauntlet tmp/curve/q1.state, 20000 games each): q1 2609.2 +/-3, 2.0.0-001 2599.6
+/-2, q1-no16 2591.1 +/-3 (48.78 %, draws 55.4 %)** - without sets 1-6 the net is 8.5 Elo below 2.0.0-001, with them
9.6 above: at this amount of new data the old sets help by about 18 Elo (two measurements, about +/-4).
**How long data is generated (Volker 2026-10-24):** on until the version without sets 1-6 has gained less than 5 Elo
over two consecutive quarters together. When a machine runs out of games it goes on with the next part book: the M4,
after quarter 4 of part 01, plays quarter 1 of part 02 (pruned leaves 1-2,252,836 = original 1-2,500,000,
`tmp/book100m-d9/play-02a.ini`, started by `next-02a.sh` once part 01d ends with exit 0). Part 02's quarter borders in
its pruned book: 2,252,836 / 4,507,289 / 6,760,142.
**HCE-HCE data ends with part 02 (Volker 2026-10-25).** Then part 03 is played **Qapla HCE against Spike**, depth 9;
the labels are each engine's own values for its own moves (Qapla's for Qapla's, Spike's for Spike's). Spike is also
Volker's engine, so its values may go into the training (the exception to "no external evaluation") - the point is
to see whether that makes a difference. One game per leaf, Qapla alternately white and black (Volker 2026-10-25).
**Step 2 = quarters 1, 2 and 4 together (Volker 2026-10-24):** a training takes ~4 h, so quarter 2 (Studio, ~24.10.
18:20) and quarter 4 (M4, ~25.10. 03:30) are trained as one step instead of two - one point of the curve fewer, but
no training that the next result makes superfluous; q124 and q124-no16 one after the other, then both into the
gauntlet. **q124 (2026-10-25 16:15, 20000 games): 2601.7 +/-3 against 2.0.0-001 2599.1 +/-2 (50.38 %, draws 57.1 %) - 2.6
Elo ahead, q1 9.6: about 7 below q1 (two measurements, about +/-4). The first version that does not reach 5 more than
the best (q1).** **q124-no16 (2026-10-26 09:29, 20000 games): 2596.9 +/-3 against 2.0.0-001 2599.8 +/-2 (49.57 %, draws 55.4 %) -
2.9 Elo below, q1-no16 was 8.4 below: without sets 1-6 the step gained 5.5 Elo (quarters 2 and 4 together, two
measurements about +/-4), so data generation goes on. The lead of the old sets: 18.0 at step 1, 5.6 at step 2.** **Step 3, q1234 = all of part 01 (2026-10-27 11:58, 20000 games): 2606.0 +/-3 against 2.0.0-001 2598.6 +/-1
(51.07 %, draws 56.5 %) - 7.4 ahead, q1 9.6: the second version in a row that does not reach 5 more than the best
(q1). By Volker's rule the curve with sets 1-6 ends here, q1 stays the best.** q1234-no16 (paused at epoch 584 while
the Studio is used for images) decides how data generation goes on. **q1234-no16 (2026-10-28 13:50, 20000 games):
2599.2 +/-3 against 2.0.0-001 2598.8 +/-1 (50.06 %, draws 56.0 %) - +0.4, q124-no16 -3.0 in the same table: quarter 3
gained 3.4 without sets 1-6, the step before (quarters 2 and 4) 5.5. The lead of the old sets: 18.0, 5.6, 7.0.**
**Step 4, without sets 1-6 only: q1234-02b-no16 = q1234-no16 plus quarter 2 of part 02 (2026-10-29 14:01, 20000
games): 2604.2 +/-3 against 2.0.0-001 2598.2 +/-1 (50.87 %, draws 55.6 %) - +6.0; q1234-no16 +0.4 and q124-no16 -3.0
in the same table: the quarter gained 5.6, quarters 3 and 02b together 9.0 - data generation goes on. q1234 (with
sets) +7.4.** **Step 5, q1234-02ab-no16 = plus quarter 1 of part 02 (2026-10-30 13:21, 20000 games): 2606.0 +/-3
against 2.0.0-001 2597.4 +/-1 (51.24 %, draws 55.6 %) - +8.6; in the same table q1234-02b-no16 +6.1: quarter 02a
gained 2.5, quarters 02b and 02a together 8.2 - data generation goes on. Without sets 1-6 the net is now level with
q1234 (with them, 2604.8): the lead of the old sets is gone (18.0, 5.6, 7.0, 1.4, -1.2).** **Step 6, q1234-02abc-no16 = plus quarter 3 of part
02 (2026-10-31 14:37, 20000 games): 2608.7 +/-3 against 2.0.0-001 2596.4 +/-1 (51.76 %, draws 56.0 %) - +12.3, first
place of the gauntlet (q1 2606.1); in the same table q1234-02ab-no16 +8.7: quarter 02c gained 3.6, quarters 02a and
02c together 6.2 - data generation goes on.** **Step 7, q1234-02abcd-no16 = all of part 02 (2026-11-03 13:25, 20000
games): 2605.2 +/-3 against 2.0.0-001 2595.9 +/-1 (51.34 %, draws 56.7 %) - +9.3; in the same table q1234-02abc-no16
+12.3 and q1234-02ab-no16 +8.6: quarter 02d -3.0, quarters 02c and 02d together +0.7 - below the 5 of Volker's stop
rule for the data generation (2026-10-24).** The HCE-against-HCE data had ended with part 02 anyway (Volker
2026-10-25); part 03 (Qapla HCE against Spike) runs on as its own experiment. (The Studio trains only between 23:00 and 05:30 and not while Volker's image jobs run, Volker
2026-10-28; two starts were aborted for that.)
**Qapla 2.0.0-002 (Volker 2026-10-28): q1234 is the final net of generation 1, Qapla data only.** Embedded as the
default net (tag 2.0.0-002); Linux build (NATIVE=1, QAPLA_USE_NNUE) `new-versions/Qapla-2.0.0-002` and
`~/chess/release20/engines/qapla20_002`. Embedded net and NnueFile give identical nodes on the M4 and on Linux.
**WDL weight 0.75, q1234-02abcd-no16-b75 (Volker 2026-11-03) = q1234-02abcd-no16 with blend 0.75 instead of 0.80, the
one factor (data, trainer 3.3.0 and every other option identical, checked on the log; 2026-11-04 13:51, 20000
games): 2608.1 +/-3 against 2.0.0-001 2595.2 +/-1 (51.86 %, draws 55.5 %), first place; q1234-02abcd-no16 (0.80)
2604.5 +/-3 in the same table - 3.6 apart, a difference of two figures of +/-3 carries about +/-4.** By Volker's plan
the blend that did better goes on: the Spike data are tried with 0.75 (q1234-02abcd-03a-no16-b75).
**Qapla 2.0.0-003 (Volker 2026-11-04): q1234-02abcd-no16 (blend 0.80) embedded** (tag 2.0.0-003; embedded net and
net file, M4 and Studio builds: identical nodes and scores, 3 positions, depth 16) - the engine of the generation 1
evaluation of the big book (src/nnue-data/generated-data.md).
**Qapla 2.0.0-004 (Volker 2026-11-10): q1234-02abcd-03a-no16-b75 embedded** - the best of the curve gauntlet (2619.6
+/-3; 02ab-03a 2619.4) - as a new test release: tag 2.0.0-004, Linux build `make Release -j
EXTRA_DEFINES="-DQAPLA_USE_NNUE" NATIVE=1` (md5 b14ae109...) in `~/chess/release20/versions/qapla20_004` (first put into `engines/`, the opponents - moved) and
`new-versions/Qapla-2.0.0-004`; embedded net and net file identical in nodes and scores (3 positions, depth 16), the
2.0.0-003 net different (and equal to qapla20_003). A first plain `make Release -j` gave the HCE engine (2.7 MB) - the
nnue build needs the define.
**2.0.0-004 against the 16 opponents of release20** (Volker, qcg on Linux, 2026-11-10 10:35 to 11-11 04:25, 1000 games
each, the same set 2.0.0-001 played in October, `~/chess/release05/qapla050-test.pgn`): 30.7 % against 29.2 % for
2.0.0-001 - **+12.8 Elo (about +/-7)**. Directly against 2.0.0-001 the same net had given +28.9 (curve gauntlet): against
other engines less than half of it remains. Per opponent from -1.0 % (Black Marlin, Minic, Counter) to +3.8 % (Velvet).
**Spike data, q1234-02abcd-03a-no16-b75 = q1234-02abcd-no16-b75 plus quarter 03a (Qapla HCE depth 9 against Spike
1.4.3 depth 8, both colours per leaf, 4,505,978 games; Volker 2026-11-03; 2026-11-05 13:07, 20000 games):
2622.2 +/-3 against 2.0.0-001 2593.3 +/-1 (54.14 %, draws 55.4 %), first place; q1234-02abcd-no16-b75 2606.3 +/-3
in the same table - 15.9 apart (a difference of two figures of +/-3 carries about +/-4).** Volker 2026-11-05: the
Spike experiment works, the Spike games go on (03c on the Studio). Next, to tell "more data" from "other data":
q1234-02ab-03a-no16-b75, quarters 02c and 02d out for 03a (28,032,134 games in the book WDL against 28,038,016).
**More data or other data, q1234-02ab-03a-no16-b75 = 02c and 02d out, 03a in (2026-11-06 12:54, 20000 games):
2620.5 +/-3 against 2.0.0-001 2591.8 +/-1 (54.12 %, draws 54.5 %); in the same table q1234-02abcd-03a-no16-b75 2620.6
and q1234-02abcd-no16-b75 2604.7.** At the same amount of data the Spike quarter in place of two HCE quarters gives
15.8 (difference of two figures of +/-3: about +/-4); the two HCE quarters on top give 0.1. The gain comes from the
other data, not from more data. Next (Volker 2026-11-06): 03a relabelled by Qapla HCE, to tell Spike's values from
the games themselves.
**q1234-02abcd-03ahce-no16-b75** (Studio, from 2026-11-09 03:57, Volker: start at once whatever the hour): as
q1234-02abcd-03a-no16-b75 with `p03q1hce` (the 03a games valued by Qapla HCE depth 9) for `p03q1` (valued by Spike) -
trainer 3.3.0 at 5df1414 as there, the data list identical but for that file. Goal: tell whether the gain of 03a comes
from Spike's values or from the games. Then the 20000 games against 2.0.0-001 on Linux, in the table of 02abcd-03a.
Stopped 05:52 at epoch 368 for Volker's video job (the watcher's rule); taken up with `--resume` at 07:24 once the
job was done (`train-q1234-02abcd-03ahce-no16-b75-resume.sh`, same command and data, the data stream starting fresh).
Stopped again 07:40 at epoch 419 for the next video job; taken up again 08:57 on Volker's go (epoch 420 on).
Done 11:01 (exit 0; epoch 800: loss 0.001544, held back 0.001623); e800 md5 c97a99e1..., on Linux as
`test/nnue/nnue-q1234-02abcd-03ahce-no16-b75-40m-v3.3.0-e800.nnue`, joined the curve gauntlet 11:02 (20000 games).
**Result (2026-11-09 20:35, 20000 games): 2614.5 +/-3** (53.42 %, draws 55.3 %); in the same table
q1234-02abcd-03a-no16-b75 (Spike's values) 2619.6, q1234-02abcd-no16-b75 (without 03a) 2603.7, 2.0.0-001 2590.7 +/-1.
Of the 15.9 that 03a gives, 10.8 (difference of two figures of +/-3: about +/-4) remain with Qapla's own values: most
of the gain comes from the games. Spike's values add 5.1 (+/-4) on top - just beyond the error of a difference.
Caveat: the relabelling searched in reverse, so Qapla's own moves changed their values too - this is Spike forward +
Qapla forward against Qapla reverse throughout; whether reverse values themselves help or hurt is what the p02q1/p02q2
reverse run tests.
**Reverse values for part 02, quarters 1 and 2** (Studio, from 2026-11-09 08:37, Volker): the 4,507,289 games of
`p02q1` and `p02q2` (Qapla HCE against itself, depth 9) valued again by the same engine at the same depth in reverse
(qet 291af9d `--analysis direction=reverse book=skip`) - a value that knows how the game went on sees a bad position
as bad earlier. Does that train a better net than the value of the game? The games are taken from the training
files (`gam2pgn values=true`), so they are exactly the trained ones; `tmp/relabel02ab/run-relabel02ab.sh` (resumable),
46 chunks, ~18 games a second, then `book100m-d9-p02q1rev-wdl.gam` and `-p02q2rev-wdl.gam`. Test before (20 games):
all matched, book end unchanged, e.g. a game ending in a repetition valued 0.00 from move 11 instead of +0.29.
Comparison: q1234-02abcd-no16-b75 with p02q1/p02q2 replaced by their reverse twins, against q1234-02abcd-no16-b75.
Relabel done 2026-11-11 23:46, converted 23:47: 2,252,836 and 2,254,453 games, moves and valued moves and file sizes
exactly as the originals; chunk 1 (100,000 games) matched by moves: all matched, same results, same valued moves,
reverse - forward mean +0.0013, mean |diff| 0.0114 win probability, 97 % within 0.05. Training
q1234-02abcd-rev02ab-no16-b75 (trainer 4.0.0 at 60d16a3, without --sqr identical to 3.3.0 of the baseline; same book
file) started 2026-11-12 00:48 on the Studio, then 20000 games on Linux after the sqr gauntlet. **Result (2026-11-12 22:56,
20000 games): 2606.5 +/-3** against q1234-02abcd-no16-b75 (the same with the values of the games) 2602.9 - 3.6 more,
inside the error of a difference (about +/-4): the reverse values bring nothing measurable. With 03ahce (2613.8 against
03a's 2618.8, -5) this says the -5 there came from Qapla's values against Spike's, not from the direction. Stopped 02:21 at epoch
301 for Volker's image/video jobs (watcher), taken up 02:51 with `--resume` once they had been gone 10 minutes
(`train-q1234-02abcd-rev02ab-no16-b75-resume.sh`, same command, data in the same order). Done 05:24 (exit 0;
e800 loss 0.001418, held back 0.001505 - not comparable with the baseline's 0.001480, the held back targets are other
values). md5 ad0939cc..., in milestones on all three machines, Studio training dir deleted. On Linux
`tmp/curve/after-sqr-rev02ab.sh` joins it (join.sh, 2.0.0-001 binary as the baseline) as soon as the sqr gauntlet's qet
has ended (~07:00). The Studio's CPUs, free again, play quarter 03c on from 1,267,983 games (05:26, no machine idle). Relabel in/ and out/
(20 GB) deleted.
**Architecture: the first layer activated twice (Volker 2026-11-11, "teste das verdoppeln")** - Stockfish's pair:
every output x of L1 goes to L2 as `min(x^2, 1) * 127/128` and as `clamp(x, 0, 1)`, so L2 reads 64 inputs instead of
32; the square keeps an output below zero alive. Trainer 4.0.0 `--sqr`, net format QAPLANN4, the engine reads it
(checks in the CHANGELOG entry: without `--sqr` bit-identical to 3.3.0, trainer and engine equal on 400 positions,
old nets 207,841,327 nodes before and after). Net **q1234-02abcd-03a-sqr-no16-b75**: the command and data of
q1234-02abcd-03a-no16-b75 (2.0.0-004, 2619.6) with `--sqr` the one factor (`tmp/book100m-d9/train-q1234-02abcd-03a-sqr-no16-b75.sh`,
Studio, on Volker's request beside the reverse relabel). Then the 20000 games against 2.0.0-001 on Linux, in the
table of 02abcd-03a - with a Linux build of this commit, since only it reads QAPLANN4. Not tested yet with it: the
skip output of L1 straight to the result, and the pairwise multiplication in the accumulator (each its own factor).
Started 07:43 (07:10 started beside a video job by mistake and stopped after 10 s, no epoch); done 12:12, exit 0, 17 s
an epoch beside the relabel. e800: loss 0.001514, held back 0.001595 (2.0.0-004's net: 0.001520 and 0.001601). md5
ea1042bd..., in milestones (M4/T7, Studio; Linux when awake), Studio training dir deleted. Trainer and engine equal on
300 positions of the net. About 5-8 % fewer nodes a second than 004's net (M4 under load, 8 s from one position,
two runs each) - the games decide. Next: Linux build of 60d16a3 or later (reads QAPLANN4), then the 20000 games.
Linux on again 11.11. evening: build d1db6ba (`new-versions/Qapla-d1db6ba-sqr`), with 2.0.0-004's net node for node
like `Qapla-2.0.0-001` (3 positions, depth 16) - so the build is no second factor; the sqr net loads (depth 12 from the
start: 141,036 nodes against 116,124 with 004's net). Joined the curve gauntlet 21:28 with `tmp/curve/join-bin.sh`
(join.sh with the binary as an argument), 20000 games.
**Result (2026-11-12 07:00, 20000 games): 2604.1 +/-3** (52.04 %, draws 55.3 %); in the same table
q1234-02abcd-03a-no16-b75 (the same without --sqr) 2618.7, 2.0.0-001 2589.9 +/-1. The doubled activation costs 14.6
(difference of two figures of +/-3: about +/-4) - although its held back loss was lower (0.001595 against 0.001601);
part of it may be its 5-8 % fewer nodes a second. Not kept; the MoE net builds on the net without it.
**Order of the next runs (Volker 2026-11-11 21:40):** 1. the reverse values of 02a/02b instead of the originals,
trained and tested (q1234-02abcd-rev02ab-no16-b75); 2. quarter 03b (Spike against HCE, M4, done ~13.11. 00:00)
added to the training and tested; 3. the MoE net: the accumulator 256 + 16, a router (the 16 extra values of both
perspectives, 32 -> 16) picks the top 2 of 16 experts of 16 neurons (512 -> 16 each), so L1 computes 32 outputs as
now; every expert has its own L2 weights (16 -> 32), the two chosen ones' contributions summed with the router's
weights - in place of the buckets by piece count, a load-balancing term in the training (A3/A4 below). One factor
against the best net with buckets on the same data (on sqr if sqr wins).
**MoE training started 2026-11-12 06:22 (Volker: "fange an zu trainieren", before the M4 finishes 03b):**
q1234-02abcd-03a-moe-no16-b75 = the command and data of q1234-02abcd-03a-no16-b75 (2.0.0-004, 8 buckets, 2619.2) with
`--stacks 1 --moe` in place of `--stacks 8`, the one factor; trainer 5.0.0 at 9abe486 (without --moe identical to
the 3.3.0 of the baseline), balance 1e-3; based on 004 and not on sqr, which stays below it (2605 +/-3 after 17,600
games). Studio, ~21 s an epoch beside 03c, done ~11:15; experts evenly used from epoch 2 (6.1-6.4 % each). Engine:
a build with `-DQAPLA_NNUE_MOE` (accumulator 272); then 20000 games on Linux after the rev02ab gauntlet.
Done 11:46 (exit 0; e800 loss 0.001527, held back 0.001608 against 004's 0.001520/0.001601); md5 d4f4d5ce..., in
milestones on all three; quantized router picks the float router's experts in 396 of 400 positions, values 11 apart
on average. Joined the Linux gauntlet 12:03 on Volker's word ("direkt in den linux test"), build 60d4dc2 with
QAPLA_NNUE_MOE (`new-versions/Qapla-60d4dc2-moe`; with the net 142,819 nodes at depth 12 from the start, without it
132,488): rev02ab's qet stopped at 10,566 games and restarted from the state with both - qet plays round by round,
so the MoE net plays alone until it reaches rev02ab's round (~105), then both share the machine.
Speed (Linux, one thread, 6 s from one middlegame position, beside the gauntlet, two runs each): the MoE build
with its net 1.25-1.27 M nodes a second, 2.0.0-001 with 004's net 1.43 M - the MoE engine is about 12 % slower
(accumulator 272 wide, the router computed in scalar int64, the experts' layers in pieces of 16).
**Result: stopped 14:27 on Volker's word ("die version ist klar schwächer") at 4,900 games: 2589.3 +/-7** against
q1234-02abcd-03a-no16-b75 (the same with the 8 buckets) 2619.5 - about 30 below (+/-8), of which the 12 % fewer nodes
a second explain only a part. The state before it joined was put back (`q1.state.before-...-moe-...`, the aborted one
kept as `q1.state.moe-aborted`), so the table holds no MoE games; rev02ab plays on alone from 10,562 games.
**Where Spike evaluates better (Volker 2026-11-12):** 50,000 games of 03a (part-03a-s8-p1.pgn), every position searched
again by Qapla HCE depth 9 forward (`tmp/spikecmp/`, the Studio 11:45-12:42, 03c paused meanwhile); 2,527,242
positions with Spike to move: Spike's game value (depth 8) against Qapla's (depth 9), each turned into a win
probability by its own fitted scale (Spike 130 cp, Qapla 140 - practically the same), paired Brier score against the
game result, positions with less than 30 cp between the two values left out (Volker: noise); found on the first 25,000
games, confirmed on the second. Spike better: minor piece endings (by far the most), rook endings (R v R), the phases
of 0-8 pieces, rook v minor and other endings with up to 4 officers (slightly) - as Volker expected: endings with
pawns and few pieces. Qapla better: the middlegame with queens and the phases of 13+ pieces (rising to the opening);
the two depths (Spike 8, Qapla 9) were chosen for equal strength and say nothing about who searched more. Only
different: positions with a passed pawn. Pure pawn endings (no pieces): with up to 4 pawns Qapla better, with more
not confirmed (the two halves disagree). Results in `tmp/spikecmp/result.txt` on the Studio.
Split by pawns (Volker: Spike is better where pawns are left): minor and rook endings with pawns Spike better, without
pawns the two values nearly always agree (2-7 % of the positions 30 cp apart); R v minor without pawns Qapla better;
other pawnless endings (e.g. Q v R) Spike better. Further (Volker): opposite-coloured bishops (B v B, with pawns,
38,009) Spike clearly better; same-coloured bishops not confirmed; B v N with pawns Spike better; an advanced passed
pawn (6th/7th rank) Spike better in endings (349,146), Qapla in the middlegame; an outside passed pawn (3+ files from
every enemy pawn) Spike better in endings, Qapla in the middlegame. `result2.txt`, `result3.txt` beside it.
Direction of the errors (`direction.txt`; positions 30+ cp apart; in win probability): Qapla HCE is too sure of the
side it favours - the advantage too high - in rook endings (+0.066, Spike -0.008), opposite-coloured bishops (+0.064,
Spike +0.004), minor endings (+0.037/+0.011), positions of 0-8 pieces (+0.085 to +0.109 against +0.013 to +0.024),
pawnless other endings (+0.131/+0.009), endings with an advanced passed pawn (+0.041/+0.013) - the drawish endings it
does not see as drawish. Rook v minor with pawns: HCE slightly too cautious (-0.010, Spike +0.005). By the owner's
side: an advanced passed pawn valued too high by HCE (+0.020, Spike +0.006); bishop v knight: the bishop's side too
low by HCE (-0.014) and too high by Spike (+0.014); outside passed pawn: HCE +0.007 too high, Spike -0.008 too low.
How the choice comes about (Volker 2026-11-12): the router starts random and assigns positions to untrained experts;
each expert is then trained only on what it was given and becomes good at exactly that - the assignment confirms
itself. The router only learns which of its two chosen experts fits better, never whether another would have become
better. Measured on the run (20,000 positions of 03a): choices changed between e100 and e200 for 18 %, e400-e500
1.5 %; the experts split by game phase - which a random router does by itself, its inputs being sums over the
pieces on the board. Each expert 6.2-6.3 % of the choices in training, 52-62 of the 120 pairs used.
Why a chosen expert is never punished enough to be switched (Volker: "das funktioniert anscheinend nicht"): the
straight-through factor uses the softmax share renormalized over the two chosen experts, so the gradients of their
two logits are equal and opposite, p1 p2 (contribution1 - contribution2): only the difference between the two is
trained. Two chosen experts that are both wrong in the same way get no gradient at all, and no third one moves up.
**Next factor:** the share from the full softmax over all 16 (Switch Transformer) - a harmful chosen expert loses
share against all others, its logit falls until another overtakes it. One line in the trainer, the engine unchanged.
**Built (Volker 2026-11-12: "baue ein bestrafungsverfahren das funktioniert" - and check during the training that the
choice changes clearly in the first states and then converges):** trainer 5.1.0 `--moe-share full` (af9652a; the
default `pair` identical to 5.0.0); every MoE epoch line ends with `switched x %` on 16,384 fixed held back
positions. Net q1234-02abcd-03a-moefull-no16-b75 = q1234-02abcd-03a-moe-no16-b75 with `--moe-share full`, the one
factor; queued on the Studio (`tmp/book100m-d9/after-moe-moefull.sh`) to start when the pair run ends (~11:50).
Started 11:56; `switched` per epoch (16,384 fixed positions): 43 % at epoch 2, ~20 % at 20, 13-16 % at 69, 8-9 % at
143, 2.6-3.2 % at 290, 1-2 % at 365, 0.5 % at 510, 0.2-0.3 % at 660, 0.07-0.16 % at the end - changing clearly at
first, then converging, as asked (the pair run: 18 % between e100 and e200 together). Stopped 16:50 at epoch 724 for
Volker's image/video jobs, taken up 17:07 with `--resume` (`train-q1234-02abcd-03a-moefull-no16-b75-resume.sh`);
done 17:38, exit 0: e800 loss 0.001548, held back 0.001614 (pair 0.001608, 004's buckets 0.001601). md5 720def16...,
in milestones on all three; Studio training dir and the pair run's states deleted. Joins the Linux gauntlet when
rev02ab ends (`tmp/curve/after-rev02ab-moefull.sh`, the MoE build 60d4dc2).
Joined the gauntlet 18:02 (on Volker's word, ahead of rev02ab's last 1,929 games); **stopped 22:01 on Volker's word at
8,101 games: 2582.3 +/-5** against the buckets' 2619.9 - about 38 below (+/-6), as far as the pair run: the punishment
that works changed nothing in games. The state before it joined was put back (`q1.state.moefull-aborted` kept);
rev02ab plays its last 1,929 games alone from 22:01.
**The fundamental error (Volker 2026-11-12):** the experts were counted with factor one, so the value did not depend on
the router's weights at all - the router learned through a straight-through factor at a function the net never
computed; and MoE models choose in every layer. **Built: trainer 6.0.0 `--moe-mix layers` (cf3de58)** - experts in all
three layers, 16 each: 512 -> 16, 16 -> 32, 32 -> 1; 3 x 16 logits straight from the accumulator (304 wide, own plus
opponent value; a router layer on accumulator values was only another linear map); in each layer the two of the highest
logits computed and mixed by their weights g1 = sigmoid(l1 - l2), g2 = 1 - g1; with `--moe-share full`. Engine build
`-DQAPLA_NNUE_MOE_LAYERS`, format QAPLANN6. Net **q1234-02abcd-03a-moel-no16-b75** = moefull's command and data with
`--moe-mix layers` (two changes against moefull, by Volker's decision); starts on the Studio when Volker's image/video
jobs have been gone 10 minutes (`tmp/start-when-free-03amoel.sh`), then the Linux gauntlet with a build of cf3de58.
Trained 13.11. 00:05-22:42 on the Studio, aborted ten times by the GPU lock and resumed; net in milestones on all
three (0cbcd85d). Joined the gauntlet 14.11. 00:42; **stopped 01:31 on Volker's word at 1,701 rated games: 2579.2
+/-11**, about 40 below the buckets' 2619.9 (+/-3), like the two MoE nets before it. The held back losses at e800 rank
the same way: buckets 0.001601, pair 0.001608, moefull 0.001614, moel 0.001617 - the nets predict worse already, it
is not the engine or the quantisation. **MoE in this form is not worth it (Volker 2026-11-14).** The split by piece
count is not the reason: one head against 8 buckets measured no difference on 2026-10-08 (above). Assumed reason, not
checked: **jumps in the evaluation** - buckets change only with a capture, the router can choose other experts after a
quiet move, so two nearly equal positions get values from different experts and the search compares them; the loss
is only ~1 % worse, the games 40 Elo. **MoE is trained again only with a solution for the jumps (Volker 2026-11-14).**
**The WDL weight depends on the number of distinct games (Volker 2026-10-18, hypothesis):** a single depth-9 result
is too random, the mass of them becomes reliable - the noise of the results averages out over distinct games
(~1/sqrt(N)) while the error of the value stays, so the best weight of the result should rise with the data. Hints:
set 1 (1 M games, September) WDL hurt; the new set (10 M) optimum 0.75-0.80; old + new (19 M) the SPRT preferred 0.75
to 0.80. **The blend is tested again whenever the data grows.**
**Idea, not planned (Volker 2026-10-19):** a set played HCE against a slightly stronger other engine, every
position labelled by HCE (no knowledge of the opponent in the labels), the WDL from those games. Learning from games
against others is the normal way and not the same as training the other's knowledge. c4 (results of sets 4-6 hurt)
is no argument against it: those players were deliberately under-trained nets with unbalanced evaluations and large
gaps, their results reflect the gaps. To watch: the results are partly opponent-specific - positions this opponent
handles badly look won; several different opponents would average that out. A direct test with the data at hand: the new set cut
to 2.5 M games, blend 0.90 against 0.80 (at 10 M 0.80 won clearly) - if 0.90 wins there, the hypothesis holds.

## The programme: the best 8-bucket net out of HCE alone (Volker, 2026-10-04)

How do we get the best result for our 8-bucket net starting from the hand written evaluation? The steps
below build on each other; the single runs further down are parts of them.

**Principle: no external evaluation.** Until further notice no evaluation of another engine goes into
the training data of our net, although it would pay (Stockfish labels: about +150 Elo on set 1). We pull
ourselves out of the swamp by our own bootstraps. The Stockfish-label runs are for learning only.

Generations (Volker, 2026-10-05), a line of descent: the hand written evaluation is the root generation
(gen 0); a net trained on labels of gen 0 is a gen-1 net - what we train now; relabelling with a gen-1
net and training on those labels gives a gen-2 net; and so on. Labels are named by the generation that
produced them (gen-0 labels = HCE labels).

1. **Wider search for the labels** - in progress: set 1 relabelled by the low-selectivity HCE (Linux
   51-101, Windows 15-50, Mac 1-14 done), then trained like the old set-1 net and played against it.
   Trained 2026-10-04 17:38-19:07: best epoch 9 (held back 0.001941), `test/nnue/nnue-set1-lowsel.nnue`;
   Head to head against the old set-1 net (e08), 3000 games on Linux, done 19:48: set1-lowsel 54.17 %
   (+/-10 each), about +29 Elo. The wider search pays - step 4 goes ahead (sets 2 and 3 already being
   labelled).
   **Correction 2026-10-07:** only chunks 1-14 (Mac) of set1-lowsel carry lowsel labels; 15-101 (Windows,
   Linux) were labelled with plain HCE - both machines still had a label-chunks.sh before 239020f, which
   dropped the options (proven: labels identical, position for position, to a run without the options).
   So the +29 above is not a measurement of the wider search, and set1-nolmr (47.98 % in the head to head
   below) was played against a net with 86 % HCE labels. Redone: set 3 chunks 1-9 and set 2 chunks 1-20
   go into the queue again; the old labels are in Linux `tmp/hce-not-lowsel/`.
   **Volker 2026-10-07: everything built on it is void until set 1 is right.** Sets 2-6 stopped (set 3
   chunks 10-16 with options are valid and kept). Set 1 chunks 15-101 relabelled with lowsel on Linux
   since ~10:45 (`test/nnue/chunks-set1-lowsel-fix` -> `labelled-set1-lowsel-fix`, options checked on the
   qet command line), ~1100 s a chunk, ~27 h. Then: chunks 1-14 (Mac, correct) + 15-101 -> .gam, trained
   exactly like the old set-1 net, head to head against it (e08, HCE labels). If the full lowsel set is
   not better, find out why the set with 14 % lowsel labels was (+29).
   15:16-16:00 the Mac helped from chunk 101 downwards (chunks 101 and 100, 2055 s a chunk with 9 engines);
   stopped by Volker, the Mac trains A1 again (resumed at epoch 446). Linux does the rest alone, done
   ~2026-10-08 11:30.
   All traces of the +29 secured in `test/nnue/forensics-set1-lowsel/` (README there): it compared 14 %
   lowsel labels **and** a trainer 818 lines newer (f6ee940, compiled loader) against e08 (171fc0a, Sep 28).
   Control (Volker 2026-10-07): set 1 HCE labels retrained 16:58 with today's trainer (851de77) and exactly
   the nolmr command -> `nnue-set1-hce-retrain.nnue`; A1 paused after epoch 462. Then on Linux, 3000 games
   each: hce-retrain vs nolmr (labels only differ), hce-retrain vs e08 (trainer only differs); the set-1
   relabelling pauses for it (`tmp/linux-hce-retrain-h2h.sh`). Third: hce-retrain vs set1-lowsel (the +29
   test with labels as the only factor). On the CPU f6ee940 (lowsel) = 1.0.0 bit for bit, 171fc0a (e08)
   differs. Then the GPU spread: the retrain once more (`tmp/mac-set1-hce-retrain2.sh`), both against
   each other. Trainer versioned from now on (1.0.0, skill nnue-trainer).
   Evening 2026-10-07 (Volker): first a starting point. The tournament of 10-04 repeated with the originals:
   set1-lowsel 53.57 % (+/-10 each, 10-04: 54.17 %) - reproduced. Now both nets retrained with their
   original trainers (e08: 0.6.1, lowsel: 1.1.1, `tmp/mac-repro-damals.sh`), then head to head. The trainer
   history is numbered (CHANGELOG, now 2.2.1): learnings 7 and 8 compared one factor; 3 to 6 did not.
   **Do the buckets pay today?** s8-sflike e800 (1.3.0 = 2.2.1 under its command, CPU-proven) against the
   same command with `--stacks 1` (`tmp/mac-sflike-1head.sh`, ~10 h after the reproduction), then head to head.
   2026-10-08 00:37: both nets retrained with their original trainers, played as on 10-04: HCE (0.6.1, e10)
   57.12 % against lowsel (1.1.1, e06), +/-10 each, 3000 games - the old 54.17 % for lowsel does not come
   back. It was those two nets, not the trainer. Details in the forensics README.
   **Labelling with lowsel/nolmr ended for good (Volker 2026-10-08):** with the same trainer HCE labels give
   the stronger net (hce-retrain 55.08 % against nolmr; retrained 0.6.1 HCE 57.12 % against 1.1.1 lowsel).
   The relabelled set-1 chunks (`labelled-set1-lowsel-fix`, 29 of 87) and the set 2-6 chunks stay on Linux
   untouched until Volker decides what to delete.
   Except one point (Volker 2026-10-08): no net was ever trained on pure lowsel labels (set1-lowsel and its
   retrain: 14 % lowsel). So set 1 is relabelled with lowsel to the end (Linux, from 03:3x, ~17 h), then
   trained with 2.2.1 and exactly the hce-retrain command, and played against hce-retrain.
   **Buckets, 2026-10-08 09:03:** s1-sflike e800 (2.2.1, one head) against s8-sflike e800 (1.3.0 = 2.2.1 under
   the command, eight heads), only --stacks different: one head 50.92 %, +/-9 each, 3000 games - no
   difference measurable (difference about +6 for one head, its error about +/-13). Held back loss e800:
   0.000909 against 0.000907. The buckets pay nothing measurable today. Logs in test/nnue/results-buckets/.
   **Set 1b - more data (Volker 2026-10-08):** HCE against HCE from the same book at depth 6, but 2 threads per
   engine. Tested on the Mac with the original set-1 binary, 200 leaves: 1 thread plays the old set-1 games
   move for move; 2 threads give 200 of 200 different games, from right after the book, and a second 2-thread
   run differs again. On Linux after the lowsel labelling (`tmp/linux-newset.sh`: first the same 1-thread check
   with the Linux binary, then the whole book, concurrency 15 x 2 threads), then labelled at depth 8 as set 1.
   In parallel the pure-lowsel set 1 is assembled and trained on the Mac (`tmp/mac-lowsel-pure.sh`).
2. **No captures, no check positions** in the training - the filter run below, against s8-e14 in the
   reference tournament. Loader filter `--skip-tactical` done 2026-10-04 (794a3d0, checked against
   python-chess, 24 % of the positions skipped); the run started on the Mac 2026-10-04 19:59 (`tmp/mac-s8-skip-train.sh`, nets to `test/nnue/nets-set1-to-6-s8-skip`).
3. **Stockfish-like training procedure** - done, the new standard (learning 8). Run 2026-10-05 from 04:52,
   nets every 100 epochs in `test/nnue/nets-s8-sflike`. Against s8-skip, 2000 games each: e100 46.67 %,
   e200 55.62 %, e300 56.35 %, e420 57.57 %, e500 58.33 % (+/-11-12). Reference field 2026-10-05: e800
   69.32 % against set1234 (+/-5, 10000 games), s8-skip 63.03 % - about +49, +233 against HCE. Volker: no worsening expected
   as the learning rate falls; e800 (~15:00) goes into the 10000-games reference tournament on Linux.
   The plan as it was:
   - fixed epoch size of 10 M positions - Stockfish takes 100 M for a net about ten times as large
   - up to 800 epochs (8 G positions), measured every 100 epochs whether the net still improves
   - learning rate lowered every epoch as in Stockfish (gamma per epoch)
   - needs a fixed epoch size and a per-epoch lr schedule in `src/trainer/train.py`
4. **If the wider search promises an advantage (1), label all sets wider** and train them with the
   procedure found best in 2 and 3; otherwise train the current labels with it.
5. **Generation 2**: relabel all sets with the gen-1 net from 4 and train a gen-2 net. If that pays,
   further generations - it will saturate.

Depth-8 tournament on Windows, 2026-10-04 (Volker): lowsel without LMR (and with it without move count
pruning, which reads the same value) against lowsel, 3000 games - nolmr 64.98 % (+/-10 each), about
+107 Elo; nodes on three test positions 1.5x-3x of lowsel. Binary `Qapla-hce-lowsel-nolmr-win.exe` from
`tmp-lowsel-label` (2db3278), options lmrDivisor=100000 lmrPvDivisor=100000.

**Set 1 labelled with nolmr** since 2026-10-04 20:24 (Volker): Windows 1-50, Linux 51-101, concurrency 30,
`test/nnue/chunks-set1-nolmr`, binaries `Qapla-hce-lowsel-nolmr-{win.exe,linux}` (node counts identical).
About 57 min per chunk at concurrency 30 (lowsel: ~9), so ~48 hours for the full set - Volker:
the full set, no subset. Then trained like the old set-1 net and played against set1-lowsel.
Volker 2026-10-06: the test starts only when Linux and Windows have both finished. Training exactly as
set1-lowsel was trained (old procedure: `--epoch-size 0 --no-skip-tactical --stacks 1 --patience 3`,
seed 1, validation-every 100, full loop until the stop), then head to head against set1-lowsel. When
Windows has finished, its labels are copied to the Mac and Windows is hibernated (`tmp/win-end-nolmr.sh`).
Meanwhile the Mac trains A1 on from epoch 293.
2026-10-07: Windows done 04:51 (copied, hibernated 04:57), Linux done 05:06; .gam 417339651 bytes as
set 1. A1 paused after epoch 415. Trained 05:15-06:52: best epoch 10 (held back 0.002042),
`test/nnue/nnue-set1-nolmr.nnue`. Head to head against set1-lowsel on Linux since 06:54, 3000 games
(`tmp/set1-nolmr-vs-lowsel.state`); A1 resumed at epoch 416, paused again after epoch 445 (08:2x, Volker needs the Mac); resume with --resume.
Stopped 07:28 by Volker after 2600 games: set1-lowsel 52.02 %, set1-nolmr 47.98 % (+/-11 each). nolmr is
not clearly better, so lowsel stays the label search (nolmr costs ~6x the labelling time).
**Next (Volker 2026-10-07): label sets 2-6 with lowsel on Linux**, concurrency 30, binary
`Qapla-hce-lowsel-wide-linux`, options ffDepthFactor=5000 futDepthFactor=5000 lmrDivisor=476: set 3
resumed 07:29 (9 of 101 chunks done before), then 2, 4, 5, 6 (`tmp/linux-lowsel-queue.sh`; chunks made
on the Mac by `tmp/make-lowsel-chunks.sh`). Chunks 1-20 of set 2 were labelled by Windows on 2026-10-04 with the
same binary and options; input chunks md5-identical, copied to Linux 2026-10-07 with .done markers.

Stopped 2026-10-04 20:20 for it (labels kept): Started on speculation (no idle machine): Windows labels set 2 with the low-selectivity HCE from
2026-10-04 ~17:15 (`test/nnue/chunks-set2-lowsel`, 101 chunks); thrown away if step 1 shows no advantage. Linux labels set 3 likewise since
2026-10-04 18:20 (`test/nnue/chunks-set3-lowsel`), paused 19:10-~20:10 for the head to head of step 1.

Outlook, not planned in detail (Volker, 2026-10-05) - WDL in two phases:
- phase 1: generations without the game result until they saturate. Search-based labels can only fix
  errors that show inside the search horizon; a misjudgement that pays off later (e.g. a king attack)
  is a stable fixpoint of "eval = search over eval" and stays in every generation.
- phase 2: new games played by the best net, trained with the game result, again generations until
  they saturate - the result plays such errors out and corrects the fixpoint of phase 1. Early WDL from
  weak games risks blurring rather than correcting (set 1: HCE game results cost 79 Elo). The results of
  the old games stay as weak as the evaluation that played them, so phase 2 needs new games.
- one measurement that fits the hardware: the first new games of phase 2 trained once with and once
  without the result.
- open (Volker, 2026-10-05): play the phase-2 games deeper than the labels (e.g. depth 12) and relabel
  every position at depth 8, or play at depth 8? Deeper games make the result a statement about the
  position rather than about a blunder a few moves later, at a multiple of the cost per game. Test:
  the same compute in depth-8 games and in deeper games, both relabelled at depth 8, both with WDL.

Planning stops there; by then we will have learned enough to plan the next part.

Filler for the Mac gpu whenever no training task is due: the Stockfish architecture on to epoch 100
(last entry of this file).

**Next: a new HCE version (Volker 2026-11-12) - goal about +100 Elo over 0.4.** Built on the HCE branch `release0.5`
(0.5.0-028), whose `test/todo.md` (the open evaluations, each switched on, tested and switched off alone) and
`plan/ideas-0.5.0.md` (27 ideas) are the base. To them come:
- what Spike evaluates better (measured 2026-11-12, `tmp/spikecmp/` on the Studio): HCE too sure of the leading side in
  drawish endings - rook endings (+0.066 win probability), opposite-coloured bishops (+0.064), 0-8 pieces, minor
  endings; an advanced passed pawn in the ending valued too high; bishop v knight: the bishop side too low
- pawn pushes against the enemy king, above all where the own pawns cover attacks of rook or queen (x-ray through
  the own pawns)
- the history table to adjust the LMR reduction (ideas 16)
- above all follow-up and counter moves (ideas 1 and 2)
Measured against 0.4 in the end.

**Step 2 of the order - 03b added (2026-11-13):** 03b done 04:43 (4,509,018 games without 96 duplicates from the
resumes), converted on the Studio: `book100m-d9-p03q2-wdl.gam` and the book file `...-bookonce-wdl-k4-q1234-02abcd-03ab.gam`
(03a and 03b). Net **q1234-02abcd-03ab-no16-b75** = q1234-02abcd-03a-no16-b75 (2.0.0-004) with p03q2 and that book file,
the one factor the data of 03b; trainer 6.0.0 (at the defaults identical to the 3.3.0 of the baseline). Starts on the
Studio when the moel training ends (~07:05) and the GPU lock is free (`tmp/p03b/after-moel-03ab.sh`), ~4.5 h; then
the Linux gauntlet against 2619.
Trained 13.11. 22:53 - 14.11. 03:18 (e800 held back 0.001696 - another held back set than 03a's, not comparable). Net in
milestones on all three: `nnue-q1234-02abcd-03ab-no16-b75-40m-v6.0.0-e800.nnue`, md5 3b485c72..., format QAPLANN2.
**Gauntlet 14.11. 05:03-15:41, 20,000 games: 2622.6 +/-3** against 03a's 2617.5 +/-3 - about 5 above with about +/-4 on
the difference: 03b adds a little, just outside the noise.

**Bucket heads trained with their future (Volker 2026-11-14):** a bucket learns from its own pieces only and never sees
how its positions go on with a few pieces less; the heads also disagree at the borders (`tmp/hce/bucket_jump.py` on
2.0.0-004: same position, own head against the head below - median 13-23 cp from 17 pieces up, 58 cp at 9 pieces, 252
cp at 5). Trainer 6.1.0 `--future-weight W`: every position also trains the head one bucket up at W. Net
**q1234-02abcd-03ab-fw75-no16-b75** = 03ab's command and data with `--future-weight 0.75`, the one factor; on the
Studio from 14.11. ~16:00 (`tmp/book100m-d9/train-q1234-02abcd-03ab-fw75-no16-b75.sh`), then the gauntlet against
2622.6 and bucket_jump.py on it.

**Spike against Qapla (Volker 2026-11-12): 03c is the last part.** After it nothing new of Spike against Qapla is
started - no 03d, no further parts of that kind.

## Going

### Mac: Stockfish architecture (SF17) trained on sets 1-6, HCE labels, to epoch 10
Goal: find out whether it is our training data that must improve. If SF's architecture and procedure
on our data stay far below the Stockfish net, the data is the lever; if it comes close, the training is.
Done 2026-10-04 12:35: e10 scored 49.08 % against HCE (+/-12, 2000 games), e1 32.64 % (+/-13). Not
answered yet - the net is far from a comparable saturation, see the run to epoch 100 below.

### Set 1 labelled with Qapla's search and Stockfish's evaluation - labels done 2026-10-04 11:51
Goal: the Stockfish-eval test for set 1 - does a better label of the same positions make the net
clearly stronger, and by how much? (Order of the levers, 2026-10-01: capacity, better labels, new games.)

Pre-test: two nets from the same 26 chunks of set 1 (260k games, 1 head, 5 epochs), Stockfish labels
against HCE labels - SPRT H1 accepted after 544 games at bounds 0/+15, and H1 accepted after 2814 games
at bounds 40/50. Why the full set anyway: the pre-test had a quarter of the data and short training,
and the advantage of the set origin (learning 2) was clear early and could no longer be measured from
three to four sets on. Whether the label advantage stays, grows or vanishes in a fully trained net is
open; only a tournament gives its size with an uncertainty, i.e. how much of the ~600 Elo gap better
labels can close. Afterwards, idea 3 (low-selectivity HCE labels, paused below).

Procedure, exactly like the old net `nets-set1-nowdl` (2026-09-28), only the labels differ:
- data: chunks 1-101 joined in order, `gamefile --pgn2gam wdl=none` -> .gam
- `src/trainer/train.py`, `--stacks 1`, L1 256, lr 1e-3, batch 16384, seed 1, validation-every 100,
  max 20 epochs, patience 3; the net is the epoch with the lowest held back loss (old: e08)
- the held back loss does not compare the two (different labels); only games:
  new against old head to head at 10+0.05, book8ply.raw, until the error is below +/-10 Elo
  (~3000 games), and each against HCE in the same setting for the link to older figures
- one unavoidable difference: the trainer has had the compiled loader since 2026-09-28
- trained 2026-10-04 12:40-13:48: best epoch 6 (held back 0.001448), net `test/nnue/nnue-set1-sf.nnue`;
  tournament `tmp/set1-sf-vs-hce-labels.state` since 13:50
- on the Mac, after the e10 tournament (Volker, 2026-10-04). The tournament is one round robin of
  set1-sf, set1-hce (e08) and HCE (the nnue binary without a net), 3000 games per pairing, concurrency 9

## Paused

### Linux: tournament HCE against the set1234 net - done 2026-10-04 18:13
HCE 37.15 % against nnue-set1234 over 10000 games (+/-6). Reference field complete.
Goal: a reference figure of our best single-head net against HCE.

### Mac: set 1 relabelled by a low-selectivity HCE (factor 3 nodes) - 14 of 101 chunks
Linux labelled chunks 51-101 with it, 2026-10-04 09:14-15:36 (`Qapla-hce-lowsel-wide-linux`, node
counts identical to the Mac, concurrency 30). Windows labels chunks 15-50 since 2026-10-04 11:55
(`Qapla-hce-lowsel-wide-win.exe`, node counts identical, concurrency 30).

Situation: labelling of set 1 started on the Mac on 2026-10-02 22:33 and was interrupted at 14 of 101
chunks so that the Mac could train the Stockfish architecture with Stockfish's training (above). Not
cancelled: it is a task to resume by itself whenever the Mac has nothing else to do.

Goal: idea 3 - do labels from a less selective HCE search alone make the net stronger? At depth 8 the
low-selectivity setting (futility off, lmrDivisor 476, ~2.9x nodes) beat the default by +112 Elo
(+/-14, 3000 games). Volker planned it as the next try after the Stockfish-eval test of set 1. Once
labelled: train set 1 exactly like the old net `nets-set1-nowdl` (procedure as in the Stockfish-label
test above) and play it against that old net.

Resume with the identical call (chunks with a .done marker are skipped, the interrupted chunk is redone):

    R=$PWD; ( nohup sh src/pipeline/label-chunks.sh test/nnue/chunks-set1-lowsel test/nnue/labelled-set1-lowsel \
        $HOME/bin/qet $R/new-versions/Qapla-hce-lowsel-wide-mac $R 8 9 1 101 \
        ffDepthFactor=5000 futDepthFactor=5000 lmrDivisor=476 >> test/log/label-set1-lowsel.log 2>&1 < /dev/null & )

Runs on every machine. The widened option limits are on the temporary branch `tmp-lowsel-label`
(GitHub; never merge, delete it when the labelling is done). To build there: `git fetch`, check out
`tmp-lowsel-label`, `make Release -j` (plus `NATIVE=1` on x86), copy `build/Release/Qapla` to
`new-versions/Qapla-hce-lowsel-wide-<os>`, check out `nnue` again. Before labelling, the same few
positions at depth 8 with the three options set must give node counts identical to the Mac binary.
The chunks are in `test/nnue/chunks-set1-lowsel` on the Mac (generated data, copied with scp); split
the remaining range between machines with `[first] [last]` as for the Stockfish labels.

~37 min per chunk at concurrency 9 on the Mac. Not beside a training on the Mac: the training's data
loader needs the cpu.

## Planned

### Best HCE training again, without captures and without check positions (Volker, 2026-10-04)
Goal: can our best training so far be improved by leaving out positions whose label the net cannot
learn? Two filters, in the loader, nothing else changes:
1. no position from which the move played is a capture - the label there may carry a recapture the
   search sees and the board does not show
2. no position with the side to move in check - engines do not evaluate those, the search always
   extends them

Stockfish's trainer skips both too (nnue-pytorch's fen skipping: captures, in check).

Baseline: `nets-set1-to-6-s8`, best epoch 14 (s8-e14) - sets 1-6 nowdl with HCE labels, `--stacks 8`,
`--blend-start 0.8 --blend-end 0.7 --epochs 20 --patience 2 --workers 6 --seed 1 --validation-every
100`. The new run repeats that exactly, with `--skip-tactical`.
The held back loss does not compare the two (different positions); only games.

Test: the 10000-games reference tournament on Linux (`test/tournament/strength-reference.ini`,
gauntlet `nnue-set1234`), in which s8-e14 already played: +17 Elo (+/-7) against set1234. The new
best epoch joins that field (see `src/pipeline/join-gauntlet.py`).

Machine: wherever a trainer is free first; the old run took 16 epochs of ~70 min, 18.5 hours on
the Mac (fewer positions per epoch with the filters).

### Fewer early positions in the training (Volker, 2026-10-05)
Our games start from the initial position and their first 8 plies come from book8ply, so the same
opening positions recur in thousands of games, each with a label - the net sees them a hundredfold.
Stockfish skips early positions with a probability falling over the ply (soft_early_fen_skipping:
keeps ~10 % at ply 0, ~15 % at 6, ~25 % at 10, ~75 % at 18, all later). To build into the loader like
the capture/check filter, Stockfish's curve first. Expected effect small: the positions concerned have
30-32 pieces, i.e. the last head (bucket 7, 32 pieces -> (32-1)/4 = 7).
Test in the Stockfish-like mode against the nets of the running step 3 at epochs 100 and 200.
Loader filter `--skip-early` done 2026-10-05 (13fa48f); the run starts on the Mac when step 3 has
written e800 (`tmp/after-e800.sh`, nets to `test/nnue/nets-s8-sflike-early`), stopped after epoch 200.
Result 2026-10-05, head to head on Windows, 2000 games each: early-e100 against step-3 e100 51.73 %
(+/-11), early-e200 against e200 50.72 % (+/-11) - no effect measurable either way.
SPRT on Windows (Volker, 2026-10-05 19:22): early-e200 against e200, H0 -2, H1 +3, max 10000 games. Meanwhile
the early run goes on on the Mac to e800 from its state after e200; stopped if the SPRT accepts H0.
Stopped 2026-10-05 21:18 at 7875 games, 50.00 %, LLR -0.14 - undecided, no decision expected before
10000 games. Volker: the old procedure stays, skipping early positions is not pursued for now (the start
book may be varied enough). The early run was stopped at e300 (`test/nnue/nets-s8-sflike-early`).

### Architecture A1: (2 x 512) x (8 x 16) x (8 x 32) x (8 x 1) (Volker, 2026-10-05)
Goal: does a more complex net play better? A wider accumulator (512 instead of 256) with a narrower
first layer (16 instead of 32, as Stockfish's 15+1) - the cost of an evaluation is dominated by the
first layer (2 x width x L1), so 512 x 16 costs about what 256 x 32 does. Taken over from Stockfish as one
step although it changes two things: Stockfish's shape is well tested; what the two parts contribute
separately can be found out later if needed.
Trained after the current training, with the procedure that turns out best (step 3 or s8-skip), on the
same data with the same filter, against the 256 x 32 net of that procedure.
Work: the sizes are compile time constants in `src/nnue/nnue-arch.h` and `src/trainer/netfile.py`
(the architecture id follows from them) - a build with 512/16, and the SIMD paths checked for it.

Result so far (A1 trained in the Stockfish-like mode from 2026-10-05 ~20:50, nets in `test/nnue/nets-a1`):
held back loss below the 256 x 32 net at every epoch (e100 0.000996 against 0.001047, e200 0.000911
against 0.000949), but head to head on Windows, 2000 games each: A1-e100 against step-3 e100 50.85 %,
A1-e200 against e200 48.93 % (+/-11) - no difference in play. The A1 binary searches about 9 % fewer
nodes per second. (A first A1 match at 27.5 % was void: the AVX2 dot product read past the 16-wide
layer, fixed in 2527211.)

Restarted 2026-10-06 ~03:00 with 20 M positions an epoch (Volker): with the learning rate falling per epoch,
a net twice as wide got its high-rate phase with half the positions it needs, which a longer run of the
same schedule cannot make up. Nets in `test/nnue/nets-a1`; the 10 M run (to e270) kept in
`test/nnue/nets-a1-10m`. ~35 hours to e800.
Result 2026-10-06: A1 (20 M) e100 against step-3 e100 57.57 % (+/-11, 2000 games), about +53 - against
50.85 % for the 10 M run at the same epoch. With the data scaled to its size the wider net plays better.
A1 (20 M) e200 against step-3 e200 55.00 % (+/-11), about +35. Against step 3 at the same amount of
data (A1 eN has seen what step-3 e2N has): about -9 at e100, about +21 at e200 (+/-22 each) - not shown
better, no sign of the advantage melting either. Volker: go on to e800, then A1-e800 into the reference
field (10000 games against set1234, where step-3 e800 stands at 69.32 %) - that decides.
Paused 2026-10-06 15:58 after epoch 292 (Volker needs the Mac). Resume: the same train.py call with
`--resume` (`--out ../../test/nnue/nets-a1 --stacks 8 --accumulator 512 --l1 16 --epoch-size 20000000
--workers 6 --seed 1 --validation-every 100`, sets 1-6 nowdl), log to `tmp/train-a1.log`.

### Architecture PSQT: a learned piece-square part per bucket - next topic (Volker, 2026-10-06)
Taken ahead of the earlier rule (Stockfish details only after +500 Elo): cheap, it improves the
evaluation substantially and carries over into every generation. Every feature gets, besides its
accumulator column, 8 PSQT values, one per bucket; they are summed and added straight to the output of
the chosen head. Training as in nnue-pytorch: output = head + (own psqt - opponent psqt) / 2, no
weighting; the PSQT weights start from the material values of the pieces. Stockfish blends 125/128 psqt
with 131/128 positional in the engine, tuned after training - for us an engine parameter for later, 1:1
to start. Cost: ~3 % more accumulator update, 1.4 MB, a new net format; checked across the SIMD paths.

State 2026-10-09: implemented (d3cb308, trainer 3.0.0 `--psqt`, net format QAPLANN3; checks in the
CHANGELOG entry). Training since 06:16 on the Mac: the command of s1-sflike e800 with `--psqt` the only
difference (`tmp/mac-sflike-psqt.sh`, ~34 s an epoch, done ~14:00); then head to head against s1-sflike e800
on Linux (the engine built there from GitHub, d3cb308).

**A1 is the new standard (Volker 2026-10-09):** reference field, 10000 games each: A1 e800 2695.1 +/-6,
s1-sflike e800 2678.6 +/-6, s8-sflike e800 2674.8 +/-5, HCE 2441.8 - A1 +253 over HCE. Defaults of trainer
and engine are switched only after the control below.
**Queued, top priority after psqt (Volker 2026-10-09): 256 x 32, 8 heads, 20 M an epoch, 800 epochs** - the A1 command with the default
sizes, so that A1 against it differs in the size only (A1 in the reference field also had twice the positions
of the sflike e800 nets). On the Mac after the psqt training (`tmp/mac-s8-20m.sh`).

**PSQT, 2026-10-09 18:40:** s1-sflike-psqt e800 (3.0.0) against s1-sflike e800 (2.2.1), --psqt the only
difference, one binary (d3cb308): psqt 49.12 %, +/-9 each, 3000 games - no measurable difference (about
-6, error of the difference about +/-13). Held back loss e800 0.000901 against 0.000909. So A1 + psqt is
not trained; the control goes on. Logs in test/nnue/results-psqt/.
**Data quantity, 2026-10-09 19:15:** set 4 whole (2 M games) against every second game of set 4 (1 M), same
source, same steps (8 heads, sflike, 200 epochs of 10 M, 2.2.1), one binary: whole 59.87 %, +/-10 each,
3000 games - about +70 for twice the distinct games. More distinct data pays clearly; the data is not
saturated. Held back loss e200 0.001090 against 0.001306. Logs in test/nnue/results-data/.
**Control, 2026-10-10 10:33:** 256 x 32, 8 heads, 20 M an epoch, e800 (3.0.0) against A1 e800 (512 x 16, same
training), head to head, 3000 games: 256 x 32 50.70 %, +/-9 each - no measurable difference (about +5, error of
the difference about +/-13). A1's lead in the reference field came from the doubled training, not from the size.
Current training: 256 x 32, 8 heads, 20 M an epoch, 800 epochs. Logs: Linux tmp/control-vs-a1*.
**Plan (Volker 2026-10-10): optimise the amount of training first, by binary search on the epoch size.**
256 x 32, 8 heads, 800 epochs, everything else the control's command. 40 M against 20 M (the control); if 40 is
better, then 80 against 40, else 30 against 20; and so on halving the step. Each step a head to head, 3000 games;
only the optimum goes into the reference field. Cost on the Mac: 40 M ~36 h, 80 M ~72 h.
**Step 1, 40 M against 20 M** (Mac CPU, 10+0.05, `tmp/s8-40m-vs-20m.state`): after 1800 games 40 M slightly
ahead, inside the error bars. **Volker 2026-10-12: the search stops here - the gap is too small for 80 M to pay,
and 30 M will not be clearly better.** If after 3000 games 40 M is ahead but still inside the bars, the same
tournament is continued to 5000 games (`tmp/mac-40m-h2h-extend.sh`).
**Result after 5000 games (2026-10-12):** 40 M 2605 +/-7, 20 M 2595 +/-7, 51.45 % for 40 M, draws 52.3 % - 40 M
ahead, the two intervals still touch (2598-2612 against 2588-2602). Nets on the T7 (`test/nnue/nets-s8-40m`, e800
also as `test/nnue/nnue-s8-40m-v3.1.0-e800.nnue`).
**SPRT on the Mac Studio (2026-10-12): H1 accepted after 7650 games, bounds 0/5** (6+0.03, 12 parallel games,
low power mode). 40 M is the new standard. It joined the reference field on Linux the same day (the depth-9
play paused for it, `tmp/linux-40m-reference.sh`).
Reference field (10000 games, 10+0.05): nnue-s8-40m-256x32-e800 2686.3 +/-6, A1 512x16 e800 2682.8 +/-6,
s1-sflike 2666.3, s8-sflike 2662.4, HCE 2429.5 +/-6 - 40 M at the top, its interval overlapping A1's.
**Safeguarding lowsel (Volker 2026-10-10)** - lowsel labelling costs days, so its gain must be secured under
today's training: (1) the control against A1 decides which training is current; (2) set 3 lowsel finished,
copied, converted; (3) HCE sets 1+3 against lowsel sets 1+3, today's training, skip, one command - labels the
only difference - then head to head. Only that decides whether sets 2, 4, 5, 6 are labelled with lowsel.
The set-1 test running on the Mac (A1 method, 50 epochs of 20 M) is an early signal.
**Set-1 label test under today's training, 2026-10-10 14:38:** set 1 pure lowsel against set 1 HCE, A1 method with
skip (512 x 16, 8 heads, 20 M an epoch, 50 epochs, trainer 3.0.0), head to head 3000 games: lowsel 50.78 %,
+/-9 each - no measurable difference (about +5, error about +/-13). The +27 of the old procedure without skip
does not carry over.
**Safeguard result, 2026-10-10 19:38:** lowsel sets 1+3 against HCE sets 1+3, 256 x 32, 8 heads, 20 M an epoch,
100 epochs, trainer 3.1.0, labels the only difference, 3000 games: 50.00 % each, +/-9 - no difference. Together
with the set-1 test (50.78 %): under today's training lowsel labels bring nothing measurable. The lowsel
labelling stays ended; the time goes into more data (the two 10 M sets). Logs in test/nnue/results-lowsel-safeguard/.
Order on the Mac (Volker 2026-10-10): the safeguard first - it decides whether the time goes into more lowsel
or into more training data - then the epoch-size search. `tmp/mac-safeguard-lowsel.sh`: 256 x 32, 8 heads,
20 M an epoch, 100 epochs (2 G positions), HCE sets 1+3 then lowsel sets 1+3 (~2 x 2.3 h).
**More data (Volker 2026-10-10) - two sets of 10 M games to compare:**
- old book 10x, mixed: sets 1-6 (9 games per leaf) + set 1b (HCE-HCE, 2 threads) = 10 M games; set 1b labelled
  on Linux after set 3 (lowsel labelling ends with set 3).
- new book, HCE only: the book extended from 1 M to 10 M leaves (same generator and settings, seed 2,
  `new-versions/Qapla-bookgen-mac`, built from c03335a without the uncommitted search files), one game per leaf
  HCE-HCE with 1 thread. **Changed (Volker 2026-10-11): played at depth 9 (as Stockfish), the evaluations of
  the play written into the pgn (`eval=true`) are the labels - no separate labelling; WDL from the results to be
  used too.** Depth 10 too risky as labels. Measured on 100 games: depth 10 costs ~8.5x depth 6, depth 9 ~0.65x
  depth 10, so ~8 days on Linux alone (Windows not used). 20 test games: the play values carry the same perspective
  as a separate depth-9 labelling and the converter reads them (`/9` suffix, mates); book plies get no value.
  The 1.68 GB book pgn made qet exit silently, so it is played in 11 parts of 1 M leaves
  (`tmp/book10m-d9/run-linux.sh`, out `test/nnue/games-book10m-d9/part-NN.pgn`).
Allows e.g.: HCE-only set against the mixed set of the same size.

**Test programme once the new set is played (Volker 2026-10-14)** - replaces the list below where they differ.
Training on the Mac Studio, and from 2026-10-15 (Volker) the SPRTs there too, beside the training, at 12 games,
`tc=2.6+0.013`, `maxgames=15000` - an SPRT finishes within one 2.2 h training, so a test round closes every
2.2 h with the next net training ahead (see the nnue skill); step 2 still runs on the M4. Every test is an SPRT of two versions against each
other, `test/sprt/sprt-standard.ini` (H0 -2, H1 3, maxgames 20000), nets at `--each tc=10+0.05 option.Hash=64`.
1. Make the trainer use the Mac Studio as fully as possible (the GPU idles at ~20 W, the main thread at ~22 %).
2. Old set (sets 1-6 nowdl), 20 M x 800, with the faster trainer, SPRT against the 20 M control
   (`nnue-s8-20m-v3.0.0-e800`). H0 -> ask Volker; H1 or undecided -> the new trainer is fine.
   Trainer 3.2.0 (fastft, 1.9x on the Mac Studio). Net `nnue-s8-20m-v3.2.0-e800` (Mac Studio, 2026-10-15 07:42-09:57),
   SPRT on the M4 from 10:01. **Volker 2026-10-15 16:20, the SPRT at LLR -2.27 after 8514 games: let it run, but
   3.2.0 is taken anyway - it is very close; steps 3-5 are tested against `nnue-s8-20m-v3.2.0-e800`**, the net of
   the same trainer.
   **Result: H0 accepted after 8933 games, bounds -2/+3** (M4, 10+0.05, 9 games; 2026-10-15 16:5x). 3.2.0 stays
   anyway (Volker, above).
3. New set, 20 M x 800, SPRT against 2 (old set, same trainer: `nnue-s8-20m-v3.2.0-e800`).
   **H1 accepted after 14856 games, bounds -2/+3** (Mac Studio, 12 games, 2.6+0.013, 2026-10-16 04:39-06:53):
   the new set (10 M HCE games from the new book, depth 9, play values as labels) beats the old sets 1-6.
4. Old + new set, 20 M x 800, SPRT against 2.
   **H1 accepted after 1728 games, bounds -2/+3** (Mac Studio, 12 games, 2.6+0.013, 2026-10-16 06:55-07:07).
   Reference field (Linux, 10000 games, 10+0.05, 2026-10-16): nnue-oldnew-20m-v3.2.0-e800 2694.3 +/-6, ahead of
   nnue-s8-40m 2674.5 +/-6 and A1 2671.0 +/-6; HCE 2417.7 +/-6. **Caveat found afterwards: the new set has no value
   on its ~18 book plies a game (the play never searched them), so a net from it never saw early positions** - fix
   under way (book evaluation in qet, values filled in by gamefile).
5. New set with WDL, three weightings of the result (looking for the best one), each SPRT against 2.
   The first try ran without results (gamefile read the result only from a [Result] tag, qet writes min=true pgns
   without one - fixed in chess-tools e703775); its nets are kept as nets-wdl95/90-noresult, their SPRTs measured
   nothing. **Again with results: WDL 0.95 (new set, book plies without value as in step 3) against step 3 - H1
   accepted after 1404 games, bounds -2/+3** (Mac Studio, 12 games, 2.6+0.013, 2026-10-16 17:26-17:36).
   **WDL 0.95 against step 4 (old + new set, no WDL): H1 accepted after 3752 games, bounds -2/+3** (2026-10-16
   17:50-18:21; 51.99 %, W 1069 D 1763 L 920) - the new set alone with WDL 0.95 is now the best net.
   Reference field (Linux, 10000 games, 10+0.05, 2026-10-16 18:50-21:30): nnue-wdl95-20m-v3.2.0-e800 2692.8 +/-6,
   step 4 (oldnew) 2684.0 +/-6, HCE 2407.4 +/-6.
   **WDL 0.90 against WDL 0.95 (both new set, with results): H1 accepted after 1983 games, bounds -2/+3** (Mac
   Studio, 12 games, 2.6+0.013, 2026-10-17 04:27-04:44; 53.73 %, W 578 D 975 L 430). 0.90 joins the reference
   field; 0.85 is in training. Reference field (Linux, 10000 games, 2026-10-17 04:46-06:57):
   nnue-wdl90-20m-v3.2.0-e800 2698.3 +/-6, wdl95 2683.0 +/-6, step 4 (oldnew) 2674.2 +/-6, HCE 2397.6 +/-6.
   **WDL 0.85 against WDL 0.90: H1 accepted after 4394 games, bounds -2/+3** (Mac Studio, 2026-10-17
   06:28-07:05; 51.63 %, W 1142 D 2253 L 999). 0.85 joins the reference field; 0.80 is in training.
   **WDL 0.80 against WDL 0.85: H1 accepted after 2883 games, bounds -2/+3** (Mac Studio, 2026-10-17
   08:28-08:52; 52.45 %, W 769 D 1486 L 628). 0.80 joins the reference field; 0.75 is in training.
   Reference field (Linux, 10000 games each, 2026-10-17 07:06-11:28): wdl80 2709.5 +/-7, wdl85 2690.2 +/-6,
   wdl90 2680.2 +/-6, wdl95 2664.9 +/-6, step 4 (oldnew) 2656.0 +/-6, HCE 2379.4 +/-6.
   **WDL 0.75 against WDL 0.80: H1 accepted after 11640 games, bounds -2/+3** (Mac Studio, 2026-10-17
   10:28-12:07; 50.66 %, W 2903 D 5987 L 2750) - the games to the decision rose from 2-4 k to 11.6 k. 0.70 was
   started and aborted after 4 min for 0.60 (a point beyond the expected optimum). Volker 2026-10-17: 0.75 and
   0.60 go into the reference field without a won head to head, to measure the curve.
   Closing run of the series (CLAUDE.md): **WDL 0.75 against WDL 0.95: H1 accepted after 1620 games, bounds
   -2/+3** (2026-10-17 12:08-12:21; 54.72 %, W 503 D 767 L 350).
   **WDL 0.60 against WDL 0.75: H0 accepted after 2979 games, bounds -2/+3** (2026-10-17 12:36-13:01; 47.67 %,
   W 671 D 1498 L 810). **The WDL weighting is settled: blend 0.75** for every further training with results. The
   optimum lies between 0.60 and 0.80, flat at 0.75-0.80; a point at 0.70 would not pay for itself. The reference
   field figures of 0.75 and 0.60 complete the curve - reference field, 10000 games each, 2026-10-17 16:3x: wdl80
   2697.9 +/-7, wdl75 2685.5 +/-6, wdl85 2678.6 +/-6, wdl90 2668.6 +/-6, wdl60 2665.5 +/-6, wdl95 2653.2 +/-6, oldnew
   2644.4 +/-6, HCE 2367.7 +/-6.
   **Volker 2026-10-17 17:0x: the standard is blend 0.80** (the reference field result is the basis); every new
   test 1:1 against the last 0.80 net (wdl80) until something better exists. c1 and c2 (0.75, started before)
   finish and are compared within the 0.75 line (c1 against wdl75, c2 against c1).
   **c1 (new set with results + book, 0.75) against wdl75: H1 accepted after 12112 games, bounds -2/+3** (Mac
   Studio, 2026-10-17 16:30-18:12; 50.62 %, W 3049 D 6163 L 2900) - the book helps under WDL too. c2 was stopped
   by mistake at epoch 357 (17:31) and resumed from its checkpoint (17:32).
   **c2 (c1 + sets 1-6 without results, 0.75) against c1: H1 accepted after 4541 games, bounds -2/+3** (Mac Studio,
   2026-10-17 18:47-19:24; 51.61 %, W 1241 D 2205 L 1095) - the old data helps under WDL too. Then c2 against wdl80
   (whether it is the new best net; not one factor): **c2 against wdl80: H1 accepted after 4828 games, bounds
   -2/+3** (2026-10-17 19:25-20:06; 51.50 %, W 1274 D 2425 L 1129). **c2 is the best net**; reference field
   (Linux, 10000 games, 20:07-22:20): nnue-c2-20m-v3.2.0-e800 2700.5 +/-6, wdl80 2691.2 +/-7, wdl75 2678.8 +/-6,
   HCE 2361.1 +/-6 - c2 +339 over HCE.
   **c1-b80 (new set with results + book, blend 0.80) against wdl80: undecided after 15000 games** (LLR -0.08, bounds
   -2/+3; 50.04 %, W 3676 D 7659 L 3665; Mac Studio 20:50-22:56). At 0.80 the book shows nothing measurable (at 0.75 it
   was H1); it stays the standard as the logical one (Volker's rule for an undecided book test).
   **c3 (c2 with the results of sets 1-3) against c2: H1 accepted after 2564 games, bounds -2/+3** (Mac Studio,
   2026-10-17 23:05-23:26; 52.75 %, W 658 D 1389 L 517) - the results of the equal-player old sets help. **c3 is the
   best net**; reference field (Linux, 10000 games, 23:28-01:40): nnue-c3-20m-v3.2.0-e800 2701.6 +/-7, c2 2694.1 +/-6,
   wdl80 2684.9 +/-7, HCE 2354.8 +/-6 - c3 +347 over HCE.
   **c1-b80-k4 (the book with WDL values, w = N/(N+4)) against c1-b80 (the plain book), blend 0.80: undecided after
   15000 games** (LLR -0.50, bounds -2/+3; 49.97 %, W 3565 D 7861 L 3574; Mac Studio 2026-10-18 01:06-03:12). Taken as
   agreed: the logical one, it did not lose - the book with WDL values (k = 4) is the standard.
   **c3-b80 (c3 at blend 0.80) against c3 (blend 0.75): H0 accepted after 6655 games, bounds -2/+3** (Mac Studio,
   2026-10-18 03:21-04:17; 48.99 %, W 1558 D 3405 L 1692) - on the combined data 0.80 is not the better blend.
   **Volker 2026-10-18: the final set is trained at blend 0.80** (the reference field had 0.80 ahead of 0.75 where the
   SPRTs preferred 0.75).
   **c4 (c3 with the results of sets 4-6 too, unequal players) against c3: H0 accepted after 1075 games, bounds
   -2/+3** (Mac Studio, 2026-10-18 05:36-05:45; 43.16 %, W 203 D 522 L 350) - the results of games between unequal
   players hurt, as Volker had assumed; sets 4-6 stay without results.
   **final1** (Mac Studio, `tmp/book10m-d9/train-final.sh final1`, 05:37-09:41, ~18 s an epoch) **against c3: H1 accepted
   after 4087 games, bounds -2/+3** (09:42-10:16; 51.77 %, W 1081 D 2070 L 936) - the best net. Reference field (Linux,
   10000 games, 10:17-12:3x): **nnue-final1-40m-v3.2.0-e800 2712.0 +/-7**, c3 2695.0 +/-7, HCE 2348.2 +/-6 - final1
   +364 over HCE. Embedded as the default net of the engine (7e6881a); Linux build `new-versions/Qapla-2.0.0-001`.
   **Then (agreed with Volker 2026-10-18):** the final set - every factor's winner (new set with results, book once
   with WDL values k = 4, sets 1-3 with results, sets 4-6 by c4, blend 0.80, 40 M x 800, 256 x 32, 8 stacks) - SPRT
   against c3, then the reference field. **Once the final net is trained and shows in the Linux reference field that it
   is the best, move the evaluation of the 100 M book from the M4 to the Mac Studio** (resume there from the M4's
   state; the same HCE build, depth 9).
   **After final1 (Volker 2026-10-18): the WDL weight by bucket** - c1-b80-k4 again with `--blend-buckets
   0.69,0.72,0.75,0.78,0.81,0.84,0.87,0.90` (bucket 7, the opening, 0.90; bucket 0, the endgame, 0.69; trainer 3.3.0,
   0bf5a15; without the option 3.3.0 trains the nets of 3.2.0, CPU-proven) against c1-b80-k4 - the distribution of
   the WDL weight over the game the only difference. Idea: the result says more the nearer the end of the game.
   **Move of the 100 M book evaluation (Volker 2026-10-18):** only when the test now on the Mac Studio is through (the
   bucket training and its SPRT against c1-b80-k4) - then the evaluation goes to the Studio with 12 engines (qet 0620e6c
   built there, `~/dev/qapla/qapla-engine-tester/build/release`; `new-versions/Qapla-hce-53f972f-studio` gives the
   node counts and scores of the M4's `Qapla-set1-hce` at depth 9, 6 positions; the state is the out file itself).
   **Bucket test: c1-k4-buckets (blend 0.69 endgame - 0.90 opening, trainer 3.3.0) against c1-b80-k4: H0 accepted
   after 2467 games, bounds -2/+3** (Mac Studio, 2026-10-18 11:44-12:05; 47.28 %, W 537 D 1259 L 671) - a WDL weight
   rising towards the endgame is not better than 0.80 everywhere.
   **Moved 12:08:** the M4 stopped at 19,223,238 of 174,845,167 positions (SIGTERM; the out file is saved every 60 s via
   .part), out and book copied (md5 identical), resumed on the Mac Studio with 12 engines (`Qapla-hce-53f972f-studio`):
   155,621,929 open, ~950 positions a second, ~45 h - done ~2026-10-20 09:00. In training: c1-b80-k4 (the book with WDL values,
   k = 4) against c1-b80.
   **How the tests go on (Volker 2026-10-17):** every test against the net that differs in exactly the factor
   tested, whichever is the best net at the time - c1 at 0.80 against wdl80 (the book), the book with WDL values
   against c1 at 0.80 (WDL in the book), c3 against c2 (the results of the old sets). **Goal: a final set that uses
   the winning choice of every factor**, trained once all factors are decided.
   **Old and new data together with WDL** (Volker 2026-10-17, replaces 10. below), blend 0.75, the book once as
   standard, one factor per step: c1 = new set with results + book, against wdl75 (the book under WDL); c2 = c1 +
   sets 1-6 without results, against c1 (the old data); c3 = c1 + sets 1-3 with results and 4-6 without, against
   c2 (the results of the equal-player sets). Later: the mix of old and new, the WDL rate of the book.
   **WDL in the book values** (Volker 2026-10-17; the rule is in the nnue-training skill, "Value, win
   probability and WDL"): target = (1 - w) * sigmoid(score/400) + w * rate, w = N/(N+4) (20 % at one game, towards
   100 % at many), the same conversion as everywhere. Two steps, one factor each: (1) the book with a fixed
   w = 0.25 against c1 (WDL in the book at all); (2) w = N/(N+4) against (1) - probably not measurable, taken for
   being the logical one unless it loses. Needs the v2 book (M4, ~18:20) and `gamefile --book2gam wdl=`
   (chess-tools 37d86c0).
6. (Volker 2026-10-16) Curriculum: epochs 1-400 old + new set, 401-800 the new set only (the "fine tuning" on the
   set that did a little better), 20 M an epoch; SPRT against 4. In the gpu gap after the wdl90 training.
   Caveat: the new set still lacks values on its book plies, so the second half sees no early positions.
   **H0 accepted after 10490 games, bounds -2/+3** against 4 (Mac Studio, 12 games, 2.6+0.013, 2026-10-16
   13:15-14:42; 49.40 %, W 2406 D 5552 L 2532). 4 stays the best 8-bucket 20 M net.
7. (Volker 2026-10-16) Old + new set at 40 M x 800 - the one left with a chance to beat 4. (Written when the first
   WDL runs looked like no gain - they had trained without results; with results WDL is the largest step, see 5.)
8. (Volker 2026-10-16) One bucket (--stacks 1) with old + new, 20 M x 800, to see whether old + new profits from them. Against the best 8-bucket
   20 M x 800 net (curr if it beats 4, else 4).
   Run with the book as standard (2026-10-17): bookonce1 = old + new set + book, --stacks 1, against bookonce (8
   stacks, otherwise identical): **H0 accepted after 10777 games, bounds -2/+3** (Mac Studio, 14:27-15:58; 49.38 %,
   W 2659 D 5326 L 2792). The 8 stacks stay.
9. (Volker 2026-10-16) The book plies of the new set, evaluated once each (qet --bookeval, depth 9, HCE), two ways:
   (a) the values filled into all 10 M games (gamefile --pgn2gam book=) - early positions weighted as in the old sets;
   (b) the evaluated book as a set of its own (gamefile --book2gam, every book position once) beside the games
   without their book plies. Both old + new, 20 M x 800; SPRT against 4 and against each other.
   Volker 2026-10-16: if (a) against (b) comes out undecided, (b) - the book as a book, every position once - is the
   standard for all further trainings (the logical one; the old sets already overweight the start positions).
   **(a) filled against 4: undecided after 15000 games** (LLR -1.79, bounds -2/+3; 49.77 %, W 3694 D 7542 L 3764;
   Mac Studio 2026-10-16 19:45-21:50).
   **(b) bookonce against 4: H1 accepted after 12102 games, bounds -2/+3** (50.64 %, W 3118 D 6020 L 2964; Mac
   Studio 2026-10-17 02:22-04:04). (b) is the standard for the book plies from now on.
   **(a) filled against (b) bookonce: H0 accepted after 5588 games, bounds -2/+3** (48.73 %, W 1374 D 2698
   L 1516; Mac Studio 2026-10-17 04:05-05:10, paused 04:27-04:45 for the WDL 0.90 SPRT).
10. (Volker 2026-10-16) After the WDL weighting is settled: the old sets together with the new set with WDL at the
   best blend - (a) sets 1-6 without results (`oldwdl1`), SPRT against the best WDL net; (b) sets 1-3 with results
   (equal players: HCE-HCE, nnue1-nnue1, nnue2-nnue2), 4-6 without (`oldwdl2`), SPRT against (a). The trainer weights
   per position, so files with and without results train together without a change.
Then decide according to what was reached.

**What the new set is tested for (Volker 2026-10-11).** Always against the best set so far (sets 1-6, nowdl),
with the identical procedure of today's standard (256 x 32, 8 heads, sflike, 800 epochs, 20 M per epoch - or
40 M if the running 40 M training wins its head to head), head to head 3000 games; the reference field only for
a winner. The mixed 10 M set is no longer the comparison.
1. new set only against old set only, both without the result.
   1b. only if the new set is not worse: the new set with WDL, the weight of the result optimised. Start with the
   weighting that was successful then: `blend 0.95` (5 % result) - on set 1 it scored 40.65 % against HCE
   against 36.45 % for nowdl (1000 games each, +/-19 each, 2026-09-29), while blend 0.7-0.8 cost 79 Elo.
   In today's procedure that means `--blend-start 0.95 --blend-end 0.95` on the `.gam` with results.
2. new set + old set together (more training data).
3. first the old set, then in all further epochs only the new set - the coarse training may take the "odd"
   games too, the fine training only the new ones.
4. first the old set without the result, then only the new set with WDL - the fine training with WDL once a
   coarse net exists.
3 and 4 need a trainer option to change the data at an epoch (minor version); the epoch of the switch is open.
**To do after the label test (Volker 2026-10-10): remove `--skip-tactical`/`--no-skip-tactical` from the
trainer (always skip) and with it `--loader python` (it cannot skip) - trainer 3.1.0, default nets identical
(test_reproducible). Not before both label-test trainings are done, so that both run the same code.**
**A1 + psqt only if psqt pays (Volker 2026-10-09)** - the A1 command with `--psqt` the only difference,
~35 h on the Mac (`tmp/mac-a1-psqt.sh`, not started), then against A1 e800. The psqt test now running
on Linux is the same question on the 256 x 32 one-head net (s1-sflike).

### Architecture A2: king mirrored left-right, HalfKA_hm (Volker, 2026-10-05)
A test of its own, after A1, so that nothing goes wrong unseen. With the own king on files e-h the
board is mirrored a<->h, 32 king squares instead of 64, each weight sees twice the positions. The engine
side is the harder part: feature indices mirrored without costing nps, the king caches (fewer of
them), and when the king crosses the d/e line the cached positions have to be updated with mirrored
bitboards.

### Architecture A3: the net chooses its bucket (Volker, 2026-10-05)
After A2. Today the bucket of a position is its piece count. Idea: a gating layer learns which of the
**8** buckets evaluates a position (mixture of experts) - same number of buckets, only the choice is
learned. Soft (softmax) in training, hard towards the end or straight-through; the engine always picks
one bucket, so it stays as fast. A load-balancing term against the choice collapsing onto few buckets.
Cheap gate input first (piece counts per type and colour, king squares) - from the accumulator it would
cost about a second first layer. Compared against the same net with buckets by piece count.
Only if the learned choice works: more buckets become an option, as they are cheap in the engine.

### Architecture A4: further mixture-of-experts steps - only if A3 shows success (Volker, 2026-10-05)
Taken from large MoE language models (one with 512 experts per layer, better than its dense sibling at
less compute per token). Costs measured against the first layer of A1 (2 x 512 x 16 = 16,384 MACs):
- a router with access to the context: the choice computed from the accumulator (2 x 512 -> 8),
  +8,192 MACs, about +50 % on the first layer
- a choice of its own per layer: layer 2 picks its expert from the 16 outputs of layer 1 - almost free
- a fixed expert plus chosen ones (e.g. 9 x 16: one always, one of 8): the fixed one learns what holds
  everywhere, the chosen ones only the particular - doubles the first layer
- more experts (8 -> 16 -> ...): no cost per position, only data per expert

### Stockfish architecture on sets 1-6 with HCE labels, on to at least epoch 100 (Volker, 2026-10-04)
Goal: the same question as the run to epoch 10 - is it our data or our net and training? - answered at
a comparable saturation. The SF17 feature transformer is 12 times as wide as ours (3072 against 256), so
it needs about 12 times the positions before it can be compared with our net: our net was close to its
plateau at ~1 G positions, which makes ~12 G for the SF net, at least 90 more epochs of 100 M. At e10
(1.0 G positions) it scored 49 % against HCE and was still rising (e1: 32.6 %); that says nothing yet.
Measure every 10 epochs against HCE (2000 games, 10+0.05, like e1 and e10) and compare with our nets.

State 2026-10-05 19:25: 14 epochs done, paused for the early-position run. Resume with
`RESUME=<ckpt> ACCELS=mps sh tmp/sf-train-to100.sh` from
`tmp/sf-train-1/lightning_logs/version_4/checkpoints/epoch=13-step=103767.ckpt` (state after epoch 14;
`test/nnue/sf-train-1/sf-train-1-e10.ckpt` is the state after epoch 10, kept out of tmp/),
`--max-epochs 100` or more, otherwise the call of `tmp/sf-train-to10.sh`. ~50 min per epoch on the Mac
gpu, ~75 hours for 90 epochs - whenever the gpu is free, last on the list.

Against the hangs: `caffeinate -dimsu` running for the whole run (the night's two "hangs" were idle sleep
of the Mac), no pinned memory on MPS (fixed in nnue-pytorch qapla-sf17), stack dumps every minute, the
gpu watcher, memory log.
   **Pure lowsel, 2026-10-08 22:31:** set1-lowselpure (2.2.1, best e07, held back 0.002041) against set1-hce-retrain
   (2.2.0 = 2.2.1, e07) - same trainer, command, games; only the labels differ: lowsel 53.88 %, +/-10 each, 3000
   games, about +27 (difference error about +/-14). The wider search does make better labels; nolmr (lmr off as
   well) made worse ones (hce-retrain 55.08 % against it). Logs in test/nnue/results-lowselpure/.
   Set 1b played 2026-10-08 20:34 - 10-09 04:25: 1,000,333 games (`test/nnue/games-hce-t2-depth6.pgn`) - 313 more
   than leaves, from the pause for the lowsel head to head (qet replayed some leaves on resume; with 2 threads
   they are other games). Labelling on Linux since 04:27 (`chunks-set1b` -> `labelled-set1b`, HCE depth 8,
   1 thread, concurrency 30, chunk 101 has 333 games).
   **Open question (Volker 2026-10-08): the order of the data.** E.g. the "wild" games of the weak nets first as a
   grounding, the "good" HCE-HCE games after. Needs a trainer option that reads the files one after another
   instead of mixed (a minor version). Not started.
   Data saturation is unknown (Volker): the old measurements had too few games for small steps and came from the
   old training, which may not have used more data; Stockfish sees every position about once, we ~8 times.
