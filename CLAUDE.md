# Qapla2 — Project Instructions

## Building

The release build used throughout the test phase is, on **every** platform:

```
make Release -j
```

Not `make BUILD_TYPE=Release -j` — the `Release` target sets `BUILD_TYPE` itself. The
binary lands in `build/Release/Qapla.exe` (`build/Release/Qapla` on Linux/macOS) and that
is the path the EPD, SPRT and CLOP runs below refer to.

## NNUE training

Everything about generating, labelling and converting game sets, training nets, the engine builds
that play them, the tournaments that measure them and the machines it all runs on is in the skill
`.claude/skills/nnue-training/SKILL.md`. Read it before any work on nnue data, a training run, a net
or a tournament between nets, and keep it current: whatever was learned the hard way goes in there.

## The NNUE trainer

How to run, change and version the trainer in `src/trainer` - major.minor.patch in `version.py` and
`CHANGELOG.md`, the reproducibility test that proves a patch, the trainer version in every trained
file name, and the one-factor rule for comparing two nets - is in the skill
`.claude/skills/nnue-trainer/SKILL.md`. Read it before touching `src/trainer`, before a training and
before a head to head between nets.

## Supervising long runs

Whenever a training, labelling, tournament or SPRT runs on any machine, and after every interruption,
the skill `.claude/skills/run-supervision/SKILL.md` applies: status timer, start checks within seconds,
watchers, finding the cause before a restart, follow-up work, no idle machine.

### x86 is built with AVX2, and that stays so

From May 2025 to January 2027 the Linux build lacked AVX2 (`-march=x86-64-v2`), which makes the engine 9 % slower (22 % with
the larger nets of September 2026) without changing a single move, so no test shows it. Volker 2027-01-02: this must not happen again.

- `ARCH_OPT` in the Makefile is `x86-64-v3` and is never lowered, for no reason. An x86 build of the net without AVX2 does not compile
  (`src/nnue/nnue-simd.h`); that guard stays.
- Older processors get binaries of their own: `make NoAVX2` (SSE4.2 and popcount) and `make OldHW` (neither). **`make Ship` builds
  everything that is shipped for a platform; a release on Windows and Linux always has all three.**
- Binaries that never leave the machine (tests, tournaments, data) are built with `NATIVE=1` on Linux and Windows.
- macOS is built for `apple-m1`, so that it runs on every Apple Silicon; native on a newer Mac uses instructions an M1 does not have.
- `-O3 -funroll-loops -flto` with PGO is the fastest we know (2027-01-02, all with AVX2 and PGO): without `-funroll-loops` 5 to 9 % slower,
  gcc 13 5 % slower, `-O2` and clang 23 within 1 % on Linux, `-O2` 3 % slower on the Mac. Do not measure these again without a reason.
- Node counts do not show a slow build. Before a binary plays in a tournament on Linux, check it:
  `objdump -d <binary> | grep -c %ymm` gives about 5,000 without AVX2 (the C library alone) and more than 10,000 with it.

## The test tools and where they live

Two programs drive the tests: **qet**, the qapla-engine-tester, and **qcg**, the Qapla Chess
GUI. They always sit in the same directory, and that directory depends on the platform:

| platform | qet | qcg |
|---|---|---|
| Windows | `c:\development\bin\qet.exe` | `c:\development\bin\qcg.exe` |
| Linux, macOS | `~/bin/qet` | `~/bin/qcg` |

The command lines further down spell the Windows paths. On Linux and macOS substitute both
sides: the tool becomes `~/bin/qet`, and the engine `cmd=` becomes the path to
`build/Release/Qapla` in the working copy. Everything else — the ini files, the relative paths
inside them, the state files — is the same on all three systems.

### Every tournament, SPRT and CLOP runs in the GUI, driven by remote control

From 2027-01-01 on, on every machine: tournaments of every kind (many opponents or a single one), SPRTs and CLOP runs are played in
**qcg**, started, watched and read out over its remote control. Volker can then look into every run at any time. Not qet on the command
line any more; the qet command lines further down in this file describe the settings, not the program to use.

- How to do it is in the skill `qapla-parameter-tuning` and in `docs/code-doku/REMOTE_CONTROL.md` of the GUI's repository.
- **If the GUI cannot do something a run needs - a setting, a result, a way to control it - the GUI is extended**, not bypassed. The aim
  is that it covers every such job completely.
