# Untested: Game state and saves

What the tests of [Game state and saves](../systems/game-state-and-saves.md) don't notice, for each source. [README.md](README.md) says how to read it.

## `src/game/game_state/game_stat_bank_get.cpp`

| Function | What can change unnoticed |
|---|---|
| `game_stat_bank_get` | a number one lower; a number that becomes 0; the number 763 one lower; the number 763 that becomes 0 |

## `src/game/game_state/game_state_item_storage.cpp`

| Function | What can change unnoticed |
|---|---|
| `game_state_tool_box_upgrade_level_set` | the call to `GameState::stat_set` left out |
| `game_state_refrigerator_upgrade_level_set` | the call to `GameState::stat_set` left out |

## `src/game/game_state/game_state.cpp`

| Function | What can change unnoticed |
|---|---|
| `GameState::clock_reset` | a number one higher; a value not stored |

No session enters the destructors of `GameState`, `AnimalEventGroupSlots` and `Singleton<GameState>`.

## `src/game/game_state/game_state_record_banks.cpp`

| Function | What can change unnoticed |
|---|---|
| `GameState::mine_floor_large_cells_clear` | a number one higher |
| `field_cells_clear` | a number one lower; a large constant one higher |

## `src/game/game_state/records_object.cpp`

No session enters the destructors of `RecordsObject` and `Singleton<RecordsObject>`.
