# nitro: the DS's own picture and model files

Most pictures, sprites, models and animations are in the file formats of Nintendo's development kit, loose or inside an
[XBB file](xbb.md). They all have one container, and the game hands them to the library (`src/lib/nns/g2d`,
`src/lib/nns/g3d`, made by `kiloflop setup`).

| File | Signature | What | Page |
|---|---|---|---|
| NCLR | RLCN | a palette | [nitro_2d](nitro_2d.md) |
| NCBR, NCGR | RGCN | characters: the pixels of a picture | |
| NCER | RECN | cells: sprites put together from characters | |
| NANR | RNAN | cell animations | |
| `tmp/*.ncg` | NCCG | a drawing tool's work file, left in ten files; no code reads it | |
| NSBMD | BMD0 | models, often with their textures | [nitro_3d](nitro_3d.md) |
| NSBCA, NSBTP, NSBTA, NSBMA | BCA0, BTP0, BTA0, BMA0 | animations: joints, texture patterns, texture movement, material colors | |

```
0x00  char signature[4]   (in the 2D files the name backwards, the blocks' names too; not in NCCG)
0x04  u16 byte_order      0xFEFF
0x06  u16 version
0x08  u32 file_size
0x0C  u16 header_size     0x10
0x0E  u16 block_count
0x10  3D files only: u32 block_offsets[block_count]
      the blocks, back to back: {char signature[4]; u32 size (with these 8 bytes); data}
```

Decoded, a file is its blocks, each a file of its own in `<file>.files/` and decoded in its turn. The build works out
the sizes and offsets.

```yaml
format: nitro
signature: RLCN
version: 256
offset_table: false
blocks:
  - {signature: TTLP, file: 0_TTLP.bin}
```
