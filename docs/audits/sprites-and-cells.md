# Boundary audit: sprites-and-cells

The checklist of the known bug classes for the files of [sprites-and-cells](../systems/sprites-and-cells.md). Each row is a site whose shape matches a class; its verdict is the reviewer's: `safe:` and why the value stays in range, or `bug:` and what goes wrong (the function at fault has a `BUG:` comment). A `safe:` verdict names its kind: `guarded` (the code checks), `data` (retail's data never reaches it) or `callers` (retail's callers never pass it); each `data` / `callers` one is an invariant in the system page's "For modders" section.

Classes: unsigned-sub (an unsigned subtraction compared, divided or used as an index), calendar-wrap (a date or time moved with no wrap), small-counter (an 8 / 16-bit counter with no cap), table-index (a table indexed by an unchecked value), divide (by a value that may be zero), count-index (a pointer table indexed by a value never compared with the count kept beside it), zero-wrap (an unsigned count taken down and then tested for 0: from 0 it wraps to its maximum).

## `src/system/render/widget_renderer.cpp`

No sites.

## `src/system/sprite/bitmap_to_tiles.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `bitmap_to_tiles` | table-index | `dst[dst_offset] = src[src_index]` | src[src_index]: src_index counted up in a loop that only the data ends | safe: callers: its one caller, Font's glyph upload, passes 16 x 16 pixels: the loop ends after width * height / 2 = 128 bytes, and s walks the same 16 x 16 bitmap's 128 bytes (the system page's For modders) |
| `bitmap_inset_to_tiles` | table-index | `dst[out] = src[src_index]` | src[src_index]: src_index (from the parameter width) unchecked | safe: callers: its one caller, SubRecipe's recipe sheet, passes 32 x 32 pixels: s walks the inner 24 x 24 block of the 512-byte bitmap (the system page's For modders) |

## `src/system/sprite/screen_entries_copy.cpp`

No sites.

## `src/system/sprite/sprite_engine.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `ObjStream::anim_at` | table-index | `return (ObjStreamAnim *)((u8 *)bank + bank->offsets[index])` | offsets[index]: index unchecked | safe: data: init passes the animation number its screen asks for in its own .knce file; every screen passes its file's animation enums, inside the file's animation count (the system page's For modders) |
| `ObjStream::cell_at` | table-index | `return (u8 *)bank + bank->offsets[id]` | offsets[id]: id unchecked | safe: data: id is the current record's cell id, read from the .knce file's animation (the system page's For modders) |
| `ObjStream::select_record` | table-index | `record_id = anim->records[index].id` | records[index]: index unchecked | safe: data: advance selects the next record only while it is below the animation's count, init selects 0, restart the animation's restart_record from the file (the system page's For modders) |
| `ObjStream::select_record` | table-index | `record_length = anim->records[index].length << 12` | records[index]: index unchecked | safe: data: advance selects the next record only while it is below the animation's count, init selects 0, restart the animation's restart_record from the file (the system page's For modders) |
| `sprite_layer_submit` | table-index | `SpriteLayer *layer = &g_sprite_layer_state.layers[index]` | layers[index]: index unchecked | safe: callers: every caller passes layer 1 of the three (the system page's For modders) |
| `sprite_layer_submit` | small-counter | `layer->after_head_count++` | after_head_count is u16 | safe: guarded: a submit with node_count at 127 returns before it counts, and the layer's two counts add up to at most the nodes submitted since the last sprite_layer_reset |

## `src/system/sprite/sprite_obj_char_shift_get.cpp`

No sites.

## `src/system/sprite/sprite_transfer_queue_append.cpp`

No sites.

## `src/system/sprite/unknown_class.cpp`

No sites.

