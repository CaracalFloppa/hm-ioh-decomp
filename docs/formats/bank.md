# bank: numbered segments

The plainest container of the game: a list of segments asked for by number (`ResourceBank`,
`src/system/filesystem/resource_bank.cpp`). Four things are kept in it:

| File | A segment is |
|---|---|
| `rom/mes/MessageDataUS.bin` | a group of [messages](MessageData.md) |
| `rom/script/Script.bin` | one event's script |
| `rom/pics/item/item.bin` | a part of an item's picture, a [NITRO file](nitro.md) |
| `rom/maps/*.bin`, `.ltr` and so on | a [map object](map_bank.md)'s variant |

```
0x00  u32 count
0x04  u32 offsets[count]     segment i starts at offsets[i]
      the segments, back to back; the last runs to the end of the file
```

Decoded, each segment is a file of its own in `<file>.files/`, and the build writes the offsets:

```yaml
format: bank
segments: ["0000.bin", "0001.bin", "0002.bin"]
```

A segment of `Script.bin` is decoded to text, which names each command and its arguments; `tools/script_dis.py` reads
and writes it, and [the script machine](../systems/script-vm.md) explains it:

```yaml
format: script
file: 0759.s
```
