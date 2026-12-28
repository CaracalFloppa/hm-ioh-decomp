# nitro_3d: models, textures and their animations

What is inside the 3D [NITRO files](nitro.md), block by block. The structs are NitroSystem's, in its header
`nnsys/g3d/binres/res_struct.h`.

| To change | Edit |
|---|---|
| a texture | its PNG, and its colors in the [palettes](#textures) beside it |
| a material's colors and flags, a node's place | the [model](#models)'s YAML |
| a shape | its display list, `<model>.<shape>.dl` |
| an animation | its [YAML](#animations) |

## Dictionaries

Every 3D block names its resources (textures, palettes, models, animations) with a dictionary (`NNSG3dResDict`):

```
0x00  u8 revision (0), u8 count, u16 the dictionary's size, u16 dummy_, u16 where the entries start (from 0x00)
0x08  count + 1 tree nodes {u8 bit, u8 left, u8 right, u8 entry}
      the entries: u16 an entry's size, u16 where the names start (from here); the entries' data
      a 16-byte name each, zero-padded
```

The nodes are a PATRICIA tree over the names' bits (bit b is bit b % 8 of byte b / 8), which
`NNS_G3dGetResDictIdxByName` walks when a dictionary has 16 names or more. The converter inserted the names in
entry order and numbered the nodes in preorder (a node, its left subtree, its right subtree); the decoded files
keep the names only and the build makes the tree again (Kiloflop's `codecs/g3d.py`; every shipped
dictionary comes out the same). `dummy_` is 8 in every dictionary of the game's
models and animations; the decoded file keeps it as `reserved`.

## Textures

The block `TEX0` of an NSBMD or NSBTX file (`NNSG3dResTex`).

```
0x08  texInfo     u32 VRAM key (0), u16 the texels' size / 8, u16 the texture dictionary (0x3C), u16 flag (0),
                  u16 0, u32 where the texels start
0x18  tex4x4Info  the same for 4x4-compressed textures and u32 where their palette indexes start (none ship)
0x2C  plttInfo    u32 VRAM key (0), u16 the colors' size / 8, u16 flag (0), u16 the palette dictionary, u16 0,
                  u32 where the colors start
0x3C  the texture dictionary: an entry is u32 TEXIMAGE_PARAM (bits 0-15 the texels' offset / 8, 16-17 repeat across
      and down, 18-19 flip, 20-22 and 23-25 the width and the height as 8 << n, 26-28 the format, 29 color 0 is
      transparent) and u32 the size before rounding up (bits 0-10 the width, 11-21 the height; bit 31: the same size,
      set in every texture here)
      the palette dictionary: an entry is u16 the palette's offset / 8, u16 flag
      the texels, texture after texture; the colors, palette after palette
```

(Offsets count from the block's 8-byte header.) Each texture is a picture, `<name>.png`. Where a byte holds several
pixels, the left one is in the lowest bits.

| format | number | picture |
|---|---|---|
| `palette4`, `palette16`, `palette256` | 2, 3, 4 | indexed PNG, a pixel its palette index (2, 4, 8 bits) |
| `a3i5`, `a5i3` | 1, 6 | indexed PNG, a pixel the texel byte: the palette index in the low 5 / 3 bits, alpha above |
| `direct` | 7 | RGBA PNG: the color, alpha 0 or 255 (bit 15) |

The palette goes with the texture in the model's materials (MDL0), so an indexed picture's palette is grays; edit
it in indexed mode. The palettes are color lines (a 3D palette's colors often have bit 15 set, so they stay
numbers):

```yaml
format: nitro_tex
textures: [{name: WOOL, picture: WOOL.png, format: palette16, color0_transparent: true}]
palettes:
  - name: WOOL_pl
    colors:
      - 33760  # 0
```

A texture's sides are 8 to 1024 pixels, a power of two; a palette holds a multiple of 4 colors. The build lays
the texels and the colors out again and writes the offsets.

## Models

The block `MDL0` of an NSBMD file (`NNSG3dResMdlSet`): a dictionary of models, the models back to back.
A model (`NNSG3dResMdl`; offsets from the model's start) is laid out in this order with no gaps but zeros to
4-byte boundaries:

```
0x00  u32 size, u32 ofsSbc, u32 ofsMat, u32 ofsShp, u32 ofsEvpMtx
0x14  NNSG3dResMdlInfo: u8 sbcType, scalingRule, texMtxMode, numNode, numMat, numShp, firstUnusedMtxStackID,
      dummy_; fx32 posScale, invPosScale; u16 numVertex, numPolygon, numTriangle, numQuad;
      fx16 boxX, boxY, boxZ, boxW, boxH, boxD; fx32 boxPosScale, boxInvPosScale
0x40  the node dictionary (an entry: u32 the node's offset from the dictionary), the nodes (NNSG3dResNodeData:
      u16 flag, fx16 _00, then by the flag fx32 translation x y z; the rotation: fx16 A, B (pivot form) or
      _01 .. _22; fx32 scale x y z and their inverses)
      a node's flag: bit 0 no translation, 1 no rotation, 2 no scale, 3 the pivot form, 4-7 the pivot's place in the
      matrix (0-8), 8 the pivot is -1 (else 1), 9 C is -B (else B), 10 D is -A (else A), 11-15 the matrix stack slot.
      The other places in the pivot's row and column are 0; A, B, C, D are the four that are left, row by row
      the render commands (SBC), zeros to a 4-byte boundary
      the materials (NNSG3dResMat): u16 the texture and palette dictionaries' offsets; the material dictionary
      (u32 the offset of each material); the texture and palette dictionaries (u16 offset, u8 count, u8 flag: the
      list of materials using it); those lists (a u8 each); zeros to a 4-byte boundary; the materials (NNSG3dResMatData:
      u16 itemTag (0), u16 its size; u32 diffuse and ambient, specular and emission, polygon attributes and their
      mask, texture parameters and their mask; u16 palette base, flag, original width, height; fx32 magW, magH; then
      by its flag the texture matrix's scale (2 fx32), rotation (2 fx16), translation (2 fx32) and the effect matrix
      (16 fx32))
      a material's flag: bit 0 it has a texture matrix, 1 without a scale, 2 without a rotation, 3 without a
      translation, 4 the original size is the texture's, 5 wireframe; 6 diffuse, 7 ambient, 8 vertex color, 9
      specular, 10 emission, 11 shininess, 12 palette base; 13 it has an effect matrix
      the shapes (NNSG3dResShp): the dictionary (u32 the offset of each shape), the shapes (u16 itemTag, u16 size 16,
      u32 flag: bit 0 normals, 1 colors, 2 texture coordinates, 3 it restores matrices; u32 the display list's
      offset from the shape, u32 its size), the display lists
      the envelope matrices (MtxFx43 invM, MtxFx33 invN, 84 bytes each) to the model's end
```

The decoded file keeps no offset and no count: the build lays each model out again in that order (every shipped
model comes out byte for byte). A model is YAML and text files beside it:

- its info (`pos_scale`, the converter's `vertices` / `polygons` / `triangles` / `quads` counts and bounding box,
  written as they are), its nodes, its materials, `textures` and `palettes` (which materials each texture and
  palette goes to, by material number), its shapes and its envelope matrices;
- `<model>.sbc`: the render commands (NitroSystem `NNS_G3D_SBC_*`, `sbc.c`), one a line: `NODEDESC node parent
  flags [store=n] [restore=n]`, `NODE node visible`, `MTX slot`, `MAT material [reuse_cache | fill_cache]`,
  `SHP shape`, `POSSCALE [inverse]`, `BB node`, `BBY node`, `NODEMIX dest matrix:node:weight ...`,
  `CALLDL offset size`, `ENVMAP material flags`, `PRJMAP material flags`, `NOP`, `RET`. In the file a command is a
  byte, then its numbers, a byte each (`CALLDL`'s are u32; `NODEMIX` has the count of its matrices after `dest`). Bits
  0-4 of the byte are the command: 0 `NOP`, 1 `RET`, 2 `NODE`, 3 `MTX`, 4 `MAT`, 5 `SHP`, 6 `NODEDESC`, 7 `BB`, 8 `BBY`,
  9 `NODEMIX`, 10 `CALLDL`, 11 `POSSCALE`, 12 `ENVMAP`, 13 `PRJMAP`. Bits 5-7 are an option: 1 is `store`, `reuse_cache`
  or `inverse`, 2 is `restore` or `fill_cache`, 3 is `store` and `restore`, in this order, a byte each;
- `<model>.<shape>.dl`: the shape's display list, one GX command packet a line, its commands separated by `;`
  with their parameters (GBATEK's geometry commands): `BEGIN_VTXS triangles; NORMAL 0 0 511; VTX_16 -9800 800
  -8200; VTX_XY -15160 800`. A packet holds one to four commands; NOP slots after the last are left out (a lone
  `NOP` is an empty packet). Parameters: `VTX_16 x y z` (4.12), `VTX_10 x y z` (4.6), `VTX_XY` / `VTX_XZ` /
  `VTX_YZ` two coordinates, `VTX_DIFF` and `NORMAL` three 10-bit values, `TEXCOORD s t` (12.4), `COLOR #rrggbb`,
  `BEGIN_VTXS triangles | quads | triangle_strip | quad_strip`, `MTX_RESTORE slot`; any other command's
  parameters are hex words (`0x...`). Lines starting with `#` are comments.

Fixed-point numbers stay integers (fx32 and fx16: 4096 is 1.0). A node is `translate`, `rotate` (the 3x3 matrix,
`_00` first) or `pivot` (`index`, `a`, `b`, `minus`, `rev_c`, `rev_d`), `scale` and `inv_scale`, `mtx_stack`;
what a node leaves out is zero, the identity, one (the flag's `TRANS_ZERO`, `ROT_ZERO`, `SCALE_ONE`); `m00`
keeps `_00` when the rotation is not a matrix. A material's colors are `#rrggbb`, its polygon and texture
attributes and their masks hex words, `flags` NNSG3dMatFlag's names:

```yaml
format: nitro_models
reserved: 8
models:
  # 0
  - name: map_col
    sbc_type: 0
    ...
    commands: map_col.sbc
    nodes:
      - {name: map_col, m00: 4096, mtx_stack: 31}  # 0
    textures: []
    palettes: []
    materials:
      # 0
      - name: map_col00
        diffuse: "#ce0000"
        ambient: "#ff0000"
        set_vertex_color: true
        ...
        polygon_attr: "0x001f30c1"
        flags: [diffuse, ambient, ...]
    shapes:
      - {name: polygon0, flags: [normal], list: map_col.polygon0.dl}  # 0
    envelopes: []
```

`reserved` is the `dummy_` of the dictionary of models. A model's own `reserved` has those of its five dictionaries, by
name, and the texture block's two numbers those of its textures and palettes. Leave them all at 8.

## Animations

Every animation block is a set (NNSG3dResAnmSet): a dictionary of animations (an entry: u32 the animation's offset
from the block's start), the animations back to back. Offsets inside an animation count from its start.

### Texture patterns (NNSG3dResTexPatAnm, PAT0)

```
0x00  'M', revision, 'PT'; u16 numFrame; u8 numTex, numPltt; u16 ofsTexName, ofsPlttName
0x0C  the material dictionary (an entry: u16 numFV, u16 flag, fx16 ratioDataFrame, u16 the keys' offset)
      the keys (u16 idxFrame, u8 idTex, u8 idPltt), material after material
      the texture names, then the palette names (16 bytes each)
```

A key shows a texture with a palette from its frame on (`anm/nsbtp.c`). The names decode to lists and a key names
its texture and palette (a number when a list repeats a name); `ratio` is ratioDataFrame (fx16: keys / frames,
from which the game guesses at which key to start looking for a frame):

```yaml
format: nitro_pattern_anims
animations:
  # 0
  - name: ripple
    frames: 60
    textures: [ripple0, ripple1]
    palettes: [ripple_pl]
    materials:
      - name: water
        ratio: 136
        keys:
          - {frame: 0, texture: ripple0, palette: ripple_pl}
          - {frame: 30, texture: ripple1, palette: ripple_pl}
```

### Joints (NNSG3dResJntAnm, JNT0)

```
0x00  'J', revision, 'AC'; u16 numFrame, numNode; u32 flag; u32 ofsRot3, ofsRot5
0x14  u16 each node's data offset; zeros to a 4-byte boundary
      each node's data: u32 tag (NNSG3dJntAnmSRTTag), then the channels the tag leaves: translation x, y, z
      (a constant fx32, or u32 info + u32 the values' offset), the rotation (a constant u32 rotation index, or
      info + offset), scale x, y, z (a constant fx32 scale and its inverse, or info + offset)
      the pivot rotations (3 fx16 each), zeros to a 4-byte boundary; the compressed matrices (5 fx16 each), zeros to
      a 4-byte boundary
      the value arrays: fx32 or fx16, for a scale in pairs (the scale, its inverse); u16 rotation indexes
tag:  bit 0 nothing moves; 1 no translation, 2 the model's, 3-5 x, y, z constant; 6 no rotation, 7 the model's,
      8 constant; 9 no scale, 10 the model's, 11-13 x, y, z constant; 24-31 the node
info: bits 30-31 the step (0, 1, 2 stand for a value every 1, 2 or 4 frames), bit 29 fx16 values, bits 16-28 the last
      frame interpolated
a pivot rotation:     {info, A, B}. info: bits 0-3 the pivot's place in the matrix, 4 it is -1, 5 C is -B, 6 D is -A
a compressed matrix:  the upper 13 bits of the five are _00, _01, _02, _10, _11 (signed). Their low 3 bits make _12:
                      those of the fifth, first, second, third and fourth, one after another from the top, are 15 bits,
                      of which the low 13 count (signed); the third row is the cross product of the other two
```

A rotation index with bit 15 set picks a pivot rotation (`rot3`), else a compressed matrix (`rot5`);
`anm/nsbca.c` reads them. A node's translation, rotation and scale are each `identity`, `base` (the model's own) or
the channels (`{const: ...}` or `{data: <list>, step, last}`); `node` is the model node it moves:

```yaml
format: nitro_joint_anims
animations:
  # 0
  - name: wave
    frames: 4
    nodes:
      - {identity: true}  # 0
      # 1
      - node: 1
        translate: [{const: 0}, {const: 25600}, {const: 0}]
        rotate: {data: 0, step: 1, last: 4}
        scale: identity
    rot3: [[34, 0, 4096], [18, 0, 4096]]
    rot5: []
    data:
      # 0
      - type: u16
        values: [32768, 32768, 32769, 32769]
```

The converter sets the constant bits of every identity part and of an identity node, and the build does the same;
a tag the fields do not say is kept as `tag`.

### Texture SRT (NNSG3dResTexSRTAnm, SRT0)

```
0x00  'M', revision, 'AT'; u16 numFrame; u8 flag; u8 texMtxMode
0x08  the material dictionary (an entry: scaleS, scaleT, rot, transS, transT, each u32 info + u32 a constant or the
      values' offset; info: bits 30-31 the step, bit 29 a constant, bit 28 fx16 values, bits 0-15 the last frame
      interpolated)
      some u32 words, the value arrays (fx32 or fx16; the rotation as fx16 sine and cosine pairs; a constant rotation
      has the sine in the low half of its word, the cosine in the high half)
```

The words after the dictionary are the first material's constants again; nothing reads them. `lead: 3` says how
many (the words themselves when they are something else).

### Material colors (NNSG3dResMatCAnm, MAT0)

```
0x00  'M', revision, 'AM'; u16 numFrame; u16 flag
0x08  the material dictionary (an entry: diffuse, ambient, specular, emission, polygon alpha, each a u32: bits 30-31
      the step, bit 29 a constant, bits 16-28 the last frame interpolated, bits 0-15 the constant or the values'
      offset)
      the value arrays (u16 colors, u8 alphas)
```

Colors read as `#rrggbb` (the GBATEK 5-bit form, as in the textures); a list of colors has `type: colors`.

### The value arrays

A JNT0, SRT0 or MAT0 animation's values decode to lists in the order the file holds them, and a channel names its
list by number; channels that read the same values share one. The build lays the lists out again in that order, each
at its alignment (fx32 values and sine / cosine pairs at 4 bytes), zeros to a 4-byte boundary after the last, and
writes the offsets. A list runs to the next one; zero bytes before the next that its alignment adds again are
padding, unless the channel's frames read them.

In the YAML, `step` is the number of frames: 1, 2 or 4. With step 1, value f is that of frame f. With step 2 or 4, value
i is that of frame i x step, up to the last frame interpolated, and a frame between two of them is worked out from both.
The frames after the last one interpolated, fewer than a step, have a value each: frame f reads value last / step + f %
step.
