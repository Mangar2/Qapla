"""Reads a packed game file directly and hands out batches, without a prepared cache.

The cache prepare.py writes is not needed. Measured: replaying a game costs almost nothing
(2.0 M positions a second) and building the features of a position costs 218,000 a second on one
core, while the training step consumes about 330,000 - so two or three worker processes feed it
without ever being the limit. The cache bought a factor of 1.5 on one core and nothing at all with
workers, for 128 bytes a position on disk against the 3 bytes a game file needs.

What the cache did buy is random access, and that is what this replaces. A position is not
addressable on its own - a packed move has no departure square, so a game can only be walked from
its start - so the unit of access is a game. An index of one offset per game makes any game
reachable, the games are visited in a random order, and a shuffle buffer breaks up the positions
inside a game, which would otherwise arrive as a hundred nearly identical rows in a row.

The split into training and validation is over whole games and over a seeded permutation, so two
game files with the same number of games get the identical split - which is what lets two nets
trained from the same games with and without the result of the game be compared.

Several files are read as one corpus. Each keeps its own index, and the game ids run through them in
the order they were named, so the permutation reaches across all of them and a batch holds games from
every file. That is why the order of the files is part of the experiment: naming them the other way
round holds different games back. Reading them in place rather than concatenating them keeps each set
a file of its own, which is what a set trained on alone needs.
"""

import os
import queue
import subprocess
import threading
import numpy as np
import torch

import format as fmt
import netfile

PADDING = netfile.FEATURE_COUNT
SLOTS = fmt.MAX_ACTIVE_FEATURES
INDEX_VERSION = 1
BUFFER_POSITIONS = 1 << 17          # the shuffle buffer of one worker


HERE = os.path.dirname(os.path.abspath(__file__))
NATIVE_SOURCE = os.path.join(HERE, 'native', 'batcher.cpp')
NATIVE_BINARY = os.path.join(HERE, 'build', 'batcher')
RECORD = 2 * SLOTS * 2 + 2 + 1          # the bytes of one position in a native batch
CSR_STARTS = netfile.FEATURE_COUNT + 2   # the start[] of batcher --csr


def native_binary():
    """The compiled loader, built on first use and again whenever its source is newer.

    Built here rather than by the Makefile: it belongs to the trainer, not to the engine, and a
    training machine that has only python and a compiler has to be able to make it.
    """
    binary = os.path.normpath(NATIVE_BINARY)
    if not os.path.exists(binary) or os.path.getmtime(binary) < os.path.getmtime(NATIVE_SOURCE):
        os.makedirs(os.path.dirname(binary), exist_ok=True)
        subprocess.run(['c++', '-O3', '-std=c++17', '-o', binary, NATIVE_SOURCE], check=True)
    return binary


def build_index(path, quiet=False):
    """One entry per game: where it starts, how many plies, how many of them carry a value.

    One pass over the file, and the result is kept beside it - 12 bytes a game, against the
    2.4 GB the file itself has for a set of this size.
    """
    cache = path + '.idx.npz'
    if os.path.exists(cache) and os.path.getmtime(cache) >= os.path.getmtime(path):
        held = np.load(cache)
        if int(held['version'][0]) == INDEX_VERSION:
            return held['offsets'], held['lengths'], held['usable']
    try:
        raw = subprocess.run([native_binary(), '--index', path], capture_output=True,
                             check=True).stdout
        count = int(np.frombuffer(raw[:8], dtype=np.uint64)[0])
        offsets = np.frombuffer(raw[8:8 + 8 * count], dtype=np.uint64).copy()
        lengths = np.frombuffer(raw[8 + 8 * count:8 + 9 * count], dtype=np.uint8).copy()
        usable = np.frombuffer(raw[8 + 9 * count:8 + 11 * count], dtype=np.uint16).copy()
        np.savez(cache, offsets=offsets, lengths=lengths, usable=usable,
                 version=np.array([INDEX_VERSION]))
        if not quiet:
            print(f'{path}: {len(offsets):,} games, {int(lengths.sum()):,} positions, '
                  f'{int(usable.sum()):,} of them with a value')
        return offsets, lengths, usable
    except (OSError, subprocess.CalledProcessError) as error:
        # Verified identical to the loop below on four sets; the loop stays for a machine that
        # cannot compile, at twenty-five minutes for one of the larger files.
        print(f'the native index is not available ({error}), building it in python', flush=True)
    offsets, lengths, usable = [], [], []
    with open(path, 'rb') as f:
        header = f.read(12)
        if len(header) != 12:
            raise ValueError(f'{path} is not a game file')
        if int.from_bytes(header[8:], 'little') != 2:
            raise SystemExit(f'{path} is not of version 2, only the compiled loader reads it')
        offset = 12
        while True:
            head = f.read(1)
            if not head:
                break
            plies = head[0]
            data = f.read(3 * plies)
            if len(data) != 3 * plies:
                raise ValueError(f'{path} ends inside a game')
            with_value = 0
            for i in range(0, 3 * plies, 3):
                record = data[i] | (data[i + 1] << 8) | (data[i + 2] << 16)
                if (record >> 13) & 0x7FF != fmt.NO_GAME_VALUE:
                    with_value += 1
            offsets.append(offset)
            lengths.append(plies)
            usable.append(with_value)
            offset += 1 + 3 * plies
    offsets = np.array(offsets, dtype=np.uint64)
    lengths = np.array(lengths, dtype=np.uint8)
    usable = np.array(usable, dtype=np.uint16)
    np.savez(cache, offsets=offsets, lengths=lengths, usable=usable,
             version=np.array([INDEX_VERSION]))
    if not quiet:
        print(f'{path}: {len(offsets):,} games, {int(lengths.sum()):,} positions, '
              f'{int(usable.sum()):,} of them with a value')
    return offsets, lengths, usable


