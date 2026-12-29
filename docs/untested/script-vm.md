# Untested: Scripts and events

What the tests of [Scripts and events](../systems/script-vm.md) don't notice, for each source. [README.md](README.md) says how to read it.

## `src/game/script/script_item_list.cpp`

| Function | What can change unnoticed |
|---|---|
| `ScriptItemList::ScriptItemList` | a number one higher |
| `ScriptItemList::clear` | a number one higher (3 places) |
| `ScriptItemList::add` | a number one higher |
| `ScriptItemList::remove` | a number one higher (3 places) |
| `FixedList<FieldObject*, 50>::begin` | a number one higher |

No session enters `FixedList<FieldObject*, 50>::operator[]`, `FixedList<FieldObject*, 50>::empty`, `FixedList<FieldObject*,
50>::end`, `FixedList<FieldObject*, 50>::begin` or the destructors of `FixedList<FieldObject*, 50>` and
`FixedArray<FieldObject*>`.

## `src/game/script/script_vm.cpp`

| Function | What can change unnoticed |
|---|---|
| `ScriptVm::ScriptVm` | a number one higher; a value not stored (2 places) |
| `ScriptVm::parse` | a condition reversed |
| `ScriptJumpEntry* lower_bound<ScriptJumpEntry*, int, ScriptJumpKeyLess>` | a number one higher |

No session enters `ScriptVm::close` or the destructors of `FixedStack<int, 100>` and `ScriptVm`.

## `src/game/script/DSFarmScriptPlayer.cpp`

| Function | What can change unnoticed |
|---|---|
| `DSFarmScriptPlayer::~DSFarmScriptPlayer` | a value not stored; a number one higher; the call to `ScriptItemList::~ScriptItemList` left out |
| `DSFarmScriptPlayer::start_event` | a number one higher; the call to `DC_FlushRange` left out (2 places) |

No session enters `DSFarmScriptPlayer::event_start_hook`, `DSFarmScriptPlayer::closed` or the destructors of `ResourceBank` and
`DSFarmScriptPlayer`.

## `src/game/script/Properties.cpp`

| Function | What can change unnoticed |
|---|---|
| `Properties::Properties` | a number one lower |
| `Properties::~Properties` | the call to `Properties::remove_all` left out; the call to `ObjectNode::operator delete` left out |
| `Properties::remove` | a value not stored |
| `Properties::create_row` | a number one lower |
| `Properties::update_row` | the call to `Cell::set_world_position` left out |
| `Properties::step_row` | a value not stored |
| `Properties::axis_step` | a number one higher |
| `Properties::free_slot` | a number one higher |

No session enters the destructor of `Properties`.
