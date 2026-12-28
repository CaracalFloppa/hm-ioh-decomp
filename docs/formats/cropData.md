# cropData: how the crops grow

How long each stage of a crop lasts, and how much sun and water it needs and stands. The file is
`rom/crop/cropData.bin`, loaded whole by `src/game/field/crop_data.cpp`: one block for each crop type 0 to 0x1B
(`CropType`, `CROP_TURNIP` to `CROP_BUCKWHEAT`), back to back. [crops and fields](../systems/crops-and-fields.md)
tells what the night does with it.

```
u8 marker                 0x99
u8 type                   the block's type; no code reads it
u8 category               no code reads it
s8 stage_count
CropStageRow stages[stage_count]
s8 regrow_stage           the stage a harvest leaves the crop at; -1: the crop is gone
```

| Offset | Type | Field | Meaning |
|---|---|---|---|
| 0x00 | u8 | `days` | the days the stage lasts at least. 0xFF, 0xFE, 0xFD: until Spring, Summer, Fall instead, whatever the sun and the water |
| 0x01 | u8 | `sun_min` | the sun it needs before it grows on |
| 0x02 | u8 | `water_min` | the water it needs |
| 0x03 | u8 | `sun_max` | the sun at which it withers |
| 0x04 | u8 | `water_max` | the water at which it withers |
| 0x05 | u8 | `sprites` | how many sprites stand on the cell, 1 or 2 |

The last stage is the ripe crop, and its `days` are how long it can stand before it withers (trees and mushroom logs
don't). A mushroom log has two more stages behind it, for growing again. A stage with both maximums at 0xFF gives its
full quality whatever the sun and the water.

No other byte of the file may be 0x99 (153): the game finds a crop by counting these markers.

```yaml
format: cropData
crops:
  # 0 CROP_TURNIP
  - type: CROP_TURNIP
    category: 0
    stages:
      - {days: 1, sun_min: 1, water_min: 1, sun_max: 9, water_max: 9, sprites: 1}
      - {days: 5, sun_min: 0, water_min: 0, sun_max: 20, water_max: 10, sprites: 1}
    regrow_stage: -1
```

Two things to keep when you edit it. The game finds a crop by counting the bytes 0x99, so no other byte of the file may
be 0x99 (153). And all 28 types need a block: a type without one quietly takes the stages of the type looked up before
it ([bugs](../bugs.md)).
