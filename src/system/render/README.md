# system/render

3D and display: model.cpp (models and the model list), effects, light, the GX display set-up, the cell draw list and its renderer, world-to-screen

Notes: docs/systems/rendering.md, docs/systems/models-3d.md and docs/systems/effects.md.

Files ([how to read the list](../../README.md#original-files)):

- [`Effect.cpp`](Effect.cpp) — One-shot field effects
- [`effect_manager.cpp`](effect_manager.cpp) \* — The effect manager
- [`gx_display_init.cpp`](gx_display_init.cpp) \* — The display set-up
- [`model.cpp`](model.cpp) — 3D model lists and model loading
- [`texture_size.cpp`](texture_size.cpp) \* — Texture sizes from sizes in tiles, the palette's transparent-color switch, and a class nothing uses
- [`widget_list.cpp`](widget_list.cpp) \* — WidgetList, the cells queued for drawing this frame: queueing (add), the animation tick (update) and the draw pass (render, draw_cell)
- [`widget_renderer.cpp`](widget_renderer.cpp) \* — The cell renderer's setup and its surface callbacks
- `world_to_screen.cpp` *(made by `kiloflop setup`)* \* — the world-to-screen projection, the game's own fast-memory (ITCM) copy of NitroSystem's NNS_G3dWorldPosToScrPos

\* our name for it: the original file's is unknown.
