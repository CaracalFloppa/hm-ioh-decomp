/* sub_screen_base.hpp: SubScreenBase, the upper-screen base the Sub* screens derive from. */
#ifndef IOH_SUB_SCREEN_BASE_H
#define IOH_SUB_SCREEN_BASE_H

#include "common/types.h"

#include "system/filesystem/xbb_file.hpp"
#include "system/sprite/screen_entries_copy.hpp"

/* SubScreenBase::bg_mask's bits: the BG screen buffers a screen owns (bg_screen_buffers[0..3]),
 * which its vblank uploads to the sub engine's BG0..BG3 and the destructor clears and uploads once
 * more. */
enum SubScreenBg {
    SUB_SCREEN_BG0 = 0x01,
    SUB_SCREEN_BG1 = 0x02,
    SUB_SCREEN_BG2 = 0x04,
    SUB_SCREEN_BG3 = 0x08,
};

/* The sub engine's BG layers as indices: bg_screen_buffers[SUB_LAYER_BG2] is the screen
 * GXS_LoadBG2Scr uploads to BG2, the buffer SUB_SCREEN_BG2's bit owns. */
enum SubScreenLayer {
    SUB_LAYER_BG0,
    SUB_LAYER_BG1,
    SUB_LAYER_BG2,
    SUB_LAYER_BG3,
};

/* The BG base of the upper-screen Sub* panels: the constructor clears the sub engine's BG memory
 * and the four screen buffers, the destructor clears the buffers again and uploads the ones the
 * panel owns. */
struct SubScreenBase {
    SubScreenBase(u8 mask);
    virtual ~SubScreenBase();
    /* A right-aligned decimal `number` (up to three digits) at tile (x, y) of BG buffer `layer`,
     * glyph `first_digit` + digit from `gfx_table`, each glyph width x height tiles
     * (screen_entries_copy). `number` is spelled unsigned int, not u32: in a source that includes
     * NitroSDK headers first, u32 is unsigned long, which would declare a different overload. */
    virtual void draw_number(unsigned int number, int x, int y, u8 width, u8 height,
                             XbbTable *gfx_table, u8 first_digit, u8 layer);

    u8 bg_mask; /* SubScreenBg bits: the BG buffers the panel owns */
};

IOH_CHECK_OFFSET(SubScreenBase, bg_mask, 0x04);
IOH_CHECK_SIZE(SubScreenBase, 0x08);

/* The screen entry of tile (x, y): its index in a bg_screen_buffers screen. */
inline int bg_screen_entry(int x, int y)
{
    return x + y * BG_SCREEN_WIDTH;
}

/* A tile position on a BG screen, or a size there (in tiles). */
struct BgTilePos {
    int x;
    int y;

    /* The position's screen entry, or -1 past the buffer (no caller tests for it); the entry just
     * past the end is returned as it is. */
    int screen_entry() const
    {
        int entry = bg_screen_entry(x, y);
        if (entry > BG_SCREEN_ENTRIES)
            entry = -1;
        return entry;
    }
};

#endif /* IOH_SUB_SCREEN_BASE_H */
