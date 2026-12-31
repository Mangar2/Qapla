# The file formats

What an engine has to implement to use the nets, and what a program has to write to make training data. All
numbers are little endian. The code for all of it is in `format.py` and `netfile.py`.

## Pieces and squares

Squares run a1 = 0, b1 = 1, ... h8 = 63. Pieces are numbered in pairs, the colour in the lowest bit
(0 = white): pawn 2/3, knight 4/5, bishop 6/7, rook 8/9, queen 10/11, king 12/13.

## The features

HalfKA with eleven piece planes. For a perspective (white or black):

```
flip   = 0 for white, 56 for black                 black sees the board mirrored top to bottom
colour = 0 for white, 1 for black
plane  = (piece - 2) xor colour                    even planes are own pieces, odd ones the opponent's
         plane 10 is the own king: no feature      plane 11, the other king, becomes plane 10
index  = ((king square xor flip) * 11 + plane) * 64 + (square xor flip)
```

That makes 45,056 features. A position has at most 31 active ones per perspective.

## The net file

This is the file of a net with or without stacks. The variants of the experimental options have magics of
their own (`QAPLANN3` to `QAPLANN6`) and are described in `netfile.py`.

| part | type | count |
|---|---|---|
| magic, `QAPLANN2` with 8 heads, `QAPLANN1` with one | byte | 8 |
| shape number | uint32 | 1 |
| accumulator bias | int16 | A |
| feature weights, one row of A per feature | int16 | 45,056 x A |
| then for every head: | | |
| bias of layer 1 | int32 | L1 |
| weights of layer 1, one row of 2A per output | int8 | L1 x 2A |
| bias of layer 2 | int32 | 32 |
| weights of layer 2, one row of L1 per output | int8 | 32 x L1 |
| bias of the output | int32 | 1 |
| weights of the output | int8 | 32 |

A is the accumulator width (256 by default), L1 the width of the first dense layer (32 by default). The shape
number is computed from the sizes and scales, so that a net of another shape is refused:

```
one head     45056 * 31 + A * 7 + L1 * 3 + 32 + 127 * 131 + 64 * 17
eight heads  the same + 8 * 1009
```

It does not cover the order of the features.

## Evaluating a position

Only integers. Activations have the scale 127, dense weights 64, biases of dense layers 127 * 64.

```
accumulator(p) = bias + sum of the weight rows of the active features of perspective p
input          = clamp(accumulator(side to move), 0, 127) followed by clamp(accumulator(other), 0, 127)
head           = min((pieces on the board - 1) / 4, 7)            integer division, kings included
hidden 1       = clamp((bias + weights * input) >> 6, 0, 127)     arithmetic shift
hidden 2       = clamp((bias + weights * hidden 1) >> 6, 0, 127)
output         = bias + weights * hidden 2
value          = output * 400 / (127 * 64)                        division towards zero
```

The value is seen from the side to move, in the unit of the search values the net was trained on.

## The game file (`.gam`)

| part | type |
|---|---|
| magic `QAPLAGM2` | 8 bytes |
| version, 2 or 4 | uint32 |
| then for every game: number of plies, 1 to 255 | uint8 |
| version 4 only: the start position, see below | 35 bytes |
| and for every ply one record | 3 bytes |

In version 2 every game starts at the initial position. A record belongs to the position **before** its move:

| bits | content |
|---|---|
| 0 - 10 | the move |
| 11 - 12 | result of the game for the side to move: 0 loss, 1 draw, 2 win, 3 none |
| 13 - 23 | value for the side to move: 0 = none, else 1 + round(probability * 2046) |

The probability is `sigmoid(value / 400)`.

The move holds its destination in bits 0 - 5 and a direction in bits 6 - 9, the index into `DIRECTIONS` of
`format.py`. For the first eight, the knight moves, the departure square is the destination **plus** the
entry. For the others it is the first occupied square met when walking from the destination **against** the
entry. Castling is the king's move of two squares. Bit 10 marks a promotion; then bits 3 - 5 hold the piece
instead of the rank: 0 - 3 for black (queen, rook, bishop, knight), 4 - 7 for white (knight, bishop, rook,
queen).

**Version 4** is for games that start anywhere, Chess960 included. The start position of a game:

| bytes | content |
|---|---|
| 0 - 31 | the squares a1, b1 .. h8, four bits each, the lower square in the lower bits; the piece as in `format.py` |
| 32 | 1 if white is to move |
| 33 - 34 | the files of the castling rooks, three bits each: white king side, white queen side, black king side, black queen side |

Castling has a code of its own there, because in Chess960 king and rook may each stay where they are: bit 10 together with a
horizontal direction, which no promotion has - index 8 of `DIRECTIONS` for the king side, 9 for the queen side. Only the
compiled loader reads this version.
