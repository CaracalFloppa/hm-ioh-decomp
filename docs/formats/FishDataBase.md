# FishDataBase: the fish

Which fish lives where, in which seasons, how big it gets and how rare it is. The file is
`rom/fish/FishDataBaseU.bin`; `FishDataBase` (`src/game/fishing/FishDataBase.cpp`) loads all of it, one `FishSpecies` a
kind of fish. The catch walks the records in order; [fishing](../systems/fishing.md) tells how.

```
u32 count
FishSpecies records[count]      0x18 bytes each
```

| Offset | Type | Field | Meaning |
|---|---|---|---|
| 0x00 | char[0x12] | `name` | the name in the assets book |
| 0x12 | u8 | `kind` | 0: an ordinary fish, whose item goes by its size; 1 to 6: a king fish; 7 to 13: junk and finds (`FishKind`) |
| 0x13 | u8 | `size_min` | the smallest size |
| 0x14 | u8 | `size_max` | the largest size |
| 0x15 | u8 | `water_mask` | the waters it lives in, a bit each (`FishWater`: `FISH_WATER_RANCH` with the rice field, `FISH_WATER_POND` the Goddess Pond, `FISH_WATER_WEST_TOWN`, `FISH_WATER_EAST_TOWN` with the meadow, `FISH_WATER_JUNGLE`, `FISH_WATER_OCEAN` the beach) |
| 0x16 | u8 | `season_mask` | the seasons it bites in, bit 0 spring to bit 3 winter |
| 0x17 | u8 | `rarity` | it can bite only when the cast's rarity roll reaches this |

```yaml
format: FishDataBase
records:
  - {name: Example, kind: 0, size_min: 10, size_max: 30, water_mask: [FISH_WATER_POND, FISH_WATER_OCEAN], season_mask: 15, rarity: 1}  # 0
```
