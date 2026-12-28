# Untested: Crops and the ranch's fields

What the tests of [Crops and the ranch's fields](../systems/crops-and-fields.md) don't notice, for each source. [README.md](README.md) says how to read it.

## `src/game/field/crop_data.cpp`

- `rice_seed_sprite_create(VecFx32*)` with the store left out: the sprite is built for another place; `GroundObject::render` puts it on its cell before it is drawn, so nothing shows; no check sees it.
- `dead_crop_sprite_create(VecFx32*)` with the store left out: the sprite is built for another place; `GroundObject::render` puts it on its cell before it is drawn, so nothing shows; no check sees it.
- `crop_tree_type_to_fruit`, `crop_fruit_to_tree_type` and `crop_tree_fruit_count`: the last `return -1` of each never runs. The check before the `switch` already turned away every other type.

| Function | What can change unnoticed |
|---|---|
| `crop_data_load` | a number one higher |
| `ground_object_others_gfx_load` | the call to `File::init` left out |
| `ground_object_break_gfx_load` | the call to `File::close` left out |
| `crop_stage_days` | a number one higher |

## `src/game/field/ground.cpp`

| Function | What can change unnoticed |
|---|---|
| `Ground::index_at_point` | a number one higher |
| `Ground::release_tables` | the call to `CellSprite::destroy` left out; a condition reversed |

No session enters the destructor of `Ground`.

## `src/game/player/player_tool_swing.cpp`

149 of 150 sampled mutants are noticed or explained (of 2,180 reached; 767 of its 2,947 mutants are in code no session runs). 60
others, outside the sample, were tried too, in two draws of 30: 26 and 23 were noticed. The remaining 11 are at the end of this list.

- `PlayerToolSwing::hammer_update()` with the call that clears the found
  stack left out; no check sees it.
- Not entered, `sickle_update`, `hoe_update`, `axe_update`, `hammer_update`, `row_setup`: most of the 767. Each look at a square's
  type, attributes or stage (`Ground::cell_type`, `cell_attr`, `cell_stage`) is compiled in with its branch for the mushroom logs and
  its answers for an index out of range. Here nearly all ask about a square beside the center, which is never a log, or one that
  the line before has already found in the field.
- Not entered, `hammer_update`: the two counts of `STAT_ROCKS_SMASHED` beside the center. They ask for a mine, and in a mine the
  function has returned before.
- Not entered, `sickle_update`, `hoe_update`, `hammer_update`, `watering_can_update`: the last branch, without a field and without
  forage. `tick` ends such a swing itself and does not call them.
- Not entered, `row_setup`: what a square on the right or below gets for an index below -1. Those indices are above the center's, or
  -1.
- Not entered: `PlayerToolSwing`'s destructors. The swing is a member of `Player` and goes with that object.
- `sickle_update` (2 places), `hoe_update` (2 places), `hammer_update`, `axe_update` and `row_setup`: a changed limit for the
  mushroom logs, or a changed answer for an index out of range, in the looks at a square; none changes what a tool does.
- `hoe_update`, `row_setup`: square 0 counts as out of range where a square on the right or below is looked at; it can't be there.
- the test for fallen fruit asks the field's first square instead; on an empty square the tests after it
  change nothing either way.
- the note that a square was worked is 2 instead of 1; it is only compared with 0.
