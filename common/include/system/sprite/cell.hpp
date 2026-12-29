/* cell.hpp: Cell, an animated picture of several sprites (NitroSystem's cell animation), drawn
 * through the widget list. A CellSprite (system/sprite/sprite_types.hpp) is one still textured
 * quad. */
#ifndef IOH_CELL_H
#define IOH_CELL_H

#include <nnsys/g2d/g2d_Renderer.h>
#include <nnsys/g2d/g2d_Image.h>
#include <nnsys/g2d/fmt/g2d_Cell_data.h>
#include <nnsys/g2d/fmt/g2d_Anim_data.h>

#include "common/types.h"
#include "game/items/item_stack.hpp"

/* Cell::draw_flags: how the widget list ticks and draws a cell (WidgetList::add / update /
 * draw_cell). */
enum CellFlag {
    CELL_HIDDEN = 0x01, /* draw_cell skips it */
    /* The scene's light color as its diffuse color, else white (the fireflies clear it). */
    CELL_LIT = 0x02,
    CELL_ANIM_PAUSED = 0x04, /* update does not tick its cell animation */
    /* In a world scene, drawn in front of the scene (SCREEN_SPACE_DEPTH), as BillboardDrawList
     * draws a CellSprite without CELL_SPRITE_WORLD; every constructor but
     * cell_create_files_transfer sets it. */
    CELL_SCREEN_SPACE = 0x08,
    CELL_POLYGON_ID_1 = 0x10, /* drawn with polygon id 1 instead of 0 */
    /* In a world scene, each of its sprites sits 0.05 behind the one before (the renderer's
     * sprite z offset), and while the list has a focus its own depth grows by 0.5 each draw (the
     * player's motion cell). */
    CELL_DEPTH_STEPPED = 0x40,
    CELL_WATER_EDGE = 0x80, /* set on EFFECT_WATER_EDGE's cell; no code tests it */
    CELL_ONSCREEN_ONLY =
        0x100 /* add drops it while it is more than 32 pixels off the screen (48 below) */
};

#define CELL_ALPHA_OPAQUE 31 /* Cell::alpha, 0 (clear) .. 31 */
#define CELL_ALPHA_HALF 15   /* about half see-through: the animals' mood icons and shadows */

struct Cell {
    /* the OAM count of the cell bank's first cell (every constructor); nothing reads it */
    u16 first_cell_oam_count;
    u16 unk_02; /* every constructor clears it; nothing reads it */
    fx32 scale_x;
    fx32 scale_y;
    fx32 x; /* on the screen, in pixels (set_position) */
    fx32 y;
    fx32 world_z; /* the world z of the position (set_world_position) */
    fx32 z;       /* the depth it is drawn at (set_depth) */
    u16 sequence; /* sequence_set */
    u8 alpha;     /* 0 .. CELL_ALPHA_OPAQUE */
    u8 unk_1F;
    u8 anims_key_type;
    u8 chr_key_type;
    u8 cells_key_type;
    void *chr_data;     /* the NCBR character file's data */
    void *palette_data; /* the NCLR palette file's data */
    void *cells_data;   /* the NCER cell bank's data (cell_file_load) */
    void *anims_data;   /* the NANR animation bank's data (anim_file_load) */
    u32 chr_key;
    /* The cell bank's largest character transfer (szByteMax), 0 without one. */
    u32 vram_transfer_size;
    u32 cells_key;
    s32 transfer_state_handle; /* the CellVramTrans state (state_handle_acquire), -1 without one */
    u32 anims_key;
    NNSG2dCellDataBank *cell_bank;       /* the cell bank, in cells_data */
    NNSG2dAnimBankData *anim_bank;       /* the animation bank, in anims_data */
    NNSG2dCellAnimation *cell_animation; /* what plays the bank's sequence; 0 for a still cell */
    NNSG2dCharacterData *character;      /* the NCGR character data (image_cache_load_transfer) */
    NNSG2dImageProxy image_proxy; /* the character image in VRAM (image_cache_load_transfer) */
    u32 vram_key;                 /* the image's texture VRAM key (image_cache_load_transfer) */
    NNSG2dImagePaletteProxy palette_proxy; /* palette_cache_load_transfer */
    u32 palette_key;
    NNSG2dRendererInstance renderer; /* cell_renderer_init */
    NNSG2dRenderSurface surface;     /* the renderer's one target (cell_renderer_init) */
    u16 draw_flags;                  /* CellFlag */

