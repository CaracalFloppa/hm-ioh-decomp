/* bitmap_to_tiles.cpp: a 4bpp bitmap, `width` pixels (width / 2 bytes) per row and `height` rows,
 * rearranged into 8x8 characters (32-byte tiles: eight 4-byte rows) for a 2D character file.
 * Font.cpp's glyph blit converts its glyph buffer with bitmap_to_tiles, SubRecipe.cpp the
 * ingredient icon's sheet with bitmap_inset_to_tiles. */
#include "system/sprite/bitmap_to_tiles.hpp"

// --------------------
// CONSTANTS
// --------------------

/* bitmap_inset_to_tiles: the border left out on each side, and both sides together. */
#define INSET_BORDER 4
#define INSET_BORDERS (2 * INSET_BORDER)

// --------------------
// FUNCTIONS
// --------------------

/* The whole bitmap, tile by tile, left to right, then the next band of eight rows. */
void bitmap_to_tiles(const unsigned char *src, unsigned char *dst, int width, int height)
{
    unsigned char row = 0;
    int base = 0;
    int column = 0;
    int src_offset = 0;
    int dst_offset = 0;
    int src_index;
    int i;
    int stride;
    int adjust;
    int total = (width * height) / PIXELS_PER_BYTE;

    if (total <= 0)
        return;
    adjust = (width / TILE_PIXELS) * TILE_ROW_BYTES;
    stride = width / PIXELS_PER_BYTE;
    adjust = stride * TILE_PIXELS - adjust;
    do {
        src_index = src_offset;
        for (i = 0; i < TILE_ROW_BYTES; i++, src_index++) {
            dst[dst_offset] = src[src_index];
            dst_offset++;
        }
        row++;
        src_offset += stride;
        if (row == TILE_PIXELS) {
            column += TILE_ROW_BYTES;
            base += TILE_ROW_BYTES;
            if (column == stride) {
                base += adjust;
                column = 0;
            }
            src_offset = base;
            row = 0;
        }
    } while (dst_offset < total);
}

/* The bitmap inside a 4-pixel border (the inner (width - 8) x (height - 8) block), each band of
 * tiles followed by one blank tile, the rest of the `width` x `height` character area cleared. */
void bitmap_inset_to_tiles(const unsigned char *src, unsigned char *dst, int width, int height)
{
    unsigned char row;
    int src_index;
    int band;
    int column;
    int src_offset;
    int k;
    int out;
    int cleared;

    row = 0;
    band = (width * INSET_BORDER) / PIXELS_PER_BYTE + INSET_BORDER / PIXELS_PER_BYTE;
    column = 0;
    out = 0;
    src_offset = band;
    while (out < width * (height - INSET_BORDERS) / PIXELS_PER_BYTE) {
        src_index = src_offset;
        for (k = 0; k < TILE_ROW_BYTES; k++, src_index++) {
            dst[out] = src[src_index];
            out++;
        }
        src_offset += width / PIXELS_PER_BYTE;
        row++;
        if (row == TILE_PIXELS) {
            band += TILE_ROW_BYTES;
            column += TILE_ROW_BYTES;
            if (column == (width - INSET_BORDERS) / PIXELS_PER_BYTE) {
                column = 0;
                band += (width / PIXELS_PER_BYTE) * TILE_PIXELS -
                        (width / TILE_PIXELS) * TILE_ROW_BYTES + TILE_ROW_BYTES;
                for (cleared = 0; cleared < TILE_BYTES; cleared++) {
                    dst[out] = 0;
                    out++;
                }
            }
            src_offset = band;
            row = 0;
        }
    }
    while (out < width * height / PIXELS_PER_BYTE) {
        dst[out] = 0;
        out++;
    }
}
