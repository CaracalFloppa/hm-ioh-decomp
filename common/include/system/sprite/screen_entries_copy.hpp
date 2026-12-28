/* screen_entries_copy.hpp: the sub screen's BG screen buffers and the copy into them
 * (screen_entries_copy.cpp). */
#ifndef IOH_SCREEN_ENTRIES_COPY_HPP
#define IOH_SCREEN_ENTRIES_COPY_HPP

#include "common/types.h"

/* A BG screen is 32 tiles wide (GBATEK "BG Map Data": a 256-pixel row of 8-pixel tiles); a
 * bg_screen_buffers screen holds BG_SCREEN_ENTRIES entries, 64 rows. */
#define BG_SCREEN_WIDTH 32
#define BG_SCREEN_ENTRIES 0x800
#define BG_SCREEN_BUFFERS 4 /* one per sub-screen BG layer (SubScreenBg) */
/* The bytes of the 24 rows the screen shows, the part of a buffer that is uploaded. */
#define BG_SCREEN_VISIBLE_BYTES (BG_SCREEN_WIDTH * 24 * sizeof(u16))

/* The sub screen's four BG screen buffers, one per layer: the screens draw into them and copy
 * each to its layer's VRAM (GXS_LoadBG<n>Scr). SubScreenBase's bg_mask bits (SubScreenBg) pick
 * the screens. An entry is a tile number with its flips and palette (GBATEK "BG Map Data"). */
extern u16 bg_screen_buffers[BG_SCREEN_BUFFERS][BG_SCREEN_ENTRIES];

void screen_entries_copy(void *src, u16 *dst, int width, int height);

#endif
