# Untested: Forage, debris and the objects on the cells

What the tests of [Forage, debris and the objects on the cells](../systems/forage-and-field-objects.md) don't notice, for each source. [README.md](README.md) says how to read it.

## `src/game/field/ground_object.cpp`

| Function | What can change unnoticed |
|---|---|
| `GroundObject::render` | a number one higher (2 places); a condition reversed; the number 10,000 one higher |
| `GroundObject::regrow_sprites_create` | the call to `CellSprite::destroy` left out (3 places); the call to `ground_object_mushroom_gfx_load` left out |
| `GroundObject::fruit_sprite_create` | a number one higher; a value not stored |
| `GroundObject::break_object_sprite_create` | a number one higher |
| `GroundObject::mine_rock_sprite_create` | a value not stored |

No session enters `FieldObject::target_pos`, `FieldObject::set_facing_direction` or the destructor of `GroundObject`.

## `src/game/field/map_forage_tables.cpp`

| Function | What can change unnoticed |
|---|---|
| `GameState::map_forage_place_new_game` | a number one higher |
| `GameState::forage_tables_new_day` | a number one higher |
| `map_forage_place` | a value not stored (3 places); a number one higher; a number one lower (2 places) |