def load_indexes(paths):
    """The indexes of several files as one, plus which file each game came from."""
    offsets, lengths, usable, source = [], [], [], []
    for number, path in enumerate(paths):
        one, two, three = build_index(path)
        offsets.append(one)
        lengths.append(two)
        usable.append(three)
        source.append(np.full(len(one), number, dtype=np.uint8))
    return (np.concatenate(offsets), np.concatenate(lengths),
            np.concatenate(usable), np.concatenate(source))


def split_games(count, seed, every):
    """Validation games and training games, over a seeded permutation of whole games.

    Whole games because the positions of one game are nearly the same position: holding back
    single positions holds nothing back, the net has seen the rest of the game. Seeded because
    two files of the same games have to get the same split.
    """
    order = np.random.default_rng(seed).permutation(count)
    validation = np.sort(order[::every])
    training = np.sort(np.setdiff1d(order, validation, assume_unique=True))
    return training, validation


class _Games(torch.utils.data.IterableDataset):
    """Walks its games in a random order and yields whole batches of positions."""

    def __init__(self, paths, game_ids, batch_size, seed, buffer=BUFFER_POSITIONS):
        self.paths, self.batch_size, self.seed, self.buffer = paths, batch_size, seed, buffer
        self.game_ids = np.asarray(game_ids)
        self.offsets, self.lengths, _, self.source = load_indexes(paths)
        self.epoch = 0

    def _positions_of(self, handles, game_id):
        """The positions of one game as (own features, opponent features, value code, result)."""
        offset = int(self.offsets[game_id])
        plies = int(self.lengths[game_id])
        handle = handles[int(self.source[game_id])]
        handle.seek(offset + 1)
        data = handle.read(3 * plies)
        board = fmt.Board()
        out = []
        for i in range(0, 3 * plies, 3):
            move, value, result = fmt._unpack_record(
                data[i] | (data[i + 1] << 8) | (data[i + 2] << 16))
            if value != fmt.NO_GAME_VALUE:
                own = fmt.WHITE if board.white_to_move else fmt.BLACK
                other = fmt.BLACK if board.white_to_move else fmt.WHITE
                first, second = fmt.features(board, own), fmt.features(board, other)
                # Padded here: a list concat costs nothing, while writing 16,384 rows into a
                # numpy array one slice at a time costs more than building the features did.
                out.append((first + [PADDING] * (SLOTS - len(first)),
                            second + [PADDING] * (SLOTS - len(second)),
                            value, result))
            departure, destination, promotion = fmt.unpack_move(move, board.squares)
            board.apply(departure, destination, promotion)
        return out

    def __iter__(self):
        info = torch.utils.data.get_worker_info()
        ids = self.game_ids if info is None else self.game_ids[info.id::info.num_workers]
        seed = self.seed + self.epoch * 1000003 + (info.id if info else 0)
        rng = np.random.default_rng(seed)
        ids = rng.permutation(ids)
        span = float(fmt.MAX_VALUE_CODE - fmt.MIN_VALUE_CODE)
        pool = []
        # Every file stays open for the whole epoch: the games arrive in a random order and would
        # otherwise be reopening a file at every second game.
        handles = [open(path, 'rb') for path in self.paths]
        try:
            for game_id in ids:
                pool += self._positions_of(handles, int(game_id))
                if len(pool) < self.buffer:
                    continue
                rng.shuffle(pool)
                keep = len(pool) % self.batch_size
                for start in range(0, len(pool) - keep, self.batch_size):
                    yield _as_arrays(pool[start:start + self.batch_size], span)
                pool = pool[len(pool) - keep:] if keep else []
        finally:
            for handle in handles:
                handle.close()
        rng.shuffle(pool)
        for start in range(0, len(pool) - self.batch_size + 1, self.batch_size):
            yield _as_arrays(pool[start:start + self.batch_size], span)


