# Nalimov endgame tablebases: file format, decompression and index

This document describes what a program needs to read Nalimov endgame tablebases (distance to
mate, up to six pieces): which file holds a position, how the compressed files are decoded, how a
position is turned into an index and how the stored value becomes a distance to mate. It
describes the format only. How files are opened, cached, shared between threads or memory mapped
is left to the implementation and deliberately not described.

Sections: 2 table files, 3 reading and decompressing, 4 index, 5 entry values, 6 reference data.
The appendix `tables.csv` lists every table; the directory `reference/` holds test data.

The words follow Qapla's bitbase code (`Square`, `File`, `Rank`, map types, piece list, index,
entry count) so that an implementation can be written in Qapla's vocabulary.

## 1 Conventions

### 1.1 Squares, files, ranks

- `Square` A1 = 0, B1 = 1, ... H1 = 7, A2 = 8, ... H8 = 63.
- `File` = square & 7 (File::A = 0 ... File::H = 7), `Rank` = square >> 3 (Rank::R1 = 0 ... Rank::R8 = 7).
- A pawn can stand on A2 ... H7 (squares 8 ... 55): 48 pawn squares. "pawn square number" =
  square − 8, 0 ... 47.

### 1.2 Map operations

The same three mappings as Qapla's `BitbaseIndex::mapSquare`:

| name | effect | formula |
| --- | --- | --- |
| `MAP_FILE` | mirror at the line between the d and e file (a ↔ h) | square ^ 7 |
| `MAP_RANK` | mirror at the line between rank 4 and 5 (1 ↔ 8), Qapla's `switchSide` | square ^ 0x38 |
| `MAP_TO_A1_D1_D4_TRIANGLE` | mirror at the A1–H8 diagonal (file ↔ rank) | (square >> 3) \| ((square & 7) << 3) |

A map type is applied to every square of the position. Where a combination is used, the order is
stated explicitly.

### 1.3 Pieces

Piece types in increasing value: PAWN < KNIGHT < BISHOP < ROOK < QUEEN, plus KING. Colours WHITE
and BLACK. "Side to move" is abbreviated wtm (white to move) and btm (black to move).

### 1.4 Arithmetic

Unless a section says otherwise, all index arithmetic is exact (no overflow) in unsigned 64 bit.
Where the format depends on a narrower intermediate width, the section says so.

### 1.5 Notation

- `C(n, k)` binomial coefficient.
- Integer division truncates.
- Hexadecimal numbers are written 0x...; bit 0 is the least significant bit.
- Byte order is stated where multi-byte values are read from a file.


## 2 From a position to the table file

### 2.1 Which materials have a table

A material is described by the non-king pieces of each side. There is one table per material for
every material with 3 to 6 pieces (kings included), except the materials in which one side has
only its king and the other side has four pieces (no "four pieces against a bare king" tables).
That makes 440 materials: 5 with three pieces, 30 with four, 110 with five, 295 with six. Two bare
kings are a draw and have no table.

The complete list, with the properties a reader needs, is the appendix file `tables.csv`
(columns explained in 2.7).

### 2.2 Canonical form of a material, table name

Every material has exactly one table, stored in one orientation. The table's **white side** and
**black side** are fixed by the table name, not by the colours in the game.

The table name is written in lower case: `k`, the pieces of the table's white side, `k`, the pieces
of the table's black side. Piece letters are `q r b n p`. Within each side the pieces are ordered
from the most valuable down: QUEEN, ROOK, BISHOP, KNIGHT, PAWN. Examples: `kqkr`, `kbnk`, `krpkb`,
`kqbnkq`.

The table's white side is the **stronger** side, decided by this rule:

1. The side with more non-king pieces is the white side.
2. With equal numbers, compare the two sides piece by piece in the order above (most valuable
   first). The first position where they differ decides; the side with the more valuable piece
   is the white side (`krpkbn`: rook beats bishop; `kbbkbp`: bishop, then bishop beats pawn).
3. Equal sides (same material on both sides) are treated in 2.4.

This rule reproduces every name of `tables.csv`.

### 2.3 Table orientation and the colour swap

The index (section 4) and the values (section 5) are defined for a position in **table
orientation**: the table's white side has the WHITE pieces. For a position from a game:

- If the WHITE pieces of the position match the table's white side, the position is already in
  table orientation.
- If the BLACK pieces of the position match the table's white side, the position has to be
  **colour swapped** first.

The colour swap is the chess symmetry "exchange the colours and mirror the board":

1. every WHITE piece becomes a BLACK piece of the same type and vice versa,
2. the side to move changes (wtm becomes btm and vice versa),
3. every square is mapped with `MAP_RANK` (square ^ 0x38): the squares of all pieces and the en
   passant square, if there is one.

The result is an equivalent position (same value, same distance to mate) in table orientation.
For a material without pawns, step 3 may be left out: the index normalises the board and gives the
identical index either way. With pawns it is required.

The side to move **after** this step selects the file (2.5): table-white to move reads the
`.nbw` file, table-black to move the `.nbb` file.

The value read from the table is from the point of view of the side to move in table orientation,
which is the same player as the side to move in the original position. It needs no further
conversion back.

### 2.4 Equal material on both sides

If both sides have the same material, either orientation is a table orientation.

- **Symmetric tables** (`symmetric = yes` in `tables.csv`: `knkn`, `kbkb`, `krkr`, `kqkq`, all
  six-piece tables with equal sides such as `kbnkbn` or `kppkpp`). Only the white-to-move file is
  used. For a position with WHITE to move, read it directly. For a position with BLACK to move,
  colour swap it (2.3); it then has WHITE to move and is read from the `.nbw` file at the index of
  the swapped position. The four-piece distributions ship `.nbb` files for `knkn`, `kbkb`, `krkr`
  and `kqkq` as well; they are never read and need not be present. The six-piece symmetric tables
  have no `.nbb` file.
- **`kpkp`** is the one table with equal material that is not symmetric: both files exist and
  both are used. The original reader colour swaps **every** `kpkp` position (its material lookup
  always reports "swapped" for this table), so a position with WHITE to move is read from the
  `.nbb` file and one with BLACK to move from the `.nbw` file, both after the colour swap of 2.3.
  Reading without the swap (WHITE to move from `.nbw`) gives the same value, because the swap is
  a true symmetry and both files are complete; either way is correct.

### 2.5 File names

A table has one file for each side to move in table orientation (only one for symmetric tables, 2.4).
The name of a file is built from:

- the table name (2.2), lower case,
- for split tables only, an extent tag (2.6),
- the side suffix `.nbw` (table-white to move) or `.nbb` (table-black to move),
- for compressed files, the suffix `.emd`.

Examples: `kqkr.nbw.emd`, `kqkr.nbb.emd`, `kbbkbp.3.nbw.emd`. An uncompressed file has no `.emd`
(`kqkr.nbw`); it holds the plain entry array (section 3 describes how entries are located).

Distributions of the tables use a few other spellings for compressed, **not split** files. A
reader that wants to accept them tries, for table name `kqkr` and suffix `nbw`:

| spelling | applies to |
| --- | --- |
| `kqkr.nbw.emd` | all tables (the standard form) |
| `kqkr_nbw.emd` | tables that are not split |
| `kqkr_nbw_emd` | tables that are not split |
| `kqkrnbw.emd` (8.3 form, the dot before the side suffix removed) | tables with at most 5 pieces |

File names are lower case; no other capitalisation is part of the format.

### 2.6 Split tables

Some six-piece tables are split into several files ("extents"), because their entry array is
larger than 2 GB. Whether a table is split is a property of the table (`split = yes` in
`tables.csv`), not of its size: several 16-bit tables larger than 2 GB are not split.

- The entry array of a split table (entries × entry width in bytes, entry width from section 5)
  is cut into pieces of exactly 2^31 bytes. Extent `i` holds the bytes
  [i · 2^31, (i + 1) · 2^31) of the array; the last extent holds the rest.
- Number of extents = (bytes of the entry array >> 31) + 1. A split table therefore has extents
  0 ... (bytes >> 31) for each side file; the two side files of one table can have different
  numbers of extents (`kbbkbp`: 5 for `.nbw`, 4 for `.nbb`).
- The extent tag is `.` followed by one character: `0` ... `9` for extents 0 ... 9, then `a`,
  `b`, ... for extents 10, 11, .... It goes between the table name and the side suffix:
  `kbbkbp.0.nbw.emd` ... `kbbkbp.4.nbw.emd`.
- Every extent is a complete file of its own (for `.emd`: its own header and blocks, section 3).
  Section 3 describes how an index is turned into extent and position.

### 2.7 The appendix `tables.csv`

Comma separated, one line per table, 440 lines after the header:

| column | meaning |
| --- | --- |
| `name` | table name (2.2) |
| `pieces` | number of pieces including the kings |
| `symmetric` | `yes`: only the `.nbw` file exists, see 2.4 |
| `entry_bits` | 8 or 16, the width of one entry (section 5) |
| `split` | `yes`: the files are split into extents (2.6) |
| `entries_wtm` | number of entries of the `.nbw` file = highest index + 1 for table-white to move |
| `entries_btm` | the same for the `.nbb` file (for symmetric tables equal to `entries_wtm`; there is no such file) |

The entry counts equal the decompressed size of a file divided by the entry width (summed over
the extents of a split table). They are not needed to read an entry but give a check for the
index (section 4) and the decoder (section 3).


## 3 Reading an entry: byte position, split files and the compressed format

A table (one material, one side to move, see section 2) is a sequence of entries. Section 4
turns a position into the entry number, the *index*. This section turns the index into bytes:
where the entry lies in the decoded data, which file holds that part, and how the compressed
`.emd` files are decoded. What the entry value means is section 5.

### 3.1 Entry width and position in the decoded data

- Most tables store one byte per entry. A fixed set of tables stores two bytes per entry
  ("16-bit tables", list in 3.8). The width is a property of the table, not of the file: it is
  not recorded in the file.
- Byte position of entry `index`: `pos = index × width`.
- The decoded data is divided into **chunks** of 8192 bytes:
  `chunk = pos >> 13`, `offset = pos & 8191`.
- 1-byte entry: the raw value is the byte at `offset`, read as a signed 8-bit number (two's
  complement, −128 … 127).
