# Sprites and cells

Everything flat that you see is one of three things. On the lower screen a **sprite** is one still picture (a crop, an
item, a letter), and a **cell** is an animated one, put together from pieces (the player, a button, a puff of dust). On
the upper screen an **OBJ stream** does what a cell does, with the hardware's own sprites.

| | Class | Drawn by |
|---|---|---|
| sprite | `CellSprite` | `BillboardDrawList` |
| cell | `Cell` | `WidgetList` |
| OBJ stream | `ObjStream` | the sprite layers of the upper screen |

[Rendering](rendering.md) tells when the lists are drawn.

## Sprites

A `CellSprite` has a picture and a palette, a place on the screen or in the world, and flags: hidden, lit, tinted,
scrolling (`CellSpriteFlag`). `sprite_create_screen` and `sprite_create_world` make one, and `item_icon_sprite_create`
makes an item's icon.

`BillboardDrawList::submit` leaves out hidden sprites, works out where a world sprite is on the screen, and leaves it
out when it isn't on it. The sprites are drawn in the order they came; only the title screen sorts them by depth.

## Cells

A `Cell` has a picture, a palette, a bank that says how the pieces fit together, and usually an animation. Its files are
Nintendo's ([nitro_2d](../formats/nitro_2d.md)). `cell_create_files` loads them from the cartridge, `cell_create_data` and
`cell_create_data_animated` take them from a loaded [XBB file](files-and-archives.md).

The player has far more pictures than fit into video memory. The `_transfer` constructors make a cell that copies only
the pictures of the present step, each time the step changes.

`WidgetList::add` takes a cell for this frame, `update` moves the animations on, `render` draws.

## Loaded pictures

Sprites and cells load through four caches (`src/system/filesystem/loader.cpp`), so that a picture is in video memory
only once however many use it:

| Cache | Entries | Holds |
|---|---|---|
| `g_image_cache` | 192 | pictures |
| `g_palette_cache` | 192 | palettes |
| `g_cell_cache` | 128 | cell banks |
| `g_anim_cache` | 128 | animations |

A picture is known by its file name **without the folder**. Each entry counts its users, and the last one to leave frees
it.

## The upper screen

The panels draw straight into the 2D engine:

- **Sprites.** A panel gives its OBJ streams to a sprite layer each frame (`sprite_layer_submit`). The layer is turned
  into a list of hardware sprites (`sprite_layer_drain`), which goes to the hardware in the V-blank
  (`sprite_oam_shadow_flush`).
- **Text** is drawn into a background ([text and fonts](text-and-fonts.md)).
- **Small pictures** are copied into a background too (`screen_entries_copy`, `bitmap_to_tiles`).

An OBJ stream's animation is in a `.knce` file and its pictures in a `.knch` file ([nitro_2d](../formats/nitro_2d.md)).

## Edges

- The upper screen has room for 127 submitted streams in a frame. Those past it are dropped, and so are those that are
  off the screen. The streams of a frame share 96 hardware sprites (`sub_oam_shadow`); one that doesn't fit is left out.

## For modders

The [boundary audit](../audits/sprites-and-cells.md) lists each unchecked access.

- Give a new picture a name no other file has, in any folder. While one of two files with the same name is loaded, the
  caches give it to whoever asks for the other.
- `sprite_layer_submit` takes a layer 0 to 2. The game uses 1.
- An `ObjStream` trusts its `.knce` file: ask only for an animation the file has, and let its records name only cells
  that are there.
- Keep the pictures in the `.knch` file, as the game does. If the `.knce` file has pictures of its own, the stream draws
  what happens to be in video memory: it asks for the copy, but nothing carries it out.
- `bitmap_to_tiles` and `bitmap_inset_to_tiles` take widths and heights that are multiples of 8, the second at least 16.
- `Cell::release` asks whether to keep the buffers. Pass 1 when the pictures came from a loaded XBB file, which still
  owns them, and 0 when the cell loaded its own files.

## The code

Start with `BillboardDrawList::submit`, then `WidgetList`.

| File | What |
|---|---|
| `src/system/sprite/sprite.cpp` | `CellSprite`, `BillboardDrawList` |
| `src/system/sprite/cell.cpp` | `Cell` |
| `src/system/render/widget_list.cpp`, `widget_renderer.cpp` | `WidgetList` and how a cell is drawn |
| `src/system/filesystem/loader.cpp` | the four caches |
| `src/system/sprite/sprite_engine.cpp` | `ObjStream`, the sprite layers |
| `src/system/sprite/screen_entries_copy.cpp`, `bitmap_to_tiles.cpp` | small pictures on the upper screen |
