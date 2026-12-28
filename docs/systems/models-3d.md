# 3D models

The island, its buildings and the animals of the minigames are 3D models. The player, the inhabitants and the animals on
the field are flat pictures that stand among them ([sprites and cells](sprites-and-cells.md)). This page is about the
models; how the field puts models and pictures into one frame is in [rendering](rendering.md).

## A model

A `ModelInstance` is one model that can be drawn: the loaded file, up to **four animations**, a position, a size and a
rotation. Several instances can share one loaded file (`shares_buffer`), as when a map has the same thing in several
places. The files are Nintendo's ([nitro_3d](../formats/nitro_3d.md)), and so is the library that draws them.

| Function | Does |
|---|---|
| `model_load_file(path)` | loads a model |
| `model_attach_anm_file` | loads a model with an animation |
| `ModelInstance::add_anm`, `set_anm_slot` | add an animation in the next place, or in a given one |

## Drawing

Each frame the objects put their models into `ModelList` (`push`). `push_if_visible` first tests the model's box against
the view and leaves out what is off the screen. The scene then draws the list and empties it for the next frame.

| Who | Its models |
|---|---|
| `Map3d` | the map, the things that stand on it, the doors ([the map](maps.md)) |
| the minigames | the animal, the milking machine, the wool ([minigames](minigames.md)) |

## Edges

- `add_anm` and `set_anm_slot` do nothing without an animation.
- `set_anm_slot` adds 1 to the number of animations even when it replaces one.

## For modders

The [boundary audit](../audits/models-3d.md) lists each unchecked access.

- A fifth animation writes over the fields behind the four. Nothing checks it.
- The texture of a scrolling sprite (`CELL_SPRITE_SCROLL`) has at most 256 pixels in the direction it scrolls. A larger
  one jumps, because the counter is a signed byte.

## The code

Start with `ModelInstance` in `src/system/render/model.cpp`.

| File | What |
|---|---|
| `src/system/render/model.cpp` | `ModelInstance`, `ModelList` |
| `src/game/field/map3d.cpp` | `Map3d` |
| `src/game/minigames/` | the minigames' models |
| `src/lib/nns/g3d/` (made by `kiloflop setup`) | Nintendo's 3D library |
