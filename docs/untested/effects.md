# Untested: Effects

What the tests of [Effects](../systems/effects.md) don't notice, for each source. [README.md](README.md) says how to read it.

## `src/game/field/tool_range_grid.cpp`

| Function | What can change unnoticed |
|---|---|
| `ToolRangeGrid::ToolRangeGrid` | a number one higher; a value not stored (3 places) |
| `ToolRangeGrid::show` | a value not stored; a number that becomes 0 |
| `ToolRangeGrid::hide_all` | the number 561 one higher |
| `ToolRangeGrid::mark_place` | a number one lower; a number that becomes 0; a number one higher; a value not stored (3 places) |

No session enters the destructor of `ToolRangeGrid`.

## `src/system/render/Effect.cpp`

| Function | What can change unnoticed |
|---|---|
| `Effect::Effect` | a number one lower |
| `Effect::cell_lit_setup` | a number one higher |

No session enters `Effect::render`, `Effect::set_cell_sequence`, `Effect::set_cell_position`, `Effect::position_set` or the
destructor of `Effect`.

## `src/system/render/effect_manager.cpp`

| Function | What can change unnoticed |
|---|---|
| `EffectManager::EffectManager` | a number one higher |
| `EffectManager::release_all_effects` | a condition reversed; the call to `ObjectPool::release_all` left out |
| `EffectManager::retire_effects` | a condition reversed |
| `EffectManager::build` | a value not stored |
| `EffectManager::tool_palette_name` | a number one lower; a number that becomes 0; a condition reversed |
| `EffectManager::release_water_effects` | a condition reversed |

No session enters the destructors of `EffectManager` and `Singleton<EffectManager>`.

## `src/game/animals/actor_shadow.cpp`

| Function | What can change unnoticed |
|---|---|
| `ActorShadow::ActorShadow` | a value not stored |
| `ActorShadow::place` | a value not stored |
| `CellShadow::create` | the call to `CellShadow::release` left out |
| `CellShadow::release` | a condition reversed; the call to `cell_cache_release_by_key` left out |
| `CellShadow::hide` | a number one higher |
| `CellShadow::place` | a number one higher |

## `src/game/animals/field_actor_step.cpp`

| Function | What can change unnoticed |
|---|---|
| `FieldActor::set_facing_from_player` | a number one higher |
| `FieldActor::is_step_blocked_ground` | the call to `VEC_Normalize` left out (2 places); a number one higher; a condition reversed |
| `FieldActor::field_cell_blocks_step` | a value not stored (2 places); a number one higher; a number that becomes 0; a condition reversed |
| `FieldActor::facing_sequence` | a number that becomes 0 |
| `FieldActor::is_step_blocked` | a number one higher |
