# Untested: Input

What the tests of [Input](../systems/input.md) don't notice, for each source. [README.md](README.md) says how to read it.

## `src/system/input/input.cpp`

| Function | What can change unnoticed |
|---|---|
| `input_touch_start` | a number one higher (3 places); a number one lower (2 places); a number that becomes 0 (2 places); the call to `TP_WaitBusy` left out |
| `input_update` | a condition reversed; a value not stored (6 places); a number one higher |
| `input_state_reset` | a value not stored (5 places) |

## `src/system/input/TouchManager.cpp`

| Function | What can change unnoticed |
|---|---|
| `TouchManager::row_add` | a number one lower |
| `TouchManager::update_gated` | a number one lower; a number that becomes 0 |
