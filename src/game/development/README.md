# game/development

Island development: buildings, the build schedule, forage, the panel of the upgrades

Notes: docs/systems/development.md.

Files ([how to read the list](../../README.md#original-files)):

- [`build_schedule_conditions.cpp`](build_schedule_conditions.cpp) \* — The building schedule's condition lists
- [`build_schedule_stats.cpp`](build_schedule_stats.cpp) \* — The building schedule's game stats: BuildSchedule::update_stats and list_for_stage (game/development/BuildSchedule.hpp declares them)
- [`BuildSchedule.cpp`](BuildSchedule.cpp) — Island development schedule: loads its data
- [`Structure.cpp`](Structure.cpp) — A forage pickup on the field
- [`StructureData.cpp`](StructureData.cpp) — The forage: where, what and how much (dropData.bin)
- [`SubExtension.cpp`](SubExtension.cpp) — Upper screen: the building-extension pages

\* our name for it: the original file's is unknown.
