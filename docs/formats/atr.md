# atr: where you can walk, and the named points

A map's walls and floors as triangles, and its named points: where the map objects, doors and events are. Three kinds
of file share the format, and `Map3d` (`src/game/field/map3d.cpp`) reads them all:

| File | Holds |
|---|---|
| `rom/maps/<map>.atr` | the triangles of the map itself |
| `rom/maps/<map>.lot` | the map's locators, its named points |
| a segment of `rom/maps/<map>.ltr` ([map_bank](map_bank.md)) | the triangles of one map object |

```
0x000  the header (TriangleFileHeader)
       0x000  char magic[4]         "ATR"
       0x004  u32 count             the triangles
       0x008  u32 unk_008           0x10001 in the .atr and .ltr files, 0x30000 in the .lot files; not read
       0x00C  u32 offset            where the triangles start: 0x1A4 (0 with none)
       0x010  u32 query_count       how many of them, from the first, the ray and point tests look at
       0x014  char name[0x10]       in an .ltr segment without a model: the locator it stands at
       0x024  u8 unk_024[0x168]     zero in every shipped file
       0x18C  u32 locator_offset    where the locators start: after the triangles
       0x190  u32 locator_count
       0x194  u8 unk_787C[0x10]     zero in every shipped file
0x1A4  MapTriangle triangles[count]            0x44 bytes each
       Map3dLocator locators[locator_count]    0x28 bytes each
```

Positions are fx32 numbers: 4096 is 1.0.

| `MapTriangle` | Type | Meaning |
|---|---|---|
| `normal` | VecFx32 | the direction it faces |
| `corners` | VecFx32[3] | written as nine numbers: x, y, z of each corner |
| `centroid` | VecFx32 | the middle of the corners; not read |
| `unk_3C` | fx32 | an angle in radians, mostly one corner's; not read |
| `unk_40` | u8[4] | 0xCC in every shipped triangle |

| `Map3dLocator` | Type | Meaning |
|---|---|---|
| `name` | char[0x10] | |
| `position` | VecFx32 | |
| `event_fx` | s32 | the event it starts, times 4096. The game's files have the events 180 to 359 as their number less 360, and the game adds 360 to a number below 0. Store an event from 360 up as it is |
| `unk_20` | u8[8] | zero; not read |

```yaml
format: atr
header: {magic: ATR, unk_008: 65537, query_count: 1, name: made_up, unk_024: "", unk_787C: ""}
triangles:
  - {normal: [0, 4096, 0], corners: [0, 0, 0, 4096, 0, 0, 0, 0, 4096], centroid: [1365, 0, 1365], unk_3C: 6434, unk_40: cccccccc}
locators:
  - {name: post_01, position: [8192, 0, -4096], event_fx: 0, unk_20: ""}
```

The build works out the counts and the offsets.
