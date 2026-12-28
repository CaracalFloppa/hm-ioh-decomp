# Untested: Inhabitants and schedules

What the tests of [Inhabitants and schedules](../systems/npcs.md) don't notice, for each source. [README.md](README.md) says how to read it.

## `src/game/npcs/npc_action_pattern_walker.cpp`

| Function | What can change unnoticed |
|---|---|
| `NpcActionPatternWalker::NpcActionPatternWalker` | a value not stored |
| `NpcActionPatternWalker::~NpcActionPatternWalker` | a value not stored |
| `NpcActionPatternWalker::apply_step` | a call left out; a large constant one higher |
| `NpcActionPatternWalker::step` | the call to `NpcWalkBehavior::idle_pose` left out |
| `NpcActionPatternWalker::can_be_touched` | a number one higher |

No session enters `NpcActionPatternWalker::at_target` or the destructor of `NpcActionPatternWalker`.

## `src/game/npcs/gift_reaction.cpp`

| Function | What can change unnoticed |
|---|---|
| `item_reaction_get` | a number one higher |

## `src/game/npcs/Inhabitant.cpp`

| Function | What can change unnoticed |
|---|---|
| `Inhabitant::Inhabitant` | a large constant one higher |
| `Inhabitant::set_shadow_visible` | a condition reversed |
| `Inhabitant::setup` | the call to `GameState::inhabitant_talked_here_set` left out |
| `Inhabitant::build_model` | a value not stored |
| `Inhabitant::path_clear` | the call to `VEC_Normalize` left out |
| `Inhabitant::step_blocked` | a number one higher |

No session enters `Inhabitant::vblank` or the destructor of `Inhabitant`.

## `src/game/npcs/npc_walk_behavior.cpp`

| Function | What can change unnoticed |
|---|---|
| `NpcWalkBehavior::speed` | a number one higher (2 places); a large constant one higher; a large constant one lower |

No session enters the destructor of `NpcWalkBehavior`.

## `src/game/npcs/InhabitantManager.cpp`

**In the game:** with a number one lower in `InhabitantManager::touch_select`, a tap on an inhabitant while a script runs without a text box starts their talk, which replaces the script.

| Function | What can change unnoticed |
|---|---|
| `InhabitantManager::InhabitantManager` | a value not stored |
| `InhabitantManager::touch_update` | the call to `InhabitantManager::player` left out |
| `InhabitantManager::touch_select` | a value not stored; a number one lower |
| `InhabitantManager::presence_arrive` | the call to `GameState::inhabitant_neglect_set` left out |
| `InhabitantManager::presence_update_all` | the call to `AppearData::AppearData` left out |
| `InhabitantManager::scheduled_map_get` | the number 1,800 one higher |

No session enters the destructors of `InhabitantManager` and `Singleton<InhabitantManager>`.

## `src/game/npcs/ActionPattern.cpp`

| Function | What can change unnoticed |
|---|---|
| `ActionPattern::load` | a number one higher (3 places) |

## `src/game/npcs/npc_goto.cpp`

| Function | What can change unnoticed |
|---|---|
| `NpcGoto::facing_restore_tick` | a number one higher |
| `NpcGoto::start` | a condition reversed; a value not stored |
| `NpcGoto::NpcGoto` | a value not stored (3 places) |
| `NpcGoto::arrive` | the call to `NpcWalkBehavior::idle_pose` left out |
| `NpcGoto::can_be_touched` | a number one lower; a number one higher |

## `src/game/npcs/npc_schedule_follower.cpp`

| Function | What can change unnoticed |
|---|---|
| `NpcScheduleFollower::wander_start` | a number one higher (3 places); a value not stored (2 places); a condition reversed |
| `NpcScheduleFollower::wander_radius` | a number that becomes 0; a number one higher; a condition reversed |
| `NpcScheduleFollower::facing_restore_tick` | a value not stored; a number one higher |
| `NpcScheduleFollower::walk` | a call left out |

No session enters `NpcScheduleFollower::can_be_touched`.
