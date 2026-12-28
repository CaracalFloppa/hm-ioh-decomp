# Displays and rendering

The field, the menus and the title are on the lower screen, and the upper one shows a panel that goes with them. The two
are drawn in different ways. The DS has one 3D engine, and the game gives it to the lower screen, where even the flat
pictures and the text are drawn as 3D polygons. The upper screen is plain 2D: backgrounds and hardware sprites.

## A frame

1. **Update.** The scene empties its three drawing lists, then the objects move. The brightness fades step.
2. **Render.** The objects put into the lists what they want drawn, and the scene draws the lists. If the update took
   longer than 33.3 ms, there is no render in this frame, and the last picture stays.
3. **V-blank**, after a rendered frame. New pictures go to video memory, the sprites of both screens to the hardware.

| List | Holds | Drawn in the field |
|---|---|---|
| `BillboardDrawList` | textured rectangles: icons, letters, the crops | first, in the order they came |
| `WidgetList` | animated cells: the player, buttons, effects | second |
| `ModelList` | [3D models](models-3d.md) | last |

What is in front is decided by depth, not by this order. The first two lists and the models are described in
[sprites and cells](sprites-and-cells.md) and [3D models](models-3d.md).

## The light

Outdoors the light has a color for each part of the day, and other colors when it is cloudy, drizzles,
rains or snows; a typhoon and a blizzard keep the usual ones. In the last hour of a part
it slides over to the next one's (`FieldScene::day_light_update`). In the rooms it is white. Models, and the sprites and
cells that are marked as lit, take the color.

## The fades

| Fade | What | Used for |
|---|---|---|
| brightness fade (`brightness_fade_start`) | the hardware's brightness of one whole screen, from or to black or white | the scripts |
| `ScreenFade`, on the `FadeOverlay` | a colored picture over the lower screen, more or less see-through | the scripts, and the darkened field behind a window |

Each takes a speed. A brightness fade has 16 steps; a `ScreenFade` has the same rule with steps of 2 (its `alpha`).

| Speed | Steps |
|---|---|
| -n | one every n + 1 frames |
| 0 | one each frame |
| n | n + 1 each frame |

## Video memory

Every scene sets up the displays the same way (`gx_display_init_main`, `gx_display_init_sub`):

| Bank | For |
|---|---|
| A, B, D | textures of the lower screen (0x60000 bytes) |
| E, F | their palettes |
| G | a background in front of the 3D picture (BG3) |
| C | backgrounds of the upper screen |
| I | sprites of the upper screen |

`CellVramTrans` keeps Nintendo's managers for this memory. A picture that is loaded is only put on a list, of up to
400, and copied in the next V-blank.

## Edges

- A brightness fade that is asked for while the screen still has one is ignored. A `ScreenFade` replaces the one that
  runs.
- `BRIGHTNESS_FADE_WAIT` changes nothing and never ends; only `brightness_fade_stop` ends it.
- While a brightness fade runs, each step waits for the V-blank by itself (`brightness_fade_step`).

## For modders

The [boundary audit](../audits/rendering.md) lists each unchecked access.

- The screen of a brightness fade is `FADE_SCREEN_SUB` (0) or `FADE_SCREEN_MAIN` (1). Nothing checks it.
- `brightness_fade_step` is for `brightness_fade_update` alone: it steps whichever screen that loop has set.
- A picture stored as a 2D sheet of characters (mapping type 0) is less than 256 characters wide and high. The table of
  texture sizes ends there.
- Set up the displays only while a scene starts. `game_app_display_reset` clears all video memory.

## The code

Start with `FieldScene::render` and `GameApp::run`.

| File | What |
|---|---|
| `src/system/render/gx_display_init.cpp` | the display set-up, the light's color |
| `src/system/sprite/cellVramTrans.cpp` | `CellVramTrans` |
| `src/system/sprite/brightness_fade.cpp` | the brightness fades |
| `src/system/sprite/fade_overlay.cpp`, `screen_fade.cpp` | `FadeOverlay`, `ScreenFade` |
| `src/system/render/world_to_screen.cpp` (made by `kiloflop setup`) | where a point of the world is on the screen |
| `src/main/FarmMain.cpp` | the frame loop, the V-blank |