- **Exception: training data.** Playing, labelling and evaluating data for the nets (game sets, `--bookeval`, `--analysis`) stays with
  qet on the command line; nobody needs to watch that.

## Everything a test produces stays inside the repository

**Logs, state files, pgn files, builds, baseline binaries, scratch files — all of it lives under
the repository directory.** Nothing in `/tmp`, nothing in a home directory, nothing beside the
repo. If I cannot find an artefact by looking inside the working copy, it is in the wrong place.

The places that already exist and are the ones to use:

| what | where |
|---|---|
| SPRT and tournament state, pgn and run logs, training checkpoints, scratch files | `tmp/` (see below) |
| nets worth keeping, training data | `test/nnue/` |
| EPD reports | `test/epd/log/` |
| CLOP logs | `test/clop/log/` |
| builds | `build/<BUILD_TYPE>/` |
| binaries kept for comparison, e.g. a baseline | `new-versions/` |

`.gitignore` keeps them out of commits; staying in the repo is about being findable, not about
being versioned.

### On the Mac, kept training data lives on the external T7

The internal disk of the Mac is too small for the nnue data. **Data that is kept for the long term -
game sets, `.gam` files, labelled chunks, trained nets and their checkpoints, the forensics - goes to
the external volume T7**, under `/Volumes/T7/qapla/test-nnue/`. Every entry there has a symlink in
`test/nnue/`, so all paths stay the same and remain findable inside the working copy.

A computation that is running may keep its data on the internal disk (`test/nnue/<dir>` as a real
directory, or `tmp/`); once it is finished and the result is worth keeping, its data moves to the T7
and is replaced by a symlink. T7 is exFAT: no hard links (they become copies), and macOS adds `._*`
files there, which are not data.

### Temporary data goes to tmp/, and tmp/ can be emptied at any time

Everything a run produces that is not meant to be kept - tournament and SPRT state, pgns and run logs,
training checkpoints, speed tests, copies of chunks, scratch files - goes to `tmp/` in the repository,
not to `test/log/` and not beside the data. `tmp/` is ignored by git and may be emptied at any moment
without asking.

Whatever is worth keeping is moved out of `tmp/` explicitly, at the moment it turns out to be worth
keeping: a net to `test/nnue/`, a binary to `new-versions/`, a result into the version log or the
learnings. What has not been moved out is gone the next time `tmp/` is emptied - that is the point.

Before starting anything that writes gigabytes, check the free disk space; a full disk breaks a
training run at its next checkpoint.

**`tmp/` holds no more than 3 GB on the M4.** Whoever creates the data clears it away:

- As soon as the result of a run or an experiment is written down, its bulk data leaves `tmp/`: what nothing needs any
  more is deleted, what may still be needed is moved to `/Volumes/T7/qapla/`. Scripts and notes may stay.
- Every status report measures `du -sh tmp`. Above 3 GB it is cleared at once, without asking, and the report says so.
- Only data Claude created itself is deleted, and nothing a running job uses.

**One working copy, one build directory.** Do not create git worktrees to build several versions
side by side. Builds are cheap and sequential: build a version, copy its binary to `new-versions/`
under a name that says which version it is, then build the next. Two runs that need two binaries at
once get two files there, not two checkouts. A second checkout hides the build from me — the
`build/` directory of the working copy stops being the version that was last tested.

## Concurrency of test runs

**30 in total, never more — and that is a budget for the whole machine, not per run.** Two runs
side by side get `--concurrency=15` each, not 30 each.

`nproc` is not the number to size this by: it counts SMT threads, and the box here has 16 physical
cores behind its 32 threads. The ini files set 30 for the case that one run has the machine to
itself; override it on the command line as soon as something else is running at the same time.

The two free threads are not spare capacity, they are for qapla-engine-tester itself. It is lean,
but it drives every engine process, writes the pgn and keeps the state file — a run that claims
every thread starves its own driver.

## Waiting for Volker is a decision too

**Leaving a machine idle until Volker decides is a decision like any other and goes through the
explicit-decision skill.** It needs a reason that can be stated: which open question only Volker can
answer, why no run is useful without that answer, and what the waiting costs. "Volker has not said
anything yet" is not such a reason; neither is carrying an instruction that was given for one
situation ("start nothing after these two SPRTs") over to the next.