- 2-byte entry: `pos` is even, so both bytes lie in the same chunk. The byte at `offset` is the
  low byte (unsigned), the byte at `offset + 1` the high byte (signed):
  `raw = high × 256 + low`, range −32768 … 32767 (little-endian, two's complement).

Every table's decoded size is `entry count × width` bytes; section 2 gives the entry counts. The
last chunk of a file may be shorter than 8192 bytes.

### 3.2 Split tables

Some tables are stored in several files, called **extents** (list in 3.8). Splitting is a fixed
property of the table. It cannot be derived from the size: several tables with more than
2^31 decoded bytes are a single file (e.g. kppkpp: 3.8 GB decoded, one file).

For a split table:

- Every extent holds 2^31 decoded bytes, i.e. 2^18 chunks; the last extent holds the rest.
  Number of extents = `(entry count × width) >> 31` plus 1; at most 18.
- Chunk `chunk` of the table lies in extent `e = chunk >> 18`, there as chunk
  `chunk & (2^18 − 1)`.
- Every extent is a complete file of its own: an uncompressed extent starts with its first
  byte, a compressed extent has its own header and numbers its blocks from 0.
- File name: the extent number is inserted between the table name and the side suffix as `.`
  followed by one character, `0` … `9` for extents 0 … 9 and `a` … `h` for 10 … 17. Example:
  `kbbkbp.3.nbb.emd` is extent 3 of kbbkbp, black to move. The other parts of the name are
  described in section 2.

A table that is not split has exactly one file per side to move (section 2 says which tables
share one file for both sides), and its chunk number is used directly.

### 3.3 Uncompressed files

A file without the `.emd` suffix contains the decoded data itself: byte `pos` of the table (of
the extent, for split tables) is at file offset `pos`. Nothing else is in the file.

### 3.4 Compressed files: layout

A compressed file (`.emd`) consists of a header followed by the compressed blocks, one directly
after the other. Block `n` decodes to chunk `n` of this file. All multi-byte numbers in the
header are big-endian.

| offset | size | content |
| --- | --- | --- |
| 0 | 64 | fixed signature text; can be ignored |
| 64 | 4 | `H`: size of the header in bytes, including the 4 checksum bytes at its end. Block 0 starts at file offset `H` |
| 68 | 2 | unused |
| 70 | 1 | `B`: log2 of the decoded block size. 13 in all Nalimov files (8192 bytes = one chunk) |
| 71 | 1 | number of distances in the distance table, always 24 |
| 72 | 4 | `N`: number of blocks |
| 76 | 4 | parameter word of the coding scheme, always 0x004001F5 in valid files; can be used as a check |
| 80 | 8·N | two 32-bit checksums per block (decoded and compressed data); not needed for decoding |
| 80 + 8·N | see below | block size table and distance table, bit-packed |
| after that, at a byte boundary | variable | code lengths of the main Huffman code, bit-packed |
| H − 4 | 4 | checksum of the header; not needed for decoding |

The checksums are not the standard CRC-32; a reader that does not verify them can skip them.

**Block size table and distance table.** Starting at file offset `80 + 8·N`, read with the bit
reader (3.5):

1. `N + 1` fields of `B` bits each. Fields 0 … N−1 are the compressed sizes in bytes of blocks
   0 … N−1. Field `N` is the *decoded* size of the last block.
2. 24 fields of `B` bits: the distance table `D[0] … D[23]`.

A field value of 0 stands for 2^B (8192). This applies to all fields of step 1: a compressed size
of 0 means 8192 bytes, a last-block size of 0 means a full block.

The code lengths start at the first byte boundary after these fields, i.e. at file offset
`80 + 8·N + ceil((N + 1 + 24) · B / 8)`.

**Position of block n.** `start(0) = H`, `start(n + 1) = start(n) + compressedSize(n)`. The end of
the last block is the end of the file.

**Decoded block sizes.** All blocks decode to 2^B = 8192 bytes except the last one, which decodes
to the size from field `N`. The decoded size of the file is `8192 · (N − 1) + lastBlockSize`; it
equals the file's share of the table's decoded size (3.1, 3.2) and serves as a check that the file
belongs to the table.

**Stored blocks.** If the compressed size of a block equals its decoded size, the block is not
coded: its bytes are the decoded data. (No such block occurs in the current table set, but the
rule is part of the format.)

### 3.5 Bit reader

All bit-packed data is read most significant bit first: the first bit is bit 7 of the first byte,
the eighth bit is bit 0 of that byte, the ninth bit is bit 7 of the next byte. A field of `k` bits
is the number formed by the next `k` bits, first bit most significant. Fields cross byte
boundaries freely.

Every block starts a new bit reader at its first byte, `start(n)`. Bits after the last bit a block
needs are padding. A decoder needs no byte outside the block; an implementation that reads ahead
must not read past the end of the file for the last block.

### 3.6 Decoding a block

#### Canonical Huffman codes

A code is given by a length per symbol, 0 … 31; length 0 means the symbol does not occur. Codes
are assigned canonically:

1. Order the occurring symbols by length, and symbols of equal length by symbol number, both
   ascending.
2. The first symbol gets the code of all zero bits. Every next symbol gets the previous code plus
   one; when the length grows, that sum is shifted left by the difference in length.
   (In other words: `code = 0; for length 1 … 31: first[length] = code; code = (code + count[length]) << 1`.)
3. Codes are read with the bit reader, first bit = most significant bit of the code. The code is
   prefix-free, so the decoder reads bits until they form a code of the current length.

The lengths of a code with two or more symbols always satisfy `Σ 2^−length = 1`. Two special
cases:

- exactly one occurring symbol: its length is 1, but it is decoded with **no bits at all**;
  every decode returns that symbol and consumes nothing.
- no occurring symbol: every decode returns symbol 0 and consumes nothing (only possible for a
  helper code that is then never used).

#### Code lengths

The main code has 1024 symbols. Its lengths are stored with a two-level scheme. Reading `n`
lengths, `readLengths(n)`:

1. Read 1 bit. If it is 1, all `n` lengths are 0; done.
2. If `n ≤ 128`: read a 5-bit width `w`. Then, until `n` lengths are read: read `w` bits as the
   next length. If that length is 0, read 4 more bits `r`; the next `r` lengths are 0 as well
   (in addition to the one just read).
3. If `n > 128` (the main code): call `readLengths(128)` (including its own step 1). Lengths 0 …
   63 of the result define helper code **A**, lengths 64 … 127 helper code **R**, each with
   symbols 0 … 63. Then, until `n` lengths are read:
   - decode a symbol `s` with code A.
   - `s < 32`: the next length is `s`.
   - `s ≥ 32`: a run of length value `v = s − 32`. Decode `t` with code R:
     - `t < 32`: the run has `t + 2` entries.
     - `t ≥ 32`: `e = t − 32`; read `e` bits as `x` (no bits for `e = 0`); the run has
       `2^e + x + 33` entries.
     The next that-many lengths are all `v`.

The lengths of the main code follow directly at the position given in 3.4.

#### The main alphabet

Symbols 0 … 255 are literal bytes. Symbols 256 … 1023 are copies: with `c = symbol − 256`,
the distance slot is `c >> 5` (0 … 23) and the length code `L = c & 31` (0 … 31).

- `L ≤ 14`: copy length `L + 1` (1 … 15).
- `L ≥ 15`: `k = L − 14` (1 … 17). If `k = 17`, read 5 bits `y` and set `k = 17 + y`. Then read
  `k` bits as `x`. Copy length `2^k + x + 14` (≥ 16).

In the current table set `k` stays far below 17 (at most 12 was observed), so the 5-bit extension
does not occur in practice. A copy never runs past the end of the block.

The copy source lies `D[slot]` bytes before the current output position. Only the 24 distances of
the file's distance table can occur. The bytes are copied one at a time in increasing order, so
a copy may overlap its own output: with a distance smaller than the length, the copied bytes
repeat (a distance of 1 repeats the previous byte). The source never lies before the start of the
block: **every block decodes on its own**, without data from other blocks.

#### Block decoding

```
out = empty; reader at start(n)
while length(out) < decodedSize(n):
    s = decode symbol with the main code
    if s < 256: append byte s
    else: determine slot and length as above; repeat length times: append out[length(out) − D[slot]]
```

There is no end symbol; the block ends when its decoded size is reached. Because the output is
produced strictly in order, decoding may stop as soon as the byte at the needed offset is
written; reading a single entry does not require decoding the rest of the block.

The main code and the distance table belong to the file: every block of a file (extent) uses the
same code and the same 24 distances.

### 3.7 Reading entry `index`

1. `pos = index × width`, `chunk = pos >> 13`, `offset = pos & 8191`.
2. For a split table: `extent = chunk >> 18`, `chunk = chunk & (2^18 − 1)`; select the extent's
   file. Otherwise the table's single file.
3. Uncompressed file: read the byte(s) at file offset `chunk · 8192 + offset`.
   Compressed file: decode block `chunk` (3.6) at least up to `offset` (+1 for 2-byte entries).
4. Form the raw value as in 3.1.

### 3.8 Tables with 2-byte entries and split tables

These lists cover all tables of the format (up to six pieces). Tables not listed have 1-byte
entries and are not split. Names as in section 2.

**2-byte entries, single file:**
krnknn krnkbb krbknn kqnkrr kppkpp knnkpp krrkpp kpppkp kpppkq

**2-byte entries, split:**
krnkbn knpkpp knnknp kbpkpp kbpknp kbpknn kbnkpp kbnknp kbbknp krpkpp krpknp krpknn krpkbp krpkbn
krpkbb krnkpp krnknp krnkbp krbkpp krbknp krrknp kqpkpp kqpkrb kqpkrr kqpkqp kqnkpp kqnkqp kqbkqp
kqrkqp knppkp kbppkp kbnpkp kbbpkp krppkp krnpkp krbpkp krrpkp kqppkp kqnpkp kqbpkp kbppkr kbnpkr
kbbpkr knppkq kbppkq kbnpkq kbbpkq krppkq krnpkq krbpkq krrpkq kqppkq kqnpkq kqbpkq kqrpkq

**1-byte entries, split:**
krbkbn kqnkrn kqnkrb kqbkrn kqbkrb knpknp kbpkbp kbnkbp kbbkbp krpkrp krnkrp krbkbp krbkrp krrkbp
krrkrp kqpknp kqpknn kqpkbp kqpkbn kqpkbb kqpkrp kqpkrn kqnknp kqnkbp kqnkrp kqbkpp kqbknp kqbkbp
kqbkrp kqrkpp kqrknp kqrkbp kqrkrp kqqknp kqqkbp kqqkrp kqqkqp kqbnkq knnpkp kbnnkp kbbnkp krnnkp
krbnkp krbbkp krrnkp krrbkp kqnnkp kqbnkp kqbbkp kqrpkp kqrnkp kqrbkp kqrrkp kqqpkp kqqnkp kqqbkp
kqqrkp knppkn knnpkn kbppkn kbnpkn kbbpkn krppkn krnpkn krbpkn krrpkn kqppkn kqnpkn kqbpkn kqrpkn
kqqpkn knppkb knnpkb kbppkb kbnpkb kbbpkb krppkb krnpkb krbpkb krrpkb kqppkb kqnpkb kqbpkb kqrpkb
kqqpkb knppkr knnpkr krppkr krnpkr krbpkr krrpkr kqppkr kqnpkr kqbpkr kqrpkr kqqpkr knnpkq kqqpkq

The same property holds for both sides to move of a table: a split table is split for white and
for black to move, each side with its own number of extents.


## 4 Index computation

A table holds one entry per index. The index is computed from the squares of the pieces, the side
to move of the table and an en passant square. This section defines the building blocks and the
index of the 3- and 4-piece classes; the 5- and 6-piece classes follow in 4.11 and use the same
building blocks by name.

### 4.1 Input of the index computation

Which table holds a position, and whether the colours of the position have to be swapped for it,
is described in section 2. The index computation receives:

- the squares of the **W side**: the side whose pieces come first in the table name, and the
  squares of the **B side**, the other side. Without colour swap the W side is White, with colour
  swap the W side is Black. The squares are the real board squares in both cases; the colour swap
  only sets the invert flag.
- `invert`: true if the colours were swapped.
- the side to move **of the table**: W to move or B to move (with colour swap, Black to move on the
  board is W to move in the table).
- the en passant square: the real board square passed over by the last double pawn step, or none.
  It is passed only if a pawn of the side to move can capture en passant (see 4.10). Otherwise
  "none" is passed, even if the game record has an en passant square.

Names used in the formulas:

- `wk`, `bk`: the king squares of the W side and the B side.
- `w1, w2, w3`: the squares of the other W side pieces, `b1, b2`: those of the B side. Within a
  side the pieces are taken in the order of the table name, which lists them by decreasing type
  (QUEEN, ROOK, BISHOP, KNIGHT, PAWN): `w1` is the most valuable piece. The piece types of these
  squares are called `t1, t2, t3` (W side) and `u1, u2` (B side), so t1 ≥ t2 ≥ t3 and u1 ≥ u2.
- Several pieces of the same type and colour: their squares are supplied in any order. Every formula
  of this section that involves two or three pieces of the same type sorts them first as stated,
  so the order of the supplied squares does not matter here.
- `ep`: the en passant square after normalisation (4.2), or none.
- "the material has pawns": at least one pawn of either side is part of the table.

All squares used below are the squares **after** normalisation (4.2), unless stated otherwise.

### 4.2 Normalisation

Every formula starts by mapping all squares of the position, including the en passant square,
with one map type. The **anchor king** decides the map type: it is the king of the side to move of
the table (`wk` for W to move, `bk` for B to move). The other king is called the **other king**.

**Material with pawns.** The map type is

- `MAP_FILE` if the anchor king stands on File::E ... File::H (before mapping), and
- additionally `MAP_RANK` if `invert` is true.

After mapping, the anchor king stands on File::A ... File::D, and the W side's pawns move towards
Rank::R8, the B side's pawns towards Rank::R1, also when the colours were swapped.

**Material without pawns.**

1. `MAP_FILE` if the anchor king stands on File::E ... File::H, `MAP_RANK` if it stands on
   Rank::R5 ... Rank::R8 (both decided on the unmapped anchor square, both applied to all squares).
   `invert` is ignored. The anchor king is now in the A1–D4 quadrant.
2. Then the anchor king's square `a` and the other king's square `o` decide on a diagonal mirror.
   The **triangle** consists of the ten squares with file ≤ File::D and rank ≤ file
   (A1, B1, C1, D1, B2, C2, D2, C3, D3, D4). The position is in normal form if `a` is in the
   triangle and either `a` is not on the A1–H8 diagonal or `o` has rank ≤ file (on or below the
   diagonal). Otherwise `MAP_TO_A1_D1_D4_TRIANGLE` is applied to all squares.

Only the two kings decide the diagonal mirror. If both kings stand on the A1–H8 diagonal, the
position and its diagonal mirror image get different indices; no further piece is consulted.

### 4.3 King pairs

Both king pair numberings enumerate pairs (anchor `a`, other `o`) in the order: `a` ascending from
A1 to H8, and for each `a`, `o` ascending from A1 to H8. Only valid pairs get a number; the numbers
are 0, 1, 2, ... in this order without gaps.

- `kingPair1806(a, o)`: valid if `a` is on File::A ... File::D, `o` ≠ `a`, and the kings are not
  adjacent (also not diagonally). 1806 pairs, numbers 0 ... 1805.
- `kingPair462(a, o)`: valid if `a` is in the triangle (4.2), `o` ≠ `a`, the kings are not
  adjacent, and, if `a` is on the A1–H8 diagonal, `o` has rank ≤ file. 462 pairs, numbers 0 ... 461.

After normalisation every legal position has a valid pair. "The king pair numbering of the
material" means `kingPair1806` for material with pawns and `kingPair462` for material without.

### 4.4 Square numbering of a moving piece

For a piece of type `t` and a king square `o` (the king the piece must not attack),
`allowed(t, o)` is the set of squares

- the piece may stand on: A2 ... H7 (squares 8 ... 55) for `t` = PAWN or NONE, all 64 squares
  otherwise,
- except `o` itself,
- except the squares from which the piece would attack `o` by contact:
  - PAWN (moving towards Rank::R8): squares `s` with `o` = `s` + 7 and file(s) ≠ File::A, or
    `o` = `s` + 9 and file(s) ≠ File::H,
  - KNIGHT: the squares a knight's move away from `o`,
  - BISHOP: the up to four diagonal neighbours of `o`,
  - ROOK: the up to four orthogonal neighbours of `o`,
  - QUEEN: the up to eight neighbours of `o`,
  - NONE: no further squares. NONE is the type used for a pawn that may attack `o` (a pawn of the
    side not to move); it is numbered like a pawn without the attack rule.

Distant attacks (a rook on the same file further away) do not remove squares.

`moverSquareNumber(t, s, o)` = the number of squares of `allowed(t, o)` that are smaller than `s`.
It is defined only for `s` in `allowed(t, o)`.

Within a group (4.5) the square of the group's own king `k` is removed as well:

- `moverNumber(t, s, k, o)` = the number of squares of `allowed(t, o)` without `k` that are smaller
  than `s`, i.e. `moverSquareNumber(t, s, o)` minus 1 if `k` is in `allowed(t, o)` and `k` < `s`.
- `moverCount(t, k, o)` = the size of `allowed(t, o)` without `k`, i.e. |allowed(t, o)| minus 1 if
  `k` is in `allowed(t, o)`.

`k` is in `allowed(t, o)` for every BISHOP, ROOK and QUEEN (the kings are never adjacent); for a
KNIGHT it is not if `k` is a knight's move away from `o`, for PAWN and NONE it is not if `k` is on
Rank::R1 or Rank::R8 or, for PAWN, if a pawn on `k` would attack `o`.

### 4.5 Groups: king pair plus up to three pieces

A group numbers one king pair together with one, two or three pieces that are numbered with
`moverNumber` relative to the other king (the pieces of the side to move, or pawns of type NONE). The arguments are

- `flip`: whether the group mirrors its squares at the ranks (see below),
- the piece types, in decreasing order (`t1` ≥ `t2` ≥ `t3`; NONE counts below PAWN),
- the own king `k` (the anchor king), the piece squares, the other king `o`,
- whether the material has pawns (selects the king pair numbering).

**Flip.** If `flip` is set and the group's lowest piece type is PAWN or NONE, `MAP_RANK` is
applied to `k`, `o` and the group's piece squares, for the group computation only. The squares
outside the group (used by the formula that calls the group) are not affected.

**Identical types.** If two or three of the group's types are equal, their squares are sorted
ascending (after the flip) before numbering, so that for equal types `s1` < `s2` < `s3`.

Let `p` = the king pair number of the material for (`k`, `o`), `n1`, `n2`, `n3` = `moverNumber`
of the pieces and `c1`, `c2`, `c3` = `moverCount` of their types, all with `k` and `o`. The
**offset** of a group within the pair:

| group | types | offset | count per pair `cnt(k, o)` |
| --- | --- | --- | --- |
| `moverGroup1` | t1 | n1 | c1 |
| `moverGroup2` | t1 = t2 | C(n2, 2) + n1 | C(c1, 2) |
| `moverGroup2` | t1 > t2 | n1 · c2 + n2 | c1 · c2 |
| `moverGroup3` | t1 = t2 = t3 | C(n3, 3) + C(n2, 2) + n1 | C(c1, 3) |
| `moverGroup3` | t1 = t2 > t3 | (C(n2, 2) + n1) · c3 + n3 | C(c1, 2) · c3 |
| `moverGroup3` | t1 > t2 = t3 | (C(n3, 2) + n2) · c1 + n1 | c1 · C(c2, 2) |
| `moverGroup3` | t1 > t2 > t3 | (n1 · c2 + n2) · c3 + n3 | c1 · c2 · c3 |

The group value is `moverGroupN(...)` = `prefix(p)` + offset, where `prefix(p)` is the sum of
`cnt` over all valid king pairs whose number is smaller than `p` (the pairs in the enumeration
order of 4.3). `moverGroupCountN(types, pawns)` is the sum of `cnt` over all valid pairs, i.e. the
number of values of the group. `prefix` and the counts depend only on the types and the king pair
numbering, so they can be computed once per type combination.

The prefix sums and group values fit into 32 bits for every group that occurs (the largest
`moverGroupCount3` is below 2^29).

### 4.6 Squares without restriction

`exclude(s, S)` = `s` minus the number of squares in the list `S` that are smaller than `s`. A
square listed twice is counted twice. It numbers the squares of a piece that cannot share a square
with the pieces in `S`.

For a pawn square the formulas subtract 8 after `exclude` (pawn square number, 1.1); the list `S`
then contains only squares on A2 ... H7.

### 4.7 Identical pieces outside a group

Two pieces of the same type outside a group are sorted ascending (`s1` < `s2`) and numbered
`C(e2, 2) + e1` with `e1`, `e2` the numbers of `s1`, `s2` after `exclude` (with the same list for
both). This is `pairIndex(e1, e2)`; for three pieces `tripleIndex(e1, e2, e3)` =
`C(e3, 3) + C(e2, 2) + e1` with `e1` < `e2` < `e3`.

### 4.8 En passant numbers

An en passant position is stored apart from the normal positions: the pawn that has just made the
double step and the capturing pawn(s) are described by an en passant number together with the
squares of the remaining pawns. All arguments are normalised squares (4.2). In a W-to-move helper
the B side has just moved a pawn from `ep` + 8 to `ep` − 8 and a W pawn captures towards Rank::R8;
in a B-to-move helper a W pawn has just moved from `ep` − 8 to `ep` + 8 and a B pawn captures
towards Rank::R1. Let `f(s)` be the file of `s` (0 ... 7).

The **capture value** of a capturing pawn on `s` is `f(s)` − 1 if it captures towards File::A
(values 0 ... 6) and `f(s)` + 7 if it captures towards File::H (values 7 ... 13): 14 values. For a
W pawn "towards File::A" means `s` + 7 = `ep`, "towards File::H" means `s` + 9 = `ep`; for a B pawn
`s` − 9 = `ep` and `s` − 7 = `ep`. If two pawns could capture, the helper takes the first case
that applies in the order given; a case "towards File::A" requires f(s) ≠ File::A, "towards
File::H" requires f(s) ≠ File::H, except in `epCapture11W/11B` and the last case of each helper,
which are taken without checking.

Below, `x` names the double-stepped pawn, `e` the square it came from (`ep` + 8 for W to move,
`ep` − 8 for B to move); the last case of each helper is the "else" case.

- `epCapture11W(w, b, ep)`: one W pawn `w`, one B pawn `b` = `ep` − 8.
  `w` + 7 = `ep`: f(w) − 1; else f(w) + 7. Range 0 ... 13.
- `epCapture11B(w, b, ep)`: `w` = `ep` + 8. `b` − 9 = `ep`: f(b) − 1; else f(b) + 7. Range 0 ... 13.
- `epCapture21W(w1, w2, b, ep)`: two W pawns, `b` = `ep` − 8. Sort `w1` < `w2`. With
  `r(s)` = `exclude(s, [b, ep, e])` − 8:
  1. `w1` + 7 = `ep`: f(w1) − 1 + (r(w2) − 1) · 14
  2. `w1` + 9 = `ep`: f(w1) + 7 + (r(w2) − 1) · 14
  3. `w2` + 7 = `ep`: f(w2) − 1 + r(w1) · 14
  4. else: f(w2) + 7 + r(w1) · 14

  Range 0 ... 14 · 44 − 1.
- `epCapture21B(w1, w2, b, ep)`: two W pawns, one of them `ep` + 8. **No sorting** inside: the
  caller passes `w1` < `w2` (every caller sorts first). With `r(s)` = `exclude(s, [b, ep, e])` − 8:
  1. `b` − 9 = `ep` and `w1` = `ep` + 8: f(b) − 1 + (r(w2) − 1) · 14
  2. `b` − 9 = `ep` (so `w2` = `ep` + 8): f(b) − 1 + r(w1) · 14
  3. `w1` = `ep` + 8: f(b) + 7 + (r(w2) − 1) · 14
  4. else: f(b) + 7 + r(w1) · 14

  Range 0 ... 14 · 44 − 1.
- `epCapture12W(w, b1, b2, ep)`: one W pawn, two B pawns. If `b2` = `ep` − 8, swap `b1` and `b2`
  (now `b1` = `ep` − 8). With `r` = `exclude(b2, [b1, w, ep, e])` − 8:
  1. `w` + 7 = `ep`: f(w) − 1 + r · 14
  2. else: f(w) + 7 + r · 14

  Range 0 ... 14 · 44 − 1.
- `epCapture12B(w, b1, b2, ep)`: `w` = `ep` + 8. Sort `b1` < `b2`.
  1. `b1` − 9 = `ep`: f(b1) − 1 + (b2 − 12) · 14
  2. `b1` − 7 = `ep`: f(b1) + 7 + (b2 − 12) · 14
  3. `b2` − 9 = `ep`: f(b2) − 1 + (exclude(b1, [ep, e]) − 8) · 14
  4. else: f(b2) + 7 + (exclude(b1, [ep, e]) − 8) · 14

  Range 0 ... 14 · 44 − 1.
- `epCapture22W(w1, w2, b1, b2, ep)`: If `b2` = `ep` − 8, swap `b1` and `b2`. Sort `w1` < `w2`.
  With `R` = (`exclude(b2, [b1, w1, w2, ep, e])` − 8) · 616 (616 = 14 · 44):
  1. `w1` + 7 = `ep`: f(w1) − 1 + (exclude(w2, [ep, e]) − 10) · 14 + R
  2. `w1` + 9 = `ep`: f(w1) + 7 + (exclude(w2, [ep, e]) − 10) · 14 + R
  3. `w2` + 7 = `ep`: f(w2) − 1 + (w1 − 8) · 14 + R
  4. else: f(w2) + 7 + (w1 − 8) · 14 + R

  Range 0 ... 14 · 44 · 43 − 1.
- `epCapture22B(w1, w2, b1, b2, ep)`: If `w2` = `ep` + 8, swap `w1` and `w2`. Sort `b1` < `b2`.
  With `R` = (`exclude(w2, [w1, b1, b2, ep, e])` − 8) · 616:
  1. `b1` − 9 = `ep`: f(b1) − 1 + (b2 − 12) · 14 + R
  2. `b1` − 7 = `ep`: f(b1) + 7 + (b2 − 12) · 14 + R
  3. `b2` − 9 = `ep`: f(b2) − 1 + (exclude(b1, [ep, e]) − 8) · 14 + R
  4. else: f(b2) + 7 + (exclude(b1, [ep, e]) − 8) · 14 + R

  Range 0 ... 14 · 44 · 43 − 1.
- `epCapture31W(w1, w2, w3, b, ep)`: three W pawns, `b` = `ep` − 8. Sort `w1` < `w2` < `w3`.
  With `q(s)` = `exclude(s, [ep, e])` − 10:
  1. `w1` + 7 = `ep`: f(w1) − 1 + (q(w2) + C(q(w3), 2)) · 14
  2. `w1` + 9 = `ep`: f(w1) + 7 + (q(w2) + C(q(w3), 2)) · 14
  3. `w2` + 7 = `ep`: f(w2) − 1 + (w1 − 8 + C(q(w3), 2)) · 14
  4. `w2` + 9 = `ep`: f(w2) + 7 + (w1 − 8 + C(q(w3), 2)) · 14
  5. `w3` + 7 = `ep`: f(w3) − 1 + (w1 − 8 + C(w2 − 8, 2)) · 14
  6. else: f(w3) + 7 + (w1 − 8 + C(w2 − 8, 2)) · 14

  Note that both remaining pawns are added into the same multiple of 14; this is the format.
  Range 0 ... 14 · 44 · 43 / 2 − 1.
- `epCapture31B(w1, w2, w3, b, ep)`: three W pawns, one of them `ep` + 8. If `w2` = `ep` + 8, swap
  `w1` and `w2`; then if `w3` = `ep` + 8, swap `w1` and `w3`. Sort `w2` < `w3`. With
  `r(s)` = `exclude(s, [w1, b, ep, e])` − 8:
  1. `b` − 9 = `ep`: f(b) − 1 + (r(w2) + C(r(w3), 2)) · 14
  2. else: f(b) + 7 + (r(w2) + C(r(w3), 2)) · 14

  Range 0 ... 14 · 44 · 43 / 2 − 1.

Here "sort" orders by square number, "swap" exchanges the two squares, and all comparisons in the
cases use the squares after these steps. `C(n, 2)` = n · (n − 1) / 2, `C(n, 3)` = n · (n − 1) ·
(n − 2) / 6; for n < 2 (resp. n < 3) the value is 0.

### 4.9 The classes with three and four pieces

The class is named by the number of pieces of the W side and of the B side, kings included: T21 =
KX vs K, T22 = KX vs KY, T31 = KXY vs K. Each class has a formula for W to move and one for B to
move. "count1(t)" abbreviates `moverGroupCount1(t, pawns)` with the material's king pair
numbering, likewise count2.

**T21** (W: K + t1; B: K). Material has pawns iff t1 = PAWN.

- W to move: `moverGroup1(no flip, t1; wk, w1, bk)`.
  Index range: count1(t1).
- B to move, t1 = PAWN: `moverGroup1(flip, NONE; bk, w1, wk)`.
  Index range: count1(NONE).
- B to move, t1 ≠ PAWN: `kingPair462(bk, wk)` · 62 + `exclude(w1, [wk, bk])`.
  Index range: 462 · 62 = 28644.

**T22** (W: K + t1; B: K + u1; t1 ≥ u1). Material has pawns iff u1 = PAWN.

W to move:

- t1 = u1 = PAWN, no en passant:
  `moverGroup1(no flip, PAWN; wk, w1, bk)` · 47 + `exclude(b1, [w1])` − 8.
- t1 = u1 = PAWN, en passant:
  count1(PAWN) · 47 + `kingPair1806(wk, bk)` · 14 + `epCapture11W(w1, b1, ep)`.
- u1 = PAWN, t1 ≠ PAWN: `moverGroup1(no flip, t1; wk, w1, bk)` · 48 + (b1 − 8).
- no pawns: `moverGroup1(no flip, t1; wk, w1, bk)` · 61 + `exclude(b1, [wk, bk, w1])`.

B to move:

- t1 = u1 = PAWN, no en passant:
  `moverGroup1(flip, PAWN; bk, b1, wk)` · 47 + `exclude(w1, [b1])` − 8.
- t1 = u1 = PAWN, en passant:
  count1(PAWN) · 47 + `kingPair1806(bk, wk)` · 14 + `epCapture11B(w1, b1, ep)`.
- u1 = PAWN, t1 ≠ PAWN: `moverGroup1(flip, PAWN; bk, b1, wk)` · 61 + `exclude(w1, [wk, bk, b1])`.
  The flip applies inside the group only; `exclude` uses the normalised squares.
- no pawns: `moverGroup1(no flip, u1; bk, b1, wk)` · 61 + `exclude(w1, [wk, bk, b1])`.

Index ranges: with two pawns count1(PAWN) · 47 + 1806 · 14 for both sides to move; with only the B
pawn count1(t1) · 48 (W to move) and count1(PAWN) · 61 (B to move); without pawns count1(t1) · 61
(W to move) and count1(u1) · 61 (B to move).

**T31** (W: K + t1 + t2; B: K; t1 ≥ t2). Material has pawns iff t2 = PAWN.

- W to move: `moverGroup2(no flip, t1, t2; wk, w1, w2, bk)`. Index range: count2(t1, t2).
- B to move, t1 = t2 = PAWN: `moverGroup2(flip, NONE, NONE; bk, w1, w2, wk)`.
  Index range: count2(NONE, NONE).
- B to move, t2 = PAWN, t1 ≠ PAWN:
  `moverGroup1(flip, NONE; bk, w2, wk)` · 61 + `exclude(w1, [wk, bk, w2])`.
  Index range: count1(NONE) · 61.
- B to move, no pawns, t1 = t2: sort `w1` < `w2`;
  `kingPair462(bk, wk)` · 1891 + `pairIndex(exclude(w1, [wk, bk]), exclude(w2, [wk, bk]))`.
  Index range: 462 · 1891 = 873642.
- B to move, no pawns, t1 > t2:
  `kingPair462(bk, wk)` · 3782 + `exclude(w1, [wk, bk])` · 61 + `exclude(w2, [wk, bk, w1])`.
  Index range: 462 · 3782 = 1747284.

All values of these classes fit into 32 bits.

**Index range and table length.** The index range is the number of indices the formula can
produce. The table file stores the entries for the indices 0 ... L − 1, where L is the table
length (`entries_wtm` / `entries_btm` of `tables.csv`, 2.7). For several tables L is smaller than the index range
(for example KRK, W to move: range 27036, length 27030), because the highest indices belong only to
positions that cannot occur. Every legal position (the side not to move not in check, also not
from a distance) has an index below L; see 4.11.6.

### 4.10 Preconditions

The index is defined only for positions that can occur in the table:

- exactly the material of the table, every piece on its own square, pawns on Rank::R2 ... Rank::R7,
- the kings not adjacent,
- the side not to move not in check. A piece of the side to move that attacks the other king by
  contact has no square number; a distant attack still gets an index, but that index can be at or beyond
  the table length (4.11.6); such positions are illegal and must not be probed,
- an en passant square only if the pawn that made the double step stands directly beyond it (W to
  move: on `ep` − 8 after normalisation, B to move: on `ep` + 8), `ep` and the square the pawn came
  from are empty, and a pawn of the side to move stands beside the double-stepped pawn. A position
  with an en passant square uses the en passant formula; the same position without the en passant
  right uses the normal formula.

For any other input the formulas produce some number, possibly outside the index range; it must
not be used.


### 4.11 The classes with five and six pieces

This section gives the index of every table with five or six pieces, in the terms of 4.1 – 4.10:
the names `wk, bk, w1, w2, w3, b1, b2, ep`, the piece types `t1 ≥ t2 ≥ t3` (W side) and
`u1 ≥ u2` (B side), normalised squares (4.2), the groups `moverGroupN` (4.5), `exclude` (4.6),
`pairIndex` and `tripleIndex` (4.7) and the en passant numbers (4.8). The preconditions of 4.10
apply.

#### 4.11.1 Classes

| class | W side | B side | pieces | example |
| --- | --- | --- | --- | --- |
| T32 | K + 2 | K + 1 | 5 | kbnkp |
| T41 | K + 3 | K | 5 | kqrbk |
| T33 | K + 2 | K + 2 | 6 | kbpknp |
| T42 | K + 3 | K + 1 | 6 | krbnkq |

No other split exists: no side has more than three pieces besides its king, so there is no
6-piece table with four pieces against a bare king.

Abbreviations in the tables:

- `count1(t)`, `count2(t, t')`, `count3(t, t', t'')`: `moverGroupCountN` of these types with the
  king pair numbering of the material (4.5).
- `pairIndex(e1, e2)` and `tripleIndex(e1, e2, e3)` always take the numbers of pieces that were
  sorted first; each row says which pieces are sorted. "sort `w1` < `w2`" means: exchange the two
  squares if `w1` > `w2`.
- Lists are written `[ ... ]` as in 4.6.

The rows of a table are tested from top to bottom; the first row whose condition holds gives the
index. "ep" in a condition means that an en passant square is given, "no ep" that none is given.
The index range of an en passant row starts right after the index range of the normal row above it:
its first term is exactly that range.

#### 4.11.2 T32: K + 2 against K + 1

Material has pawns iff `t2` = PAWN or `u1` = PAWN.

W to move. `G` = `moverGroup2(no flip, t1, t2; wk, w1, w2, bk)`.

| # | condition | index | index range |
| --- | --- | --- | --- |
| W1 | `t1` = `t2` = `u1` = PAWN, no ep | `G` · 46 + `exclude(b1, [w1, w2])` − 8 | count2(PAWN, PAWN) · 46 |
| W2 | same, ep | count2(PAWN, PAWN) · 46 + `kingPair1806(wk, bk)` · 616 + `epCapture21W(w1, w2, b1, ep)` | 1806 · 616 |
| W3 | `t2` = `u1` = PAWN, `t1` ≠ PAWN, no ep | `G` · 47 + `exclude(b1, [w2])` − 8 | count2(t1, PAWN) · 47 |
| W4 | same, ep | count2(t1, PAWN) · 47 + `moverGroup1(no flip, t1; wk, w1, bk)` · 14 + `epCapture11W(w2, b1, ep)` | count1(t1) · 14 |
| W5 | `u1` = PAWN, `t2` ≠ PAWN | `G` · 48 + (b1 − 8) | count2(t1, t2) · 48 |
| W6 | `u1` ≠ PAWN (with or without W pawns) | `G` · 60 + `exclude(b1, [wk, bk, w1, w2])` | count2(t1, t2) · 60 |

B to move.

| # | condition | index | index range |
| --- | --- | --- | --- |
| B1 | `t1` = `t2` = `u1` = PAWN, no ep | sort `w1` < `w2`; `moverGroup1(flip, PAWN; bk, b1, wk)` · 1081 + `pairIndex(exclude(w1, [b1]) − 8, exclude(w2, [b1]) − 8)` | count1(PAWN) · 1081 |
| B2 | same, ep | sort `w1` < `w2`; count1(PAWN) · 1081 + `kingPair1806(bk, wk)` · 616 + `epCapture21B(w1, w2, b1, ep)` | 1806 · 616 |
| B3 | `t2` = `u1` = PAWN, `t1` ≠ PAWN, no ep | `moverGroup1(flip, PAWN; bk, b1, wk)` · 2820 + `exclude(w1, [wk, bk, w2, b1])` · 47 + `exclude(w2, [b1])` − 8 | count1(PAWN) · 2820 |
| B4 | same, ep | count1(PAWN) · 2820 + `kingPair1806(bk, wk)` · 812 + `exclude(w1, [wk, bk, w2, b1, ep, ep − 8])` · 14 + `epCapture11B(w2, b1, ep)` | 1806 · 812 |
| B5 | `u1` = PAWN, `t2` ≠ PAWN, `t1` = `t2` | sort `w1` < `w2`; `moverGroup1(flip, PAWN; bk, b1, wk)` · 1830 + `pairIndex(exclude(w1, [wk, bk, b1]), exclude(w2, [wk, bk, b1]))` | count1(PAWN) · 1830 |
| B6 | `u1` = PAWN, `t2` ≠ PAWN, `t1` > `t2` | `moverGroup1(flip, PAWN; bk, b1, wk)` · 3660 + `exclude(w1, [wk, bk, b1])` · 60 + `exclude(w2, [wk, bk, w1, b1])` | count1(PAWN) · 3660 |
| B7 | `u1` ≠ PAWN, `t1` = `t2` = PAWN | sort `w1` < `w2`; `moverGroup1(flip, u1; bk, b1, wk)` · 1128 + `pairIndex(w1 − 8, w2 − 8)` | count1(u1) · 1128 |
| B8 | `u1` ≠ PAWN, `t2` = PAWN, `t1` ≠ PAWN | `moverGroup1(flip, u1; bk, b1, wk)` · 2880 + `exclude(w1, [wk, bk, w2, b1])` · 48 + (w2 − 8) | count1(u1) · 2880 |
| B9 | no pawns, `t1` = `t2` | sort `w1` < `w2`; `moverGroup1(no flip, u1; bk, b1, wk)` · 1830 + `pairIndex(exclude(w1, [wk, bk, b1]), exclude(w2, [wk, bk, b1]))` | count1(u1) · 1830 |
| B10 | no pawns, `t1` > `t2` | `moverGroup1(no flip, u1; bk, b1, wk)` · 3660 + `exclude(w1, [wk, bk, b1])` · 60 + `exclude(w2, [wk, bk, w1, b1])` | count1(u1) · 3660 |

The index range of a table is the sum over the rows that apply to its material, e.g. kppkp, W to
move: count2(PAWN, PAWN) · 46 + 1806 · 616.

#### 4.11.3 T41: K + 3 against K

Material has pawns iff `t3` = PAWN.

W to move: `moverGroup3(no flip, t1, t2, t3; wk, w1, w2, w3, bk)`. Index range count3(t1, t2, t3).

B to move. The B side has no piece besides its king, so with pawns the W pawns form the group (type
NONE, 4.4), and without pawns the plain king pair is used.

| # | condition | index | index range |
| --- | --- | --- | --- |
| B1 | `t1` = PAWN (three W pawns) | `moverGroup3(flip, NONE, NONE, NONE; bk, w1, w2, w3, wk)` | count3(NONE, NONE, NONE) |
| B2 | `t2` = PAWN, `t1` ≠ PAWN | `moverGroup2(flip, NONE, NONE; bk, w2, w3, wk)` · 60 + `exclude(w1, [wk, bk, w2, w3])` | count2(NONE, NONE) · 60 |
| B3 | `t3` = PAWN, `t2` ≠ PAWN, `t1` = `t2` | sort `w1` < `w2`; `moverGroup1(flip, NONE; bk, w3, wk)` · 1830 + `pairIndex(exclude(w1, [wk, bk, w3]), exclude(w2, [wk, bk, w3]))` | count1(NONE) · 1830 |
| B4 | `t3` = PAWN, `t2` ≠ PAWN, `t1` > `t2` | `moverGroup1(flip, NONE; bk, w3, wk)` · 3660 + `exclude(w1, [wk, bk, w3])` · 60 + `exclude(w2, [wk, bk, w1, w3])` | count1(NONE) · 3660 |
| B5 | no pawns, `t1` = `t2` = `t3` | sort `w1` < `w2` < `w3`; `kingPair462(bk, wk)` · 37820 + `tripleIndex(exclude(w1, [wk, bk]), exclude(w2, [wk, bk]), exclude(w3, [wk, bk]))` | 462 · 37820 |
| B6 | no pawns, `t1` = `t2` > `t3` | sort `w1` < `w2`; `kingPair462(bk, wk)` · 113460 + `pairIndex(exclude(w1, [wk, bk, w3]), exclude(w2, [wk, bk, w3]))` · 62 + `exclude(w3, [wk, bk])` | 462 · 113460 |
| B7 | no pawns, `t1` > `t2` = `t3` | sort `w2` < `w3`; `kingPair462(bk, wk)` · 113460 + `exclude(w1, [wk, bk])` · 1830 + `pairIndex(exclude(w2, [wk, bk, w1]), exclude(w3, [wk, bk, w1]))` | 462 · 113460 |
| B8 | no pawns, `t1` > `t2` > `t3` | `kingPair462(bk, wk)` · 226920 + `exclude(w1, [wk, bk])` · 3660 + `exclude(w2, [wk, bk, w1])` · 60 + `exclude(w3, [wk, bk, w1, w2])` | 462 · 226920 |

#### 4.11.4 T33: K + 2 against K + 2

Material has pawns iff `t2` = PAWN or `u2` = PAWN.

W to move. `G` = `moverGroup2(no flip, t1, t2; wk, w1, w2, bk)`.

| # | condition | index | index range |
| --- | --- | --- | --- |
| W1 | all four pieces PAWN, no ep | sort `b1` < `b2`; `G` · 1035 + `pairIndex(exclude(b1, [w1, w2]) − 8, exclude(b2, [w1, w2]) − 8)` | count2(PAWN, PAWN) · 1035 |
| W2 | same, ep | count2(PAWN, PAWN) · 1035 + `kingPair1806(wk, bk)` · 26488 + `epCapture22W(w1, w2, b1, b2, ep)` | 1806 · 26488 |
| W3 | `t2` = `u1` = `u2` = PAWN, `t1` ≠ PAWN, no ep | sort `b1` < `b2`; `G` · 1081 + `pairIndex(exclude(b1, [w2]) − 8, exclude(b2, [w2]) − 8)` | count2(t1, PAWN) · 1081 |
| W4 | same, ep | count2(t1, PAWN) · 1081 + `moverGroup1(no flip, t1; wk, w1, bk)` · 616 + `epCapture12W(w2, b1, b2, ep)` | count1(t1) · 616 |
| W5 | `t2` = `u2` = PAWN, `t1` ≠ PAWN, `u1` ≠ PAWN, no ep | `G` · 2773 + (`exclude(b2, [w2])` − 8) · 59 + `exclude(b1, [wk, bk, w1, w2, b2])` | count2(t1, PAWN) · 2773 |
| W6 | same, ep | count2(t1, PAWN) · 2773 + `moverGroup1(no flip, t1; wk, w1, bk)` · 798 + `exclude(b1, [wk, bk, w1, w2, b2, ep, ep + 8])` · 14 + `epCapture11W(w2, b2, ep)` | count1(t1) · 798 |
| W7 | `t2` = PAWN, no B pawn, `u1` = `u2` | sort `b1` < `b2`; `G` · 1770 + `pairIndex(exclude(b1, [wk, bk, w1, w2]), exclude(b2, [wk, bk, w1, w2]))` | count2(t1, PAWN) · 1770 |
| W8 | `t2` = PAWN, no B pawn, `u1` > `u2` | `G` · 3540 + `exclude(b2, [wk, bk, w1, w2])` · 59 + `exclude(b1, [wk, bk, w1, w2, b2])` | count2(t1, PAWN) · 3540 |
| W9 | no W pawn, `u1` = `u2` = PAWN | sort `b1` < `b2`; `G` · 1128 + `pairIndex(b1 − 8, b2 − 8)` | count2(t1, t2) · 1128 |
| W10 | no W pawn, `u2` = PAWN, `u1` ≠ PAWN | `G` · 2832 + (b2 − 8) · 59 + `exclude(b1, [wk, bk, w1, w2, b2])` | count2(t1, t2) · 2832 |
| W11 | no pawns, `u1` = `u2` | sort `b1` < `b2`; `G` · 1770 + `pairIndex(exclude(b1, [wk, bk, w1, w2]), exclude(b2, [wk, bk, w1, w2]))` | count2(t1, t2) · 1770 |
| W12 | no pawns, `u1` > `u2` | `G` · 3540 + `exclude(b1, [wk, bk, w1, w2])` · 59 + `exclude(b2, [wk, bk, w1, w2, b1])` | count2(t1, t2) · 3540 |

In W5, W8 and W10 the less valuable B piece `b2` is the more significant number and `b1` is
numbered after it; in W12 (no pawns) it is the other way round.

B to move, except for the symmetric tables with pawns (below). `H` =
`moverGroup2(flip, u1, u2; bk, b1, b2, wk)` with pawns, `moverGroup2(no flip, u1, u2; bk, b1, b2, wk)`
without.

| # | condition | index | index range |
| --- | --- | --- | --- |
| B1 | `t2` = `u1` = `u2` = PAWN, `t1` ≠ PAWN, no ep | `H` · 2714 + (`exclude(w2, [b1, b2])` − 8) · 59 + `exclude(w1, [wk, bk, w2, b1, b2])` | count2(PAWN, PAWN) · 2714 |
| B2 | same, ep | count2(PAWN, PAWN) · 2714 + `kingPair1806(bk, wk)` · 35112 + `exclude(w1, [wk, bk, w2, b1, b2, ep, ep − 8])` · 616 + `epCapture12B(w2, b1, b2, ep)` | 1806 · 35112 |
| B3 | `t2` = `u2` = PAWN, `t1` ≠ PAWN, `u1` ≠ PAWN, no ep | `H` · 2773 + (`exclude(w2, [b2])` − 8) · 59 + `exclude(w1, [wk, bk, w2, b1, b2])` | count2(u1, PAWN) · 2773 |
| B4 | same, ep | count2(u1, PAWN) · 2773 + `moverGroup1(flip, u1; bk, b1, wk)` · 798 + `exclude(w1, [wk, bk, w2, b1, b2, ep, ep − 8])` · 14 + `epCapture11B(w2, b2, ep)` | count1(u1) · 798 |
| B5 | `t2` = PAWN, `t1` ≠ PAWN, no B pawn | `H` · 2832 + (w2 − 8) · 59 + `exclude(w1, [wk, bk, w2, b1, b2])` | count2(u1, u2) · 2832 |
| B6 | no W pawn, B pawns, `t1` = `t2` | sort `w1` < `w2`; `H` · 1770 + `pairIndex(exclude(w1, [wk, bk, b1, b2]), exclude(w2, [wk, bk, b1, b2]))` | count2(u1, u2) · 1770 |
| B7 | no W pawn, B pawns, `t1` > `t2` | `H` · 3540 + `exclude(w2, [wk, bk, b1, b2])` · 59 + `exclude(w1, [wk, bk, w2, b1, b2])` | count2(u1, u2) · 3540 |
| B8 | no pawns, `t1` = `t2` | as B6 | count2(u1, u2) · 1770 |
| B9 | no pawns, `t1` > `t2` | `H` · 3540 + `exclude(w1, [wk, bk, b1, b2])` · 59 + `exclude(w2, [wk, bk, b1, b2, w1])` | count2(u1, u2) · 3540 |

Again `w2` is the more significant number when there are B pawns (B7), `w1` when there are no
pawns (B9).

**Symmetric tables with pawns** (kppkpp, knpknp, kbpkbp, krpkrp, kqpkqp), B to move: the index is
the W-to-move index of the same position with the two sides exchanged: `wk` ↔ `bk`, `w1` ↔ `b1`,
`w2` ↔ `b2`, the table side to move becomes W, `invert` is negated, `ep` is passed unchanged. The
normalisation (4.2) and the rows W1 ... W12 are then applied to this exchanged input. The index
range is the same as for W to move. (Symmetric tables are never probed with `invert` = true, so in
practice the exchanged input has `invert` = true, which ranks-mirrors it in 4.2.) The symmetric
tables without pawns (knnknn, kbbkbb, krrkrr, kqqkqq, kbnkbn, krnkrn, krbkrb, kqnkqn, kqbkqb,
kqrkqr) use the B-to-move rows above.

Two B-to-move cases exist only for kppkpp (all four pieces PAWN, without and with en passant). As
kppkpp takes the exchanged W-to-move index, they are never used and not described.

#### 4.11.5 T42: K + 3 against K + 1

Material has pawns iff `t3` = PAWN or `u1` = PAWN.

W to move. `G` = `moverGroup3(no flip, t1, t2, t3; wk, w1, w2, w3, bk)`.

| # | condition | index | index range |
| --- | --- | --- | --- |
| W1 | `u1` = PAWN, `t1` = PAWN (four pawns), no ep | `G` · 45 + `exclude(b1, [w1, w2, w3])` − 8 | count3(PAWN, PAWN, PAWN) · 45 |
| W2 | same, ep | count3(PAWN, PAWN, PAWN) · 45 + `kingPair1806(wk, bk)` · 13244 + `epCapture31W(w1, w2, w3, b1, ep)` | 1806 · 13244 |
| W3 | `u1` = `t2` = PAWN, `t1` ≠ PAWN, no ep | `G` · 46 + `exclude(b1, [w2, w3])` − 8 | count3(t1, PAWN, PAWN) · 46 |
| W4 | same, ep | count3(t1, PAWN, PAWN) · 46 + `moverGroup1(no flip, t1; wk, w1, bk)` · 616 + `epCapture21W(w2, w3, b1, ep)` | count1(t1) · 616 |
| W5 | `u1` = `t3` = PAWN, `t2` ≠ PAWN, no ep | `G` · 47 + `exclude(b1, [w3])` − 8 | count3(t1, t2, PAWN) · 47 |
| W6 | same, ep | count3(t1, t2, PAWN) · 47 + `moverGroup2(no flip, t1, t2; wk, w1, w2, bk)` · 14 + `epCapture11W(w3, b1, ep)` | count2(t1, t2) · 14 |
| W7 | `u1` = PAWN, no W pawn | `G` · 48 + (b1 − 8) | count3(t1, t2, t3) · 48 |
| W8 | `u1` ≠ PAWN (with or without W pawns) | `G` · 59 + `exclude(b1, [wk, bk, w1, w2, w3])` | count3(t1, t2, t3) · 59 |

B to move with a B pawn (`u1` = PAWN). `g` = `moverGroup1(flip, PAWN; bk, b1, wk)`, `c` =
count1(PAWN).

| # | condition | index | index range |
| --- | --- | --- | --- |
| B1 | `t1` = PAWN (three W pawns), no ep | sort `w1` < `w2` < `w3`; `g` · 16215 + `tripleIndex(exclude(w1, [b1]) − 8, exclude(w2, [b1]) − 8, exclude(w3, [b1]) − 8)` | `c` · 16215 |
| B2 | same, ep | `c` · 16215 + `kingPair1806(bk, wk)` · 13244 + `epCapture31B(w1, w2, w3, b1, ep)` | 1806 · 13244 |
| B3 | `t2` = PAWN, `t1` ≠ PAWN, no ep | sort `w2` < `w3`; `g` · 63779 + `exclude(w1, [wk, bk, w2, w3, b1])` · 1081 + `pairIndex(exclude(w2, [b1]) − 8, exclude(w3, [b1]) − 8)` | `c` · 63779 |
| B4 | same, ep | sort `w2` < `w3`; `c` · 63779 + `kingPair1806(bk, wk)` · 35112 + `exclude(w1, [wk, bk, w2, w3, b1, ep, ep − 8])` · 616 + `epCapture21B(w2, w3, b1, ep)` | 1806 · 35112 |
| B5 | `t3` = PAWN, `t2` ≠ PAWN, `t1` = `t2`, no ep | sort `w1` < `w2`; `g` · 83190 + `pairIndex(exclude(w1, [wk, bk, w3, b1]), exclude(w2, [wk, bk, w3, b1]))` · 47 + `exclude(w3, [b1])` − 8 | `c` · 83190 |
| B6 | same, ep | sort `w1` < `w2`; with `L` = `[wk, bk, w3, b1, ep, ep − 8]`: `c` · 83190 + `kingPair1806(bk, wk)` · 23142 + `pairIndex(exclude(w1, L), exclude(w2, L))` · 14 + `epCapture11B(w3, b1, ep)` | 1806 · 23142 |
| B7 | `t3` = PAWN, `t2` ≠ PAWN, `t1` > `t2`, no ep | `g` · 166380 + `exclude(w1, [wk, bk, w3, b1])` · 2773 + `exclude(w2, [wk, bk, w1, w3, b1])` · 47 + `exclude(w3, [b1])` − 8 | `c` · 166380 |
| B8 | same, ep | `c` · 166380 + `kingPair1806(bk, wk)` · 46284 + `exclude(w1, [wk, bk, w3, b1, ep, ep − 8])` · 798 + `exclude(w2, [wk, bk, w1, w3, b1, ep, ep − 8])` · 14 + `epCapture11B(w3, b1, ep)` | 1806 · 46284 |
| B9 | no W pawn, `t1` = `t2` = `t3` | sort `w1` < `w2` < `w3`; `g` · 35990 + `tripleIndex(exclude(w1, [wk, bk, b1]), exclude(w2, [wk, bk, b1]), exclude(w3, [wk, bk, b1]))` | `c` · 35990 |
| B10 | no W pawn, `t1` = `t2` > `t3` | sort `w1` < `w2`; `g` · 107970 + `pairIndex(exclude(w1, [wk, bk, b1]), exclude(w2, [wk, bk, b1]))` · 59 + `exclude(w3, [wk, bk, w1, w2, b1])` | `c` · 107970 |
| B11 | no W pawn, `t1` > `t2` = `t3` | sort `w2` < `w3`; `g` · 107970 + `exclude(w1, [wk, bk, b1])` · 1770 + `pairIndex(exclude(w2, [wk, bk, w1, b1]), exclude(w3, [wk, bk, w1, b1]))` | `c` · 107970 |
| B12 | no W pawn, `t1` > `t2` > `t3` | `g` · 215940 + `exclude(w1, [wk, bk, b1])` · 3540 + `exclude(w2, [wk, bk, w1, b1])` · 59 + `exclude(w3, [wk, bk, w1, w2, b1])` | `c` · 215940 |

B to move without a B pawn (`u1` ≠ PAWN). `g` = `moverGroup1(flip, u1; bk, b1, wk)` with pawns,
`moverGroup1(no flip, u1; bk, b1, wk)` without, `c` = count1(u1).

| # | condition | index | index range |
| --- | --- | --- | --- |
| B13 | `t1` = PAWN (three W pawns) | sort `w1` < `w2` < `w3`; `g` · 17296 + `tripleIndex(w1 − 8, w2 − 8, w3 − 8)` | `c` · 17296 |
| B14 | `t2` = PAWN, `t1` ≠ PAWN | sort `w2` < `w3`; `g` · 66552 + `exclude(w1, [wk, bk, w2, w3, b1])` · 1128 + `pairIndex(w2 − 8, w3 − 8)` | `c` · 66552 |
| B15 | `t3` = PAWN, `t2` ≠ PAWN, `t1` = `t2` | sort `w1` < `w2`; `g` · 84960 + `pairIndex(exclude(w1, [wk, bk, w3, b1]), exclude(w2, [wk, bk, w3, b1]))` · 48 + (w3 − 8) | `c` · 84960 |
| B16 | `t3` = PAWN, `t2` ≠ PAWN, `t1` > `t2` | `g` · 169920 + `exclude(w1, [wk, bk, w3, b1])` · 2832 + `exclude(w2, [wk, bk, w1, w3, b1])` · 48 + (w3 − 8) | `c` · 169920 |
| B17 | no pawns, `t1` = `t2` = `t3` | as B9 | `c` · 35990 |
| B18 | no pawns, `t1` = `t2` > `t3` | sort `w1` < `w2`; `g` · 107970 + `pairIndex(exclude(w1, [wk, bk, w3, b1]), exclude(w2, [wk, bk, w3, b1]))` · 61 + `exclude(w3, [wk, bk, b1])` | `c` · 107970 |
| B19 | no pawns, `t1` > `t2` = `t3` | as B11 | `c` · 107970 |
| B20 | no pawns, `t1` > `t2` > `t3` | as B12 | `c` · 215940 |

B18 is not B10: without pawns the single piece `w3` is excluded from the pair's squares and numbered
last over 61 squares; with a B pawn the pair is numbered without `w3`, and `w3` comes last over 59
squares.

#### 4.11.6 Sorting, arithmetic, index range

**Sorting.** Every row that involves two or three pieces of the same type and side sorts them,
either explicitly as stated or inside the helper it calls (`moverGroupN`, `epCapture21W`,
`epCapture12B`, `epCapture22W`, `epCapture31W`, `epCapture31B`; 4.5, 4.8). The only helper that
needs sorted input, `epCapture21B`, is called in T32 B2 and T42 B4 after an explicit sort. No
index depends on the order in which identical pieces are supplied.

**Arithmetic.** Compute every formula in unsigned 64 bit; all terms are non-negative (the
subtractions of 8 never go below zero for a position that satisfies 4.10). The original computes
several partial sums and products in 32 bit (for example the whole index of T41 B5 ... B8, T33 W11 and B8,
T42 B1, B9, B13, B17 ... B19, and `G` · 45 of T42 W1). Each such partial value is at most the final
index, and in T33 W12, T33 B9 and T42 B20 the original adds a partial value of at most half the
final index twice. Every table that uses a fully 32-bit row has an index range below 2^32, and the
tables with a larger range (up to about 1.8 · 10^10) use only rows whose 32-bit parts stay far
below 2^32 or the halved form. Exact 64-bit arithmetic therefore gives the original indices for
every existing table.

**Index range and table length.** For every table the sum of the index ranges of its rows is at
least the table length; for some tables it is larger (as in 4.9). For a legal position (the side
not to move not in check at all) the index is always below the table length. A position in which
the side not to move is in check from a distance gets an index (4.10), but that index can be equal
to or larger than the table length, e.g. kqqqk or krrrk W to move, kqqkp W to move, krrkpp W to
move. Such positions are illegal and must not be probed; an index that is not below the table
length must not be read.


## 5 Entry values

Each index (section 4) selects one entry of the file's entry array. This section says how wide an
entry is and what it means. All results are from the point of view of the **side to move in table
orientation**, which is the side to move of the original position as well (2.3).

### 5.1 Entry width

The width is a fixed property of the table: column `entry_bits` of `tables.csv`.

- **8 bit** (one byte per entry): all three-, four- and five-piece tables and most six-piece
  tables.
- **16 bit** (two bytes per entry): 64 six-piece tables whose distances do not fit into 8 bits,
  for example `kppkpp`, `krnknn`, `kpppkp`, `kqnpkq`. The width cannot be derived from a file;
  it has to come from the table list.

Entry `i` of a table starts at byte `i` (8 bit) or byte `2 · i` (16 bit) of the entry array. A
16-bit entry is stored **little endian** and is a signed two's complement number: low byte at
`2 · i`, high byte at `2 · i + 1`, value = high · 256 + low with the high byte taken as signed.

### 5.2 Values of 16-bit entries

Let `v` be the signed 16-bit value.

| `v` | meaning |
| --- | --- |
| 0 | draw |
| 32767 | **broken**: no legal position belongs to this index (or the position is not covered). The entry carries no information |
| 1 ... 32766 | win, the side to move mates after `2 · (32767 − v) − 1` plies |
| −32766 ... −1 | loss, the side to move is mated after `2 · (32766 + v)` plies |
| −32767 | loss after 65532 plies (special value of the scheme; not expected in real tables) |
| −32768 | win after 65533 plies (special value of the scheme; not expected in real tables) |

"Plies" counts every move up to and including the mating move:

- win: always odd. 1 = the side to move mates with its next move ("mate in 1").
- loss: always even. 0 = the side to move is checkmated now, 2 = it is mated after its next move
  and the opponent's reply.
- In moves as "mate in N" counts them: N = (plies + 1) / 2.

Stalemate and every other drawn position is 0.

### 5.3 Values of 8-bit entries

Let `s` be the entry as a signed byte (−128 ... 127).

| `s` | meaning |
| --- | --- |
| 0 | draw |
| 127 | broken, as above (exception in 5.4) |
| 1 ... 126 | win after `2 · (127 − s) − 1` plies (126 = mate in 1 move, 1 = mate in 126 moves) |
| −126 ... −1 | loss after `2 · (126 + s)` plies (−126 = checkmated now, −1 = mated in 125 moves) |
| −127 | loss after 252 plies (mated in 126 moves) |
| −128 | win after 253 plies (mate in 127 moves) |

The two values −127 and −128 extend the range by one move in each direction; they are not part of
the linear formulas.

Equivalently, an 8-bit value is converted into the 16-bit scale and then read with 5.2:

| `s` | 16-bit value |
| --- | --- |
| 0 | 0 |
| 127 | 32767 (broken) |
| 1 ... 126 | `s` + 32640 |
| −126 ... −1 | `s` − 32640 |
| −127 | −32640 |
| −128 | +32640 |

### 5.4 The one exception: seven entries of `kppkp`

Seven positions of `kppkp` with the table's black side to move are lost in 127 moves (254 plies),
one move more than the 8-bit range can express. The table stores them as 127 (broken). A reader
must replace the stored value by **loss after 254 plies** (16-bit value −32639) when it reads the
`kppkp.nbb` file at one of these indexes:

| index (decimal) | index (hex) |
| --- | --- |
| 56802428 | 0x0362BC7C |
| 56811076 | 0x0362DE44 |
| 56849992 | 0x03637648 |
| 56858640 | 0x03639810 |
| 59592489 | 0x038D4F29 |
| 67775659 | 0x040A2CAB |
| 71071628 | 0x043C778C |

The rule is keyed on table, file and index only: it applies to every position that maps to one of
these entries, whether it was colour swapped or not. No other table needs such a rule.

### 5.5 Examples

| table | entry width | stored | result |
| --- | --- | --- | --- |
| `kqk` btm: White Kb6 Qb7, Black Ka8 | 8 | −126 (0x82) | loss, 0 plies (checkmated) |
| `kqk` wtm: White Kb6 Qc7, Black Ka8 | 8 | 126 (0x7E) | win, 1 ply (mate in 1) |
| `kqk` btm: White Kb6 Qc6, Black Ka8 | 8 | −125 (0x83) | loss, 2 plies |
| `kqk` btm: White Kb6 Qc7, Black Ka8 (stalemate) | 8 | 0 | draw |
| any 8-bit table | 8 | 1 (0x01) | win, 251 plies (mate in 126) |
| any 8-bit table | 8 | −127 (0x81) | loss, 252 plies |
| any 8-bit table | 8 | −128 (0x80) | win, 253 plies |
| any 8-bit table | 8 | 127 (0x7F) | broken |
| `kppkp.nbb` at index 71071628 | 8 | 127 (0x7F) | loss, 254 plies (5.4) |
| any 16-bit table | 16 | bytes `FE 7F` = 32766 | win, 1 ply |
| any 16-bit table | 16 | bytes `00 FF` = −256 | loss, 2 · (32766 − 256) = 65020 plies — far beyond real tables, shown only for the byte order |
| any 16-bit table | 16 | bytes `02 80` = −32766 | loss, 0 plies (checkmated) |
| any 16-bit table | 16 | bytes `FF 7F` = 32767 | broken |

### 5.6 What a value does not say

- **Castling.** Positions with castling rights are not in the tables.
- **The 50 move rule** is ignored: a win can take more than 50 moves without a capture or pawn
  move.
- **Broken** means only that the entry holds no value. A reader treats it as "not found".


## 6 Reference data

The directory `reference/` holds data produced by a reader that was verified against the
tables (retrograde consistency over all 3-4-5 tables and the available 6-piece tables). An
implementation of this document can be checked against it bit for bit, part by part:
decompression without the index, the index without any table file, and the values on top of both.

All files are plain text, `;` separated, with one header line. Hexadecimal values are lower case
without `0x`. Data generated on 2026-12-03 from the directory `Nalimov/tb` (subdirectories `3-4-5`
complete, `6` with kbbkbp, kbnknn, knnknn, knnnkr, kppkpp, kpppkp, kqqqkp).

| file | rows | content |
| --- | --- | --- |
| `tables.csv` | 440 | every table the format defines, with sizes and the files present (more columns than the appendix `tables.csv` of section 2) |
| `files.csv` | 309 | every `.emd` file: size, block layout |
| `file-hashes.csv` | 309 | every `.emd` file: hash of the complete decoded content, sample bytes |
| `blocks.csv` | 78,192 | hash of single decoded blocks |
| `positions.csv` | 339,764 | positions with table, index, stored entry and result |
| `special.csv` | 14 | positions at the seven kppkp entries that need an override |

### 6.1 Hash

`fnv1a64` is 64-bit FNV-1a: start with h = 0xcbf29ce484222325; for every byte in order:
h = h XOR byte, then h = h × 0x100000001b3 modulo 2^64. Written as 16 hex digits.

### 6.2 tables.csv

| column | meaning |
| --- | --- |
| `table` | table name, e.g. `kqkr`: white has the pieces between the two `k`, black the rest |
| `class` | `T` + number of white pieces + number of black pieces, kings included (kqkr = T22, kqrk = T31, kppkp = T32) |
| `symmetric` | 1: only the white-to-move file is read, also for black to move. Some symmetric tables come with a `.nbb` file as well (kbkb, krkr ...), it is never read |
| `entry_bytes` | 1 or 2 bytes per entry |
| `split` | 1: the table is stored in several files `name.0.nbw.emd`, `name.1.nbw.emd`, ... |
| `entries_wtm`, `entries_btm` | number of entries (index range 0 ... entries − 1) of the white-to-move and black-to-move file |
| `files_wtm`, `files_btm` | the files present, in order, `-` if none |
| `blocks_wtm`, `blocks_btm` | number of blocks of each of these files |

For every present file the decoded size equals entries × entry_bytes (summed over the parts of a
split table).

### 6.3 files.csv and file-hashes.csv

`files.csv`: `file` name, `file_size` in bytes, `blocks`, `block_size` (decoded bytes of every
block but the last), `last_block_size`, `decoded_size` = (blocks − 1) × block_size + last_block_size.

`file-hashes.csv`: `file`, `blocks`, `decoded_size`, `fnv1a64_of_decoded_file` (all decoded blocks
of the file concatenated in block order), `first_32_bytes_of_block_0_hex`,
`first_32_bytes_of_last_block_hex`. Every block of every file was decoded and its checksum
verified when the data was produced; none failed.

### 6.4 blocks.csv

`file`, `block` (0-based), `decoded_length`, `fnv1a64` of the decoded block.

All blocks of the 3- and 4-piece files are listed. For the 5- and 6-piece files only blocks 0, 1,
the last two and about 250 further blocks per file are listed; the whole file is covered by
`file-hashes.csv`. A wrong whole-file hash is located with these rows.

### 6.5 positions.csv

| column | meaning |
| --- | --- |
| `fen` | the position. Castling field always `-`; the en passant field as in FEN |
| `table` | name of the table that holds the position |
| `class` | class of that table, see 6.2 |
| `file` | the side file read: `table.nbw` or `table.nbb` (for a split table the part follows from the index) |
| `swapped` | `yes`: the colours of the position had to be swapped to match the table (white of the table is black of the position) |
| `case` | how the position was built, see below |
| `index` | the index into the side file, decimal. For 2-byte tables the entry starts at byte 2 × index |
| `stored` | the stored entry in hex, bytes in file order (2 bytes for 2-byte tables); `-` if the file is not present |
| `value` | the entry on the common signed 16-bit value scale, `-` without file |
| `result` | `W n`: the side to move mates in n plies (odd), `L n`: the side to move is mated after n plies (even, `L 0` = checkmated), `D 0`: draw, `illegal`: the entry marks the position as broken; `-` without file |

`result` follows from `value` v: v = 0 → `D 0`; v = 32767 → `illegal`; v = −32767 → `L 65532`;
v = −32768 → `W 65533`; other v > 0 → `W` 2·(32767 − v) − 1; other v < 0 → `L` 2·(32766 + v).

Every position is legal as far as the tables require: kings not adjacent, pawns on ranks 2 to 7,
the side not to move is not in check. The side to move may be in check.

Each table appears with white and with black to move and, unless its two sides have the same
material, also with the colours swapped. Tables or sides without a file still have rows (with
`stored`, `value` and `result` = `-`), so the index can be checked for every table class, every
material and both sides to move. Rows per class: T21 9,200; T22 23,240; T31 28,240; T32 143,600;
T41 67,600; T33 27,676; T42 40,208. 284,360 rows have a value, 3,480 of them from a 2-byte table
(kppkpp).

`case`:

| case | positions |
| --- | --- |
| `random` | random placement |
| `diag` | no pawns; kings, often also the first other piece, on the A1–H8 diagonal |
| `sympair` | two identical pieces (not pawns) on squares that mirror each other at the A1–H8 diagonal; without pawns the kings are mostly on the diagonal |
| `pawnrank` | pawns mostly on rank 2 or rank 7 |
| `ep` | the FEN has an en passant square, the pawn that just moved two squares stands in front of it, and at least one pawn of the side to move stands beside that pawn and can capture (pins are not considered). 1 or 2 capturing pawns, a- and h-file included, both colours to move: 2,800 rows with a value, 3,840 in all |
| `ep-ignored` | the FEN has an en passant square and the pawn that moved stands in front of it, but no pawn of the side to move can capture. The index is the index of the same position without en passant square: the square has to be ignored. 768 rows |

Observation: kpkp has the same material on both sides but is not a symmetric table; every kpkp
row has `swapped` = `yes`.

### 6.6 special.csv

Same columns as `positions.csv`, `case` = `override`. kppkp with black to move has seven
indexes — 56802428, 56811076, 56849992, 56858640, 59592489, 67775659, 71071628 — whose stored
entry is 0x7f, the value that otherwise marks a broken position. For these indexes the correct
result is `L 254` (value −32639). The file lists two positions for each index.

### 6.7 Using the data

1. **Decompression**: decode every block of a file, compare the length and hash of the listed
   blocks with `blocks.csv` and the hash of the whole decoded file with `file-hashes.csv`.
   `files.csv` gives the block layout to expect from the file header.
2. **Index**: for every row of `positions.csv` compute from the FEN alone the table, `swapped`,
   the side file and the index. This needs no table file; the rows without value check the
   tables that are not present.
3. **Values**: read the entry at the index, compare `stored`, then convert and compare `result`.
   Finally check the rows of `special.csv`.
4. **Sizes**: `entries_wtm` and `entries_btm` of `tables.csv` are the sizes an implementation
   computes for each table.