    /* The setters and queries. */
    void start_animation();
    void sequence_set(u16 index);
    void set_animation_speed(fx32 speed);
    bool animation_active() const;
    bool sequence_loops(int index) const;
    void set_depth(int z);
    void set_z(int z);
    void set_position(int x, int y);
    int set_world_position(VecFx32 *pos);
    void set_world_position(int x, int y, int z);
    void draw_flags_set(u16 mask);
    void draw_flags_assign(u16 value);
    void draw_flags_clear(u16 mask);
    /* Releases the cell's cache entries and frees it; the loaded buffers are freed too unless
     * keep_buffers is set. A null cell is ignored. */
    static void release(Cell *cell, int keep_buffers);

    /* The item boxes' slot circle: play the circle's animation for the item class and hold state
     * (the equipment slots' form also for the selected slot); a null cell is ignored. Defined in
     * item_circle.cpp. */
    void rucksack_circle_play(ItemClass item_class, int hold_state);
    void equip_circle_play(ItemClass item_class, int hold_state, int selected);
};

IOH_CHECK_OFFSET(Cell, first_cell_oam_count, 0x00);
IOH_CHECK_OFFSET(Cell, unk_02, 0x02);
IOH_CHECK_OFFSET(Cell, scale_x, 0x04);
IOH_CHECK_OFFSET(Cell, scale_y, 0x08);
IOH_CHECK_OFFSET(Cell, x, 0x0C);
IOH_CHECK_OFFSET(Cell, y, 0x10);
IOH_CHECK_OFFSET(Cell, world_z, 0x14);
IOH_CHECK_OFFSET(Cell, z, 0x18);
IOH_CHECK_OFFSET(Cell, sequence, 0x1C);
IOH_CHECK_OFFSET(Cell, alpha, 0x1E);
IOH_CHECK_OFFSET(Cell, anims_key_type, 0x20);
IOH_CHECK_OFFSET(Cell, chr_key_type, 0x21);
IOH_CHECK_OFFSET(Cell, cells_key_type, 0x22);
IOH_CHECK_OFFSET(Cell, chr_data, 0x24);
IOH_CHECK_OFFSET(Cell, palette_data, 0x28);
IOH_CHECK_OFFSET(Cell, cells_data, 0x2C);
IOH_CHECK_OFFSET(Cell, anims_data, 0x30);
IOH_CHECK_OFFSET(Cell, chr_key, 0x34);
IOH_CHECK_OFFSET(Cell, vram_transfer_size, 0x38);
IOH_CHECK_OFFSET(Cell, cells_key, 0x3C);
IOH_CHECK_OFFSET(Cell, transfer_state_handle, 0x40);
IOH_CHECK_OFFSET(Cell, anims_key, 0x44);
IOH_CHECK_OFFSET(Cell, cell_bank, 0x48);
IOH_CHECK_OFFSET(Cell, anim_bank, 0x4C);
IOH_CHECK_OFFSET(Cell, cell_animation, 0x50);
IOH_CHECK_OFFSET(Cell, character, 0x54);
IOH_CHECK_OFFSET(Cell, image_proxy, 0x58);
IOH_CHECK_OFFSET(Cell, vram_key, 0x7C);
IOH_CHECK_OFFSET(Cell, palette_proxy, 0x80);
IOH_CHECK_OFFSET(Cell, palette_key, 0x94);
IOH_CHECK_OFFSET(Cell, renderer, 0x98);
IOH_CHECK_OFFSET(Cell, surface, 0x130);
IOH_CHECK_OFFSET(Cell, draw_flags, 0x178);
IOH_CHECK_SIZE(Cell, 0x17C);

/* The cell factories (Cell::release is their counterpart). The data ones take the four graphics
 * files already in memory (character, palette, cell bank, animation bank) and the names they are
 * cached under; the file ones take the four paths and load them. x and y are pixels.
 * cell_create_files_transfer's cell copies each animation frame's characters to VRAM as it shows,
 * the others keep them all there. */
Cell *cell_create_data(void *chr, void *pltt, void *cells, const char *chr_name,
                       const char *pltt_name, const char *cells_name, short x, short y);
Cell *cell_create_data_animated(void *chr, void *pltt, void *cells, void *anims,
                                const char *chr_name, const char *pltt_name, const char *cells_name,
                                const char *anims_name, short x, short y);
Cell *cell_create_files_transfer(const char *chr_path, const char *pltt_path,
                                 const char *cells_path, const char *anims_path, short x, short y);
Cell *cell_create_files(const char *chr_path, const char *pltt_path, const char *cells_path,
                        const char *anims_path, short x, short y);

#endif