**Waiting time is a real loss.** Every hour a machine stands idle is an hour of games that is gone
for good — on Linux at 5+0.01 that is around 10000 games. So before leaving a machine idle, look for
the most useful run that does not depend on the open answer: the SPRT that belongs to a finished
CLOP, a run that measures something the decision will need anyway, a pending confirmation. Only when
no such run exists is waiting the right decision, and the reason is written into
`plan/decisions.md` and stated in the report.

## Do not waste time

Do nothing that is unnecessary from today's point of view: no extra run, no repetition, no safeguard whose result
would not change the next step. When something is running that no longer gets us further, because a decision or a
result has overtaken it, say so at once and propose to stop it.

## Mandatory: node-count comparison run for behaviour-neutral engine changes

Any change to the engine that is **not supposed to change how it plays** (refactorings,
cleanups, new code behind a zero weight, renamed/moved functions, performance rewrites,
…) MUST be verified with a comparison EPD run **before and after** the change:

```powershell
c:\development\bin\qet.exe --settingsfile=test/epd/epd-wmtest-depth.ini --engine name="Qapla current" cmd=c:/development/qapla2/build/Release/Qapla.exe
```

Run it from the repository root (the paths in the ini are relative to it). Rebuild
(`make Release -j`) between the two runs.

**Do not set `rapid=true`** (neither in the ini nor on the command line). Rapid mode drops
all engine `info` lines to gain speed, and the node counts come from exactly those lines —
with rapid enabled the run reports no node counts and is useless for this purpose.

The report is written to
`test/epd/log/epd-report-<timestamp>.log`; the last two lines are the relevant ones:

```
Finished EPD test for engine: Qapla current, success rate: 22.00%, total nodes: 172461836
[Timer] Total runtime: elapsed = 0:08.224
```

Acceptance criteria:

- **total nodes must be identical** to the baseline run. Any difference means the search
  actually took a different path — the change is *not* behaviour-neutral and must be
  investigated, not waved through.
- **runtime must stay within 5%** of the baseline (`[Timer] Total runtime`). Identical node
  counts with a clearly slower run mean the change costs speed, which is a regression even
  though play is unchanged. Note that runtime is noisier than node counts — repeat the run
  before concluding that a difference is real.

**That runtime criterion holds only while the node counts are identical.** The ini runs the 100
positions at concurrency 10, so the reported time is a makespan and not a sum: it depends on how
the per position costs happen to divide among ten workers. Once the counts differ, the packets
differ too, and the wall clock can fall while the total computing time rises — this has happened
here, by a tenth, in a version that was in fact a shade slower per node. To compare speed across
different searches, measure nodes per second one position at a time, single threaded.

Report both numbers (baseline vs. new) when presenting such a change.

### The node count answers one question: identical or not

**Identical, or not identical. There is no "barely different" and no "very different".** A
difference below 50 % carries no information about size at all, and must never appear as one —
not in the version log, not in a code comment, not in an answer to me.

Why the size means nothing: it takes one position to move the whole figure. A minimal change can
make a threat visible exactly at the last searched ply. From there the node fails high or fails
low where it did not before, and an entirely different set of nodes gets searched — two to five
times as many for that one position is ordinary. `wmtest` is not balanced either, it holds cheap
and expensive positions, and the same event in an expensive one dominates the total on its own.

It cancels just as easily. Several positions can run completely differently and their surpluses and
deficits can nearly balance, leaving a total that looks almost unchanged. So a small difference does
not even mean that few positions changed — it means nothing at all.

Twenty-five nodes and three percent are therefore the same statement: **the change is reached**.
"Only 25 nodes" is not evidence that a change is harmless; several changes in this project that
looked inert by that measure were rejected by their SPRT.

Exact identity is the one figure that does carry weight, because cancelling out to the very node is
not something that happens by accident.

So write "identical" or "different", and give the two counts. Do not write "−2.85 %", "only 25
nodes of difference", "barely changed", "a large change". Only a difference of the order of 50 % or
more says something in its own right, namely that the search effort itself moved.

And identical is a statement about *this* test set at *this* depth, never about the code being
dead. The ini runs depth 18 for that reason: a change that was invisible at depth 14 here turned
out to be reached at 16, and 18 costs only a few seconds more. If identity still matters for a
conclusion, rerun deeper before drawing it.

