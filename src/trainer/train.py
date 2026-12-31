"""Trains a net on packed game files.

    python3 train.py games.gam [more.gam ...] --stacks 8 --l1 16 --out nets

An epoch is a fixed number of positions out of an endless stream of the games, and the run goes to
--epochs; a net goes out every --save-every epochs. The older procedure, one pass over the data an
epoch and a stop on the held back loss, is --epoch-size 0.

The loss on games it does not train on is measured at one fixed blend, --blend-end, and not at the
blend of the epoch, which walks. Otherwise the epochs would not be comparable and the curve would
show the blend rather than the net. It is not the last word on which net plays better: only games are.

The device is MPS on a Mac, CUDA where there is one, the CPU otherwise.
"""

import argparse
import os
import re
import time

import torch

import export
import netfile
import version
from dataset import PositionCache
from gamedata import GameFile
from model import HalfKaNet, loss_of, neighbour_loss_of
from optimizer import LookaheadAdam


# Every file a training writes carries the version of the trainer in its name (CHANGELOG.md), so that
# a net can always be traced to the trainer that made it.
def file_name(kind, epoch, digits, extension):
    return '%s-v%s-epoch%0*d.%s' % (kind, version.VERSION, digits, epoch, extension)


def save_state(state, path):
    """torch.save through a temporary file and a rename: a run stopped in the middle of the save (the GPU
    lock ends interruptible runs with SIGTERM) leaves the previous file whole instead of half of a new one."""
    temporary = path + '.tmp'
    torch.save(state, temporary)
    os.replace(temporary, path)


def same_minor(other):
    """A run may only be continued by a trainer that makes the same nets: same major and minor."""
    return other.split('.')[:2] == version.VERSION.split('.')[:2]


def pick_device(name):
    if name != 'auto':
        return torch.device(name)
    if torch.backends.mps.is_available():
        return torch.device('mps')
    if torch.cuda.is_available():
        return torch.device('cuda')
    return torch.device('cpu')


