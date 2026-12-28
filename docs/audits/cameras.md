# Boundary audit: cameras

The checklist of the known bug classes for the files of [cameras](../systems/cameras.md). Each row is a site whose shape matches a class; its verdict is the reviewer's: `safe:` and why the value stays in range, or `bug:` and what goes wrong (the function at fault has a `BUG:` comment). A `safe:` verdict names its kind: `guarded` (the code checks), `data` (retail's data never reaches it) or `callers` (retail's callers never pass it); each `data` / `callers` one is an invariant in the system page's "For modders" section.

Classes: unsigned-sub (an unsigned subtraction compared, divided or used as an index), calendar-wrap (a date or time moved with no wrap), small-counter (an 8 / 16-bit counter with no cap), table-index (a table indexed by an unchecked value), divide (by a value that may be zero), count-index (a pointer table indexed by a value never compared with the count kept beside it), zero-wrap (an unsigned count taken down and then tested for 0: from 0 it wraps to its maximum).

## `src/game/field/Game.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `FieldScene::light_channel_get` | table-index | `case GX_LIGHT_RED: level = table[day_phase][GX_LIGHT_RED]` | table[day_phase]: day_phase unchecked | safe: callers: day_light_update passes game_clock_day_phase(), which returns one of the four DAY_PHASE values, and (that + 1) % DAY_PHASE_COUNT; both tables have DAY_PHASE_COUNT rows |
| `FieldScene::light_channel_get` | table-index | `case GX_LIGHT_GREEN: level = table[day_phase][GX_LIGHT_GREEN]` | table[day_phase]: day_phase unchecked | safe: callers: day_light_update passes game_clock_day_phase(), which returns one of the four DAY_PHASE values, and (that + 1) % DAY_PHASE_COUNT; both tables have DAY_PHASE_COUNT rows |
| `FieldScene::light_channel_get` | table-index | `case GX_LIGHT_BLUE: level = table[day_phase][GX_LIGHT_BLUE]` | table[day_phase]: day_phase unchecked | safe: callers: day_light_update passes game_clock_day_phase(), which returns one of the four DAY_PHASE values, and (that + 1) % DAY_PHASE_COUNT; both tables have DAY_PHASE_COUNT rows |

## `src/game/field/scene_camera.cpp`

No sites.

## `src/game/minigames/minigame_scene.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `MinigameScene::ui_layer_z` | table-index | `return ui_layer_z_table[layer]` | ui_layer_z_table[layer]: layer unchecked | safe: callers: its callers are CellHandle::create, SpriteHandle::create and create_sized, whose every caller passes a SCENE_UI_LAYER_* constant (SpriteEffectNode's layer comes from IconNode, SCENE_UI_LAYER_TOP), all below SCENE_UI_LAYER_COUNT, the table's six rows |

## `src/system/render/world_to_screen.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `world_to_screen` | divide | `FX_InvAsync(w)` | FX_InvAsync by w | safe: callers: w is 0 only for a point in the plane of a camera with perspective. The field's projection has a fixed w (1, and 1024 from the first picture on). In the minigames two places ask: a petted animal's head and the touch on a sheep. For these the distance was worked out from the camera tables and the models' boxes, not measured in a running game. At rest every petted animal's box ends at least 2.1 units before the camera's plane (chick and lamb are the nearest), and at least 3 in the closing pose; an animation may reach a little past the box. The sheep run within 15 units of the middle, where the box's nearest corner is still about half a unit before the plane; the point asked about is the body's node, not that corner (a sheep that has not come in waits at 1000, 1000, far behind the camera, and lands beside the screen). Nothing checks it: the divider does not fault, it answers -1 (GBATEK, "DS Maths", DIV0), both quotients round to 0, and the point is given as the middle of the view, on the screen |