When a change *is* meant to alter play, the node count is expected to differ — then the run
serves as proof that the new code is actually wired in and reached.

## Trying out a new version (SPRT)

Any change meant to make the engine stronger is decided by an SPRT run, never by the EPD
success rate.

1. Build HEAD *before* the change and copy the binary somewhere outside the repo — that is
   the baseline.
2. Apply the change, commit, tag it with the next version number (`0.4.0-027` → `0.4.0-028`,
   annotated). Every tested version gets its own tag.
3. Rebuild *after* tagging: the Makefile takes `QAPLA_VERSION` from `git describe --tags`,
   so the engine reports `Qapla 0.4.0-028` and the tag is visible in the test output. A
   build made before the tag shows `<tag>-<n>-g<hash>` instead — no code edit needed, only
   the right order. The version is a compile flag, not a make dependency: after tagging use
   `make BUILD_TYPE=Release clean` first (the `clean` target needs `BUILD_TYPE`
   spelled out), otherwise the old string stays in the binary.
   Verify with `printf 'uci\nquit\n' | ./build/Release/Qapla.exe | grep "^id name"`.
4. Run the EPD test once: the node count must differ, otherwise the change is not active.
5. Run (from the repo root, own state file per experiment):

```powershell
c:\development\bin\qet.exe --settingsfile=test/sprt/sprt-standard.ini --engine name=Qapla-baseline cmd=<baseline.exe> --engine name=Qapla-<change> cmd=c:/development/qapla2/build/Release/Qapla.exe gauntlet=true --sprt file=test/log/sprt-<change>.state
```

Command line parameters override the ini. Engine names must not contain spaces. Change
`test/sprt/sprt-standard.ini` only if qet reports an error in it.

**A time control other than the one in the ini goes in as `--each tc=20+0.1`, before the
`--engine` blocks.** `tc=` is also an option of `--engine`, so written after an engine block it
silently applies to that engine alone and the other one keeps the ini value. The run then compares
one engine at 20 seconds against one at 5 and reports a winrate near 90 % — the only warning is
the number itself. Check the move times in the pgn when a result looks too good.

The `--sprt file=` state file holds the tournament state. The run may be stopped at any
time and continued with the exact same call. If the LLR is still close to a bound at the
20000 games of the ini, continue with a raised limit, e.g. `--sprt maxgames=30000`, using
the same state file. With bounds only 5 Elo apart the LLR moves slowly — game counts in
the thousands say nothing, do not read a tendency into them.

qet signals the result via its exit code: 14 = H1 accepted, 15 = H0 accepted, 16 = undecided
within maxgames. A non-zero exit code here is a result, not an error.

### Short time control or tournament depth: depends on the search depth

**What the code of a change depends on the search depth is tested at tournament depth; everything
else at the 5+0.01 of the ini.** Check it in the code, do not guess, and do not copy the setting of
the last run. The dependency counts both ways:

- **directly:** the depth (or ply, or the remaining time) is part of the formula. Example: the null
  move reduction R = (2847 + 307 · depth + …) / 1024 — at a short time control the large depths never
  occur and a CLOP sets the coefficients for the wrong depths.
- **indirectly:** the code reads something whose state is built up by the search and therefore
  depends on how deep it searches. Example: the history tables — every update is computed from the
  depth (`computeChange(depth + 1)` in `search/butterfly-boards.h`), and how full the tables get, and
  so how good they are, depends on the size of the search. 0.5.0-036 won its SPRT at 2+0.004 and was
  worth nothing at tournament depth (2000 games: −3 ± 10 Elo).

Tournament depth costs about seven times the games per hour (Linux: ~0.4 against ~2.9 games/s).

The reference is the qcg tournament on Linux, which plays 15 games in parallel; an engine there
searches about 2.7 M nodes/s (qet `--systemtest`). The same depth per move is

| machine | engines in parallel | time control |
|---|---|---|
| Linux, the tournament | 15 | 20+0.1 |
| Linux | 30 | 29+0.15 |
| Studio | 12 | 11.6+0.06 |
| M4 (fanless, throttles under sustained load) | 8 | 19.5+0.1 |
| Mac mini M6 | 10 | 11.2+0.05 |

