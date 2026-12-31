"""Proves that the trainer produces the same nets as the version recorded in reproducible.json.

    .venv/bin/python test_reproducible.py            # check against the record, exit 1 on a difference
    .venv/bin/python test_reproducible.py --record   # write the record anew (only for a minor or major)

The trainer is versioned like the engine is checked by its node count (CHANGELOG.md): a patch must
produce bit-identical nets under every setting, a minor changes the net under at least one. This test
is the proof. It trains a small fixture - the 2000 games of testdata/games.gam - on the CPU, once per entry of
RUNS, and compares the md5 of every net written with the record.

On the CPU two runs with the same seed give the same bits, the workers included. On the GPU (mps) they
do not, not even without workers (measured 2026-10-07), so this test cannot run there, and a GPU
training carries a spread of its own that only games measure.

RUNS is the smallest set that still reaches every option that changes a net: each procedure (one pass
an epoch with Adam, fixed epochs with lookahead or plain Adam), one and eight heads, the
filters, the sizes, the worker count (it changes the order), non-default values of every number, and a
resumed run. A new option that changes nets gets a place in one of them, or a run of its own.

"ranger" in the name of a run stands for the lookahead optimizer, after the one used up to 6.1.2.

The fixture has no game results, so the blend has no effect on it. RUNS_WDL train a second fixture, the same
2000 games with their results (3.3.0: before, no run reached the game result at all).
"""

import argparse
import glob
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys

import format

HERE = os.path.dirname(os.path.abspath(__file__))
SOURCE = os.path.join(HERE, 'testdata', 'games.gam')
WORK = os.path.join(HERE, 'build', 'reproducible')
RECORD = os.path.join(HERE, 'reproducible.json')

COMMON = ['--device', 'cpu', '--batch-size', '1024', '--report-every', '1000000']
RUNS = {
    'pass-adam-1head': ['--epoch-size', '0', '--epochs', '2', '--workers', '2'],
    'pass-adam-8heads-neighbours': ['--epoch-size', '0', '--epochs', '2', '--stacks', '8', '--neighbours',
                                    '--neighbour-weight', '0.5', '--skip-early', '--seed', '7',
                                    '--validation-every', '50', '--blend-start', '0.9', '--blend-end',
                                    '0.5', '--learning-rate', '5e-4', '--patience', '1', '--workers', '0'],
    'fixed-ranger-1head': ['--epoch-size', '100000', '--epochs', '2', '--save-every', '1',
                           '--validate-every', '1', '--workers', '2'],
    'fixed-adam-8heads-512x16': ['--epoch-size', '100000', '--epochs', '2', '--save-every', '1',
                                 '--stacks', '8', '--accumulator', '512', '--l1', '16', '--skip-early',
                                 '--optimizer', 'adam', '--lr-gamma', '0.9', '--learning-rate', '2e-3',
                                 '--workers', '1'],
    'fixed-ranger-1head-psqt': ['--epoch-size', '100000', '--epochs', '2', '--save-every', '1',
                                '--psqt', '--workers', '2'],
    'pass-adam-8heads-psqt': ['--epoch-size', '0', '--epochs', '2', '--stacks', '8', '--psqt',
                              '--workers', '2'],
    # The doubled activation (4.0.0) on every path that activates the first layer: one head, the
    # stacked forward, and all_heads through the neighbours.
    'fixed-ranger-1head-sqr': ['--epoch-size', '100000', '--epochs', '2', '--save-every', '1',
                               '--sqr', '--workers', '2'],
    'fixed-ranger-8heads-sqr': ['--epoch-size', '100000', '--epochs', '2', '--save-every', '1',
                                '--stacks', '8', '--sqr', '--workers', '2'],
    'pass-adam-8heads-neighbours-sqr': ['--epoch-size', '0', '--epochs', '2', '--stacks', '8',
                                        '--neighbours', '--sqr', '--workers', '2'],
    # The mixture of experts (5.0.0), with the balancing term at a non-default weight.
    'fixed-ranger-moe': ['--epoch-size', '100000', '--epochs', '2', '--save-every', '1', '--moe',
                         '--moe-balance', '0.002', '--workers', '2'],
    # 5.1.0: the router trained with the share of the full softmax.
    'fixed-ranger-moe-full': ['--epoch-size', '100000', '--epochs', '2', '--save-every', '1', '--moe',
                              '--moe-share', 'full', '--workers', '2'],
    # 6.1.0: every position trains the head one stack up as well, its future, at a non-default weight.
    'fixed-ranger-8heads-future': ['--epoch-size', '100000', '--epochs', '2', '--save-every', '1',
                                   '--stacks', '8', '--future-weight', '0.75', '--workers', '2'],
    # 6.0.0: experts in all three layers, the logits from the accumulator, the chosen two mixed by their weights.
    'fixed-ranger-moe-layers': ['--epoch-size', '100000', '--epochs', '2', '--save-every', '1', '--moe',
                                '--moe-share', 'full', '--moe-mix', 'layers', '--workers', '2'],
}
# On the fixture with results: the blend as one number, and one blend per bucket.
RUNS_WDL = {
    'wdl-fixed-ranger-8heads-blend': ['--epoch-size', '100000', '--epochs', '2', '--save-every', '1',
                                      '--stacks', '8', '--blend-start', '0.8', '--blend-end', '0.8',
                                      '--workers', '2'],
    'wdl-fixed-ranger-8heads-blendbuckets': ['--epoch-size', '100000', '--epochs', '2', '--save-every', '1',
                                             '--stacks', '8', '--blend-buckets',
                                             '0.69,0.72,0.75,0.78,0.81,0.84,0.87,0.90', '--workers', '2'],
    # 6.5.0: the result counted by its difference from the usual one, in both losses.
    'wdl-fixed-ranger-8heads-resultscale': ['--epoch-size', '100000', '--epochs', '2', '--save-every', '1',
                                           '--stacks', '8', '--blend-start', '0.75', '--blend-end', '0.75',
                                           '--result-scale', '135', '--validate-every', '1', '--workers', '2'],
    'wdl-pass-adam-8heads-neighbours-resultscale': ['--epoch-size', '0', '--epochs', '2', '--stacks', '8',
                                                   '--neighbours', '--result-scale', '135', '--workers', '2'],
}
# A resumed run: one epoch, then --resume to the second. Its second net is recorded.
RESUMED = ('fixed-ranger-resumed', ['--epoch-size', '100000', '--save-every', '1', '--workers', '2'])
# 6.4.0: a further stage of training, started from the last net of another run.
SECOND_STAGE = ('fixed-ranger-8heads-second-stage', 'fixed-ranger-8heads-future',
                ['--epoch-size', '100000', '--epochs', '1', '--save-every', '1', '--stacks', '8',
                 '--learning-rate', '4.375e-4', '--lr-gamma', '0.995', '--workers', '2'])


