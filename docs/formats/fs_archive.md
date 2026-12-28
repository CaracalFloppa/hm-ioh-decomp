# fs_archive: the files of the Wi-Fi settings

`dwc/utility.bin` holds everything the Nintendo Wi-Fi Connection settings screens need: pictures, text, fonts and
sounds. It is a small file system of its own, which overlay 6 opens under the name `dwc`.

```
0x00  CARDRomRegion fnt   {u32 offset, u32 length} of the name table (offset 0x10)
0x08  CARDRomRegion fat   {u32 offset, u32 length} of the allocation table: {u32 start, u32 end} a file
0x10  the name table, laid out as a ROM's: the directories ({u32 offset of the directory's entries, u16 first file
      id, u16 parent directory, or for the root the number of directories}), then each directory's entries: a length
      byte (0x80 set: a subdirectory), the name, and a subdirectory's u16 id (0xF000 | index); a 0 byte ends it
      zero bytes to a 32-byte boundary, the allocation table, zero bytes to a 32-byte boundary
      the files in id order, each at a 4-byte boundary, with 0xFF bytes between them
```

A directory lists its files first and then its subdirectories, and the file ids follow the order of the directories.
Decoded, each file lies under its own path:

```yaml
format: fs_archive
directories: [char/, move/, msg/, sound/]
files: [char/eb2Ap.nsc.l, char/eb2HlAp.nsc.l, ...]
```

| Files | What | Page |
|---|---|---|
| `*.l` | packed files, each one of the others | [lz](lz.md) |
| `.nsc`, `.ncg`, `.ncl`, `.nce`, `move/banner.char`, `move/banner.plt` | screens, characters, palettes, cells, an icon and its colors | [nitro_2d](nitro_2d.md) |
| `msg/*.bmg`, `msg/*.NFTR` | text in seven languages, fonts | [utility](utility.md) |
| `sound/sound_data.sdat.l` | the sounds | [sdat](sdat.md) |
| `move/child.srl` | a program the DS sends to another DS; kept as bytes | |
