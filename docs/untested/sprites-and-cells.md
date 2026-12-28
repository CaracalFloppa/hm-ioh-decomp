# Untested: Sprites and cells

What the tests of [Sprites and cells](../systems/sprites-and-cells.md) don't notice, for each source. [README.md](README.md) says how to read it.

## `src/system/sprite/bitmap_to_tiles.cpp`

| Function | What can change unnoticed |
|---|---|
| `bitmap_to_tiles` | a number one higher (2 places) |
| `bitmap_inset_to_tiles` | a number one higher; a value not stored (2 places); a condition reversed |

## `src/system/sprite/sprite_obj_char_shift_get.cpp`

| Function | What can change unnoticed |
|---|---|
| `sprite_obj_char_shift_get` | a number one higher (2 places); a condition reversed (2 places); a number one lower; a number that becomes 0; a large constant one higher |

## `src/system/sprite/sprite_engine.cpp`

| Function | What can change unnoticed |
|---|---|
| `ObjStream::inactive` | a condition reversed |
| `sprite_oam_shadow_flush` | the call to `DC_FlushRange` left out |
| `sprite_oam_shadow_clear` | the call to `DC_InvalidateRange` left out |
| `ObjStream::select_record` | a number that becomes 0 |

## `src/system/sprite/unknown_class.cpp`

No session enters the destructor of `UnkClass_02057578`.

## `src/system/sprite/sprite_transfer_queue_append.cpp`

The tests notice every change that was tried here, and they enter its one function.

## `src/system/sprite/screen_entries_copy.cpp`

The tests notice every change that was tried here, and they enter its one function.

## `src/system/render/widget_renderer.cpp`

| Function | What can change unnoticed |
|---|---|
| `cell_renderer_init` | a value not stored (2 places) |
