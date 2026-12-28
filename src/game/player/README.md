# game/player

The player: Player / PlayerUser, motion, collapse, the field-tool action

Notes: docs/systems/player-condition.md, docs/systems/field-tools.md and docs/systems/field.md.

Files ([how to read the list](../../README.md#original-files)):

- [`motion.cpp`](motion.cpp) — The motion cells of the field's actors: the inhabitants, the animals and others
- [`player_base.cpp`](player_base.cpp) \* — The player in the field: the queue of actions and what each does, the walk over the ground and the hop, the ride, the held item, the tools' marks and Stamina, sleep and the day's payout, the two gauges, sounds and footsteps, and what the accessories change
- [`player_collapse_handle.cpp`](player_collapse_handle.cpp) \* — Counts a collapse when a gauge is empty and starts its event
- [`player_tool_swing.cpp`](player_tool_swing.cpp) \* — The swing of a field tool
- [`PlayerMotion.cpp`](PlayerMotion.cpp) — The player's motion cells
- [`PlayerUser.cpp`](PlayerUser.cpp) — The player character the user controls

\* our name for it: the original file's is unknown.
