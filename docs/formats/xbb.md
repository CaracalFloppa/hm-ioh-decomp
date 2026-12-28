# xbb: the game's archives

A file with other files inside, each found by its name or its number. Most of the pictures are kept this way, in the
`.xbb` files and in many `.bin` files: every file that starts with `XBB\1`. The game reads them through `XbbTable`
([files and archives](../systems/files-and-archives.md)).

```
0x00  char magic[4]      "XBB\1"; no code reads it
0x04  u32 count
0x08  u32 type           0, 1: the entries have names; 3: they have numbers
0x0C  u32 hash_seed      0 in every shipped file
0x10  u8 unk_10[16]
0x20  XbbFileEntry entries[count]    {u32 data_offset, u32 data_size, u32 name_offset, u32 key}
      XbbFilePair pairs[count]       types 0 and 1: {u32 key, u32 index}, sorted by key for the search
      the names, each ending in a NUL, in entry order
      the contents in entry order, each at the next multiple of the file's alignment
      zero bytes
```

The key of a named entry is a hash of its name (`xbb_name_hash`): for each byte c of the name, with s the sum of the
bytes so far, `h += rotl(c, s & 31) + rotl(seed, c & 31)`. In a type 3 file the key is the number the game asks for,
and there are no names. Six files are of type 3: `rom/console/MiniMap1.bin`, `rom/effect/weather.bin`,
`rom/pics/equipment_icon/equipment_icon.bin`, `rom/pics/menu_icon/menu_icon_Eng.bin` and the two compressed
[fonts](font.md).

Decoded, each entry is a file of its own in `<file>.files/`, called after the entry where the name allows and after
its index where not (`0017.ncg` for `tmp/event_up_hero.ncg`). `align` is the alignment, 2 to 256, and `tail` the zero
bytes at the end:

```yaml
format: xbb
archive: {type: 0, hash_seed: 0, align: 256, tail: 216}
entries:
  - {name: example.NCLR, file: example.NCLR}
```

The build works out the offsets, sizes, keys and pairs, so an entry may grow or shrink. The game tables that are kept in
XBB files ([schedule](schedule.md), [action_pattern](action_pattern.md), [appear](appear.md), [build](build.md),
[dropData](dropData.md)) are decoded field by field.