def blend_of(blend, own_features):
    """The blend of every position of a batch: one number for all, or with --blend-buckets (a tensor of
    one blend per bucket) the blend of each position's bucket - (pieces - 1) // 4, as the layer stack."""
    if not torch.is_tensor(blend):
        return blend
    active = (own_features != netfile.FEATURE_COUNT).sum(dim=1)
    return blend[(active // 4).clamp(max=len(blend) - 1)]


def measure(model, cache, batch_size, device, blend, max_batches=None, result_scale=None):
    """The mean loss over a cache, without training on it."""
    model.eval()
    total, batches = 0.0, 0
    with torch.no_grad():
        for own, opponent, value, result, counts in cache.batches(
                batch_size, device, shuffle=False):
            total += float(loss_of(model(own, opponent), value, result, counts,
                                   blend_of(blend, own), result_scale))
            batches += 1
            if max_batches is not None and batches >= max_batches:
                break
    model.train()
    return total / max(1, batches)


def take_up(model, optimizer, out, device):
    """Continues from the newest checkpoint in out: which epoch comes next and where the rule stood.

    A training cannot be split into pieces, so on a machine that may be taken away it has to be able
    to carry on. Without this a reclaimed spot instance started again at epoch one - seven times in
    three and a half hours once, each attempt overwriting the nets of the one before.

    An old checkpoint holds the weights alone. It is accepted, and the run goes on from the epoch its
    name gives, but Adam starts with empty moments and the stopping rule starts over: what it does not
    know it cannot restore, and saying so is better than pretending otherwise.
    """
    pattern = re.compile(r'^net-(?:v(\d+\.\d+\.\d+)-)?epoch(\d+)\.pt$')
    kept = sorted((int(m.group(2)), m.group(1), f) for f in os.listdir(out)
                  for m in [pattern.match(f)] if m)
    if not kept:
        print('--resume: nothing to take up in %s, starting at epoch 1' % out, flush=True)
        return 1, float('inf'), 0, 0
    epoch, made_by, name = kept[-1]
    if made_by is None or not same_minor(made_by):
        raise SystemExit('--resume: %s was written by trainer %s, this is %s - a run is only continued '
                         'by the same major.minor' % (name, made_by or 'before versioning', version.VERSION))
    path = os.path.join(out, name)
    held = torch.load(path, map_location=device, weights_only=False)
    if not isinstance(held, dict) or 'model' not in held:
        model.load_state_dict(held)
        print('--resume: %s holds the weights only - going on at epoch %d, with the optimizer and '
              'the stopping rule starting over' % (name, epoch + 1), flush=True)
        return epoch + 1, float('inf'), 0, 0
    model.load_state_dict(held['model'])
    optimizer.load_state_dict(held['optimizer'])
    print('--resume: %s, going on at epoch %d, best so far epoch %d at %.6f, %d epochs without an '
          'improvement' % (name, held['epoch'] + 1, held['bestEpoch'], held['bestLoss'],
                           held['since']), flush=True)
    return held['epoch'] + 1, held['bestLoss'], held['bestEpoch'], held['since']


def make_optimizer(model, arguments):
    """Plain Adam for the old procedure, ours with lookahead for the epochs of a fixed size."""
    if arguments.optimizer == 'adam':
        return torch.optim.Adam(model.parameters(), lr=arguments.learning_rate)
    return LookaheadAdam(model.parameters(), lr=arguments.learning_rate)


def train_in_fixed_epochs(arguments, cache, validation, device):
    """Stockfish's way: an epoch is a fixed number of positions, not a pass over the data.

    The positions come from one endless stream: when a pass over the games is used up the next one
    starts, with games in a new order, as nnue-pytorch's loader cycles through its files. The
    learning rate falls by --lr-gamma after every epoch (StepLR, step 1). There is no stopping rule:
    the run goes to --epochs, and the nets in between are measured in games. The held back loss is
    only watched, every --validate-every epochs.

    A net goes out every --save-every epochs, the state to continue from after every epoch
    (last.pt) and kept every 100. --resume continues from last.pt; the stream then starts a fresh
    pass, which is the one thing a resumed run does differently from an uninterrupted one.
    """
    torch.manual_seed(arguments.seed)
    model = HalfKaNet(stacks=arguments.stacks, psqt=arguments.psqt, sqr=arguments.sqr,
                      moe=arguments.moe, moe_share=arguments.moe_share,
                      moe_mix=arguments.moe_mix).to(device)
    if arguments.start_from:
        export.load(model, arguments.start_from)
        print('starting from the weights of %s' % arguments.start_from, flush=True)
    optimizer = make_optimizer(model, arguments)
    scheduler = torch.optim.lr_scheduler.StepLR(optimizer, step_size=1, gamma=arguments.lr_gamma)
    lookahead = arguments.optimizer == 'lookahead'
    steps = arguments.epoch_size // arguments.batch_size
    if arguments.result_scale is not None:
        print('the result counts by its difference from sigmoid(value / %g); the losses compare only with runs of the '
              'same scale' % arguments.result_scale)
    print('epochs of %d positions (%d batches of %d), up to %d epochs, %s at lr %g falling by %g '
          'an epoch, device %s' % (steps * arguments.batch_size, steps, arguments.batch_size,
                                   arguments.epochs, arguments.optimizer, arguments.learning_rate,
                                   arguments.lr_gamma, device), flush=True)
    first = 1
    last = os.path.join(arguments.out, 'last.pt')
    if arguments.resume and os.path.exists(last):
        held = torch.load(last, map_location=device, weights_only=False)
        if not same_minor(held.get('version', '0.0.0')):
            raise SystemExit('--resume: %s was written by trainer %s, this is %s - a run is only '
                             'continued by the same major.minor'
                             % (last, held.get('version', 'before versioning'), version.VERSION))
        model.load_state_dict(held['model'])
        optimizer.load_state_dict(held['optimizer'])
        scheduler.load_state_dict(held['scheduler'])
        first = held['epoch'] + 1
        print('--resume: going on at epoch %d, lr %g' % (first, scheduler.get_last_lr()[0]),
              flush=True)

    fast = getattr(cache, 'csr', False)

    def stream():
        while True:
            if fast:
                yield from cache.csr_batches(device)
            else:
                yield from ((*batch, None) for batch in cache.batches(arguments.batch_size, device))

    def for_inference(on):
        # Measuring and writing a net use the slow weights of the lookahead, the steps move the fast ones.
        if lookahead:
            optimizer.use_slow_weights() if on else optimizer.use_fast_weights()

    # --blend-buckets: one fixed blend per bucket for the whole run, in training and for the held back
    # loss alike; it replaces --blend-start and --blend-end.
    buckets = None if arguments.blend_buckets is None else torch.tensor(
        arguments.blend_buckets, device=device, dtype=torch.float32)
    batches = stream()
    # With --moe: the router's choices on fixed held back positions, compared from epoch to epoch - how many
    # positions get another pair of experts. The probe only reads the validation set; it changes no net.
    probe, choices = [], None
    if arguments.moe and validation is not None:
        for own, opponent, *_rest in validation.batches(arguments.batch_size, device, shuffle=False):
            probe.append((own, opponent))
            if sum(len(o) for o, _ in probe) >= 16384:
                break
    for epoch in range(first, arguments.epochs + 1):
        blend = arguments.blend_start + (arguments.blend_end - arguments.blend_start) \
            * (epoch - 1) / max(1, arguments.epochs - 1) if buckets is None else buckets
        model.train()
        for_inference(False)
        # The loss is summed on the device and read only when it is printed: reading it after
        # every batch made the host wait for the GPU, so the next batch could not be prepared
        # while the current one ran.
        total, start = torch.zeros((), device=device, dtype=torch.float64 if device.type == 'cpu'
                                   else torch.float32), time.time()
        for seen in range(1, steps + 1):
            own, opponent, value, result, counts, csr = next(batches)
            if arguments.future_weight > 0:
                outputs, stack = model.all_heads(own, opponent, csr)
                loss = neighbour_loss_of(outputs, stack, value, result, counts, blend_of(blend, own),
                                         0.0, arguments.future_weight, arguments.result_scale)
            else:
                loss = loss_of(model(own, opponent, csr), value, result, counts, blend_of(blend, own),
                               arguments.result_scale)
            reported = loss.detach()
            if arguments.moe:
                # The balancing term trains the router; the loss printed is the loss of the values alone.
                loss = loss + arguments.moe_balance * model.balance
            optimizer.zero_grad(set_to_none=True)
            loss.backward()
            optimizer.step()
            model.clamp_weights()
            total += reported
            if seen % arguments.report_every == 0:
                print('  epoch %d, batch %d/%d, loss %.6f, %.0f positions per second'
                      % (epoch, seen, steps, total.item() / seen,
                         seen * arguments.batch_size / (time.time() - start)), flush=True)
        total = total.item()
        lr = scheduler.get_last_lr()[0]
        scheduler.step()
        for_inference(True)
        line = 'epoch %d done, lr %.3g, blend %s, loss %.6f' % (
            epoch, lr, '%.2f' % blend if buckets is None else 'by bucket', total / steps)
        if arguments.moe:
            # The share of each expert in this epoch's choices, in per cent, expert 0 first.
            usage = model.usage / model.usage.sum()
            line += ', experts %s' % ' '.join('%.1f' % (100 * u) for u in usage.tolist())
            model.usage = torch.zeros_like(model.usage)
            if probe:
                now = torch.cat([model.moe_choice(own, opponent) for own, opponent in probe])
                if choices is not None:
                    line += ', switched %.2f %%' % (100 * (now != choices).any(dim=1).float().mean().item())
                choices = now
        if validation is not None and epoch % arguments.validate_every == 0:
            line += ', held back %.6f' % measure(model, validation, arguments.batch_size, device,
                                                 arguments.blend_end if buckets is None else buckets,
                                                 result_scale=arguments.result_scale)
        if epoch % arguments.save_every == 0 or epoch == arguments.epochs:
            export.export(model, os.path.join(arguments.out, file_name('net', epoch, 3, 'nnue')))
        state = {'epoch': epoch, 'model': model.state_dict(), 'optimizer': optimizer.state_dict(),
                 'scheduler': scheduler.state_dict(), 'version': version.VERSION}
        save_state(state, last)
        if epoch % 100 == 0:
            save_state(state, os.path.join(arguments.out, file_name('state', epoch, 3, 'pt')))
        print('%s, %.0f s' % (line, time.time() - start), flush=True)


def train(arguments):
    print('trainer %s' % version.VERSION, flush=True)
    netfile.configure(accumulator=arguments.accumulator, l1=arguments.l1)
    print('net: accumulator %d, first layer %d%s, %d stack(s)'
          % (netfile.ACCUMULATOR_SIZE, netfile.L1_SIZE,
             ' activated twice (sqr)' if arguments.sqr else '', arguments.stacks), flush=True)
    device = pick_device(arguments.device)
    if all(name.endswith('.gam') for name in arguments.cache):
        # Straight out of the packed game file: no prepared cache, the split over whole games and
        # over a seeded permutation, so two files of the same games get the same one.
        fast = arguments.epoch_size > 0 and (arguments.fast_ft == 'on'
                                             or (arguments.fast_ft == 'auto' and device.type == 'mps'))
        if fast and device.type != 'mps':
            raise SystemExit('--fast-ft on needs the mps device')
        cache = GameFile(arguments.cache, arguments.batch_size, seed=arguments.seed,
                         validation_every=arguments.validation_every, part='training',
                         workers=arguments.workers, loader='native',
                         skip_tactical=True, skip_early=arguments.skip_early, csr=fast)
        print('feature transformer: %s' % ('fastft (Metal kernels, csr batches)' if fast
                                           else 'EmbeddingBag'), flush=True)
        validation = GameFile(arguments.cache, arguments.batch_size, seed=arguments.seed,
                              validation_every=arguments.validation_every, part='validation',
                              workers=arguments.workers, loader='native',
                              skip_tactical=True, skip_early=arguments.skip_early)
    else:
        if len(arguments.cache) != 1:
            raise SystemExit('several sources are only read as .gam game files')
        cache = PositionCache(arguments.cache[0])
        validation = PositionCache(arguments.validation) if arguments.validation else None
    if arguments.psqt and arguments.neighbours:
        raise SystemExit('--psqt does not take --neighbours')
    if arguments.psqt and arguments.sqr:
        raise SystemExit('--psqt does not take --sqr: no net format has both')
    if arguments.moe and (arguments.psqt or arguments.sqr or arguments.stacks != 1 or arguments.neighbours
                          or arguments.epoch_size <= 0 or arguments.accumulator != 256 or arguments.l1 != 32):
        raise SystemExit('--moe stands alone: no --psqt, --sqr, --stacks, --neighbours, other sizes, and only '
                         'with --epoch-size')
    if arguments.blend_buckets is not None:
        if arguments.epoch_size <= 0:
            raise SystemExit('--blend-buckets only with --epoch-size')
        print('blend by bucket (0 = fewest pieces): %s'
              % ' '.join('%.2f' % b for b in arguments.blend_buckets), flush=True)
    if arguments.future_weight > 0 and (arguments.stacks == 1 or arguments.epoch_size <= 0 or arguments.psqt
                                        or arguments.moe or arguments.neighbours):
        raise SystemExit('--future-weight only with --stacks and --epoch-size, without --psqt, --moe, --neighbours')
    if arguments.start_from and arguments.moe:
        raise SystemExit('--start-from does not take --moe')
    if arguments.epoch_size > 0:
        if arguments.neighbours:
            raise SystemExit('--epoch-size does not take --neighbours')
        return train_in_fixed_epochs(arguments, cache, validation, device)
    if arguments.start_from:
        raise SystemExit('--start-from only with --epoch-size')
    if arguments.optimizer != 'adam':
        raise SystemExit('--optimizer lookahead only with --epoch-size')
    # The initial weights come from the seed too. Without it two runs on the same data started from
    # different nets, and their losses could not be compared step by step - which is how the
    # compiled loader was checked against the python one.
    torch.manual_seed(arguments.seed)
    model = HalfKaNet(stacks=arguments.stacks, psqt=arguments.psqt, sqr=arguments.sqr,
                      moe=arguments.moe, moe_share=arguments.moe_share,
                      moe_mix=arguments.moe_mix).to(device)
    optimizer = torch.optim.Adam(model.parameters(), lr=arguments.learning_rate)
    batches = len(cache) // arguments.batch_size
    print('%d positions, %d batches of %d, device %s'
          % (len(cache), batches, arguments.batch_size, device))
    if validation is not None:
        print('%d positions held back for validation, measured at blend %.2f'
              % (len(validation), arguments.blend_end))
    bestLoss, bestEpoch, since = float('inf'), 0, 0
    first = 1
    if arguments.resume:
        first, bestLoss, bestEpoch, since = take_up(model, optimizer, arguments.out, device)

    for epoch in range(first, arguments.epochs + 1):
        # The blend walks from the first value to the second over the run: follow
        # the search first, then let the results of the games correct it.
        blend = arguments.blend_start + (arguments.blend_end - arguments.blend_start) \
            * (epoch - 1) / max(1, arguments.epochs - 1)
        model.train()
        total, seen = 0.0, 0
        start = time.time()
        for own, opponent, value, result, counts in cache.batches(arguments.batch_size, device):
            if arguments.neighbours:
                outputs, stack = model.all_heads(own, opponent)
                loss = neighbour_loss_of(outputs, stack, value, result, counts, blend,
                                         arguments.neighbour_weight, arguments.neighbour_weight,
                                         arguments.result_scale)
            else:
                prediction = model(own, opponent)
                loss = loss_of(prediction, value, result, counts, blend, arguments.result_scale)
            optimizer.zero_grad(set_to_none=True)
            loss.backward()
            optimizer.step()
            model.clamp_weights()
            total += loss.detach().item()
            seen += 1
            if seen % arguments.report_every == 0:
                print('  epoch %d, batch %d/%d, loss %.6f, %.0f positions per second'
                      % (epoch, seen, batches, total / seen,
                         seen * arguments.batch_size / (time.time() - start)), flush=True)
        trained = total / max(1, seen)
        # The checkpoint carries the optimizer and the stopping rule as well as the weights, so that
        # --resume continues the run rather than starting a similar one. Adam's moments are part of
        # the state: without them the first epoch after a resume takes a different step than it would
        # have, and the run is no longer the run it claims to continue.
        save_state({'epoch': epoch, 'model': model.state_dict(),
                    'optimizer': optimizer.state_dict(), 'bestLoss': bestLoss,
                    'bestEpoch': bestEpoch, 'since': since},
                   os.path.join(arguments.out, file_name('net', epoch, 2, 'pt')))
        export.export(model, os.path.join(arguments.out, file_name('net', epoch, 2, 'nnue')))
        if validation is None:
            print('epoch %d done, blend %.2f, loss %.6f, %.0f s'
                  % (epoch, blend, trained, time.time() - start), flush=True)
            continue

        held = measure(model, validation, arguments.batch_size, device, arguments.blend_end,
                       result_scale=arguments.result_scale)
        improved = held < bestLoss
        if improved:
            bestLoss, bestEpoch, since = held, epoch, 0
        else:
            since += 1
        print('epoch %d done, blend %.2f, loss %.6f, held back %.6f%s, %.0f s'
              % (epoch, blend, trained, held, ' (best)' if improved else
                 ' (%d epochs without an improvement)' % since, time.time() - start),
              flush=True)
        save_state({'epoch': epoch, 'model': model.state_dict(),
                    'optimizer': optimizer.state_dict(), 'bestLoss': bestLoss,
                    'bestEpoch': bestEpoch, 'since': since},
                   os.path.join(arguments.out, file_name('net', epoch, 2, 'pt')))
        if since >= arguments.patience:
            print('stopping: the loss on the games it does not train on has not improved '
                  'for %d epochs. Epoch %d was the best of them at %.6f.'
                  % (since, bestEpoch, bestLoss), flush=True)
            break
    if validation is not None and bestEpoch:
        print('best epoch %d, held back loss %.6f - %s'
              % (bestEpoch, bestLoss, file_name('net', bestEpoch, 2, 'nnue')), flush=True)


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('cache', nargs='+',
                        help='one or more .gam game files, read as one corpus in the order given, '
                             'or the prefix of a prepared cache')
    parser.add_argument('--seed', type=int, default=1,
                        help='decides the split and the order; the same seed gives the same split')
    parser.add_argument('--validation-every', type=int, default=100,
                        help='every nth game, over the permutation, is held back')
    parser.add_argument('--workers', type=int, default=2,
                        help='processes that read and build features, 0 for none')
    parser.add_argument('--out', default='.', help='where the checkpoints and nets go')
    parser.add_argument('--epochs', type=int, default=None,
                        help='800 with --epoch-size (the default), 20 with --epoch-size 0')
    parser.add_argument('--batch-size', type=int, default=16384)
    parser.add_argument('--fast-ft', choices=['auto', 'on', 'off'], default='auto',
                        help='the feature transformer on fastft\'s Metal kernels: auto = on for mps '
                             '(trainer 3.2.0); off = EmbeddingBag as before')
    parser.add_argument('--learning-rate', type=float, default=None,
                        help='8.75e-4 with lookahead, 1e-3 with adam')
    parser.add_argument('--start-from', default=None, metavar='NET',
                        help='with --epoch-size: the initial weights are those of this net file of the same shape, for '
                             'a further stage of training on other data; optimizer and learning rate start anew. A run '
                             'taken up with --resume goes on from its own state')
    parser.add_argument('--blend-start', type=float, default=0.8,
                        help='weight of the search value at the first epoch')
    parser.add_argument('--blend-end', type=float, default=0.7,
                        help='and at the last one; what is left is the game result')
    parser.add_argument('--result-scale', type=float, default=None,
                        help='the result of a game counts only by what it differs from the usual result of the value, '
                             'sigmoid(value / scale), so that it does not pull every advantage up. The scale is '
                             'measured in the games: 135 for the static evaluation of Qapla HCE in its own games. '
                             'Default: the result itself counts')
    parser.add_argument('--blend-buckets', default=None,
                        help='with --epoch-size: one blend per bucket for the whole run, comma separated, '
                             'bucket 0 (1-4 pieces) first - the bucket of the layer stack, (pieces - 1) // 4, '
                             'whatever --stacks is; replaces --blend-start/--blend-end, the held back loss '
                             'too. E.g. 0.69,0.72,0.75,0.78,0.81,0.84,0.87,0.90')
    parser.add_argument('--validation', default=None,
                        help='prefix of a cache of games not trained on, as prepare.py '
                             '--validation-every writes it')
    parser.add_argument('--patience', type=int, default=3,
                        help='epochs without an improvement on it before stopping')
    parser.add_argument('--stacks', type=int, default=1,
                        help='how many layer stacks: 1 is the net as it was, 8 one head per phase '
                             'of the game, chosen by the number of pieces as in the engine')
    parser.add_argument('--accumulator', type=int, default=256,
                        help='width of the accumulator per perspective; the engine has to be built '
                             'with the same size')
    parser.add_argument('--l1', type=int, default=32,
                        help='width of the first dense layer of each head; the engine has to be '
                             'built with the same size')
    parser.add_argument('--psqt', action='store_true',
                        help='a piece-square part as Stockfish has it: per feature one value per bucket '
                             '(chosen like the layer stack), half the difference of the two '
                             'perspectives added to the output; started from the material. Writes the '
                             'net format QAPLANN3')
    parser.add_argument('--sqr', action='store_true',
                        help='every output of the first dense layer activated twice, as Stockfish '
                             'does: min(x^2, 1) * 127/128 and clamp(x, 0, 1), so the second layer reads '
                             'twice as many inputs. Writes the net format QAPLANN4')
    parser.add_argument('--moe', action='store_true',
                        help='a mixture of experts in place of the layer stacks: 16 more accumulator values per '
                             'perspective feed a router (32 -> 16) that picks the top 2 of 16 experts of 16 '
                             'first-layer neurons; each expert has its own columns of the shared second layer. '
                             'Only with --epoch-size and --stacks 1. Writes the net format QAPLANN5')
    parser.add_argument('--moe-share', choices=('pair', 'full'), default='pair',
                        help='how the router learns: pair (5.0.0) trains only the difference between the two '
                             'chosen experts, so two wrong ones are never punished; full takes their share of the '
                             'softmax over all experts, so a chosen expert that hurts loses share against every '
                             'other one until another takes its place (Switch Transformer)')
    parser.add_argument('--moe-mix', choices=('sum', 'layers'), default='sum',
                        help='sum (5.x): experts in the first layer only, picked by a router, each counted with factor '
                             'one; layers: experts in all three layers, 512 -> 16, 16 -> 32, 32 -> 1, 16 each, '
                             'the 3 x 16 logits straight from the accumulator (own plus opponent), the two chosen in each '
                             'layer mixed by their weights g1 = sigmoid(l1 - l2), g2 = 1 - g1. Writes the net format '
                             'QAPLANN6')
    parser.add_argument('--moe-balance', type=float, default=1e-3,
                        help='weight of the balancing term against the router collapsing onto few experts '
                             '(Switch Transformer: experts x sum of choice fraction x mean share, 1 when even)')
    parser.add_argument('--neighbours', action='store_true',
                        help='with stacks: every position trains its own head and the two next to '
                             'it; the held back loss is still measured with the own head alone, as '
                             'the engine evaluates')
    parser.add_argument('--neighbour-weight', type=float, default=1.0,
                        help='what a neighbouring head counts against the own one')
    parser.add_argument('--future-weight', type=float, default=0.0,
                        help='with --stacks and --epoch-size: every position also trains the head of the '
                             'next stack up (more pieces), for which it is the future of its game, with this '
                             'weight against the own head; 0 = off. The held back loss is measured with the '
                             'own head alone, as the engine evaluates')
    parser.add_argument('--skip-early', action=argparse.BooleanOptionalAction, default=False,
                        help='keep early positions only with a probability rising over the ply, by '
                             'nnue-pytorch\'s default curve (0.1 at ply 0 to 1.0 from ply 20) - '
                             'in training and validation alike; a test, off by default')
    parser.add_argument('--epoch-size', type=int, default=10_000_000,
                        help='positions per epoch: an epoch is a fixed slice of an endless stream, as '
                             'in nnue-pytorch, with no stopping rule - the standard (learning 8); 0 for '
                             'the old way, one pass an epoch and a stop on the held back loss')
    parser.add_argument('--lr-gamma', type=float, default=0.992,
                        help='with --epoch-size: the learning rate is multiplied by it after every '
                             'epoch (nnue-pytorch: 0.992)')
    parser.add_argument('--optimizer', choices=['adam', 'lookahead'], default=None,
                        help='lookahead: Adam with positive-negative momentum and lookahead (optimizer.py) - the default with --epoch-size; '
                             'adam: the default with --epoch-size 0, and the only choice there')
    parser.add_argument('--validate-every', type=int, default=10,
                        help='with --epoch-size: epochs between two measurements of the held back loss')
    parser.add_argument('--save-every', type=int, default=100,
                        help='with --epoch-size: epochs between two nets written (nnue-pytorch: 20; ours 100)')
    parser.add_argument('--resume', action='store_true',
                        help='carry on from the newest checkpoint in --out instead of starting over')
    parser.add_argument('--device', default='auto')
    parser.add_argument('--report-every', type=int, default=50)
    arguments = parser.parse_args()
    if arguments.blend_buckets is not None:
        try:
            arguments.blend_buckets = [float(b) for b in arguments.blend_buckets.split(',')]
        except ValueError:
            raise SystemExit('--blend-buckets: numbers separated by commas')
        if len(arguments.blend_buckets) != 8 or not all(0.0 <= b <= 1.0 for b in arguments.blend_buckets):
            raise SystemExit('--blend-buckets: eight blends from 0 to 1, bucket 0 first')
    fixed = arguments.epoch_size > 0
    if arguments.epochs is None:
        arguments.epochs = 800 if fixed else 20
    if arguments.optimizer is None:
        arguments.optimizer = 'lookahead' if fixed else 'adam'
    if arguments.learning_rate is None:
        arguments.learning_rate = 8.75e-4 if arguments.optimizer == 'lookahead' else 1e-3
    train(arguments)