def md5(path):
    with open(path, 'rb') as stream:
        return hashlib.md5(stream.read()).hexdigest()


def fixture(work=WORK, results=False):
    """The test games in a directory of the run's own, by default without the results of the games."""
    path = os.path.join(work, 'fixture-wdl.gam' if results else 'fixture.gam')
    if not os.path.exists(path):
        os.makedirs(work, exist_ok=True)
        format.write_games(path, [[(move, value, result if results else format.RESULT_NONE)
                                   for move, value, result in game]
                                  for game in format.read_games(SOURCE)])
    return path


def epoch_of(name):
    return int(re.search(r'epoch0*(\d+)\.nnue$', name).group(1))


def nets(out):
    found = sorted(glob.glob(os.path.join(out, '*.nnue')), key=epoch_of)
    return [md5(path) for path in found]


def train(name, options, data):
    out = os.path.join(WORK, name)
    shutil.rmtree(out, ignore_errors=True)
    os.makedirs(out)
    command = [sys.executable, '-u', 'train.py', data, '--out', out] + COMMON + options
    done = subprocess.run(command, cwd=HERE, capture_output=True, text=True)
    if done.returncode:
        raise SystemExit('%s failed:\n%s' % (name, done.stdout[-2000:] + done.stderr[-2000:]))
    return out


def run_all():
    data = fixture()
    result = {'fixture': md5(data), 'runs': {}}
    for name, options in RUNS.items():
        result['runs'][name] = nets(train(name, options, data))
        print('%-30s %s' % (name, ' '.join(m[:8] for m in result['runs'][name])), flush=True)
    name, options = RESUMED
    out = train(name, options + ['--epochs', '1'], data)
    command = [sys.executable, '-u', 'train.py', data, '--out', out] + COMMON + options \
        + ['--epochs', '2', '--resume']
    done = subprocess.run(command, cwd=HERE, capture_output=True, text=True)
    if done.returncode:
        raise SystemExit('%s failed:\n%s' % (name, done.stdout[-2000:] + done.stderr[-2000:]))
    result['runs'][name] = nets(out)
    print('%-30s %s' % (name, ' '.join(m[:8] for m in result['runs'][name])), flush=True)
    name, first, options = SECOND_STAGE
    start = max(glob.glob(os.path.join(WORK, first, '*.nnue')), key=epoch_of)
    result['runs'][name] = nets(train(name, options + ['--start-from', start], data))
    print('%-30s %s' % (name, ' '.join(m[:8] for m in result['runs'][name])), flush=True)
    data = fixture(results=True)
    result['fixture_wdl'] = md5(data)
    for name, options in RUNS_WDL.items():
        result['runs'][name] = nets(train(name, options, data))
        print('%-30s %s' % (name, ' '.join(m[:8] for m in result['runs'][name])), flush=True)
    return result


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--record', action='store_true',
                        help='write the nets of this trainer as the new record (minor or major only)')
    arguments = parser.parse_args()
    import version
    result = run_all()
    result['version'] = version.VERSION
    if arguments.record:
        with open(RECORD, 'w') as stream:
            json.dump(result, stream, indent=2)
            stream.write('\n')
        print('recorded for %s' % version.VERSION)
        return
    with open(RECORD) as stream:
        record = json.load(stream)
    if result['fixture'] != record['fixture'] or result['fixture_wdl'] != record.get('fixture_wdl', result['fixture_wdl']):
        raise SystemExit('the fixture differs from the recorded one - the test proves nothing')
    differ = [name for name in record['runs'] if record['runs'][name] != result['runs'].get(name)]
    missing = [name for name in result['runs'] if name not in record['runs']]
    if differ or missing:
        print('DIFFERENT from %s: %s%s' % (record['version'], ', '.join(differ),
                                         ('; not in the record: ' + ', '.join(missing)) if missing else ''))
        sys.exit(1)
    print('identical to %s in all %d runs' % (record['version'], len(record['runs'])))


if __name__ == '__main__':
    main()
