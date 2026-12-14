#!/usr/bin/env python3
"""Release check of the tablebase access: Nalimov and Syzygy.

Runs a few positions with a known answer through the engine over UCI and checks the score
it reports, so a release cannot ship with a tablebase access that loads but does not work.
Part of the delivery procedure (delivery/deployment.md), run on every host against every
binary that ships.

Usage, from the repository root:
    python3 test/release-tablebases.py --engine <binary> --nalimov <dir> --syzygy <dir>

<dir> is the directory holding the table files (Nalimov: the 3-4-5 piece `.emd` files,
Syzygy: the `.rtbw`/`.rtbz` files up to 5 pieces). Both are required: a release check that
skips one of them checks less than it claims. Exit code 0 = every case passed.

Where the expected values come from:
- KQK mate 7: the engine finds the same mate without any tables at depth 17.
- KRPKR (Lucena position) mate 21: the mate line has to stay consistent over two plies -
  mate -20 for the defender after the first move, mate 20 after its best reply.
- Fifty move rule: with 80 halfmoves already played the 41 plies of that mate do not fit,
  so no mate may be reported, while 50 halfmoves still leave room for it.
- Syzygy: a win shows as a value in the tablebase band (>= TB_WIN_VALUE = 28000 cp);
  with 99 halfmoves played every non-zeroing move draws.
"""

import argparse
import re
import subprocess
import sys
import time

TB_WIN_VALUE = 28000
DEPTH = 4
TIMEOUT_SECONDS = 60

LUCENA = "1K1k4/1P6/8/8/8/8/r7/2R5 w - - {} 1"
KQK = "8/8/4k3/8/8/2K5/8/2Q5 w - - 0 1"
KRKR = "8/8/4k3/8/8/2K5/r7/7R w - - 0 1"


class Engine:
    """A UCI engine process, one search at a time."""

    def __init__(self, path, options):
        self.process = subprocess.Popen([path], stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                                        stderr=subprocess.STDOUT, text=True, bufsize=1)
        self.send("uci")
        self.read_until("uciok")
        for name, value in options.items():
            self.send(f"setoption name {name} value {value}")
        self.send("isready")
        self.read_until("readyok")

    def send(self, line):
        self.process.stdin.write(line + "\n")
        self.process.stdin.flush()

    def read_until(self, prefix):
        lines = []
        deadline = time.time() + TIMEOUT_SECONDS
        while time.time() < deadline:
            line = self.process.stdout.readline()
            if not line:
                break
            line = line.strip()
            lines.append(line)
            if line.startswith(prefix):
                return lines
        raise RuntimeError(f"no '{prefix}' from the engine within {TIMEOUT_SECONDS} s")

    def search(self, position):
        """Searches position ('fen ... [moves ...]') and returns (score, tbhits, bestmove).
        score is ('mate', n) or ('cp', n) from the last info line with a score."""
        self.send("ucinewgame")
        self.send(f"position {position}")
        self.send(f"go depth {DEPTH}")
        score, tbhits = None, 0
        for line in self.read_until("bestmove"):
            match = re.search(r"\bscore (cp|mate) (-?\d+)", line)
            if match:
                score = (match.group(1), int(match.group(2)))
            match = re.search(r"\btbhits (\d+)", line)
            if match:
                tbhits = max(tbhits, int(match.group(1)))
            if line.startswith("bestmove"):
                return score, tbhits, line.split()[1]
        raise RuntimeError("search ended without bestmove")

    def quit(self):
        self.send("quit")
        try:
            self.process.wait(timeout=10)
        except subprocess.TimeoutExpired:
            self.process.kill()


class Checker:
    def __init__(self):
        self.failures = 0

    def check(self, name, ok, observed):
        print(f"{'PASS' if ok else 'FAIL'}  {name}: {observed}")
        if not ok:
            self.failures += 1


