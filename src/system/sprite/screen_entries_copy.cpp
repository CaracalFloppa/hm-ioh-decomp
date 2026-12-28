/* screen_entries_copy.cpp: the sub screen's BG screen buffers, and the copy that puts a block of
 * screen entries (an icon) into one of them. */
#include "system/sprite/screen_entries_copy.hpp"

#include <nitro/mi/memory.h>

// --------------------
// DATA
// --------------------

/* 32-byte aligned for the DMA fills and copies that clear the buffers and move them to BG VRAM. */
u16 bg_screen_buffers[BG_SCREEN_BUFFERS][BG_SCREEN_ENTRIES] ATTRIBUTE_ALIGN(32);

// --------------------
// FUNCTIONS
// --------------------

/* Copy `height` rows of `width` screen entries, packed in `src`, into a BG screen at `dst`. */
void screen_entries_copy(void *src, u16 *dst, int width, int height)
{
    int i;
    int size = width * 2;

    for (i = 0; i < height; i++) {
        MIi_CpuCopy16(src, dst, size);
        src = (char *)src + size;
        dst += BG_SCREEN_WIDTH;
    }
}
