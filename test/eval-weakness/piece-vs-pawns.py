#!/usr/bin/env python3
"""
Piece against pawns in the endgame: how Qapla HCE and Spike judge it, against the results (Volker 2026-12-01).

A position qualifies when, for five plies in a row,
  - there are no queens,
  - side A has the same rooks as side B and exactly one minor piece more (knight or bishop), at most three
    pieces besides the king,
  - side B has at least two pawns more than A, and A has at least one pawn.
Only the first qualifying position of a game is taken. For it the script records the evaluation of the next
Qapla move and of the next Spike move (both turned to the view of A), the result from A's view, the pawn
difference and the passed pawns of B (no pawn of A ahead on its own or an adjacent file) with the most advanced
of them.

Usage:
    piece-vs-pawns.py [--max-games N] [--workers N] <pgn>
"""

import argparse
import multiprocessing
import re
import sys

import chess

MATE = 100000
TOKEN = re.compile(r'\{([^}]*)\}|([a-h][1-8][a-h][1-8][qrbnQRBN]?)|(1-0|0-1|1/2-1/2|\*)')
EVAL = re.compile(r'\s*([+-]?)(?:M(\d+)|(\d+(?:\.\d+)?))/')
HEADER = re.compile(r'\[(\w+)\s+"([^"]*)"\]')
RESULT = {'1-0': 1.0, '0-1': 0.0, '1/2-1/2': 0.5}
HOLD = 5
CLIP = 1000


def parse_eval(comment):
    m = EVAL.match(comment)
    if not m:
        return None
    sign = -1 if m.group(1) == '-' else 1
    if m.group(2) is not None:
        return sign * MATE
    return sign * round(float(m.group(3)) * 100)


def counts(board, color):
    return [chess.popcount(board.pieces_mask(t, color)) for t in (chess.PAWN, chess.KNIGHT, chess.BISHOP,
                                                                     chess.ROOK, chess.QUEEN)]


def piece_side(board):
    """The side with the extra piece if the position qualifies, else None."""
    w = counts(board, chess.WHITE)
    b = counts(board, chess.BLACK)
    if w[4] or b[4]:
        return None
    for a, o, color in ((w, b, chess.WHITE), (b, w, chess.BLACK)):
        if a[3] == o[3] and a[1] + a[2] == o[1] + o[2] + 1 and a[1] + a[2] + a[3] <= 3 \
                and o[0] - a[0] >= 2 and a[0] >= 1:
            return color
    return None


def equal_side(board):
    """WHITE if the position is a queenless endgame with equal material (at most three pieces a side), else None."""
    w = counts(board, chess.WHITE)
    b = counts(board, chess.BLACK)
    if w[4] or b[4] or w[3] != b[3] or w[1] + w[2] != b[1] + b[2] or w[0] != b[0] or w[1] + w[2] + w[3] > 3:
        return None
    return chess.WHITE


def evals_after(moves, evals, ply, a_white, qapla_white):
    """Next Qapla and next Spike evaluation after ply, from the view of side a."""
    q = s_ = None
    for j in range(ply + 1, min(len(moves), ply + 7)):
        if evals[j] is None:
            continue
        mover_white = j % 2 == 0
        view = evals[j] if mover_white == a_white else -evals[j]
        view = max(-CLIP, min(CLIP, view))
        if mover_white == qapla_white and q is None:
            q = view
        if mover_white != qapla_white and s_ is None:
            s_ = view
    return q, s_


def passers(board, color):
    """Number of passed pawns of color and the rank (1..8 from its view) of the most advanced."""
    own = board.pieces(chess.PAWN, color)
    theirs = board.pieces(chess.PAWN, not color)
    n = 0
    best = 0
    for sq in own:
        f = chess.square_file(sq)
        r = chess.square_rank(sq)
        free = True
        for o in theirs:
            of = chess.square_file(o)
            orank = chess.square_rank(o)
            if abs(of - f) <= 1 and ((color == chess.WHITE and orank > r) or (color == chess.BLACK and orank < r)):
                free = False
                break
        if free:
            n += 1
            rel = r + 1 if color == chess.WHITE else 8 - r
            best = max(best, rel)
    return n, best


