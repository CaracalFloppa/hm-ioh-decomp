# Untested: Mines

What the tests of [Mines](../systems/mines.md) don't notice, for each source. [README.md](README.md) says how to read it.

## `src/ui/assets_book/ShisanMineral.cpp`

| Function | What can change unnoticed |
|---|---|
| `ShisanMineral::update` | a number one lower; a number that becomes 0 |
| `ShisanMineral::create_item_sprites` | a condition reversed (2 places); a value not stored; the number 335 one higher; the number 335 one lower; the number 335 that becomes 0 |

No session enters the destructor of `ShisanMineral`.

## `src/game/mines/mine_tables.cpp`

| Function | What can change unnoticed |
|---|---|
| `mine_table_load` | the call to `File::init` left out; the call to `File::close` left out (2 places) |
| `mine_ore_hole_sprite_load` | a value not stored |
| `mine_ore_ladder_sprite_load` | a value not stored |
| `mine_ore_dig_sprite_load` | a value not stored |
| `mine_rock_type_to_item` | a number one lower |

No session enters `FieldScene::mine_descend_event` or `FieldScene::mine_ladder_event`.
