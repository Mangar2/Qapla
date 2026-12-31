"""A quick test that the trainer works on this machine - under a minute, on the CPU.

    python3 test_trainer.py

It needs nothing but the games in testdata/. It checks that the game file survives reading, writing and
the way through a pgn, that the compiled loader and the python code build the same features, and that a
short training makes a net whose integer evaluation agrees with the model and which is the same when the
training is repeated. Whether a change of the trainer changes its nets is another question, answered by
test_reproducible.py.
"""

import contextlib
import glob
import importlib.util
import io
import itertools
import os
import subprocess
import sys
import tempfile
import unittest

import numpy as np
import torch

import convert
import export
import format as fmt
import gamedata
import netfile
from model import HalfKaNet

HERE = os.path.dirname(os.path.abspath(__file__))
GAMES = os.path.join(HERE, 'testdata', 'games.gam')


def content(path):
    with open(path, 'rb') as stream:
        return stream.read()


def load_script(name):
    """A script whose file name is no module name."""
    spec = importlib.util.spec_from_file_location(name.replace('-', '_'), os.path.join(HERE, name + '.py'))
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


class Workspace(unittest.TestCase):

    def setUp(self):
        holder = tempfile.TemporaryDirectory()
        self.addCleanup(holder.cleanup)
        self.directory = holder.name

    def path(self, name):
        return os.path.join(self.directory, name)


class GameFiles(Workspace):

    def test_written_as_read(self):
        fmt.write_games(self.path('copy.gam'), list(fmt.read_games(GAMES)))
        self.assertEqual(content(GAMES), content(self.path('copy.gam')))

    def test_moves_survive_a_pgn(self):
        with contextlib.redirect_stdout(io.StringIO()):
            load_script('export-pgn').write(GAMES, self.path('games.pgn'), 200)
        with open(self.path('games.pgn')) as stream:
            blocks = stream.read().split('\n\n')
        texts = [block for block in blocks if block.strip() and not block.lstrip().startswith('[')]
        games = list(itertools.islice(fmt.read_games(GAMES), 200))
        self.assertEqual(len(games), len(texts))
        for game, text in zip(games, texts):
            moves = convert._parse_movetext(text, convert.Counters())
            self.assertEqual([move for move, _, _ in game], [fmt.pack_move(*move[:3]) for move in moves])


class Loader(Workspace):

    def test_compiled_loader_builds_the_same_features(self):
        count = 100
        ids = np.arange(count, dtype=np.uint32).tobytes()
        done = subprocess.run([gamedata.native_binary(), '--dump', GAMES], input=ids, check=True,
                              capture_output=True).stdout
        expected = []
        for game in itertools.islice(fmt.read_positions_by_game(GAMES), count):
            for squares, kings, white_to_move, value, result in game:
                board = fmt.Board()
                board.squares, board.kings, board.white_to_move = squares, kings, white_to_move
                own = fmt.WHITE if white_to_move else fmt.BLACK
                row = []
                for perspective in (own, own ^ 1):
                    active = fmt.features(board, perspective)
                    row += active + [gamedata.PADDING] * (gamedata.SLOTS - len(active))
                expected.append(np.array(row + [value], dtype='<u2').tobytes() + bytes([result]))
        self.assertGreater(len(expected), 1000)
        self.assertEqual(b''.join(expected), done)


class Training(Workspace):

    def train(self, name):
        out = self.path(name)
        os.makedirs(out)
        data = os.path.join(out, 'games.gam')
        with open(data, 'wb') as stream:
            stream.write(content(GAMES))
        done = subprocess.run([sys.executable, 'train.py', data, '--out', out, '--device', 'cpu',
                               '--stacks', '8', '--l1', '16', '--batch-size', '1024', '--epoch-size', '50000',
                               '--epochs', '2', '--save-every', '1', '--validate-every', '1', '--workers', '1'],
                              cwd=HERE, capture_output=True, text=True)
        self.assertEqual(0, done.returncode, done.stdout + done.stderr)
        return out

    def test_net_repeats_and_agrees_with_the_model(self):
        first, second = self.train('first'), self.train('second')
        nets = sorted(glob.glob(os.path.join(first, '*.nnue')))
        self.assertEqual(2, len(nets))
        for net in nets:
            self.assertEqual(content(net), content(os.path.join(second, os.path.basename(net))))

        netfile.configure(256, 16)
        self.addCleanup(netfile.configure)
        network = netfile.read(nets[-1])
        model = HalfKaNet(stacks=8)
        model.load_state_dict(torch.load(os.path.join(first, 'last.pt'), map_location='cpu',
                                         weights_only=False)['model'])
        model.eval()
        # A net file put into a model comes out of it unchanged - what --start-from rests on.
        started, again = HalfKaNet(stacks=8), self.path('again.nnue')
        export.load(started, nets[-1])
        export.export(started, again)
        self.assertEqual(content(nets[-1]), content(again))
        differences = []
        for board, _, _ in itertools.islice(fmt.read_positions(GAMES), 0, 400, 20):
            own = fmt.WHITE if board.white_to_move else fmt.BLACK
            active = [fmt.features(board, own), fmt.features(board, own ^ 1)]
            padded = [torch.tensor([a + [gamedata.PADDING] * (gamedata.SLOTS - len(a))]) for a in active]
            with torch.no_grad():
                expected = model(*padded).item() * netfile.NET_VALUE_SCALE
            differences.append(abs(netfile.evaluate(network, *active) - expected))
        # The integers round every layer, which came to less than 5 when the test was written.
        self.assertLess(max(differences), 10, differences)


if __name__ == '__main__':
    unittest.main()
