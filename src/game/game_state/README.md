# game/game_state

GameState: its records, item storage, stat banks and limits, the records object

Notes: docs/systems/game-state-and-saves.md.

Files ([how to read the list](../../README.md#original-files)):

- [`game_stat_bank_get.cpp`](game_stat_bank_get.cpp) \* — Which of the four stat banks keeps a stat, by its id
- [`game_stat_limits.cpp`](game_stat_limits.cpp) \* — Each game stat's maximum and its new-game default
- [`game_state.cpp`](game_state.cpp) \* — The saved game
- [`game_state_item_storage.cpp`](game_state_item_storage.cpp) \* — GameState's item storage: the new game's reset and starting rucksack, then the rucksack, the toolbar, the five storage pieces (the Tool Box, the Refrigerator, the Cabinet, the Beauty Box and the Quality Improver) and the selected tool slot
- [`game_state_record_banks.cpp`](game_state_record_banks.cpp) \* — The grids of the field records: the ranch, the greenhouse, the rice field, the mushroom logs and the mine floor
- [`game_stats_daily_refresh.cpp`](game_stats_daily_refresh.cpp) \* — The nightly game-stat refresh
- [`records_object.cpp`](records_object.cpp) \* — The records object: the obfuscated stat bank behind the assets book and the Wi-Fi ranking, the two grids of rank records, the ranking week and last-submission dates

\* our name for it: the original file's is unknown.
