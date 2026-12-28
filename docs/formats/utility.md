# utility: text and fonts of the Wi-Fi settings

The `msg/` folder of the [Wi-Fi settings](fs_archive.md), each file [packed](lz.md): the text in seven languages
(`*.bmg`) and three fonts (`*.NFTR`, NitroSystem's format).

## .bmg: messages

```
0x00  char magic[8]    "MESGbmg1"
0x08  u32 size         the size of the file
0x0C  u32 blocks       2
0x10  u8 encoding      2: UTF-16
0x11  zeros to 0x20
INF1  {u32 kind, u32 size}, u16 count, u16 size of an entry (4), u16 group, u8 color, u8 reserved,
      then for each message a u32 offset into DAT1's text; zeros to a 32-byte boundary
DAT1  {u32 kind, u32 size}, then the texts: an empty one at offset 0, then each message's in order, each ending in a zero
      character; zeros to a 32-byte boundary
```

Decoded, the messages are a list of texts in id order (a message's id is its place in the list),
`\n` a line break:

```yaml
format: bmg
group: 0
color: 0
reserved: 0
messages:
  - "An example message\non two lines"  # 0
  - ""  # 1
```

The build writes the texts back to back and computes the offsets and sizes, so a message may grow or shrink.

## .NFTR: fonts

A NitroSystem font (`NNSG2dFont`, signature `RTFN`): the [NITRO file](nitro.md) header (version 1.0), then

```
FINF  u8 fontType, s8 linefeed, u16 alterCharIndex, {s8 left, u8 glyphWidth, s8 charWidth} defaultWidth,
      u8 encoding, u32 pGlyph, u32 pWidth, u32 pMap (each the offset of a block's data from the file's start)
CGLP  u8 cellWidth, u8 cellHeight, u16 cellSize, s8 baselinePos, u8 maxCharWidth, u8 bpp, u8 flags, then the
      glyphs, cellSize bytes each: cellWidth x cellHeight pixels row by row, bpp bits each, the first pixel in a
      byte's high bits
CWDH  u16 indexBegin, u16 indexEnd, u32 pNext (0), then {left, glyphWidth, charWidth} for each glyph
CMAP  one or more: u16 ccodeBegin, u16 ccodeEnd, u16 mappingMethod, u16 reserved, u32 pNext (the next map; 0 for
      the last), then the map: direct (0) the glyph of ccodeBegin (the codes after it take the glyphs after it);
      table (1) a u16 glyph for each code (0xFFFF: none); scan (2) u16 num, then {u16 code, u16 glyph} pairs
```

each block padded with zeros to a 4-byte boundary. Decoded, the glyphs are a picture (`glyphs.png`, 16 a row, the
pixel values as grays: 1 bit a pixel in the shipped fonts), the widths a `[left, glyph width, char width]` row for each
glyph, and the maps their codes:

```yaml
format: nftr
version: 256
font_type: 0
linefeed: 12
alter_char: 0
default_width: [0, 8, 8]
encoding: 1
cell: {width: 8, height: 12, baseline: 10, max_width: 8, bpp: 1, flags: 0}
glyphs: 3
picture: glyphs.png
widths:
  - [0, 6, 7]  # 0
  - [1, 5, 7]  # 1
  - [0, 8, 8]  # 2
maps:
  - {first: 65, last: 66, glyph: 0}
  - {first: 97, last: 99, glyphs: [0, null, 1]}
  - {first: 0, last: 65535, pairs: [[12354, 2]]}
```

The build lays the blocks out in that order and computes every size and pointer; a glyph added at the end of the
picture needs its row in `widths` and `glyphs` raised to match.
