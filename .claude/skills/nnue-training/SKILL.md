---
name: nnue-training
description: Everything about building and measuring Qapla's own NNUE - generating and labelling game sets, converting them, training nets on the Mac, building the engine binaries that play them, running epoch and reference tournaments on the Linux and Windows machines, and reporting. Use whenever the work touches nnue data, a training run, a net, a labelling run or a tournament between nets.
---

# NNUE training for Qapla

The goal: a net of our own that is clearly stronger than the hand written evaluation (HCE). The
target bar is Stockfish's net in Qapla, roughly 500-600 Elo above HCE. Stockfish details (PSQT
accumulator, a second small net) only come after our net has gained about 500 Elo - do not propose
them earlier.

Background documents in the repository - read the one that matters before acting:

| what | where |
|---|---|
| the data sets, their recipes and sizes | `test/nnue/dataset/DATASET.md` |
| how the data was generated, loader, GPU instance | `src/nnue-data/generated-data.md` |
| trainer overview | `src/trainer/README.md` |
| the pipeline steps (play, label, convert, train) | `src/pipeline/pipeline.toml` |
| machine config (hosts, paths, AWS) - **not in git** | `src/pipeline/local.toml`, shape in `local.example.toml` |

## Machines and what each is for

| machine | reach | repo | used for |
|---|---|---|---|
| Mac (MacBook Air M4, fanless, local) | - | `/Users/volkerbohm/dev/qapla/qapla` | training (MPS GPU), small tournaments/SPRTs at concurrency 9 |
| Mac Studio (M5 Max) | `ssh macstudio` | `~/dev/qapla/Qapla` | **training (MPS) from 2026-10-13**, tournaments/SPRTs, depth-9 play. 18 cores: 6 super + 12 performance, 48 GB, 820 GB free |
| Linux `qapla` | `ssh mangar@qapla` | `~/dev/qapla` | tournaments (14 pairs), labelling (15 engines). 16 real cores |
| Windows `Ryzen9` | `ssh mangar@Ryzen9` | `C:\development\Qapla2` | tournaments, labelling. 16 cores (5950X, Zen 3, AVX2, no AVX-512) |
| AWS | `aws login --remote` | - | spot instances; currently nothing runs there, data removed |

- Code reaches the other machines **only through GitHub** (`git pull` there). Generated data -
  nets, game files, pgns, chunks - is copied directly with `scp`.
- Nothing machine specific goes into git: `local.toml` is ignored, scripts stay neutral.
- Linux: never put extra load on it while a tournament runs there. Kill qet with `pkill -x qet`,
  never with a pattern - a pattern matches the ssh command line itself.
- Windows over ssh: the default shell is cmd. For anything non-trivial pipe a script into the msys
  bash: `printf '...' | ssh mangar@Ryzen9 "C:/msys64/usr/bin/bash.exe -s"` (put
  `export PATH=/usr/bin:$PATH` first). A process started by an ssh session on Windows dies with the
  session: start long runs through WMI with a `.cmd` file written locally and copied over:
  `powershell -NoProfile -Command "Invoke-CimMethod -ClassName Win32_Process -MethodName Create -Arguments @{CommandLine='cmd /c C:\development\Qapla2\test\log\<name>.cmd'; CurrentDirectory='C:\development\Qapla2'}"`.
  Never build escaped cmd/powershell strings inline - write the file locally, `scp` it.
- Tools: Mac/Linux `~/bin/qet`, Windows `C:\development\bin\qet.exe`. The qet source is
  `~/dev/qapla/engine-tester` (branch 0.7.0); on Windows `C:\development\qapla-engine-tester`,
  `cmake --preset release && cmake --build --preset release`, then copy to `C:\development\bin`.

### Speed of the machines