class _NativeGames:
    """The same stream as _Games, produced by the compiled loader.

    Everything that makes a run comparable is decided here, in python, exactly as before: which
    games a stream gets (every n-th of the shuffled list), the seed of each stream and epoch, and the
    order of the games, drawn with numpy from that seed. The compiled loader replays the games in that
    order, builds the features - verified bit for bit against _positions_of - and shuffles inside its
    buffer with a generator of its own. So a buffer holds the same positions as before, only in a
    different order.

    Several streams are read in turn, as the DataLoader read its workers in turn, and a stream that
    has ended drops out of the rotation. Each runs in its own process and is read by a thread of its
    own, so a slow one never holds up the others' pipes. One stream delivers about four million
    positions a second, twenty times what the gpu of the mac consumes - more than one is only
    worth having on a machine with a much faster gpu.
    """

    def __init__(self, paths, game_ids, batch_size, seed, buffer=BUFFER_POSITIONS, streams=1,
                 skip_tactical=False, skip_early=False, csr=False):
        self.paths, self.batch_size, self.seed, self.buffer = paths, batch_size, seed, buffer
        self.csr = csr
        self.game_ids = np.asarray(game_ids)
        self.streams = max(1, streams)
        self.skip_tactical = skip_tactical
        self.skip_early = skip_early
        self.epoch = 0
        self.binary = native_binary()

    def _start(self, stream):
        ids = self.game_ids[stream::self.streams]
        seed = self.seed + self.epoch * 1000003 + stream
        order = np.random.default_rng(seed).permutation(ids).astype(np.uint32)
        process = subprocess.Popen([self.binary, '--batch', str(self.batch_size), '--buffer',
                                    str(self.buffer), '--seed', str(seed)]
                                   + (['--skip-tactical'] if self.skip_tactical else [])
                                   + (['--skip-early'] if self.skip_early else [])
                                   + (['--csr'] if self.csr else [])
                                   + list(self.paths),
                                   stdin=subprocess.PIPE, stdout=subprocess.PIPE)
        # The loader reads every id before it writes a byte, so writing them all at once cannot
        # block against a full output pipe.
        process.stdin.write(order.tobytes())
        process.stdin.close()
        waiting = queue.Queue(maxsize=4)

        def read():
            size = self.batch_size * RECORD
            while True:
                chunk = process.stdout.read(size)
                if len(chunk) < size:
                    waiting.put(None)
                    return
                if not self.csr:
                    waiting.put(chunk)
                    continue
                # batcher --csr: uint32 n, int32 start[FEATURE_COUNT + 2], int32 rows[n]
                head = process.stdout.read(4)
                if len(head) < 4:
                    waiting.put(None)
                    return
                n = int.from_bytes(head, 'little')
                tail = process.stdout.read(4 * (CSR_STARTS + n))
                if len(tail) < 4 * (CSR_STARTS + n):
                    waiting.put(None)
                    return
                waiting.put((chunk, tail))

        threading.Thread(target=read, daemon=True).start()
        return process, waiting

    def __iter__(self):
        streams = [self._start(stream) for stream in range(self.streams)]
        span = float(fmt.MAX_VALUE_CODE - fmt.MIN_VALUE_CODE)
        size = self.batch_size
        try:
            active = list(range(len(streams)))
            while active:
                for stream in list(active):
                    chunk = streams[stream][1].get()
                    if chunk is None:
                        active.remove(stream)
                        continue
                    csr = None
                    if self.csr:
                        chunk, tail = chunk
                        csr = (np.frombuffer(tail, dtype=np.int32, count=CSR_STARTS),
                               np.frombuffer(tail, dtype=np.int32, offset=4 * CSR_STARTS))
                    features = size * SLOTS * 2
                    own = np.frombuffer(chunk, dtype=np.uint16, count=size * SLOTS).reshape(size, SLOTS)
                    other = np.frombuffer(chunk, dtype=np.uint16, count=size * SLOTS,
                                          offset=features).reshape(size, SLOTS)
                    codes = np.frombuffer(chunk, dtype=np.uint16, count=size,
                                          offset=2 * features).astype(np.float32)
                    stored = np.frombuffer(chunk, dtype=np.uint8, count=size,
                                           offset=2 * features + 2 * size)
                    # The same three columns _as_arrays makes.
                    values = (codes - fmt.MIN_VALUE_CODE) / span
                    counts = (stored != fmt.RESULT_NONE).astype(np.float32)
                    results = np.minimum(stored, 2).astype(np.float32) / 2.0
                    if self.csr:
                        yield own, other, values, results, counts, csr
                    else:
                        yield own, other, values, results, counts
        finally:
            for process, _ in streams:
                if process.poll() is None:
                    process.kill()
                process.wait()


