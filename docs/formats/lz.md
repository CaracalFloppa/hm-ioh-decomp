# lz: compressed files

Some files are packed with the DS's own LZ77 compression (type 0x10): the `.l` files of the
[Wi-Fi settings](fs_archive.md) and 122 of the player's pictures (`*_LZ.bin` in the archives of `rom/pics/char`).

```
0x00  u8  type        0x10
0x01  u24 size        the size unpacked
0x04  blocks: a flag byte, then 8 items, the flag's top bit first: 0 a plain byte, 1 a copy of 3 to 18 bytes from
      1 to 4096 bytes back (two bytes, big-endian: (length - 3) << 12 | (distance - 1))
```

Decoded, it is the file inside, called the same without the `.l` or the `_LZ`, which is decoded in its
turn:

```yaml
format: lz
file: eb2Ap.nsc
ties: nearest
pad_to: 1
```

The build packs a file as the original tool did: at each place the longest earlier match, but never a copy from one byte
back, which the format would allow. Of equally long ones, `ties` says which: `nearest` in the Wi-Fi settings, `farthest`
in the player's pictures. `pad_to: 4` means zeros to a 4-byte boundary at the end. So an unedited file comes back byte
for byte. Outside the Wi-Fi settings the tools go by the bytes, not the name: a file is taken for a packed one only if
it unpacks and packs back to the same bytes.