Measured with `qet --systemtest maxcores=N step=1 steptime=30` (10+0.05, Hash 64): nps **per engine**
(qet's `avg-nps`) at a given number of parallel games. qet's `total-nps` is not used - at the last step of the
M4 run it reported 22.1 M against 9 x 1.63 M. Use the table to scale a time control between machines: equal
nps per engine means equal search.

**NNUE** - the 256 x 32 8-head net (`nnue-s8-40m-v3.1.0-e800.nnue`), binary from 39d3491/d3cb308 built with
`QAPLA_USE_NNUE`, 2026-10-12:

| parallel games | M4 | Mac Studio, normal | Mac Studio, low power |
|---|---|---|---|
| 1 | 3.90 M | 3.95 M | 2.98 M |
| 6 | 2.31 M | 3.45 M | 2.78 M |
| 9 | 1.63 M | 3.15 M | 2.22 M |
| 12 | - | 2.90 M | 1.71 M |
| 17 | - | 2.73 M | 1.38 M |

**HCE** - the same binary without a net (run in a directory without `qapla.nnue`), M4, 2026-10-12:

| parallel games | M4 |
|---|---|
| 1 | 5.25 M |
| 6 | 3.08 M |
| 9 | 2.58 M |

**Windows Ryzen9** (5950X, 16 cores / 32 threads, the same CPU as Linux - similar, not identical),
`Qapla-stacks-nnue.exe` (4725387, avx2; same node count as the Mac with the 40 M net), 2026-10-12:

| parallel games | NNUE | HCE | HCE / NNUE |
|---|---|---|---|
| 1 | 1.67 M | 3.64 M | 2.18 |
| 8 | 1.61 M | 3.44 M | 2.14 |
| 16 | 1.55 M | 3.34 M | 2.16 |
| 20 | 1.35 M | 2.95 M | 2.19 |
| 24 | 1.19 M | 2.59 M | 2.18 |
| 30 | 0.97 M | 2.22 M | 2.30 |

Up to 16 games each has a core of its own: flat nps, tiny spread (NNUE 15-30 k). From 17 on two games share a
core through SMT; the spread jumps (NNUE up to 187 k at 22, HCE up to 476 k at 21) while some cores are shared
and some not, and falls again once nearly all are (NNUE 51 k at 30). At 30 an engine has 58 % (NNUE) and 61 %
(HCE) of its single-game speed. SMT pays: 30 games give 29.1 M NNUE in all against 24.8 M with 16 (+17 %).

**Compare machines by what the whole machine delivers at the number of games it is run with**, never core
against core: the cores are of different kinds (super, performance, efficiency, SMT threads) and a single
game alone says nothing about a tournament. NNUE in all (nps per engine x parallel games, short runs):

| machine | parallel games | NNUE in all |
|---|---|---|
| Mac Studio M5 Max, normal | 17 | 46.4 M |
| Ryzen 5950X (Windows; Linux the same CPU) | 30 | 29.1 M |
| Mac Studio M5 Max, low power | 12 | 20.6 M |
| M4 MacBook Air | 9 | 14.7 M (less under sustained load) |

**These figures hold for that NNUE version only, not for HCE, and the other way round.** The ratio between
the machines differs: HCE is 1.35x the NNUE speed on the M4 with one game, 1.58x with nine. A time control
scaled for the one does not carry over to the other. Mac Studio HCE and Linux are not measured yet (Linux has the same CPU as Windows).

- **The figures are short-run figures and higher than under sustained load.** A systemtest step lasts
  30 s on a cool machine. The M4 is a fanless MacBook Air - it holds its temperature by lowering the clock: in a repeat on 2026-10-12, after three tests, it was ~20 %
  slower at every step (3.05 M with one game, 1.88 M with six, 1.43 M with eight). powermetrics (Volker)
  showed the CPU at ~12 W from 4 games on, falling to ~10 W at 7 and ~8 W after; the E-core clock stayed
  about constant, the P-core clock fell. In the long tournaments it is clearly warmer than in these tests.
  For a time control that has to hold over hours, measure over a much longer run.
  Training (GPU) and games (CPU) on the M4 share this one heat budget: running both at once always cost
  speed on both sides - this is why. Train or play on the M4, not both.
  **With the lid closed on battery the M4 sleeps** (2026-11-09/10, Volker closed it on purpose): only DarkWakes of a
  few seconds every 2-16 minutes - 03b fell from ~5 to ~0.1 games a second for three hours. A sudden collapse of
  the rate there: `pmset -g log | grep -E " (Sleep|Wake|DarkWake) "` first.
- Mac Studio in **low power mode** (Volker uses it, at full load the machine is loud): the throughput flattens
  from ~11 games on (2.6 M with one game, 19.7 M total with 17). It is **not** "performance cores only" (an
  earlier guess): powermetrics during the 12-game SPRT showed all 18 cores busy at ~14 W CPU, the clocks
  capped - both performance clusters at 2652 MHz (max 4380), the super cluster at 1980 MHz (max 4608).
  Volker's reading: macOS caps the clocks so that a super core at ~1980 MHz is about as fast as a performance
  core at ~2652 MHz and treats all threads alike. The systemtest supports it: the per-move nps spread stays
  as small as in normal mode (80-105 k on 1.7-2.9 M, i.e. 3-6 %, up to 14 games); a 25 % slower cluster would
  show a far larger spread. From 15 games on the spread grows (139-217 k). The first SPRT there ran 12 games
  at 6+0.03. **In low power mode never more than 12 parallel games** - the throughput does not grow beyond that.
- **Mac Studio for long runs: normal mode, 12 parallel games.** At 12 games in normal mode the CPU draws ~50 W
  and the machine stays quiet; in the systemtest with 17 it got loud (Volker 2026-10-13). HCE at
  depth 9 (10 M book play): ~10.2 games/s in low power mode (~14 W), 14.1 games/s in normal mode (~50 W);
  Linux at 30 ~12, the M4 at 9 ~6.1 (throttled).
  14 games (2026-10-13): ~56 W, 16.9 games/s, the fan came on briefly and went quiet again - the limit of what
  runs without the fan. Depth-9 games are short moves with much engine-tester traffic in between, so the load
  is not continuous; a time-control tournament at 14 may well be louder.
  16 games (2026-10-13): 19.0 games/s; the fan rose at the start and settled quiet again - the fan reacts to
  the step in load, not to the steady heat. 16 is the setting for depth-9 play there.
- mediaanalysisd (photo analysis of a new Mac) took up to ~1.8 cores at times during the low-power run
  (steps 11-13 too low).

**Training on the M4** (MPS), today's procedure (256 x 32, 8 heads, sflike, 40 M positions an epoch,
6 workers), from the 40 M run of 2026-10-11/12: ~163 s an epoch, ~247 k positions/s when nothing else runs;
170-190 s while the Mac is used. 800 epochs ~36-38 h.