Give it as `--each tc=...` before the `--engine` blocks, as described above.

**Studio beside load Claude started itself: 13.5+0.07, short time control 2.1+0.01.** Only when Claude knows that a high load of its own runs on the
Studio at the same time, a net training for example. Load from anybody else is ignored: use the values of the tables, do not ask and
do not interrupt the work for it, because nobody can tell whether that load is short or lasting.

**The short time control is scaled per machine in the same way.** The ini's 5+0.01 is meant for Linux
with 30 engines; the other machines search more nodes per second per engine and need a shorter time
for the same depth, by the factor of the table above:

| machine | engines in parallel | short time control |
|---|---|---|
| Linux | 30 | 5+0.01 |
| Studio | 12 | 1.8+0.01 |
| M4 | 8 | 3.2+0.01 |
| Mac mini M6 | 10 | 1.6+0.01 |

qet takes the increment in steps of 10 ms (2.3+0.005 becomes 2.3+0.01), so the scaling goes into the base time:
5 s + 40 moves × 0.01 s = 5.4 s per game on Linux, times the factor of the tournament table (Studio 0.40, M4 0.67, Mac mini 0.38),
minus the 0.4 s of the increment.

Runs on different machines that are to be compared — two CLOPs of the same question, a CLOP and its
SPRT — otherwise play at different depths, and a difference between them cannot be told apart from
the difference in depth.

### An SPRT has exactly one output

**H0 accepted, H1 accepted, or undecided. Nothing else.**

And "accepted" means less than it sounds like. An SPRT weighs exactly two candidate values against
each other, the ones given as `eloh0` and `eloh1`. "H0 accepted" says: of those two, H0 is the more
likely one — the data favour it over H1 at the chosen alpha and beta. It does **not** say the true
value is `eloh0`, nor that it lies below `eloh0`, and it says nothing whatsoever about any value
that was not one of the two.

So the run yields no Elo figure, and the score at the stopping point is not one either. A run stops
the moment the LLR reaches a bound, and that is what stopped it, so the score is biased by the very
mechanism that ended the run. Reading a magnitude out of it invents a number the run never measured,
and two such numbers from two runs can be neither compared nor added.

Two consequences follow from it being a comparison of two candidates. The bounds must be genuinely
different values — a test that weighs a candidate against itself has nothing to weigh. And the
closer the two sit, the more games are needed, because the test has to tell two nearly identical
candidates apart: bounds far apart decide quickly, narrow bounds can run for tens of thousands of
games without deciding. Narrow is not the careful choice, it is the expensive one.

This binds everything written down, not just the summary line: **version log entries, code comments
and answers to me.** Write "H0 accepted after 6532 games, bounds −2/+3". Do not write "costs 7 Elo".
The game count is a fact about the run and may be reported; it says how quickly the two candidates
separated, not how large the effect is.

### When an Elo figure is wanted after all

Usually it is not. We are looking for *better*, and that is exactly the question an SPRT answers.
Ask for a magnitude only when something actually depends on it.

When it does, the way to get one is a **tournament**, never an SPRT. Engine A against engine B, run
until the error bound qet reports next to the Elo difference has fallen below the target — under
±5 Elo, say. That yields a figure *and* its uncertainty, which is what an Elo number has to carry
to mean anything.

The figure is always written with that uncertainty. Without one it claims a precision it does not
have.

H1 accepted → the change stays. H0 accepted → move the commit to a branch `dead/<change>`
as documentation of what was already tried and revert it on the working branch.

### Closing run after a series of SPRTs

Once **more than two** SPRTs have been run to find the best version of one todo item, the winner
has to prove itself in a final run against the version the item started from.

Every single run accepts at alpha = 0.05, so over a series the chance that one of the survivors is
worth nothing is no longer small — and a run stops at the moment it reaches its bound, which
favours whatever was fluctuating upwards. Nor can the single runs be added up — they are
decisions, not amounts. The closing run is the only statement that covers the item as a whole.

If it fails, the series produced nothing, whatever the single runs said.

### Evaluations are not tested versions

