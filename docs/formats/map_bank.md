# map_bank: the objects of a map

Houses, trees, doors and everything else that stands on a map and can look different from one day to the next. A map
object has several variants, such as the sizes of your house, and the map shows one of them or none
(`map_object_variant_get`). `Map3d` (`src/game/field/map3d.cpp`) loads them; [the map](../systems/maps.md) tells when.

## The index (.idx)

`rom/maps/<map>.idx` says how many variants each object has:

```
u8 count          the map objects, at most 64
u8 counts[count]  the variants of each
```

```yaml
format: map_index
segments: [1, 1, 3, 1]
```

## The banks

The other files are [banks](bank.md) with a segment for each variant: first all of object 0's, then object 1's, and so
on. Segment n of one file belongs to segment n of the others.

| File | A segment is |
|---|---|
| `.bin` | the object's model (NSBMD) |
| `.ltr` | the triangles you bump into ([atr](atr.md)) |
| `.wna`, `.txa`, `.mta`, `.cha` | the object's animations: texture pattern (NSBTP), texture movement (NSBTA), material colors (NSBMA), joints (NSBCA) |
| `.dr`, `.dra` | a door's model and its animation (NSBMD, NSBCA) |

Decoded, a segment is `null` when it is empty, `{atr: ...}` when it holds triangles, and otherwise a
[NITRO](nitro.md) file of its own in `<file>.files/`:

```yaml
format: map_bank
segments:
  - null
  - "0001.nsbmd"
  - atr:
      header: {magic: ATR, unk_008: 65537, query_count: 0, name: made_up, unk_024: "", unk_787C: ""}
      triangles: []
      locators: []
```

Keep the order: the index and the other banks go by the segment's number.
