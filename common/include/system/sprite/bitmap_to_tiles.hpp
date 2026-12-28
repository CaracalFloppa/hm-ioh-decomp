/* bitmap_to_tiles.hpp: a bitmap rearranged into 8x8 characters. */
#ifndef IOH_BITMAP_TO_TILES_HPP
#define IOH_BITMAP_TO_TILES_HPP

/* A 4bpp character: TILE_PIXELS x TILE_PIXELS pixels, two pixels a byte, so a row of
 * TILE_ROW_BYTES. */
#define TILE_PIXELS 8
#define PIXELS_PER_BYTE 2
#define TILE_ROW_BYTES (TILE_PIXELS / PIXELS_PER_BYTE)
#define TILE_BYTES (TILE_PIXELS * TILE_ROW_BYTES)

void bitmap_inset_to_tiles(const unsigned char *src, unsigned char *dst, int width, int height);
void bitmap_to_tiles(const unsigned char *src, unsigned char *dst, int width, int height);

#endif