**SPRTs between nets run on the Mac Studio, beside the training (Volker 2026-10-15)** - one machine for train and
test, no copying of nets; Linux stays for the reference field and data, the M4 for extra runs. Concurrency 12
(quiet). The time control was first scaled to the nps of Linux, where 10+0.05 is the standard: NNUE per engine at 12
games on the Studio 2.90 M, on Linux at 30 games 0.97 M (systemtest, short runs) - factor 0.33: 3.3+0.017 would
give the search of Linux at 10+0.05. **Volker 2026-10-15: the SPRT has to finish within one training (20 M x 800,
~2.2 h), `--sprt maxgames=15000`, so a test round closes every 2.2 h with one net in training ahead.** 15000 games
in 2.2 h at 12 games is 6.3 s a game; at 10+0.05 a game takes ~24 s a slot (M4 SPRT, 2026-10-15), so
**`--each tc=2.6+0.013 option.Hash=64`** (0.26 of 10+0.05 - shallower than Linux at 10+0.05). For NNUE only.
Results still compare only within a machine.

**Trainer 3.2.0 (fastft, 2026-10-15) on the Mac Studio**: 20 M an epoch in 9 s (10 s with 16 games of play beside
it), ~2.1-2.2 M positions/s - 1.9x trainer 3.1.0; 800 x 20 M in ~2.2 h. The python process then needs about half
a core, the gpu shows ~100 % at ~30 W (memory-bound gathers and sums, not the matrix units an image model fills
at ~100 W). So the Mac Studio trains AND plays (or tests) at the same time; the play lost ~11 % beside 3.1.0.
The training fills the gpu so far that the screen of the Mac Studio can hang - a login at its console did
(2026-10-16). Freeze the training for that and let it go on: `kill -STOP <pid of train.py>`, then `kill -CONT`;
nothing is lost.
**Training on the Mac Studio** (MPS, M5 Max), same command, 2026-10-13, while the depth-9 play ran with 16 games:
~38 s an epoch, ~1.05-1.12 M positions/s - **4.3x the M4**; 800 epochs ~8.5 h. The play lost ~11 % meanwhile
(19 -> 16.9 games/s); no heat contest as on the M4, only noise. Setup there: `src/trainer/.venv` from brew
python 3.14 with torch 2.14.0 and numpy 2.5.3 (the M4's versions), the native batcher builds itself on first use,
sets 1-6 nowdl copied to `test/nnue/dataset/` (md5 checked). `train.py` does not create `--out` - mkdir it first.
Pull the working copy there before every training: the trainer reaches the Studio only through GitHub.

## Where things go

Run outputs - tournament and SPRT state, pgns, run logs, training checkpoints, speed tests, chunk
copies - go to `tmp/` (see CLAUDE.md), which may be emptied at any time. What is worth keeping is
moved out explicitly: nets to `test/nnue/`, binaries to `new-versions/`. Check free disk space before
anything that writes gigabytes: a Stockfish-architecture checkpoint is 1.6 GB per epoch.
Old checkpoints of Stockfish-architecture training go to the external SSD of the Mac,
`/Volumes/T7/qapla/<run>/` (copy, compare, then remove locally); the `.nnue` nets stay in the repo.

**Milestone nets** (Volker 2026-10-30/31): only milestones are kept - the first net, every new standard, every
release net, the best of each measured series and the top 4 of the running gauntlet. They sit in
`test/nnue/milestones/` on the T7 (M4 symlink), the Mac Studio and Linux, identical on all three (`MD5.txt`,
`README.txt` with the role of each). Training directories with checkpoints and every net in between are deleted
once the result is recorded. A net a running tournament state loads stays until that tournament has ended.

## The data path

```
play (qet, depth 6)  ->  template pgn  ->  label (qet analysis, depth 8, direction=reverse)
  ->  labelled pgn (lan, values in comments)  ->  convert  ->  .gam (QAPLAGM2)  ->  train
```

- **.gam format**: 3 bytes per ply - 11 bit move, 2 bit result, 11 bit value code (win
  probability, sigmoid(v/400)). Defined in `src/trainer/format.py`.
- Sets 1-3 are 1 M games each, sets 4-6 2 M each - 9 M games, 1.04 G positions in all (counted
  2026-10-05). Who played them: set 1 HCE-HCE (1/9 of the games), set 2 nnue1-nnue1, set 3 nnue2-nnue2,
  set 4 nnue1-HCE, set 5 nnue2-HCE, set 6 nnue1-nnue2. Positions with a value: 139 M, 124 M, 138 M,
  190 M, 252 M, 197 M. Each exists as `<set>.gam` (with
  results) and `<set>-nowdl.gam` (result RESULT_NONE). nowdl trained better on set 1 in September (0.x trainer);
  on the new set the results help a lot (blend 0.80, see "Value, win probability and WDL").
- The template pgn of a set is not kept; it is derivable from the .gam.
- **Converters** - use the C++ tool, byte-identical to the Python scripts and ~60x faster:
  `~/dev/qapla/chess-tools/build/release/gamefile --pgn2gam in=<pgn> out=<gam> wdl=none`
  and `--gam2pgn in=<gam> out=<pgn>`. (Python originals: `src/trainer/convert.py`,
  `src/trainer/export-pgn.py`.) Build: `cmake --preset release && cmake --build --preset release`
  in `~/dev/qapla/chess-tools`.
- A subset of a .gam by game index: `format.read_games` / `format.write_games` in a few lines of
  Python, run from `src/trainer`.

### The new sets: one game per leaf of a large book (Volker 2026-10-11 / 2026-10-17)

The data that made the best nets: a book of N leaves (Qapla's `nnuebook add`, `new-versions/Qapla-bookgen-mac`), one
game per leaf HCE against HCE at depth 9, the play values as labels, the results for WDL; the book itself evaluated
once (`qet --bookeval`, version 2) and trained once per position (bookonce). Details and commands in
`src/nnue-data/generated-data.md`.

**For more data (Volker 2026-10-17): a book ten times the largest so far - 100 M leaves** (`start-positions-100m.bok`,
the 10 M book extended by 90 M leaves, seed 3), built and evaluated on the M4. **Once evaluated it is split into 10
books** with `gamefile --booksplit in=<book> out=<name>.bok parts=10` (chess-tools 4add7dc, Volker's splitter: leaf i
in book order goes with its line into part (i mod 10) + 1, so every part gets all opening moves alike, each carries
the payload, together they hold every line once). **Each part is the start of an independent training set** - 10
sets of 10 M games that can be produced one after another, on any machine.

### Labelling (relabelling a set with another engine)

1. `gamefile --gam2pgn` the set's .gam (with results!) to a template pgn.
2. Split into chunks of 10000 games with `split_into_chunks` from `src/pipeline/pipeline.py` -
   chunk k holds games (k-1)*10000 .. k*10000-1 of the set.
3. Copy the chunks to each machine and run
   `sh src/pipeline/label-chunks.sh <chunks> <out> <qet> <engine> <engine dir> 8 <concurrency> [first] [last] [Option=value ...]`.
   It writes a `.done` marker per finished chunk and skips marked chunks, so it can be stopped and
   restarted. `[first] [last]` splits a set between machines. Everything after the range becomes a
   UCI option of the engine. Use a separate chunk directory per labelling engine (hard links), so
   the markers do not mix.
   **Pull the working copy of every machine before a labelling with options, and prove the options
   reach the engine.** A label-chunks.sh older than 239020f takes the range but drops every option
   after it without a word: on 2026-10-04 Linux and Windows (both at fe600b3) labelled set1-lowsel
   15-101, set 2 1-20 and set 3 1-9 with plain HCE; it showed only as half the chunk time, found three
   days later. The proof: label ~50 games of the chunk with and without the options and compare with
   the run's output - it must be identical to the one with options (`tmp/cmp2.py` style, matched by
   move sequence). The chunk time is a hint too: the wide lowsel options cost a factor ~2.2.
4. qet analysis may write games in a different order; the game set is the same. Check with a
   multiset comparison of the move sequences before comparing two labellings.

Throughput at depth 8 (one chunk = 10000 games): Stockfish eval ~43 min on Linux (15 engines),
~46 min on Windows (15); low-selectivity HCE ~37 min on the Mac (9).

## Engine binaries

The Makefile release build is `make Release -j`. Variants needed here:

| binary | build |
|---|---|
| nnue engine (plays a net) | `make Release -j EXTRA_DEFINES="-DQAPLA_USE_NNUE"` plus `NATIVE=1` on x86 |
| HCE opponent | the same source **without** `QAPLA_USE_NNUE` (or the nnue build without a net) |
| Stockfish eval | branch `nnue-branch`, `EXTRA_DEFINES="-DUSE_STOCKFISH_EVAL"`; nets `nn-1111cefa1111.nnue` and `nn-37f18f62d772.nnue` are read from `nnue/` under the working directory - run it with qet `dir=<repo>/test/nnue/stockfish-eval` |

- **Without `QAPLA_USE_NNUE` the engine silently plays HCE whatever `NnueFile` says.**
  `nnueeval` still loads the net, so it is no proof. The proof is a short search with and without
  the net: the node counts must differ. `epoch-tournament.sh` checks this before every epoch.
- `NATIVE=1` on Linux: without it the nnue takes the 128 bit path and loses ~22 % speed.
  Windows: `-arch:AVX2` is in the Makefile already; `NATIVE=1` works there too.
- Stockfish eval on Windows needs `USE_SSE2 USE_SSSE3 USE_SSE41` besides `USE_AVX2` (fixed in the
  nnue-branch Makefile) - without them the values are deterministic but wrong. Check any new
  platform build against Linux or the Mac: identical node counts on a few positions.
- `nnue-branch` converts Stockfish's value with its own `to_cp` before the search sees it.
- **A change of EXTRA_DEFINES needs `make BUILD_TYPE=Release clean` first.** The defines are no make
  dependency: without the clean the old objects are linked and the binary is the previous shape or
  variant, silently (2026-10-05: an "A1" build on the Mac was 256 x 32, a "before" build on Windows
  was A1 and refused the 256 net, so its node check ran without a net). After every build check what
  it is: `printf 'stat\nnew\nnnueeval net <net>\nquit\n' | <binary>` - the `new` is needed, without
  it nnueeval evaluates the empty board.
- **A new net shape is checked across the SIMD paths**: the same net, the same positions at a fixed
  depth on the Mac (NEON) and on Linux or Windows (AVX2) must give identical node counts. The AVX2 dot
  product once stepped by 32 bytes and read past a 16-wide layer (fixed in 2527211); nnueeval at one
  position did not show it, a tournament did (-175 Elo).
- Net shapes: `-DQAPLA_NNUE_ACCUMULATOR=512 -DQAPLA_NNUE_L1=16` and `train.py --accumulator 512 --l1 16`
  (architecture test A1); the shape number of the file refuses a net of another shape.
- Build one version at a time in the one working copy; copy binaries to `new-versions/` under a
  telling name. Never commit search flags switched on for an experiment.
- The Makefile compiles **every `.cpp` under the repo** - never leave scratch `.cpp` files in
  `test/log`.

## Training

**Read the skill `nnue-trainer` first**: the trainer is versioned (major.minor.patch, CHANGELOG.md),
every change is proven or recorded by `test_reproducible.py`, trained files carry the version in their
name (`net-v2.2.1-epoch09.nnue`), and two nets are compared only when they differ in one factor.

Run on the Mac, from `src/trainer`, with the venv: `src/trainer/.venv/bin/python` (system python
has no torch). Create the output directory first.

```
.venv/bin/python -u train.py <gam> [<gam> ...] --out <dir> --blend-start 0.8 --blend-end 0.7 \
    --epochs 20 --patience 2 --workers 6 --seed 1 --validation-every 100 --stacks 1
```

- **Captures and checks are always skipped** (learning 7: about +75 Elo); from trainer 3.1.0 there is no
  option to keep them. The held back loss of a filtered run compares only with filtered runs.
- **Stockfish's procedure is the default** (learning 8, about +44 to +53 Elo over our old way): epochs of
  10 M positions out of an endless stream, lookahead Adam (`optimizer.py`, up to trainer 6.1 RangerLite) at lr 8.75e-4 falling by 0.992 an epoch, up to 800
  epochs, no stopping rule, a net every 100 epochs (`--save-every`), held back loss every 10
  (`--validate-every`). `--epoch-size 0` gives the old way (one pass an epoch, Adam, `--patience`).
- `--stacks 8` = 8 layer stacks (heads by piece count, one shared accumulator). Needs a lot of
  data - for small corpora (a single set or less) train **one head** (`--stacks 1`).
- `--neighbours` trains head i on buckets i-1, i, i+1 as well; it only reaches the heads (~1 % of
  the weights), the accumulator sees the same data - expect little.
- `--resume` continues from the newest checkpoint; `--loader native` (default) is the compiled
  loader `src/trainer/native/batcher.cpp`.
- Nets are written per epoch as `net-v<version>-epochNN.nnue` (before versioning, i.e. nets trained before 2026-10-07: `net-epochNN.nnue`); the log's `best epoch` line names the one with
  the lowest held back loss. Single-head nets are written as QAPLANN1, stacked as QAPLANN2.
- The pipeline wraps this: `python3 src/pipeline/pipeline.py run --only <step>`; steps carry
  `done = true` when they must not run again.
- **Determinism (measured 2026-10-07, 30 000 games of set 1, seed 1):** on the CPU (`--device cpu`)
  two runs give bit-identical nets, `--workers 6` included. On the GPU (mps) they do not, not even
  with `--workers 0`: the loss agrees to ~3 digits, the nets differ. The number of workers changes the
  order of the data, so it is part of the command. Consequence: a trainer change that is meant to
  change nothing is proven on the CPU (identical md5 before/after, like the node count for the
  engine); a GPU run has a run-to-run spread of its own, which a head to head between two nets of
  the same command measures.
- **A comparison of two nets differs in one factor only.** Never play a new net against an old one
  trained with an older trainer or another command; retrain the baseline first (2026-10-07: the
  "+29 Elo for lowsel labels" compared a 14 % lowsel net trained with f6ee940 against e08 from 171fc0a).
- **Held back loss compares runs only with the same labels.** Nets trained on different labels
  (HCE vs Stockfish) have different targets - only games decide.
- Strength follows positions processed, not distinct positions; without heads the plateau was
  ~4-6 G positions at ~62-63 % against HCE.

### Value, win probability and WDL - fixed, everywhere the same (Volker 2026-10-17)

- **One conversion, never changed in one place alone:** probability = 1 / (1 + exp(-value / 400)), value
  in the engine's unit (a pawn 80-95, what Qapla reports as UCI cp). The 400 is `NET_VALUE_SCALE`
  (`src/nnue/nnue-arch.h`, also the scale the net is quantized and read with), `VALUE_SCALE` in
  `src/trainer/format.py`, in `src/nnue-data/game-file.h` and in chess-tools `game-file.h`. A .gam holds the
  probability as an 11-bit code.
- **WDL weight of the games: blend 0.80** (`--blend-start 0.80 --blend-end 0.80`; Volker 2026-10-17 17:0x, from
  the reference field, where wdl80 stands above wdl75 - the SPRT had preferred 0.75; the series 0.95 -> 0.60 is in
  `plan/run-goals.md`). A position with a game result gets 20 % result, 80 % value - the same 20 % the book
  formula below gives one game. **New nets are compared 1:1 against the last 0.80 net** (wdl80 for now) until a
  better one exists. Runs started at 0.75 before that (c1, c2) finish and are compared within the 0.75 line.
- **Book positions are trained once each** (bookonce, `gamefile --book2gam compact=true`), however often they
  were played. Up to 2026-10-17 they carried no WDL at all (result "none", value only).
- **WDL in the book values** (`gamefile --book2gam ... compact=true wdl=k:4`, chess-tools 37d86c0): the
  value of a book position is mixed in probability space with the score rate r = (W + D/2)/N of the N games
  through it: target = (1 - w) * sigmoid(score/400) + w * r, **w = N / (N + 4)** - 20 % at one game, 50 % at 4,
  80 % at 16, towards 100 % at many. Rationale (Volker): at high significance WDL is the true win
  probability, HCE only estimates it. Consequence, intended: an early rook loss, which the games lose
  practically always, gets ~100 % like a lost queen - more than the formula gives even a queen (rook ~76 %,
  queen ~91 %); the meaning sits in the position, not in the piece. Mates stay unchanged, N = 0 unchanged.
  Source: the v2 count book with scores (`--bookwdl book=<eval-v2.bok> out=<eval-v2-wdl.bok>`), where a node
  is the position after its move for score and counts alike.
- **Measured, for reference:** the games of the new set are much sharper than the formula - positions at 65 %
  by the formula score 88 %, at 75 % they score 97 % (2.25 M positions of part 01, 2026-10-17). That is a
  property of HCE playing HCE to the end, not a reason to change the 400.

## Training the Stockfish architecture on the Mac (nnue-pytorch, local branch qapla-sf17)

`~/dev/qapla/nnue-pytorch`, branch `qapla-sf17` (base e215624), venv `.venv` (Python 3.12 via uv).
Local changes, see `QAPLA-SF17.md` there:
- `ft_quantized_one = 127`: Stockfish 17 reads the accumulator with 1.0 = 127; with 255 the nets
  evaluate wrong in Stockfish 17 / Qapla's nnue-branch (wrong sign even).
- Metal kernels for the sparse feature transformer (`model/modules/feature_transformer/metal.py`):
  ~37,000 positions/s on the M4 GPU against ~18,000 on the CPU and ~4,900 with the stock MPS path.
- No pinned memory without CUDA: on MPS the prefetch thread's pinning deadlocks the training
  (sometimes after hours, sometimes at the first batch).
- Is it running? Check `ioreg -r -d 1 -c IOAccelerator | grep -o '"Device Utilization %"=[0-9]*'`
  (99 while training) right after the start - do not wait for the progress bar, it prints every 20 %.
- Data: `gamefile --gam2binpack` (chess-tools), the score written so that nnue-pytorch's target is our
  probability. Export: `serialize.py <ckpt> <net> --features "HalfKAv2_hm^" --l1 3072 --l2 15 --l3 32`.
- Play: nnue-branch built with `-DUSE_STOCKFISH_EVAL -DQAPLA_SF_BIG_NET_ONLY`; the net goes in as
  `nnue/big.nnue` under the engine's `dir=` (with the small net file beside it, unused).

## Measuring

**The reference field measures how much better, not whether** (Volker 2026-10-10). "Is X better?" is a
direct head to head, 3000 games, one factor. Only a net that won it - or is at least ahead, even if not yet
statistically safe - goes into the 10000-game reference field to get its place and its figure against HCE.

- **Epoch tournament** - every epoch against HCE, 1500 games, only the best epoch so far, one at a
  time: `sh src/pipeline/epoch-tournament.sh <run> <nets dir> <training log> <binary> <host>`
  (host from local.toml: `qapla` or `ryzen9`). One state file per epoch:
  `test/log/epochs-<run>-eNN.state`. Stop it with `pkill -f "epoch-tournamen[t].sh"`.
- **Reference tournament** on Linux: `test/tournament/strength-reference.ini`, 10000 games per
  pairing, reference `nnue-set1234` (gauntlet). A new engine joins by an `[engine]` section in the
  state file before `[tournament]` (see `src/pipeline/join-gauntlet.py`), then qet is restarted with
  `--tournament file=<state>` alone. Paused tournaments resume with the identical call.
- **Building a temporary branch on another machine**: `git checkout -B <branch> origin/<branch>`
  after the fetch. A plain checkout of a branch that exists there already takes the old local tip -
  2026-10-04 a Windows build silently came out of the previous commit.
- **A third engine on the command line of a finished two-engine tournament** (same state file) plays
  the missing pairing against the gauntlet engine first, but afterwards also the pairing of the two
  non-gauntlet engines, `gauntlet=true` notwithstanding (2026-10-04, e10 started against e1). Watch for
  the end of the wanted pairing and stop qet then, or give the newcomer a state file of its own.
  **An engine added as an `[engine]` section to the state file** of a `type=gauntlet` tournament (qet restarted with
  `--tournament file=<state>` alone) plays the gauntlet engine only - tested 2026-10-23 with three engines at depth 1:
  A-G and B-G played, A-B not. That is the way to add candidates to the curve tournament (`tmp/curve/` on Linux).
- **SPRT** for "is A better than B": `test/sprt/sprt-standard.ini`, `--each tc=10+0.05 option.Hash=64`
  **before** the engine blocks, challenger `gauntlet=true`, own state file. Exit 14 = H1, 15 = H0,
  16 = undecided.
- **Depth-8 comparison** of search settings: `test/tournament/depth8-selectivity.ini`.
- `python3 src/pipeline/status.py` shows the Mac training, the Linux tournament with Elo per engine,
  and AWS. It reads only Linux; Windows has to be asked directly.

### How to state results - non-negotiable

- Every strength statement carries its uncertainty as a number: 1500 games ~ +/-15 Elo per value,
  the difference of two such ~ +/-21; 5000 ~ +/-11; 10000 ~ +/-8. No "plateau", "better",
  "equal" unless the gap is clearly outside it. A consistent series of measurements counts for more
  than any single one. The "best" of several noisy values is biased upward.
- No hedging phrases ("this is no proof") - the number and a plain classification are enough.
- An SPRT yields H0, H1 or undecided - never quote its win rate or an Elo figure from it.

## Results so far (2026-10-03) - extend this table

| what | result |
|---|---|
| set1234 (1 head) vs HCE | 63.18 % (5000 games) |
| set123456 with 8 heads, best e14, vs HCE | ~ +118 Elo (+/-15, 1500 games) |
| s8-e14 vs set1234 | +17 Elo (+/-7, 10000 games) |
| HCE vs set1234 | about -91 Elo (+/-11, 3900 games, paused) |
| low-selectivity HCE (futility off, lmrDivisor 476, ~2.9x nodes) vs default, depth 8 | +112 Elo (+/-14, 3000 games) |
| nets from 26 chunks of set 1 (260k games, 1 head, 5 epochs), Stockfish labels vs HCE labels | SPRT H1 accepted after 544 games, bounds 0/+15 |
| the same two nets, second SPRT | H1 accepted after 2814 games, bounds 40/50 |

Open work: Stockfish relabelling of set 1 (Windows chunks 1-50, Linux 51-101), low-selectivity
HCE relabelling of set 1 on the Mac (paused at 14 of 101, `test/log/label-set1-lowsel.log`),
HCE-vs-set1234 reference pairing paused on Linux at round 44.

## Reporting while running unattended

Volker often follows only through the app and sees only the chat. Report every 30 minutes in the
chat: a table machine | task | state, the relevant tournament figures with uncertainty, and only
what changed or needs attention. Use a background `sleep 1800` as the timer - cron schedules do not
fire in the VS Code extension.
