# font: the letters

The letters of the game's text and the codes they go by, in `rom/font/`. `src/system/text/Font.cpp` loads them;
[text and fonts](../systems/text-and-fonts.md) tells how a line is drawn.

| File | What |
|---|---|
| `FontIndex.bin` | the wide letters, 16x16 pixels, 0x80 bytes each |
| `FontIndex2.bin` | the narrow letters, 8x16 pixels, 0x40 bytes each |
| `font2x2.bin` | a two-byte Shift-JIS code for each wide letter, in the same order |
| `font1x2.bin` | a one-byte code for each narrow letter |
| `FontIndex.bin_huff`, `FontIndex2.bin_huff` | the letters compressed; no code reads them |
| `*.NCLR`, `window.kncl` | the text colors: a [NITRO file](nitro.md) each, and a [palette without a header](nitro_2d.md#palettes) |

## Letters

A pixel is 4 bits, row by row, the left one of a byte in its low half. Decoded, the letters are one picture, 16 a row
in file order, in grays:

```yaml
format: font_glyphs
glyph_width: 16
glyph_height: 16
count: 1418
picture: FontIndex.png
```

Edit the picture in indexed mode, colors 0 to 15. It may be taller than the letters need.

## Codes

A code file is Shift-JIS text, decoded as rows of 16 characters. A character is drawn with the letter at its own place,
so the first code goes with letter 0. (The last code of `font2x2.bin`, a carriage return and line feed, counts as
one.)

```yaml
format: font_codes
rows:
  - "　、。，．・：；？！゛゜´｀¨＾"
```

## Compressed letters (.bin_huff)

An [XBB file](xbb.md) of type 3 with one letter per entry, each packed with the DS's own Huffman compression (GBATEK,
"BIOS Decompression Functions": a u32 header, the tree, then the bits in 32-bit words, top bit first). The decoded form
is the same picture, and each entry keeps its key and its tree. A letter that uses a color its tree lacks gets a new
tree.

```yaml
format: font_glyphs_huffman
glyph_width: 16
glyph_height: 16
count: 1418
picture: FontIndex.png
archive: {type: 3, hash_seed: 0, align: 4, tail: 0}
entries:
  - {key: 305419896, tree: "01c00102"}  # 0
```