def analyse_game(text):
    headers = dict(HEADER.findall(text))
    if 'hce' not in (headers.get('White'), headers.get('Black')):
        return None
    body = text[text.rfind(']') + 1:]
    moves = []
    evals = []
    result = None
    for comment, move, res in TOKEN.findall(body):
        if move:
            moves.append(move.lower())
            evals.append(None)
        elif res:
            result = res
        elif moves and evals[-1] is None:
            evals[-1] = parse_eval(comment)
    if result not in RESULT or len(moves) < 40:
        return None
    board = chess.Board()
    qapla_white = headers.get('White') == 'hce'
    sides = []
    eq = []
    snapshot = {}
    control = None
    for i, mv in enumerate(moves):
        try:
            board.push(chess.Move.from_uci(mv))
        except Exception:
            return None
        if control is None:
            e = equal_side(board)
            eq.append(e)
            if e is not None and len(eq) >= HOLD and all(x == e for x in eq[-HOLD:]):
                cq, cs = evals_after(moves, evals, i - HOLD + 1, qapla_white, qapla_white)
                if cq is not None and cs is not None:
                    control = cq - cs
        if not snapshot:
            s = piece_side(board)
            sides.append(s)
            if s is not None and len(sides) >= HOLD and all(x == s for x in sides[-HOLD:]):
                snapshot = {'ply': i - HOLD + 1, 'side': s}
        if snapshot and control is not None:
            break
    if not snapshot:
        return {'control': control} if control is not None else None
    board = chess.Board()
    for mv in moves[:snapshot['ply'] + 1]:
        board.push(chess.Move.from_uci(mv))
    a = snapshot['side']
    n_pass, best_rank = passers(board, not a)
    wa = counts(board, a)
    wb = counts(board, not a)
    q, s_ = evals_after(moves, evals, snapshot['ply'], a == chess.WHITE, qapla_white)
    if q is None or s_ is None:
        return {'control': control} if control is not None else None
    score = RESULT[result] if a == chess.WHITE else 1.0 - RESULT[result]
    return {
        'control': control,
        'imbalance': True,
        'qapla_has_piece': (a == chess.WHITE) == qapla_white,
        'pawn_diff': wb[0] - wa[0],
        'passers': n_pass,
        'best_rank': best_rank,
        'qapla': q,
        'spike': s_,
        'score': score,
        'sig': 'R' * wa[3] + 'B' * wa[2] + 'N' * wa[1] + 'P%d' % wa[0] + ' vs ' + 'R' * wb[3] + 'B' * wb[2]
               + 'N' * wb[1] + 'P%d' % wb[0],
    }


def read_games(path, limit):
    lines = []
    in_body = False
    n = 0
    with open(path, 'rb') as f:
        for raw in f:
            line = raw.decode('utf-8', 'replace')
            if line.startswith('[') and in_body:
                yield ''.join(lines)
                n += 1
                if limit and n >= limit:
                    return
                lines = []
                in_body = False
            elif line.strip() and not line.startswith('['):
                in_body = True
            lines.append(line)
    if lines and in_body:
        yield ''.join(lines)


def table(rows, key, title):
    groups = {}
    for r in rows:
        groups.setdefault(key(r), []).append(r)
    print(title)
    print('  %-10s %7s %8s %9s %9s %9s' % ('group', 'n', 'score A', 'qapla A', 'spike A', 'q - s'))
    for k in sorted(groups):
        g = groups[k]
        n = len(g)
        sc = sum(r['score'] for r in g) / n
        q = sum(r['qapla'] for r in g) / n
        s = sum(r['spike'] for r in g) / n
        print('  %-10s %7d %7.1f%% %+9.0f %+9.0f %+9.0f' % (k, n, 100 * sc, q, s, q - s))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--max-games', type=int, default=0)
    ap.add_argument('--workers', type=int, default=2)
    ap.add_argument('pgn')
    args = ap.parse_args()
    with multiprocessing.Pool(args.workers) as pool:
        results = [r for r in pool.imap_unordered(analyse_game, read_games(args.pgn, args.max_games), chunksize=500)
                   if r is not None]
    controls = [r['control'] for r in results if r.get('control') is not None]
    rows = [r for r in results if r.get('imbalance')]
    print('control: %d queenless endgames with equal material, Qapla minus Spike from Qapla\'s view: %+.0f'
          % (len(controls), sum(controls) / max(1, len(controls))))
    for r in rows:
        # Qapla minus Spike from the view of the side Qapla plays, the control offset taken off
        r['bias'] = (r['qapla'] - r['spike']) * (1 if r['qapla_has_piece'] else -1)
    print('positions: %d (A = side with the extra minor piece, evaluations in centipawns from A\'s view, '
          'clipped to +-%d)' % (len(rows), CLIP))
    table(rows, lambda r: 'all', 'All')
    table(rows, lambda r: '%d' % min(r['passers'], 3), 'By passed pawns of B (3 = 3 or more)')
    table(rows, lambda r: '%d' % min(r['pawn_diff'], 4), 'By pawn difference (4 = 4 or more)')
    table(rows, lambda r: '%d' % r['best_rank'], 'By rank of the most advanced passer of B (0 = none)')
    table(rows, lambda r: 'Qapla=A' if r['qapla_has_piece'] else 'Qapla=B', 'By who has the piece')
    for side in (True, False):
        sub = [r for r in rows if r['qapla_has_piece'] == side]
        table(sub, lambda r: '%d' % min(r['passers'], 3),
              'Qapla %s, by passed pawns of B' % ('has the piece (A)' if side else 'has the pawns (B)'))
    sigs = {}
    for r in rows:
        sigs.setdefault(r['sig'], []).append(r)
    print('Most frequent material signatures')
    for sig, g in sorted(sigs.items(), key=lambda x: -len(x[1]))[:12]:
        n = len(g)
        print('  %-22s %6d %7.1f%% %+7.0f %+7.0f' % (sig, n, 100 * sum(r['score'] for r in g) / n,
                                                    sum(r['qapla'] for r in g) / n, sum(r['spike'] for r in g) / n))


if __name__ == '__main__':
    sys.exit(main())