The items in `test/todo.md` are **evaluations**, a different procedure from trying out a version.
Their code is complete and committed before the first run, every variant switched off. Each item
is switched on in the working copy, measured (EPD, CLOP, SPRT against that committed baseline),
and switched off again — afterwards `git diff` is empty. No commit, no tag, no `dead/` branch,
no version log entry; the result, including exactly what was switched on and any tuned values, is
recorded in the „Erledigt“ section of `test/todo.md`. The rules above on what an SPRT does and
does not say apply unchanged.

Nothing an evaluation finds stays active, H1 included. Turning results into a version comes
afterwards, as a tested version by the procedure above.

## The version log

`plan/version-log.md` gets an entry for **every** tagged version, written as soon as its result
is in — the kept ones and the reverted ones alike. A version whose entry is missing is a version
nobody can learn anything from later. Entries stay in ascending version order.

**The entry goes into a commit of its own.** Never into the commit that carries the change it
describes: when that change loses its SPRT and gets reverted, the revert takes the entry with it
and the record of the failure disappears — which is exactly the record worth keeping. After a
revert, check that the entry is still in the file.

## Tuning parameter values (CLOP)

Values are tuned with a CLOP run, then confirmed by an SPRT like any other change.

**Search and eval parameters are exposed differently.** Both flows build the normal `Release`
binary and differ only in what makes the options appear: a group flag for search values, a
per-file define for eval values. Read the section that matches what is being tuned and do not mix
the two — the wrong switch simply exposes nothing, or exposes hundreds of options that have
nothing to do with the run.

`ReleaseOpt` is used by neither flow. It only sets `PARAM_OPTIMIZE` globally, and it does not
compile: `PARAM_OPTIMIZE` turns `MaterialBalance::PAWN_VALUE_EG` into a runtime variable, which
`basics/tablebase-value.h` uses to initialise the `constexpr TB_CURSED_BONUS`.

### Search parameters only

**`ReleaseOpt` has nothing to do with search parameters.** It only sets `PARAM_OPTIMIZE`, which is
the eval switch. `tunable<>` does not read that define — the group flag alone decides whether the
UCI option exists — so a search parameter run uses the normal `Release` build.

1. Set the group flag of the parameters to be tuned to true — do not commit that — and build
   `make Release -j`. Check the options are there:
   `printf 'uci\nquit\n' | ./build/Release/Qapla.exe | grep "^option name"`.
2. Run (engine as parameter, the ini defines none — a command line `--engine` adds an engine
   instead of replacing one):

```powershell
c:\development\bin\qet.exe --settingsfile=test/clop/clop-standard.ini --engine name=Qapla cmd=c:/development/qapla2/build/Release/Qapla.exe --clop samples=<N> --clopvalue name=<UciOption> min=<min> max=<max> [--clopvalue ...]
```

3. Round the estimates, put them in as the new defaults, set the group flag back to false,
   then tag and run the SPRT against the previous version.

### Eval parameters only

Eval values are exposed by a per-file define instead of a group flag, and **for them
`ReleaseOpt` must not be built at all.** `ReleaseOpt` defines `PARAM_OPTIMIZE`, and every eval
file turns that into its own switch:

```cpp
#ifdef PARAM_OPTIMIZE
#define PARAM_OPTIMIZE_KING_ATTACK
#endif
```

So `ReleaseOpt` activates *all* of them at once — `PARAM_OPTIMIZE_BISHOP`, `_KNIGHT`, `_PAWN`,
`_QUEEN`, `_ROOK`, `_THREAT`, `_SPACE`, `_KING_ATTACK`, `_IMBALANCE`, `_MATERIALBALANCE`,
`_PST` — which floods the UCI option list with hundreds of entries that have nothing to do with
the run and costs speed in the parts that are not being tuned.

Instead add the define of the affected file only, above its `#ifdef PARAM_OPTIMIZE` block:

```cpp
#define PARAM_OPTIMIZE_KING_ATTACK
```

and build the normal `make Release -j`. Only that file's parameters become UCI
options, the rest of the eval keeps its compile time constants.

Steps 2 and 3 of the search flow apply unchanged. Remove the define again when the run is done —
it must never be committed.

### Applies to both

**Never tune more than 10 parameters in one run.** CLOP cannot separate more than that; split the
set into runs of related values instead.

**Values that can cancel each other out do not go into the same run.** Numerator and denominator
of the same division are the clearest case: countless pairs produce the same quotient, so the run
has no way to tell them apart and estimates nothing. Split them — tune one side, confirm it with an
SPRT, then tune the other side against the new baseline.

