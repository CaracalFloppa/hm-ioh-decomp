# system/sprite

2D: cells, sprites, the OBJ stream engine, fades

Notes: docs/systems/sprites-and-cells.md.

Files ([how to read the list](../../README.md#original-files)):

- [`bitmap_to_tiles.cpp`](bitmap_to_tiles.cpp) \* — A 4bpp bitmap, `width` pixels (width / 2 bytes) per row and `height` rows, rearranged into 8x8 characters (32-byte tiles: eight 4-byte rows) for a 2D character file
- [`brightness_fade.cpp`](brightness_fade.cpp) \* — The master-brightness fades of the two screens (FADE_SCREEN_MAIN, _SUB): a fade to or from black or white, stepped once a frame by brightness_fade_update, or a plain wait (the other modes)
- [`cell.cpp`](cell.cpp) — Cell (2D sprite) object: creation, setup and release
- [`cellVramTrans.cpp`](cellVramTrans.cpp) — Cell VRAM-transfer object
- [`fade_overlay.cpp`](fade_overlay.cpp) \* — The fade overlay, the one global FadeOverlay that holds the FADE screen sprite and the ScreenFade running on it
- [`screen_entries_copy.cpp`](screen_entries_copy.cpp) \* — The sub screen's BG screen buffers, and the copy that puts a block of screen entries (an icon) into one of them
- [`screen_fade.cpp`](screen_fade.cpp) \* — The color fade over the field
- [`sprite.cpp`](sprite.cpp) — Sprite and 3D draw-object creation
- [`sprite_engine.cpp`](sprite_engine.cpp) \* — The 2D sprite engine
- [`sprite_obj_char_shift_get.cpp`](sprite_obj_char_shift_get.cpp) \* — How far apart two OBJ character names are in VRAM, by the display's mapping mode
- [`sprite_transfer_queue_append.cpp`](sprite_transfer_queue_append.cpp) \* — The queue of the character copies to VRAM that the sprite engine asks for
- [`unknown_class.cpp`](unknown_class.cpp) \* — A class of unknown purpose and its one global object (no tag, string or caller names it)

\* our name for it: the original file's is unknown.
