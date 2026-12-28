# dropData: what grows wild

How many weeds, stones, flowers and grasses appear on each part of the island overnight. The file is
`rom/drop/dropData.bin`, an [XBB file](xbb.md) with five entries for each area, read by
`src/game/development/StructureData.cpp`. [forage](../systems/forage-and-field-objects.md) tells what the night does
with it.

An entry's name is its area and its season: `farm_spring.bin`, `farm_summer.bin`, `farm_autumn.bin`, `farm_winter.bin`
and `farm_start.bin`.

| Name | Area | Name | Area |
|---|---|---|---|
| `peak` | the mountaintop | `seaside` | the beach |
| `mountain` | the mountain | `wild` | the jungle |
| `forest` | the forest | `plain` | the meadow |
| `ruin1` | West Town | `farm` | the ranch |
| `ruin2` | East Town | `rice` | the rice field |

An entry is one row for each `ForageType` (`FORAGE_WEEDS1` first), and a row is a pair of bytes {base, random_extra} in
each column. The number drawn is base plus a random 0 to random_extra, both ends included: {base: 1, random_extra: 2} gives 1, 2 or 3.

| Entry | Columns |
|---|---|
| spring, summer, autumn | `first_day` (of the season, whatever the weather), `sunny`, `clear`, `cloudy`, `rain`, `drizzle`, `typhoon` |
| winter | `first_day`, `sunny`, `clear`, `cloudy`, `snow`, `blizzard` |
| start | `quota`, used in place of the season's column when a new game begins; `cap`, whose base is the most of the type an area holds |

The last three rows are what a night does to the ranch itself: how many empty tilled cells become untilled, how many pieces
of Lumber lying there break, and how many trees fall. Tilled cells go in any weather from Spring to Fall; trees fall only in a
storm. Two areas have entries that do nothing: the meadow has no room for forage, and no code reads the rice
field's. The ranch has no caps.

```yaml
format: dropData
archive: {type: 0, hash_seed: 0, align: 2, tail: 0}
entries:
  - name: farm_autumn.bin
    rows:
      - {first_day: {base: 0, random_extra: 2}, sunny: {base: 1, random_extra: 1}, clear: {base: 1, random_extra: 1}, cloudy: {base: 1, random_extra: 1}, rain: {base: 2, random_extra: 2}, drizzle: {base: 2, random_extra: 2}, typhoon: {base: 0, random_extra: 0}}  # 0 FORAGE_WEEDS1
```
