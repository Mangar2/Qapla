# Qapla NNUE trainer

Trains small HalfKA nets for a chess engine: it reads packed files of played games, trains with PyTorch
and writes a quantized net file. It made the net of the chess engine
[Qapla](https://github.com/Mangar2/Qapla) 2.0.

**Read this first**

- **All of the code was written by an AI** (Claude Code), directed by Volker Böhm.
- **There is no support and no release.** This is the state one engine is trained with, published in case
  parts of it are useful to somebody. Things change without notice.
- **It is built for one engine.** Feature order, quantization and net file are Qapla's own. Another engine
  has to implement [FORMATS.md](FORMATS.md) to play with these nets.

## What it does

- **Input:** HalfKA, 45,056 features per perspective (own king square x 11 piece planes x 64 squares).
- **Net:** an accumulator of 256 neurons per perspective, then 512 -> 32 -> 32 -> 1 with clipped ReLU.
  The first dense layer can be 16 wide (`--l1 16`), the dense layers can exist eight times, chosen by the
  number of pieces (`--stacks 8`). Qapla plays with both.
- **Labels:** the search value of the position and the result of the game, mixed.
- **Data:** read straight from the game files by a small C++ loader, about three bytes a position. Positions
  whose move is a capture, or in which the side to move is in check, are left out.
- **Procedure:** epochs of a fixed number of positions, Adam with positive-negative
  momentum and lookahead, a learning rate that falls after every epoch.
- **Reproducible:** on the CPU the same seed gives the same net, bit for bit. On a GPU it does not.

## Setup

Needed are Python 3, a C++17 compiler that answers to `c++`, and macOS or Linux; the loader uses `mmap`,
so Windows is not supported. It is used and tested on Apple silicon, where training runs on the GPU (MPS) with
two Metal kernels of its own. CUDA is chosen when it is there, but it is not tested with this version.

```
python3 -m venv .venv
.venv/bin/pip install -r requirements.txt
.venv/bin/python test_trainer.py
```

The test runs on the CPU in under a minute. It uses the 2000 games in `testdata/`, builds the loader into
`build/`, trains a tiny net twice and checks that both are the same and that the net file evaluates like the
model.

## Training a net

**1. Get games.** The input is a pgn in long algebraic notation (`e2e4`, `e7e8q`), started from the normal
initial position, with the value of each move in a comment, in pawns and seen from the side to move:

```
1. e2e4 {+0.31} e7e5 {-0.25} 2. g1f3 {+0.28} ...
```

[qapla-engine-tester](https://github.com/Mangar2/qapla-engine-tester) writes such files.

**2. Convert them.**

```
.venv/bin/python convert.py games.pgn games.gam              # with the results of the games
.venv/bin/python convert.py games.pgn games.gam --wdl none   # values only
```

Use `--wdl none` for games between players of different strength: there the result says something about the
players, not about the position. For large files the tool `gamefile` of
[qapla-chess-tools](https://github.com/Mangar2/qapla-chess-tools) does the same much faster.

**3. Train.**

```
.venv/bin/python -u train.py games.gam more-games.gam --out nets \
    --stacks 8 --l1 16 --epoch-size 40000000 --epochs 800 \
    --blend-start 0.75 --blend-end 0.75 --workers 6
```

These are the settings of Qapla's current net, which was trained on about 37 million games. For a first try
leave out `--epoch-size` (10 million positions) and take fewer epochs. The output directory gets

| file | what |
|---|---|
| `net-v<version>-epoch<n>.nnue` | the quantized net for the engine, every `--save-every` epochs (100) |
| `state-v<version>-epoch<n>.pt` | the state of the training, kept every 100 epochs |
| `last.pt` | the state after the last epoch; the same command with `--resume` goes on from it |

**4. Measure it in games.** A lower loss does not mean a stronger net.

## The options that matter

| option | default | meaning |
|---|---|---|
| `--stacks` | 1 | 8: one set of dense layers per range of piece counts |
| `--accumulator`, `--l1` | 256, 32 | sizes of the net; the engine has to be built for the same ones |
| `--epoch-size` | 10,000,000 | positions per epoch |
| `--epochs` | 800 | the run always goes to the end |
| `--learning-rate`, `--lr-gamma` | 8.75e-4, 0.992 | start value and the factor after every epoch |
| `--blend-start`, `--blend-end` | 0.8, 0.7 | weight of the search value; the rest is the result of the game |
| `--start-from` | | a net file to start from, for a second stage of training on other data |
| `--value-scale` | 400 | win probability of a value = sigmoid(value / scale); fit it to the results of your games |
| `--validation-every` | 100 | every n-th game is held back for the validation loss |
| `--workers` | 2 | streams that read data; the order of the data depends on it |
| `--seed` | 1 | initial weights, split and order |

`train.py --help` lists all of them. `--psqt`, `--sqr`, `--moe`, `--neighbours`, `--future-weight` and
`--skip-early` are experiments that are off by default.

## The loss

```
target     = blend * value + (1 - blend) * result     both as a win probability, 0 to 1
prediction = sigmoid(net output / value scale)
loss       = mean(|prediction - target| ^ 2.5)
```

A search value in the engine's unit becomes a probability with `sigmoid(value / value scale)`. The game files are written
with 400; `--value-scale` lets the loss use another one, for the value and the net output alike. It should match how often a
value really wins in the games trained on - otherwise the value and the result of the same position contradict each other. A position whose game
has no result is trained on the value alone.

## The files

| file | purpose |
|---|---|
| `train.py` | the training |
| `model.py`, `optimizer.py`, `fastft.py` | the net and its loss, the optimizer, the Metal kernels |
| `gamedata.py`, `native/batcher.cpp` | the data loader; it is compiled on first use |
| `format.py` | the game file, the packed move and the features |
| `netfile.py`, `export.py` | the net file, its integer evaluation, and the quantization |
| `convert.py`, `export-pgn.py` | pgn to game file and back |
| `verify.py` | prints the value a single headed or stacked 256 x 32 net gives the start position, to compare with the engine |
| `test_trainer.py` | the quick test |
| `test_reproducible.py`, `reproducible.json` | proves that a change leaves the nets bit-identical, a few minutes |
| `compare_trainers.py`, `trainer-comparisons.md` | compares the nets of two commits, and the results so far |
| `prepare.py`, `dataset.py`, `upgrade.py` | older: a prepared cache instead of game files, and the first game file format |

## Changing it

[CHANGELOG.md](CHANGELOG.md) has the history and the rules of the version number: a patch leaves every net
bit-identical, a minor changes at least one, a major changes the procedure or the net file.
`test_reproducible.py` decides which of them a change is. Its record was made on Apple silicon; another CPU or
another PyTorch version may round differently, so record it anew there before you change anything. One run,
`fixed-ranger-moe-layers`, is known not to be reproducible and always reports a difference.

If you change feature order, quantization or net file, change both sides. A mismatch gives no error, only
wrong values. The value `verify.py` prints and the value of the engine have to be equal, not just close.

## Licence

The trainer is in the public domain under the [Unlicense](LICENSE).

The training procedure (epochs of a fixed size, the learning rate and its decay, the kind of optimizer) follows
[nnue-pytorch](https://github.com/official-stockfish/nnue-pytorch); its code is not used.
