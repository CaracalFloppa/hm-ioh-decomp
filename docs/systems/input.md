# Input

Once a frame the game reads the buttons and the touch screen into a few globals, and everything else looks there. A
screen with several things to touch also has a `TouchManager`, which decides which of them a touch belongs to. How the
buttons move the player is in [field.md](field.md).

## Buttons and stylus

`input_update` runs at the start of every frame:

| Global | Holds |
|---|---|
| `g_keys_held` | the buttons that are down (`PAD_BUTTON_*`, `PAD_KEY_*`) |
| `g_keys_pressed`, `g_keys_released` | the buttons that went down or up in this frame |
| `g_touch_x`, `g_touch_y` | where the stylus is, or was last, in pixels |
| `g_touch_flags` | down, pressed in this frame, released in this frame, repeat (`TouchFlag`) |

A stylus held down repeats: first on its 13th frame, then every 4th. The buttons are counted the same way, but no code
reads their repeat.

The touch screen is sampled four times a frame, and the newest good sample counts. With no calibration in the DS's
settings the game stops at start-up. While the DS is closed the globals are cleared
([main loop](main-loop-and-scenes.md)).

## Touching a screen

Each thing that can be touched is a `MenuWidget`, and its row in the screen's `TouchManager` has a rectangle and a key.
The rows are in order of their keys, and the lower key comes first:

1. The rows of the lowest key are asked whether the touch is on them, then those of the next key, and so on.
2. After the first key with a touched row the asking stops.
3. The rows of all later keys are told that the touch is elsewhere.

So what lies on top needs the lower key. `TouchManager::update_gated` leaves the update out while either screen fades.

## Edges

- A rectangle includes both its ends, so it is one pixel wider and higher than its size says.
- Two touched rows with the same key are both pressed.
- A row that was deactivated can't be enabled again; it leaves the list at the end of the next update. While the
  manager is switched off nothing leaves the list.
- A touch can be lost for a frame ([bugs](../bugs.md), `input_update`).

## For modders

The [boundary audit](../audits/input.md) lists each unchecked access.

- A key stays below 0xFFFF, the key of the list's end.
- A row's width and height are bytes: 255 at most.
- Another button for something is a test of `g_keys_pressed`. Look first at what else reads that button on the same
  screen, since nothing marks a press as used.

## The code

Start with `input_update`, then `TouchManager::update`.

| File | What |
|---|---|
| `src/system/input/input.cpp` | the buttons and the stylus, each frame |
| `src/system/input/input_touch_init.cpp` | the touch screen's start-up and calibration |
| `src/system/input/TouchManager.cpp`, `touch_manager_row.cpp` | `TouchManager`, `TouchManagerRow` |
| `src/ui/menu_widget.cpp` | `MenuWidget`: one thing to touch, and what a touch makes of it |
