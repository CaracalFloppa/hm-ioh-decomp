# game/npcs

Inhabitants: schedules, appear data, the inhabitant actors and walks, gift reactions

Notes: docs/systems/npcs.md.

Files ([how to read the list](../../README.md#original-files)):

- [`ActionPattern.cpp`](ActionPattern.cpp) — NPC action patterns: loads the pattern data
- [`AppearData.cpp`](AppearData.cpp) — NPC appearance data: when and where each character appears
- [`gift_reaction.cpp`](gift_reaction.cpp) \* — How an inhabitant reacts to an item given to them: the inhabitants' gift preferences
- [`Inhabitant.cpp`](Inhabitant.cpp) — A resident on the field: model, walking, facing, talking
- [`inhabitant_of_model.cpp`](inhabitant_of_model.cpp) \* — The character a model shows: the event models (npc_is_event_model) map through the file's table, any other id is its own character
- [`InhabitantManager.cpp`](InhabitantManager.cpp) — The inhabitants: schedules, live list, touch selection
- [`npc_action_pattern_walker.cpp`](npc_action_pattern_walker.cpp) \* — An inhabitant's walk through an action pattern, the NpcWalkBehavior NpcActionPatternWalker
- [`npc_goto.cpp`](npc_goto.cpp) \* — An inhabitant's walk to a point, the NpcWalkBehavior NpcGoto
- [`npc_model.cpp`](npc_model.cpp) \* — A character's model and name by npc id: its model name (npc_model_name_get), its cell set count (npc_cell_set_count_get), its display name (npc_name_format) and, for the player's two tool models (NPC_PLAYER_M_TOOL, NPC_PLAYER_W_TOOL), the cell set of each cell (npc_cell_set_ids_get)
- [`npc_places.cpp`](npc_places.cpp) \* — The place id of each map index and two small class tables
- [`npc_schedule_follower.cpp`](npc_schedule_follower.cpp) \* — An inhabitant's walk behavior at its schedule point, the NpcWalkBehavior NpcScheduleFollower
- [`npc_walk_behavior.cpp`](npc_walk_behavior.cpp) \* — The walk behaviors' abstract base NpcWalkBehavior
- [`schedule.cpp`](schedule.cpp) — NPC schedules: entry expansion

\* our name for it: the original file's is unknown.
