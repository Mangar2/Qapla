# Training Qapla's NNUE

This is how Qapla's neural network evaluation came about: what we did, in which order, and what each
step was worth in playing strength. It describes principles and results, not every setting.

**One rule for the whole project: no outside knowledge.** Every training position and every label comes
from an engine of the author: from Qapla itself and, in the latest part of the data, from games of Qapla
against Spike. Spike is the author's earlier engine, developed together with a friend and last released in
2011; in those games its own evaluations label the positions after its moves. No evaluation of anybody
else's engine went into the net. The net is meant to grow out of our own hand-crafted evaluations, above all Qapla's (HCE),
pulling itself up by its own bootstraps.

**How strength is measured.** Whether a step is better is decided by a sequential test (SPRT) of the new
net against the previous one, differing in that step alone. How much it is worth is measured in a
reference field: tournaments at 10+0.05 seconds per game from a common opening book, 10,000 games per net
against a fixed reference. Those figures are typically accurate to within about ±6 to ±7 Elo per net;
differences smaller than that are not claimed. Each heading gives what a step gained over the previous one
and, in brackets, where it stands against the HCE - all from one reference table (October 18, 2026).
The steps after Qapla 2.0.0-001 have a table of their own, see "After 2.0.0-001".

**All these Elo gains were measured in games of Qapla against itself.** Against other engines only part of them
remains. As a rule of thumb, multiply a gain on this page by **two thirds** to get the progress against other
engines. The measurements behind it are in "Against other engines".

## The net

A standard NNUE architecture, kept small:

- **Input:** HalfKA features - every piece on its square, seen from the king of each side,
  45,056 features per perspective.
- **Accumulator:** 256 neurons per perspective, updated incrementally as moves are made and unmade; the
  two perspectives are concatenated.
- **Head:** 512 → 16 → 32 → 1 with clipped ReLU, in eight copies ("layer stacks"); the number of pieces
  on the board chooses which one evaluates a position.
- **Quantized** to 16-bit accumulator weights and 8-bit dense weights for fast integer inference.

Up to Qapla 2.0.0-004 the first layer of the head had 32 neurons instead of 16. A wider net (512 accumulator
neurons, 1024 → 16 → 32 → 1) was tried in October and played no better than 512 → 32 → 32 → 1 at the same amount of
training, so the cheaper accumulator stayed.

## The training data

### A book of positions from the search tree

We did not start from games of strong players. We started from a book of **one million start
positions** built by Qapla itself: from the initial position, all moves, then lines taken half at
random out of Qapla's own search tree, kept only while their value stays close to the best line. The
idea: a net is asked to evaluate the positions a search visits, not only the positions that end up
being played, so the training positions should come from the same place.

### Six sets of games, labelled by Qapla's search

