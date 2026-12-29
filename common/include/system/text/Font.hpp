/* The game font: the glyphs rom/font/FontIndex.bin (16x16) and FontIndex2.bin (8x16), the codes
 * they stand for (rom/font/font2x2.bin and font1x2.bin), the text palettes (the .NCLR files in
 * rom/font/), and Font, which decodes text and draws the glyphs. */
#ifndef IOH_FONT_HPP
#define IOH_FONT_HPP

#include <nnsys/g2d/g2d_Image.h>

#include "common/types.h"

class File;
struct CellSprite;

/* The text palettes, by their .NCLR names in rom/font/: a glyph's `color`
 * (Font::glyph_sprite_create, FontManager::add_text / add_number). */
enum FontColor {
    FONT_WINDOW,
    FONT_BLUE,
    FONT_RED,
    FONT_MENU_YELLOW,
    FONT_MENU_WHITE,
    FONT_BLUE02,
    FONT_GREEN,
    FONT_WINDOW_RED,
    FONT_WINDOW_BLUE,
    FONT_BLACKBACK_WHITE,
    FONT_TODAY,
    FONT_PALETTE_COUNT
};

/* A text token's kind (Font::text_token_size): its byte count, or 0 for an '@' control code,
 * which takes TEXT_CONTROL_BYTES. */
enum TextTokenKind {
    TEXT_TOKEN_CONTROL = 0,  /* '@' and its code */
    TEXT_TOKEN_ONE_BYTE = 1, /* a 1-byte code: an 8x16 glyph (font1x2.bin) */
    TEXT_TOKEN_TWO_BYTE = 2, /* a Shift-JIS code: a 16x16 glyph (font2x2.bin) */
};

/* A control token's length: '@' and its code byte (Font::text_token_decode). */
#define TEXT_CONTROL_BYTES 2

/* Font::glyph_blit's character slots, four characters each, slot `index` from character 4 * index +
 * 1 on BG0 and 4 * index on BG1. A text BG screen entry names 1024 characters (NitroSDK's
 * GX_SCRFMT_TEXT_CHARNAME_MASK, 0x3FF), so the slots from FONT_GLYPH_SLOTS on start over, from
 * character FONT_WRAP_FIRST_CHAR. */
#define FONT_GLYPH_SLOTS 0x100
#define FONT_WRAP_FIRST_CHAR 3

/* The font renderer: it decodes text and draws the glyphs, as sprites or as background
 * characters. The glyphs and palettes themselves are shared (font_load_common). */
struct Font {
    Font();
    virtual ~Font();

    /* the TextTokenKind of the token at `text` */
    TextTokenKind text_token_size(unsigned char *text);
    int glyph16_lookup(u16 *key);                /* a 2-byte code's index in font2x2.bin, or 0 */
    int glyph8_lookup(unsigned char *character); /* a 1-byte code's index in font1x2.bin, or 0 */
    /* One text token at `cursor`: its kind to *len, its glyph (or control code) to *out; the
     * byte count, -1 at the end. */
    int text_token_decode(unsigned char *cursor, s16 *out, unsigned char *len);
    /* Glyph sprite `out` for glyph `token` (`token_len` 2: a 16x16 glyph, else 8x16) at (x, y)
     * with palette `color` and depth `depth`. */
    void glyph_sprite_create(CellSprite *out, int token, int token_len, u8 x, u8 y, u8 color,
                             u8 depth);
    /* Glyph `token` (`width` 2: 16x16, 1: 8x16) as characters from `index` on: with `on_bg0`, into
     * BG0 with its screen entries at tile (x, y) in palette row `palette_row`, else into BG1 only
     * (`index`: FONT_GLYPH_SLOTS). */
    void glyph_blit(int token, u32 width, u8 x, u8 y, u8 palette_row, u32 index, u8 on_bg0);
    void glyph_release(CellSprite *glyph); /* its VRAM, then its pixel block */
    void text_layer_clear();               /* clear the sub screen's BG0 text layer */

    u32 unk_04; /* no code touches it */
};

IOH_CHECK_SIZE(Font, 0x08);

/* A whole file loaded into a heap buffer. */
struct FontFile {
    FontFile(const char *path);
    virtual ~FontFile();

    u8 *image; /* the file image */
    u32 size;  /* its byte count */
};

IOH_CHECK_OFFSET(FontFile, image, 0x04);
IOH_CHECK_OFFSET(FontFile, size, 0x08);
IOH_CHECK_SIZE(FontFile, 0x0C);

/* One text palette: the palette proxy palette_cache_load fills, its cache handle and key;
 * Font::glyph_sprite_create copies them into each glyph sprite. */
struct FontPalette {
    NNSG2dImagePaletteProxy proxy;
    u8 *palette_data; /* palette_cache_load result */
    u32 vram_key;     /* palette_cache_release_by_vram_key in font_free */
};

IOH_CHECK_OFFSET(FontPalette, palette_data, 0x14);
IOH_CHECK_OFFSET(FontPalette, vram_key, 0x18);
IOH_CHECK_SIZE(FontPalette, 0x1C);

/* FontIndex.bin, open while the 16x16 glyphs are read one at a time (the index not loaded). */
extern File font_index_file;

void font_free(void);
void font_load_common(void);
void font_load_index(void);
void font_load_index_streamed(void);
void font_unload_all(void);
void font_unload_streamed(void);

#endif