def show(result):
    score, tbhits, bestmove = result
    return f"score {score[0]} {score[1]}, tbhits {tbhits}, bestmove {bestmove}" if score else \
        f"no score, tbhits {tbhits}, bestmove {bestmove}"


def is_mate(result, n):
    return result[0] == ("mate", n) and result[1] > 0


def check_nalimov(engine_path, directory, checker):
    engine = Engine(engine_path, {"NalimovPath": directory})
    try:
        result = engine.search(f"fen {KQK}")
        checker.check("Nalimov KQK: mate 7", is_mate(result, 7), show(result))

        start = f"fen {LUCENA.format(0)}"
        result = engine.search(start)
        checker.check("Nalimov Lucena: mate 21", is_mate(result, 21), show(result))
        first = result[2]
        result = engine.search(f"{start} moves {first}")
        checker.check(f"Nalimov Lucena after {first}: mate -20", is_mate(result, -20), show(result))
        reply = result[2]
        result = engine.search(f"{start} moves {first} {reply}")
        checker.check(f"Nalimov Lucena after {first} {reply}: mate 20", is_mate(result, 20), show(result))

        result = engine.search(f"fen {LUCENA.format(50)}")
        checker.check("Nalimov Lucena, 50 halfmoves played: mate 21", is_mate(result, 21), show(result))
        result = engine.search(f"fen {LUCENA.format(80)}")
        no_mate = result[0] is not None and result[0][0] == "cp" and result[1] > 0
        checker.check("Nalimov Lucena, 80 halfmoves played: no mate (fifty move rule)", no_mate, show(result))

        result = engine.search(f"fen {KRKR}")
        draw = result[0] is not None and result[0][0] == "cp" and abs(result[0][1]) <= 1 and result[1] > 0
        checker.check("Nalimov KRKR: draw", draw, show(result))
    finally:
        engine.quit()


def check_syzygy(engine_path, directory, checker):
    engine = Engine(engine_path, {"SyzygyPath": directory})
    try:
        start = f"fen {LUCENA.format(0)}"
        result = engine.search(start)
        win = result[0] is not None and result[0][0] == "cp" and result[0][1] >= TB_WIN_VALUE and result[1] > 0
        checker.check("Syzygy Lucena: tablebase win", win, show(result))

        # The move chosen has to keep the win: after it and the defender's reply the
        # attacker is still in a tablebase win.
        first = result[2]
        reply = engine.search(f"{start} moves {first}")[2]
        result = engine.search(f"{start} moves {first} {reply}")
        win = result[0] is not None and result[0][0] == "cp" and result[0][1] >= TB_WIN_VALUE and result[1] > 0
        checker.check(f"Syzygy Lucena after {first} {reply}: still a tablebase win", win, show(result))

        result = engine.search(f"fen {LUCENA.format(80)}")
        win = result[0] is not None and result[0][0] == "cp" and result[0][1] >= TB_WIN_VALUE and result[1] > 0
        checker.check("Syzygy Lucena, 80 halfmoves played: tablebase win", win, show(result))

        result = engine.search(f"fen {LUCENA.format(99)}")
        draw = result[0] is not None and result[0][0] == "cp" and abs(result[0][1]) <= 1 and result[1] > 0
        checker.check("Syzygy Lucena, 99 halfmoves played: draw (fifty move rule)", draw, show(result))
    finally:
        engine.quit()


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--engine", required=True, help="path of the binary to check")
    parser.add_argument("--nalimov", required=True, help="directory of the Nalimov tables")
    parser.add_argument("--syzygy", required=True, help="directory of the Syzygy tables")
    args = parser.parse_args()

    checker = Checker()
    check_nalimov(args.engine, args.nalimov, checker)
    check_syzygy(args.engine, args.syzygy, checker)
    print(f"{'PASSED' if checker.failures == 0 else 'FAILED'}: {checker.failures} failure(s)")
    return 0 if checker.failures == 0 else 1


if __name__ == "__main__":
    sys.exit(main())