def _as_arrays(rows, span):
    """One batch as the five arrays the model wants.

    uint16 for the features, not int64: an index reaches 45,056 and the batch travels from a worker
    process to the main one, where eight bytes a slot would be four times the traffic for nothing.
    The cast to the long the embedding wants happens once the batch is on the device.
    """
    own = np.array([row[0] for row in rows], dtype=np.uint16)
    other = np.array([row[1] for row in rows], dtype=np.uint16)
    codes = np.fromiter((row[2] for row in rows), dtype=np.float32, count=len(rows))
    stored = np.fromiter((row[3] for row in rows), dtype=np.uint8, count=len(rows))
    values = (codes - fmt.MIN_VALUE_CODE) / span
    counts = (stored != fmt.RESULT_NONE).astype(np.float32)
    results = np.minimum(stored, 2).astype(np.float32) / 2.0
    return own, other, values, results, counts


class GameFile:
    """A game file as a source of batches, with the same shape PositionCache had."""

    def __init__(self, paths, batch_size, seed=1, validation_every=100, part='training',
                 workers=2, buffer=BUFFER_POSITIONS, loader='native', skip_tactical=True,
                 skip_early=False, csr=False):
        paths = [paths] if isinstance(paths, str) else list(paths)
        offsets, lengths, usable, _ = load_indexes(paths)
        training, validation = split_games(len(offsets), seed, validation_every)
        ids = training if part == 'training' else validation
        self.paths, self.batch_size, self.workers = paths, batch_size, workers
        self.game_count = len(ids)
        self.position_count = int(usable[ids].sum())
        self.loader = loader
        self.csr = csr
        if loader == 'native':
            self.dataset = _NativeGames(paths, ids, batch_size, seed, buffer,
                                        streams=min(workers, 2) if workers else 1,
                                        skip_tactical=skip_tactical, skip_early=skip_early,
                                        csr=csr)
        else:
            if skip_tactical or skip_early:
                raise SystemExit('skipping captures and checks needs the native loader; '
                                 'the python loader only with --no-skip-tactical')
            self.dataset = _Games(paths, ids, batch_size, seed, buffer)
        # With skip_tactical the count is that of the positions before the filter: the index does
        # not know which are skipped. It only sizes the progress lines.
        print(f'{part}: {self.game_count:,} games, {self.position_count:,} positions'
              f'{" over " + str(len(paths)) + " files" if len(paths) > 1 else ""}'
              f'{", captures and checks skipped" if skip_tactical else ""}'
              f'{", early positions thinned" if skip_early else ""}')

    def __len__(self):
        return self.position_count

    def csr_batches(self, device):
        """Batches with the features grouped by feature (batcher --csr), for fastft on MPS:
        (own, opponent as int32, values, results, counts, (start, rows))."""
        self.dataset.epoch += 1
        # non_blocking: the copies go into the gpu queue without the host waiting for it, so the next
        # batch is prepared while the current one runs.
        for own, other, values, results, counts, csr in self.dataset:
            yield tuple(torch.from_numpy(a).to(device, non_blocking=True) for a in
                        (own.astype(np.int32), other.astype(np.int32), values, results, counts)) \
                + ((torch.from_numpy(csr[0]).to(device, non_blocking=True),
                    torch.from_numpy(csr[1]).to(device, non_blocking=True)),)

    def batches(self, batch_size, device, shuffle=True, generator=None):
        # batch_size and shuffle are fixed when the file is opened; the arguments stay for the
        # sake of the interface PositionCache defined.
        self.dataset.epoch += 1
        if self.loader == 'native':
            for row in self.dataset:
                own, other, values, results, counts = row[:5]
                yield (torch.from_numpy(own).to(device).long(),
                       torch.from_numpy(other).to(device).long(),
                       torch.from_numpy(values).to(device), torch.from_numpy(results).to(device),
                       torch.from_numpy(counts).to(device))
            return
        loader = torch.utils.data.DataLoader(self.dataset, batch_size=None,
                                             num_workers=self.workers,
                                             persistent_workers=False)
        for own, other, values, results, counts in loader:
            yield (own.to(device).long(), other.to(device).long(), values.to(device),
                   results.to(device), counts.to(device))