From every book position a game was played at depth 6. Every position of every game was then searched
to depth 8 by the HCE, and that search value became the label. The labelling ran in
[qapla-engine-tester](https://github.com/Mangar2/qapla-engine-tester), which walks each game backwards and
which spread the work over a Linux machine, a Windows machine and, for a while, cloud instances.

To make the games diverse we used three different players: the HCE and two deliberately weak early
nets, trained on far too little data. Games between them - all against all, six sets - wander into
positions a strong engine would never reach, while the labels still come from a sound search:

| set | players | games |
|---|---|---|
| 1 | HCE - HCE | 1 M |
| 2 | early net 1 - early net 1 | 1 M |
| 3 | early net 2 - early net 2 | 1 M |
| 4 | early net 1 - HCE | 2 M |
| 5 | early net 2 - HCE | 2 M |
| 6 | early net 1 - early net 2 | 2 M |

Together **9 million games and about 1 billion labelled positions**. They carried the net up to Qapla 2.0.0-001;
the current net is trained without them, see "After 2.0.0-001".

### A larger book, one game per leaf

The second generation of data uses the same idea at a larger scale. The book was grown from one million
to **ten million leaves**, and from every leaf exactly one game was played, HCE against HCE, at **depth 9**.
The evaluations of the play itself are the labels - no separate labelling pass - and the results of the
games are kept. About 18 opening moves of each game come from the book and were never searched in the
games; so the book itself was evaluated once, every position at depth 9, and is trained as a set of its
own, **each book position exactly once**, however often it was played.

For each book position the book also counts the wins, draws and losses of the games through it. Where
many games went through a position, that score is a better estimate of its value than the search: its
value is mixed with the score, with a weight that grows with the number of games (20 % for one game, 50 %
for four, close to 100 % for many). An early lost rook, which these games lose practically always, thus
counts like a lost queen - the meaning sits in the position, not in the piece.

The next book has 100 million leaves. It was evaluated in the same way and split into ten parts that share the
opening moves alike, so that they can be played independently of each other. Start positions the games of the
first large book had already run through were removed. Two parts were played HCE against HCE, about 18 million games, and half of a third one against Spike:

### Games against Spike

Nine million games Qapla HCE against Spike, two per book leaf with the colours exchanged. Qapla searched to
depth 9, Spike to depth 8, which makes the two about equally strong. Each engine's own evaluation labels the
positions after its moves, and the results of the games are used as in the other sets.

The current net is trained on **about 37 million games**: 10 million from the first large book, 18 million HCE
against HCE and 9 million against Spike, plus the 75 million positions of the 100 million leaf book, each once.

## The main line

### Trained on one set, 139 million positions (−132 vs. HCE)

The first real net, trained on set 1 alone, was still clearly weaker than the hand-crafted evaluation
it learned from.

### More and more diverse data: +223 (+91 vs. HCE)

Trained on sets 1 to 4 the net passed the HCE. The games of the weak nets mattered: a set played by a
weak net against itself made the net learn faster than the HCE's own games.

### Eight heads and a newer trainer: +17 (+108 vs. HCE)

One head per range of piece counts, sharing the same accumulator, measured together with a change of
the trainer. Trained identically under today's procedure, one head and eight play equally strong.

### Leaving out captures and checks: +75 (+184 vs. HCE)

Positions from which a capture is played, or in which the side to move is in check, are left out.
Leaving these positions out (about a quarter of all) changed nothing else and was one of the
largest single gains. It is now always on.

### Fixed-size epochs and a decaying learning rate: +49 (+233 vs. HCE)

Until here an epoch was one pass over the data, with a fixed learning rate, stopped when the loss on
held-back games stopped improving. We switched to a different procedure: epochs of a fixed size
(10 million positions, scaled to the size of our net) drawn from an endless stream of the data, the
RangerLite optimizer, and a learning rate that falls a little after every epoch - 800 epochs in all,
with no stopping rule.

### More training per epoch: +24 (+257 vs. HCE)

With the learning rate falling after every epoch, the size of an epoch decides how many positions the
net sees while it still learns fast. Epochs of 20 million positions instead of 10 gave a clear gain, and 40
million gave a little more again. (The wider net of the earlier version of this page owed its lead to the
doubled training, not to its size.)

### The new games: +20 (+277 vs. HCE)

The old six sets together with the ten million new games, at half the training per epoch of the step
before. The new set alone already beat the old six sets.

### The result of the game, a fifth of the target: +53 (+330 vs. HCE)

The largest step since leaving out captures. The label of a position becomes 80 % its search value and
20 % the result of its game - the result knows what a depth-9 search does not. The share was searched from
5 % to 40 %: each step up to 20-25 % won clearly, 40 % lost. In these games a small advantage is converted
very reliably - positions the search gives 65 % end up scoring 88 % - and the result carries exactly that.

An early test on the old set 1 had found the opposite (the result cost about 80 Elo); it used an older
trainer, a far shorter training and other games, and did not hold up here.

### Old sets, book and new games together: +9 (+339 vs. HCE)

The new games with their results, the book once per position, and the six old sets without results - each
of these confirmed separately to help.

### The results of the old games between equal players: +8 (+347 vs. HCE)

Sets 1 to 3, where both sides were the same player, with their results as well. The results of sets 4 to 6,
games between unequal players, made the net clearly weaker - there the result says more about the players
than about the position.

### Every winning choice, with 40 million positions an epoch: +17 (+364 vs. HCE)

One net from all the choices that won: the new games with their results, the book once per position with
the score of its games mixed in, sets 1 to 3 with results and 4 to 6 without, a fifth of the target from
the result, and epochs of 40 million positions. It became Qapla 2.0.0-001.

## After 2.0.0-001: +52

From here on every net played 20,000 games at 10+0.05 against Qapla 2.0.0-001, all in one table. Each figure is
accurate to about ±3 Elo, the difference between two nets to about ±4. The brackets give the distance to 2.0.0-001;
these figures cannot be added to the ones against the HCE above, as opponent and table are different.

### More games HCE against HCE, the old sets left out: +9 (+9 vs. 2.0.0-001)

The 18 million new games were added in quarters, and each stage was trained with and without the six old sets.
With one quarter of a part the old sets were still worth about 18 Elo; with a whole part that had shrunk to about
7, and they were dropped. More games of the same kind then paid less and less: the last two quarters together
brought less than one Elo.

### A quarter of the target from the result: +4 (+13)

25 % result instead of 20 %. The gain is no larger than the uncertainty of the comparison; the share was kept.

### Games against Spike: +16 (+29)

The first 4.5 million games against Spike gained more than the 9 million games of the second part HCE against HCE
(+9). Two cross-checks show where it comes from:

- **Other data, not more data.** With two quarters HCE against HCE taken out for them, the amount of data
  unchanged, the gain was the same.
- **Mostly the games, less the labels.** With Spike's evaluations replaced by those of Qapla's HCE, about 11 of the 16
  Elo remained.

### Another 4.5 million games against Spike: +5 (+34)

A small gain, just outside the uncertainty. A third batch of the same size brought nothing more.

### A smaller first layer: +18 (+52)

16 instead of 32 neurons in the first layer of the head, everything else unchanged: 512 → 16 → 32 → 1. This is the **current best
net**, carried by Qapla 2.0.0-005 and all later versions so far.

## Against other engines

In a tournament against other engines Qapla 2.0.0-001 gained about **315 Elo over the HCE
version, not the 364** our reference field measures - about 15 % less. The figures on this page are
therefore not transferable one to one to play against other engines.

The tournament: a gauntlet against the 16 engines of the Qapla 0.5 test set (Amoeba 3.4, Avalanche 1.3.0,
Carp 2.0.0, Counter 3.8, Drofa 3.1.0, Lynx 1.7.0, Marvin 5.0.0, Minic 2.46, Nalwald 17.1, Princhess 0.17.0,
Simbelmyne 1.9.0, Tcheran 7.0, Vajolet2 2.8, Viridithas 5.1.0, Willow 3.0 and Qapla 0.4.0-091), 1,000 games
per opponent at 20+0.1 seconds, one thread each, from an 8-ply book:

| | score | performance |
|---|---|---|
| Qapla 0.5.0-001, the HCE release | 37.7 % (16,000 games) | −87 |
| Qapla 2.0.0-001 | 77.4 % (16,000 games) | +213 |

Over all 16 opponents the net version is **about 318 Elo stronger**. Two possible causes for the smaller gap:

- **A gap of more than 300 Elo is hard to measure exactly.** At scores around 80 % a few games more or less
  move the figure a lot, and our reference field measures every net against one far weaker opponent.
- **We optimise against ourselves.** Every step was decided by games between Qapla versions; what wins
  there does not have to win as much against engines that play differently.

For the later nets a stronger field was needed: Stockfish 8, Counter 5.5, Leorik 3.2.1, Marvin 6.3.0, Avalanche 2.1.0,
Carp 3.0.0, Tcheran 10.0, Minic 3.24, Koivisto 6.0, Viridithas 8.1.0, Renegade 1.0.0, akimbo 0.7.0, Black Marlin 7.0,
Halogen 11, Velvet 5.1.0 and Weiawaga 6.0.0, again 1,000 games per opponent at 20+0.1:

| | score (16,000 games) | gain over 2.0.0-001 | in our own table |
|---|---|---|---|
| Qapla 2.0.0-001 | 29.2 % | | |
| Qapla 2.0.0-004, the first games against Spike | 30.7 % | +13 | +29 |
| Qapla 2.0.0-005, the current best net | 33.3 % | +33 | +52 |

The gains, accurate to about ±7 Elo, are again smaller than those between our own versions: of the +52 of the
current net 64 % remain, of the +29 of 2.0.0-004 less than half. The large step from the HCE to 2.0.0-001 kept more, about 85 %.
Two thirds is the rule of thumb we use. The three versions differ
in the net; their search is from September 2026, before the improvements of Qapla HCE 1.0 and 1.1.

With the search of HCE 1.1 the same net scores much better. Qapla 2.0.0-007, the net of 2.0.0-005 unchanged, reached
**47.8 %** against the same 16 engines (16,000 games at 30+0.15 with twice as many engines in parallel, which gives
about the same search depth). That is about 105 Elo more, all of it from the search.

## How good is our data? A net trained on Lc0 games

**A comparison only.** This net uses outside knowledge, so it is no part of Qapla and never will be. It answers one question:
how far does our own data carry, compared with the best that is freely available?

We trained a second net from scratch, exactly like our best one: the same size, the same trainer and settings, 800 epochs of
40 million positions, a quarter of the target from the result of the game. Only the data was exchanged, completely:

| | our best net | comparison net |
|---|---|---|
| games | about 37 million: Qapla HCE against itself and against Spike | 44 million, the Leela Chess Zero project against itself (test80, April 2024) |
| labels | our own searches, mostly at depth 9 | the evaluations of Lc0, taken unchanged as centipawns |
| evaluated positions | 4.4 billion | 4.4 billion |

Both nets played with the same engine, Qapla 2.0.0-007, against the same 15 engines (the stronger field above without Black
Marlin 7.0, which lost many games on time) at 30+0.15:

| net | score | games |
|---|---|---|
| our best net | 46.0 % | 15,000 |
| trained on Lc0 games | **57.8 %** | 12,936 |

**The net from our own games is about 80 Elo behind** (±6), and it is behind against every one of the 15 opponents. Net,
training and search are the same, so the difference comes from the data. Whether it is the games or the evaluations was not
separated. The tournament was stopped early because more games would not have changed the picture.

## Tried, and no better

Each against the best net of its day, differing in that point only.

Before 2.0.0-001:

- **A wider label search** (less pruning, about three times the nodes per label): no difference once the
  training was today's.
- **A wider net** (512 instead of 256 accumulator neurons): no difference at the same training.
- **A piece-square part per bucket**, as Stockfish has it: no difference.
- **Fewer early positions**, as Stockfish skips them: no difference.
- **One head instead of eight**: no difference.
- **First all data, then the new games only** (a fine tuning on the better set): no gain.
- **The book values written into every game** instead of once per position: no gain.

After 2.0.0-001:

- **Mixture of experts** (16 small heads, a learned router picks two for each position, in place of the eight heads by
  piece count), in three variants: 30 to 40 Elo weaker. Our unproven explanation is that a quiet move can change
  the chosen heads and make the evaluation jump.
- **The first layer activated twice**, squared and plain: 15 Elo weaker, partly perhaps because it is 5 to 8 % slower.
- **Games evaluated again backwards**, so that each search knows how the game went on: no measurable difference.
- **Each head trained on the positions of its neighbour with fewer pieces as well**: no gain, ended after 9,100 games.
- **A third batch of games against Spike**: no gain, with either size of the first layer.
- **A newer HCE for a quarter of the first part**: 2.25 million games played again by Qapla HCE 1.1 instead of the HCE from
  September 2026, 6 % of the data: no measurable difference (45.8 % against 46.0 % in the field of 15 engines, 15,000 games each).
