# Untested: Script commands

What the tests of [Script commands](../systems/script-commands.md) don't notice, for each source. [README.md](README.md) says how to read it.

## `src/game/script/field_scene_commands.cpp`

- `STACK_CLEAR` for the Beauty Box, `INHABITANT_SET_GIFT_TODAY`, `INHABITANT_CLEAR_GIFT_TODAY` and
  `THROWN_ITEM_MILESTONE`: no script of the game uses these commands.
- The answers of `BED_ZONE_AT_PLAYER`, `FISH_WATER_AHEAD` and `FISH_ROLL_CATCH` when no map is loaded: the scripts ask
  only on a map.
- The functions of `FixedList<int, 58>` and `FixedArray<int>`: the compiler made them with the class, and the commands
  don't call them.

**In the game:** with a number one higher in `FieldScene::cmd_animation`, in the bigger houses, one part of the refrigerator (`icebox_04`) isn't animated, or the game crashes.

| Function | What can change unnoticed |
|---|---|
| `FieldScene::cmd_calendar` | a value not stored; a large constant that becomes 0 |
| `FieldScene::cmd_screens` | the number 435 one higher; a condition reversed; a number one higher (2 places) |
| `FieldScene::cmd_npc_actor` | a large constant one higher |
| `FieldScene::cmd_item_query` | a large constant one higher; a number one higher |
| `FieldScene::cmd_item_stack` | a large constant one lower |
| `FieldScene::cmd_player_action` | a large constant one higher |
| `FieldScene::cmd_fishing` | a number one higher |
| `FieldScene::cmd_camera` | a large constant one higher |
| `FieldScene::cmd_properties` | a large constant one lower |
| `FieldScene::cmd_animals` | a number one lower; a number one higher (2 places) |
| `FieldScene::cmd_game_stat` | a number one higher |
| `FieldScene::cmd_animation` | a number one higher |

No session enters `FixedList<int, 58>::empty`, `FixedList<int, 58>::operator[]`, `FixedList<int, 58>::end`, `FixedList<int,
58>::begin` or the destructors of `FixedList<int, 58>` and `FixedArray<int>`.