**A parameter whose range holds fewer than 5 values does not go into a run.** If the range can be
widened — by rescaling the term it sits in — widen it and tune it. If it cannot, because the value
is inherently discrete (a move number, a ply count, a small integer divisor), it is not a tunable
value at all: write it as a named compile time constant, not as a `param<>` call. A UCI option that
CLOP cannot move only clutters the option list.

Samples: ~2000 for a single parameter, ~5000 from five parameters upwards. Each sample costs
`gamespersample` games — 5000 samples took ~3.2 hours here.

CLOP estimates a value the more precisely the narrower the interval it has to explore. Pick the
width from the change to be expected: wide for a value that was never tuned, narrow when
re-optimizing a value that is already good.

The UCI option must accept that whole range. If its own limits
are narrower, widen the limits of the UCI parameter and rebuild — otherwise CLOP proposes
values the engine never actually plays with.

## Shape of a tunable value

Applies to search and eval alike. Giving a name to a value that cannot move does not make it
tunable.

- Every case gets its own coefficients. Never derive one case from another — no scaling, no
  ratio, no shared factor. Dependent values cannot be moved apart by a tuning run.
- Every influence on the value enters as its own coefficient, not as a fixed multiplier, offset
  or exemption.
- Each coefficient must have room to move. A value confined to a few integers carries no signal.

When an existing expression has the wrong shape, reformulate it. Do not put a parameter into the
old form.

**First decide which of two things the change is: a reformulation or a redesign.** They start from
different values.

- A **reformulation** re-expresses behaviour that is meant to stay, only in a shape that can be
  tuned. The question it answers is whether the same idea can be tuned better.
- A **redesign** rebuilds a mechanism because a measurement showed it acts in the wrong place, at
  the wrong depth or in the wrong direction. The question it answers is whether the mechanism
  works better where the measurement says it falls short.

**A redesign does not start at the old values.** Reproducing them would rebuild exactly the
behaviour the redesign exists to change, and a tuning run started there has to travel the whole
way back. A redesign starts at values taken from the measured target, with their source named, and
its ranges reach both the target and the old behaviour. Before it is built, one sentence states
which measured gap it closes and that the start values move it in that direction. The node count
differs, as intended.

**A reformulation starts at the values it replaces.** The new coefficients get the defaults that
reproduce the old expression exactly, proven by an identical node count, and only then does a run
tune them. Choosing other new values and tuning from there mixes two changes that have to be
measured separately — afterwards nobody can say whether a gain came from the new shape or from the
new values.

When the new form cannot reproduce the old values exactly, its defaults are fitted **as close as
possible** to the old values, and the tuning run starts from there. The node count is then not identical; state
the largest deviation from the old values with the change.

If two of the new coefficients coincide at that starting point and a third one therefore has no
effect, that is not a reason to move them apart by hand. Tune the two that do have an effect
first, then the third one against the values they reached.

## Tunable search parameters

Define them at the call site, using the value where it is needed instead of routing it through
a constant or a member. The definition is `tunable<OPTIMIZE, NAME, DEFAULT, MIN, MAX>()`, which
returns the parameter value, see `search/tunable.h`:

- `OPTIMIZE` false → `DEFAULT` as a compile time constant, the call is optimized away and no
  UCI option exists.
- `OPTIMIZE` true → the value is read from a variable that is registered as a UCI spin option
  named `NAME` with the limits `MIN` and `MAX` before main.

`OPTIMIZE` is a group flag; the group flags live in `search/search-config.h` and are false
by default. Set one to true only for a tuning run. Node count must be identical for both flag
states as long as all values are at their defaults.

`MIN` and `MAX` are the limits reported to the UCI interface and thus the range a CLOP run can
explore — see the CLOP section above.

Do not add search parameters via the eval-style `UciParameterProvider` classes; those stay
for eval only.

## ToDo

If I ask you to work on ToDo
- They are comments in the code
- After doing them remove the ToDo comment and replace it by the result, usually the decision of an
  SPRT — see the rule on what an SPRT does and does not say
- If successful, create a new commit with a new version tag
- Once the last ToDo is done, see, if there is still something to checkin, if so do so.
- Finally push all to github.

