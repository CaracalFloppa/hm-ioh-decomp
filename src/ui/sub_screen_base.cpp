/* sub_screen_base.cpp: the upper screen's BG base, the class the Sub* panels derive from: it
 * clears the BG screen buffers and draws right-aligned numbers. */
#include "ui/sub_screen_base.hpp"

#include <nitro/gx/gx_load.h>
#include <nitro/gx/gx_vramcnt.h>
#include <nitro/mi/dma.h>
#include <nitro/mi/memory.h>

#include "common/heap.h"
#include "common/types.h"

#include "system/render/gx_display_init.hpp"
#include "system/sprite/screen_entries_copy.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* Take the sub BG bank, clear the sub BG VRAM, give the bank back and clear the
 * four BG screen buffers. `mask` is the buffers this screen uploads. */
SubScreenBase::SubScreenBase(u8 mask)
{
    bg_mask = mask;
    GX_DisableBankForSubBG();
    GX_SetBankForLCDC(GX_VRAM_LCDC_C);
    MI_CpuClearFast((void *)HW_LCDC_VRAM_C, HW_VRAM_C_SIZE);
    GX_SetBankForSubBG(GX_VRAM_SUB_BG_128_C);
    gx_planes_enable_and_bg_scroll_reset(0);
    MI_DmaFill32(3, bg_screen_buffers, 0, sizeof(bg_screen_buffers));
}

/* Clear the buffers and upload the ones this screen owns. */
SubScreenBase::~SubScreenBase()
{
    MI_DmaFill32(3, bg_screen_buffers, 0, sizeof(bg_screen_buffers));
    if (bg_mask & SUB_SCREEN_BG0)
        GXS_LoadBG0Scr(bg_screen_buffers[SUB_LAYER_BG0], 0, BG_SCREEN_VISIBLE_BYTES);
    if (bg_mask & SUB_SCREEN_BG1)
        GXS_LoadBG1Scr(bg_screen_buffers[SUB_LAYER_BG1], 0, BG_SCREEN_VISIBLE_BYTES);
    if (bg_mask & SUB_SCREEN_BG2)
        GXS_LoadBG2Scr(bg_screen_buffers[SUB_LAYER_BG2], 0, BG_SCREEN_VISIBLE_BYTES);
    if (bg_mask & SUB_SCREEN_BG3)
        GXS_LoadBG3Scr(bg_screen_buffers[SUB_LAYER_BG3], 0, BG_SCREEN_VISIBLE_BYTES);
}

/* `number` right-aligned, up to three digits, at tile (x, y) of BG buffer `layer`: glyph
 * `first_digit` + digit from `gfx_table`, one width x height tile cell per digit. */
void SubScreenBase::draw_number(unsigned int number, int x, int y, u8 width, u8 height,
                                XbbTable *gfx_table, u8 first_digit, u8 layer)
{
    int digit;
    int below_100 = -1;
    int ones = -1;

    /* Three digits at most: from 1000 the hundreds digit indexes past the ten digit cells. */
    if (number >= 100) {
        digit = (s32)number / 100;
        screen_entries_copy(gfx_table->data_at(first_digit + digit),
                            bg_screen_buffers[layer] + bg_screen_entry(x - 2, y), width, height);
        below_100 = (s16)(number - digit * 100);
    }
    if (number >= 10) {
        if (below_100 == -1)
            below_100 = (s16)number;
        digit = below_100 / 10;
        screen_entries_copy(gfx_table->data_at(first_digit + digit),
                            bg_screen_buffers[layer] + bg_screen_entry(x - 1, y), width, height);
        ones = (s16)(below_100 - digit * 10);
    }
    if (ones == -1)
        ones = (s16)number;
    screen_entries_copy(gfx_table->data_at(first_digit + ones),
                        bg_screen_buffers[layer] + bg_screen_entry(x, y), width, height);
}
