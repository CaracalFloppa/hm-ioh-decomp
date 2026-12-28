# Untested: The field and its objects

What the tests of [The field and its objects](../systems/field.md) don't notice, for each source. [README.md](README.md) says how to read it.

## `src/game/field/field_object.cpp`

| Function | What can change unnoticed |
|---|---|
| `FieldObject::touched` | a number one higher (2 places) |

No session enters the destructor of `FieldObject`.

## `src/game/field/map3d.cpp`

- `Map3d::~Map3d()`, the copy that doesn't free the map's memory: nothing calls it. A map is always deleted, and that is the
  other copy, which the sessions test.

**In the game:** with a number one higher in `Map3d::objects_load`, on a map with several touchable objects, part of the hit area of the first is wrong.

**In the game:** with a value not stored in `Map3d::target_under_screen_point`, a tap on an object of the map misses it, or hits in the wrong place.

| Function | What can change unnoticed |
|---|---|
| `Map3d::lot_load` | the call to `File::init` left out |
| `Map3d::locator_event_id` | a number one higher |
| `Map3d::objects_load` | a number one higher |
| `Map3d::target_under_screen_point` | a value not stored |

## `src/game/player/motion.cpp`

| Function | What can change unnoticed |
|---|---|
| `MotionCellSet::create` | a condition reversed |
| `MotionCellSet::release` | a condition reversed (2 places); the call to `operator delete[]` left out; a value not stored |
| `MotionCellSet::cells_animation_create` | a value not stored (2 places); a number one lower |
| `MotionCellSet::cell_data` | a number one higher |
| `MotionCellSet::cell_sequence_set` | a value not stored |

No session enters `MotionCellSet::create_from_array`, `HeapArray<Cell*>::begin`, `HeapArray<Cell*>::end` or the destructors of
`HeapArray<Cell*>`, `MotionCellSet` and `FixedArray<Cell*>`.

## `src/game/player/PlayerMotion.cpp`

No session enters the destructor of `PlayerMotion`.
