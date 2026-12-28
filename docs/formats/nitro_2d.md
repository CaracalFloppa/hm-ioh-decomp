# nitro_2d: pictures, palettes and sprites

What is inside the 2D [NITRO files](nitro.md), block by block, and the few 2D files that have no header. The structs
are NitroSystem's, in its headers `nnsys/g2d/fmt/`.

| To change | Edit |
|---|---|
| a picture | the PNG of its [characters](#characters), in indexed mode |
| its colors | the lines of its [palette](#palettes) |
| how a sprite is put together | its [cells](#cells) |
| how it moves | its [cell animation](#cell-animations) |
| a background | its characters, its palette and its [screen](#characters-and-screens-without-a-header) |

## Characters

The block `RAHC` of an NCBR or NCGR file (`NNSG2dCharacterData`).

```
0x00  u16 H, u16 W         height and width in 8x8 characters (0xFFFF: no size, a sprite's characters)
0x04  GXTexFmt pixelFmt    3: 16 colors (4 bits a pixel), 4: 256 colors (8 bits)
0x08  u32 mappingType      how the OBJ characters map into VRAM (GXOBJVRamModeChar): 0 for a picture with a size;
                           0x10, 0x100010, 0x200010: a character number counts 32, 64 or 128 bytes
0x0C  u32 characterFmt     bits 0-7: 0 characters (8x8 one after another), 1 a bitmap (rows of pixels);
                           bit 8: the characters go to VRAM as the animation runs
0x10  u32 szByte           the pixels' size
0x14  u32 offset           0x18
0x18  the pixels; a 4-bit pixel pair's left one in the low nibble
```

The pixels are an indexed PNG, `chars.png`, its palette grays with index 0 see-through (the colors are in the
NCLR beside it). Edit it in indexed mode (indexes 0..15 for 16 colors). A block with a size (873 of the game's 1,809)
is a picture of W x H characters, a bitmap's rows as they are, characters each in its place:

```yaml
format: nitro_char
height: 24
width: 32
bits: 4
mapping: 0
bitmap: true
vram_transfer: false
picture: chars.png
```

### Sprites

The other 936 blocks have no size: they hold the pixels of sprites, one after another, and the [cells](#cells) in the
NCER file beside the picture say how large each sprite is and where it starts. All of these are bitmaps: a sprite's
pixels are rows of its full width. The picture shows the sprites in their order, from left to right in rows of at most
256 pixels, and `sprites` lists their sizes. The comments say where in the picture each one is:

```yaml
format: nitro_char
height: 65535
width: 65535
bits: 4
mapping: 2097168
bitmap: true
vram_transfer: true
picture: chars.png
sprites:
  - "32x32"  # 0, 0
  - "16x8"  # 32, 0
```

Draw inside the sprites: a pixel outside them all belongs to none, and the build refuses it. The build needs only
this list, not the cells. To give a sprite another size, change it in both, and check the character numbers of the
sprites after it. Each sprite starts at a whole unit of `mapping` (32, 64 or 128 bytes), after 0xCC bytes if the one
before it ends inside a unit; the build adds them.

In the game's own files every sprite has one size, even if several cells use it. Where cells use the same pixels with
several sizes, or the NCER file is missing, the picture is instead the bytes cut into 8x8 characters, 32 a row, with
`characters` their count in place of `sprites`, and a sprite wider than 8 pixels looks scrambled in it.

## Palettes

The block `TTLP` of an NCLR file (`NNSG2dPaletteData`).

```
0x00  GXTexFmt fmt, BOOL bExtendedPlt, u32 szByte, u32 offset (0x10)
0x10  the colors, BGR555, to the block's end
```

A color is two bytes: bits 0-4 red, 5-9 green, 10-14 blue. Decoded it is `#rrggbb`, and the build takes it back
exactly; a color with bit 15 set stays a number. `bits` is fmt (4 or 8 bits),
`extended` is bExtendedPlt. `size` keeps szByte as it is: the
colors' size, but in the 26 files with a `PMCP` block it is 512 less that size.

A palette without a header is the colors alone: `rom/font/window.kncl`, the `.kncl` entries of the console archives,
the `.ncl` files and `move/banner.plt` of the [Wi-Fi settings](fs_archive.md).

```yaml
format: palette
colors:
  - "#ff00bd"  # 0
  - "#f7ce94"  # 1
```

## Characters and screens without a header

The console archives' `.kncg` files and the Wi-Fi settings' `.ncg` files (and their icon, `move/banner.char`) are 8x8
characters one after another, 4 bits a pixel. A `.knch` file is the same after 12 bytes (`KnchFile`: "KnCH", u32 the
size after the magic, u16 8, u16 the characters' size). They decode to `chars.png`, 32 characters a row:

```yaml
format: chars
bits: 4
characters: 1024
picture: chars.png
```

The `.knsc` and `.nsc` files are text backgrounds' screens (`GXScrFmtText`, u16 an entry: bits 0-9 the
character, 10 flipped left to right, 11 flipped upside down, 12-15 the palette). Each entry is `<character>/<palette>`,
then `h` and `v` for the flips, 32 entries a line:

```yaml
format: screen
rows:
  - "1/3 2/3 2/3 ... 2/3 1/3h"
```

## Streamed OBJ animations (.knce)

The console archives' `.knce` files (and the four entries of `rom/console/MiniMap1.bin`) are the game's own sprite
animations, played by `ObjStream` (sprite_engine.cpp; `KnceFile`): the magic "KnCE", then three banks, each
`ObjStreamBank` (u32 its size, for each entry a u16 offset from the bank's start, the entries back to back, zeros to a
4-byte boundary):

```
animations   ObjStreamAnim: u8 end_mode (ObjStreamEndMode), u8 restart_record, u16 count, then `count` records
             {u16 length, u16 id}: how long it shows, and the cell
cells        ObjCell: u16 count, then `count` OAM entries (three attribute halfwords; the position from the
             stream's point)
characters   empty in every file (size 4): the cells name characters already in VRAM
```

An animation is its end mode (`stop`, `restart`, `hold`, `hold_3`), restart record and records; a cell its OAM
list, the fields as a cell bank's ([Cells](#cells)):

```yaml
format: knce
animations:
  - {end_mode: restart, restart_record: 0, records: [{length: 8, id: 0}, {length: 8, id: 1}]}  # 0
cells:
  - [{x: -8, "y": -8, size: "16x16", char: 0, palette: 0}]  # 0
```

## The Wi-Fi settings' cells (.nce)

The `char/*Main.nce` files (`cellInfo.c`): a SELLINFO for each entry (u16 num, the OAM count; u16 attr; u32 the
offset of its OAM entries from the file's start), then the entries' OAM attributes (three halfwords each) back to
back in entry order, zeros to a 4-byte boundary. A cell is its `attr` and OAM list:

```yaml
format: utility_cells
cells:
  - attr: 4
    oams:
      - {x: 0, "y": 0, size: "64x32", char: 96, palette: 0}
```

## NITRO-CHARACTER's character file (NCCG)

The `tmp/*.ncg` entries of ten console archives are NITRO-CHARACTER's work files (no code reads them), a
[NITRO container](nitro.md) of four blocks:

```
CHAR  u32 width, u32 height (in characters), u32 color mode (0: 16 colors), then the characters
ATTR  u32 width, u32 height, then a byte for each character: the palette that NITRO-CHARACTER shows it with
LINK  the linked palette file (a Windows path), a zero byte, zeros to a 4-byte boundary
CMNT  the comment, the same way (empty in every file)
```

The characters are a picture (`chars.png`, `format: nc_char` with `width`, `height`, `bits`); the attributes are
a line of numbers for each row (`format: nc_attr`), the texts `text:` (`format: nc_text`).

## Labels (LBAL)

A cell or animation file's names, as the converter wrote them: a u32 offset for each name (from the first name), then
the names, each ending in a zero byte, with no padding. They decode to a list, the n-th name the n-th cell's or
animation's:

```yaml
format: labels
names: [CellAnime0, CellAnime1]
```

## Cells

The block `KBEC` of an NCER file (`NNSG2dCellDataBank`): each cell is a list of OAM entries (hardware sprites) placed
around the cell's center. The pointers are offsets in the block (the library makes them addresses when it loads the
file).

```
0x00  u16 numCells, u16 cellBankAttr     bit 0: each cell has a bounding rectangle
0x04  u32 the cells' offset (0x18), u32 mappingMode (a character number counts 32 << mappingMode bytes;
      the two MENTALICON files have other values here),
      u32 the VRAM transfer data's offset or 0,
      u32 string bank (0), u32 extended data (0)
0x18  the cells: u16 numOAMAttrs, u16 cellAttr, u32 the first OAM's offset in the OAM array
      (+ s16 maxX, maxY, minX, minY with a rectangle)
      the OAM attributes, u16 attr0, attr1, attr2 each, every cell's in cell order
      zeros to a 4-byte boundary
      the VRAM transfer data: u32 szByteMax, u32 8, then for each cell u32 srcDataOffset, u32 szByte: the part of the
      pixels that the cell uses; its character numbers count from there
cellAttr: bits 0-5 the bounding circle's radius / 4; bit 8 flip H, 9 flip V, 10 flip HV, 11 has a rectangle
```

A cell is its radius in pixels, its flags, its rectangle and VRAM transfer (when the file has them) and its OAMs.
An OAM is its position from the cell's center (`x` -256..255, `y` -128..127), its size in pixels (the shape and
size bits: `8x8` .. `64x64`, `16x8` .. `64x32`, `8x16` .. `32x64`), the character name and palette, and only when
set: `priority`, `flip_h`, `flip_v`, `hidden`, `affine` (the parameter number, with `double_size`), `mode`
(blend, window, bitmap), `mosaic`, `colors: 256` (GBATEK's OBJ attributes). An OAM whose bits do not decode that
way would be `attr: [attr0, attr1, attr2]` (none in the game).

```yaml
format: nitro_cells
mapping: 2
vram_max: 2048
cells:
  # 0
  - radius: 56
    oams:
      - {x: -24, "y": -48, size: "32x32", char: 0, palette: 0}
      - {x: 8, "y": -48, size: "16x32", char: 4, palette: 0}
    vram: [0, 1152]
```

## Cell animations

The block `KNBA` of an NANR file (`NNSG2dAnimBankData`): sequences of frames, each frame a cell shown for a number of
video frames.

```
0x00  u16 numSequences, u16 numTotalFrames
0x04  u32 the sequences' offset (0x18), u32 the frames' offset, u32 the contents' offset, u32 0, u32 0
0x18  the sequences: u16 numFrames, u16 loopStartFrameIdx, u32 animType, u32 playMode, u32 its frames' offset (from
      the first frame)
      the frames: u32 the content's offset (from the first content), u16 frames (video frames shown), u16 pad16 (0xBEEF)
      the contents: u16 cell index (index); u16 index, u16 rotZ, fx32 sx, sy, s16 px, py (SRT);
      u16 index, u16 pad_ (0xBEEF), s16 px, py (T)
animType: the type in the high half (1: cells), the element in the low byte (0 index, 1 SRT, 2 T)
playMode: 1 forward, 2 forward loop, 3 reverse, 4 reverse loop
```

A frame is its content and `frames`: `{cell: 2, frames: 10}`, with `rotate`, `scale_x`, `scale_y` (fx32: 4096 is
1.0), `x`, `y` for SRT and `x`, `y` for T. The converter stores each content once and points every frame that
shows the same at it, padding with 0xCCCC; `pool` says how, and the build lays the contents out the same way:
`file` (shared across the file, padded at the end), `sequence` (shared within a sequence, each sequence padded to
4 bytes), `file_aligned` (shared across the file, each sequence's new contents padded). `frame_pad` (or a frame's
`pad`) keeps a pad16 other than 0xBEEF.

```yaml
format: nitro_cell_anims
pool: sequence
sequences:
  # 0
  - mode: forward_loop
    loop_start: 0
    element: index
    frames:
      - {cell: 2, frames: 10}
      - {cell: 1, frames: 10}
```

## Small blocks

- `TXEU` (a user extension block): one u32, 0 (1 in two files): `value: 0`.
- `SOPC` (NNSG2dCharacterPosInfo, in NCGR files): where the characters sit in the picture they were cut from:
  `x`, `y`, `width`, `height` (u16 each).
- `PMCP` (NNSG2dPaletteCompressInfo, in NCLR files): u16 numPalette, u16 pad16 (0xBEEF), u32 8, then the palette
  numbers the file holds: `palettes: [0, 1, 2]`.

A small block that does not decode that way would be `hex:` its bytes (none in the game).
