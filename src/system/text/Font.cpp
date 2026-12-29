/* Font.cpp: the game font: the glyph indexes and code tables it loads, the text palettes, the
 * renderer's token decoder and glyph lookups and the glyph release.
 *
 * The renderer is the class Font (constructor and destructors here); it, FontFile and FontPalette
 * are in system/text/Font.hpp. */
#include "system/filesystem/File.hpp"
#include "system/text/Font.hpp"

#include <nitro/gx/gx_load.h>
#include <nitro/mi/memory.h>
#include <nitro/os/ARM9/cache.h>
#include <nitro/os/common/tick.h>
#include <nnsys/gfd/VramManager/gfd_TexVramMan_Types.h>
#include <nnsys/gfd/VramTransferMan/gfd_VramTransferManager.h>

#include "common/heap.h"

#include "system/filesystem/loader.hpp"
#include "system/render/texture_size.hpp"
#include "system/sprite/bitmap_to_tiles.hpp"
#include "system/sprite/cell.hpp"
#include "system/sprite/sprite_types.hpp"
#include "system/text/Msg.hpp"
#include "system/text/sjis.hpp"

// --------------------
// CONSTANTS
// --------------------

/* The sub screen's BG0 text map: one screen entry (u16) per 8x8 tile of the 256x192 screen. */
#define FONT_TEXT_MAP_SIZE (GX_LCD_SIZE_X / 8 * (GX_LCD_SIZE_Y / 8) * sizeof(u16))

/* A glyph's pixels, 4 bits each: 16x16 for a two-byte code, 8x16 for a one-byte one. */
#define GLYPH16_BYTES 128
#define GLYPH8_BYTES 64

/* A character slot of Font::glyph_blit holds a 16x16 glyph: four characters. */
#define FONT_SLOT_BYTES GLYPH16_BYTES

// --------------------
// DATA
// --------------------

/* The eleven text palettes (font_load_common loads them, font_free frees them). */
static FontPalette *font_palettes[FONT_PALETTE_COUNT];
/* FontIndex.bin, kept open while its 16x16 glyphs are read one at a time
 * (font_load_index_streamed). */
File font_index_file;
/* The text palettes' files, by FontColor. */
static const char *font_palette_paths[FONT_PALETTE_COUNT] = {
    /* FONT_WINDOW */ "rom/font/window.NCLR",
    /* FONT_BLUE */ "rom/font/font_blue.NCLR",
    /* FONT_RED */ "rom/font/font_red.NCLR",
    /* FONT_MENU_YELLOW */ "rom/font/font_menu_yellow.NCLR",
    /* FONT_MENU_WHITE */ "rom/font/font_menu_white.NCLR",
    /* FONT_BLUE02 */ "rom/font/font_blue02.NCLR",
    /* FONT_GREEN */ "rom/font/font_green.NCLR",
    /* FONT_WINDOW_RED */ "rom/font/font_window_red.NCLR",
    /* FONT_WINDOW_BLUE */ "rom/font/font_window_blue.NCLR",
    /* FONT_BLACKBACK_WHITE */ "rom/font/font_blackback_white.NCLR",
    /* FONT_TODAY */ "rom/font/font_today.NCLR",
};
/* rom/font/font1x2.bin: the 1-byte codes (Font::glyph8_lookup). */
static FontFile *font_codes8;
/* FontIndex.bin's 16x16 glyphs (font_load_index). */
static u8 *font_glyphs16;
/* The glyph indexes: FontIndex.bin (16x16 glyphs) and FontIndex2.bin (8x16). */
static const char *font_index_path = "rom/font/FontIndex.bin";
static const char *font_index2_path = "rom/font/FontIndex2.bin";
/* rom/font/font2x2.bin: the 2-byte codes (Font::glyph16_lookup). */
static FontFile *font_codes16;
/* FontIndex2.bin's 8x16 glyphs (font_load_common). */
static u8 *font_glyphs8;
/* 1: FontIndex.bin is in memory (font_load_index); 0: its glyphs stream from font_index_file. */
static bool font_index_loaded;

// --------------------
// FUNCTIONS
// --------------------

Font::Font()
{
}

Font::~Font()
{
}

/* The kind of the text token at `text` (TextTokenKind), told by its first byte: '@' starts a
 * control code, a Shift-JIS lead byte a two-byte code. */
TextTokenKind Font::text_token_size(unsigned char *text)
{
    unsigned char lead_byte = *text;

    if (lead_byte == '@') {
        return TEXT_TOKEN_CONTROL;
    }
    if (lead_byte >= SJIS_LEAD_KANJI2_FIRST) {
        return TEXT_TOKEN_TWO_BYTE;
    }
    if (lead_byte > SJIS_LEAD_SYMBOLS_FIRST - 1 &&
        lead_byte < SJIS_LEAD_KANJI1_LAST + 1) { /* rows 1..62 */
        return TEXT_TOKEN_TWO_BYTE;
    }
    return TEXT_TOKEN_ONE_BYTE;
}

/* The index of a 2-byte code in the 16x16 code table, or 0. */
int Font::glyph16_lookup(u16 *key)
{
    FontFile *file = font_codes16;
    /* BUG: size is the table's byte count but p steps 2 bytes, so a code missing from the table is
     * searched for through twice the table, past its end; a match out there gives a glyph past
     * FontIndex.bin. Four of the shipped texts have such a code, two codes in all: a stray 0x81
     * before a "?" in three (message bank 38 entry 0, bank 97 entry 11, bank 98 entry 102), and a
     * Windows-1252 apostrophe (0x92) before an "s" in one (bank 121 entry 5700). The stray byte
     * takes the character after it into its code. In the field neither code finds a match, so each
     * shows glyph 0, a blank, and the "?" or the "s" is lost. */
    unsigned int count = file->size;
    u16 *codes = (u16 *)file->image;
    unsigned int i;

    for (i = 0; i < count; i++) {
        if (*key == *codes++)
            return (int)i;
    }
    return 0;
}

/* The index of a 1-byte code in the 8x16 code table, or 0. */
int Font::glyph8_lookup(unsigned char *character)
{
    FontFile *file = font_codes8;
    unsigned int count = file->size;
    unsigned char *codes = file->image;
    unsigned int i;

    for (i = 0; i < count; i++) {
        if (*character == *codes++)
            return (int)i;
    }
    return 0;
}

/* FontFile's constructor: load the whole file at `path`. */
FontFile::FontFile(const char *path)
{
    File file;

    file.open(path);
    image = new ("Font.cpp(153)") u8[file.length()];
    file.read(file.length(), image);
    size = file.length();
}

/* Free the file image. */
FontFile::~FontFile()
{
    delete[] image;
}

/* Decode one text token at `cursor`: its kind (text_token_size) goes to *len, its glyph (or
 * control code) to *out. Returns the byte count, -1 at the end of the text. */
int Font::text_token_decode(unsigned char *cursor, s16 *out, unsigned char *len)
{
    TextTokenKind kind;
    /* its address is taken for glyph16_lookup; each case starts by clearing it */
    unsigned int token;

    if (*cursor == 0)
        return -1;
    kind = text_token_size(cursor);
    *len = kind;
    switch (*len) {
    case TEXT_TOKEN_CONTROL:
        token = 0;
        token = (unsigned char)cursor[0] << 8;
        token |= (unsigned char)cursor[1];
        *out = token;
        return TEXT_CONTROL_BYTES;
    case TEXT_TOKEN_TWO_BYTE:
        token = 0;
        token = (unsigned char)cursor[1] << 8;
        token |= (unsigned char)cursor[0];
        *out = glyph16_lookup((u16 *)&token);
        return SJIS_CHAR_BYTES;
    case TEXT_TOKEN_ONE_BYTE:
        *out = glyph8_lookup(cursor);
        return 1;
    }
    return 0;
}

void Font::glyph_sprite_create(CellSprite *out, int token, int token_len, u8 x, u8 y, u8 color,
                               u8 depth)
{
    typedef u8 Glyph16[GLYPH16_BYTES];
    typedef u8 Glyph8[GLYPH8_BYTES];
    int size;
    int center_x;
    int center_y;

    if (token_len == TEXT_TOKEN_TWO_BYTE) {
        if (font_index_loaded == true) {
            out->image_data = new u8[sizeof(Glyph16)];
            size = sizeof(Glyph16);
            out->image_attr.sizeS = GX_TEXSIZE_S16;
            MI_CpuCopy8(((const Glyph16 *)font_glyphs16)[token], out->image_data, size);
        } else {
            out->image_data = new u8[sizeof(Glyph16)];
            size = sizeof(Glyph16);
            out->image_attr.sizeS = GX_TEXSIZE_S16;
            font_index_file.seek(token * sizeof(Glyph16), FS_SEEK_SET);
            font_index_file.read(size, out->image_data);
        }
    } else if (token_len == TEXT_TOKEN_ONE_BYTE) {
        out->image_data = new u8[sizeof(Glyph8)];
        size = sizeof(Glyph8);
        out->image_attr.sizeS = GX_TEXSIZE_S8;
        MI_CpuCopy8(((const Glyph8 *)font_glyphs8)[token], out->image_data, size);
    }
    DC_FlushRange(out->image_data, size);

    out->palette_data = font_palettes[color]->palette_data;
    out->palette_key = font_palettes[color]->vram_key;
    out->palette = font_palettes[color]->proxy;

    out->chr = 0;
    center_y = y + 8;
    center_x = x + token_len * 4;
    out->rect.set_wrapper(center_x, center_y, token_len * 8, 16, 0, 0, CELL_ALPHA_OPAQUE);

    out->world.x = center_x << FX32_SHIFT;
    out->world.y = center_y << FX32_SHIFT;
    out->world.z = 0;
    out->draw_size_x = out->rect.w;
    out->draw_size_y = out->rect.h;
    image_attr_pltt_use_set(&out->image_attr, 0);
    out->image_attr.sizeT = GX_TEXSIZE_T16;
    out->image_attr.fmt = GX_TEXFMT_PLTT16;
    out->image_attr.bExtendedPlt = FALSE;
    out->image_attr.mappingType = GX_OBJVRAMMODE_CHAR_2D;
    out->z = depth << FX32_SHIFT;
    out->draw_flags = 0;

    out->vram_key = NNS_GfdAllocTexVram(size, FALSE, 0);
    NNS_GfdRegisterNewVramTransferTask(NNS_GFD_DST_3D_TEX_VRAM, NNS_GfdGetTexKeyAddr(out->vram_key),
                                       out->image_data, size);

    if (token_len == TEXT_TOKEN_TWO_BYTE && !font_index_loaded)
        font_index_file.seek_top();
}

/* Draw glyph `token` (`width` 2: 16x16, 1: 8x16) as characters from `index` on: with `on_bg0`,
 * into BG0's characters with its screen entries at tile (x, y) in palette row `palette_row`,
 * else into BG1's characters only. A slot takes four characters: slot `index` is characters 4 *
 * index + 1 on, a slot from FONT_GLYPH_SLOTS on 4 * (index - FONT_GLYPH_SLOTS) +
 * FONT_WRAP_FIRST_CHAR on. That is BG0; on BG1 slot `index` is characters 4 * index on. */
void Font::glyph_blit(int token, u32 width, u8 x, u8 y, u8 palette_row, u32 index, u8 on_bg0)
{
    u8 *glyphs;
    u32 size;
    u32 tile_count;
    u16 *screen;
    int i;
    u8 *glyph;
    u8 *chars;
    u32 tile = index << 2;

    if (width == TEXT_TOKEN_TWO_BYTE) {
        size = GLYPH16_BYTES;
        tile_count = 4;
        glyphs = font_glyphs16;
    } else if (width == TEXT_TOKEN_ONE_BYTE) {
        size = GLYPH8_BYTES;
        tile_count = 2;
        glyphs = font_glyphs8;
    } else {
        return;
    }

    screen = new ("Font.cpp(395)") u16[tile_count];
    for (i = 0; i < tile_count; i++) {
        if (index >= FONT_GLYPH_SLOTS)
            screen[i] = (((index - FONT_GLYPH_SLOTS) << 2) + FONT_WRAP_FIRST_CHAR + i) |
                        (palette_row << GX_SCRFMT_TEXT_COLORPLTT_SHIFT);
        else
            screen[i] = (tile + 1 + i) | (palette_row << GX_SCRFMT_TEXT_COLORPLTT_SHIFT);
    }
    DC_FlushRange(screen, tile_count * 2);

    glyph = new ("Font.cpp(411)") u8[size];
    chars = new ("Font.cpp(412)") u8[size];
    if (width == TEXT_TOKEN_TWO_BYTE && !font_index_loaded) {
        font_index_file.seek(size * token, FS_SEEK_SET);
        font_index_file.read(size, glyph);
        DC_FlushRange(glyph, size);
    } else {
        MI_CpuCopy8(glyphs + size * token, glyph, size);
    }
    if (width == TEXT_TOKEN_TWO_BYTE)
        bitmap_to_tiles(glyph, chars, 16, 16);
    else
        MI_CpuCopy8(glyph, chars, size);

    if (on_bg0) {
        DC_FlushRange(chars, size);
        if (index >= FONT_GLYPH_SLOTS)
            GXS_LoadBG0Char(chars,
                            (index - FONT_GLYPH_SLOTS) * FONT_SLOT_BYTES +
                                FONT_WRAP_FIRST_CHAR * TILE_BYTES,
                            size);
        else
            GXS_LoadBG0Char(chars, index * FONT_SLOT_BYTES + TILE_BYTES, size);
        GXS_LoadBG0Scr(screen, (x + y * 32) * 2, width * 2);
        GXS_LoadBG0Scr(&screen[width / 2 + 1], (x + (y + 1) * 32) * 2, width * 2);
    } else {
        DC_FlushRange(chars, size);
        GXS_LoadBG1Char(chars, index * FONT_SLOT_BYTES, size);
    }
    delete[] chars;
    delete[] glyph;
    delete[] screen;
}

/* Release a glyph sprite: its VRAM, then its pixel block. */
void Font::glyph_release(CellSprite *glyph)
{
    NNS_GfdFreeTexVram(glyph->vram_key);
    delete[] glyph->image_data;
}

/* Clear the sub screen's BG0 text layer with a zeroed map. */
void Font::text_layer_clear()
{
    u8 *blank_map = new ("Font.cpp(513)") u8[FONT_TEXT_MAP_SIZE];

    MI_CpuFill8(blank_map, 0, FONT_TEXT_MAP_SIZE);
    DC_FlushRange(blank_map, FONT_TEXT_MAP_SIZE);
    GXS_LoadBG0Scr(blank_map, 0, FONT_TEXT_MAP_SIZE);
    delete[] blank_map;
}

/* Load FontIndex2.bin (the 8x16 glyphs), the eleven text palettes and the two
 * code tables. */
void font_load_common(void)
{
    const char *path = font_index2_path;
    int i;

    {
        File file;

        file.open(path);
        font_glyphs8 = new ("Font.cpp(531)") u8[file.length()];
        OS_GetTick();
        file.read(file.length(), font_glyphs8);
        DC_FlushRange(font_glyphs8, file.length());
    }
    for (i = 0; i < ARRAY_COUNT(font_palettes); i++) {
        font_palettes[i] = new ("Font.cpp(546)") FontPalette;
        font_palettes[i]->palette_data = palette_cache_load(
            &font_palettes[i]->proxy, font_palette_paths[i], &font_palettes[i]->vram_key);
    }
    font_codes16 = new ("Font.cpp(557)") FontFile("rom/font/font2x2.bin");
    font_codes8 = new ("Font.cpp(558)") FontFile("rom/font/font1x2.bin");
}

/* Open FontIndex.bin to stream the 16x16 glyphs, load the rest, and mark the
 * index as not in memory. */
void font_load_index_streamed(void)
{
    font_index_file.open(font_index_path);
    font_load_common();
    font_index_loaded = 0;
}

/* Load FontIndex.bin (the 16x16 glyphs) into memory, then the rest. */
void font_load_index(void)
{
    const char *path = font_index_path;
    {
        File file;

        file.open(path);
        font_glyphs16 = new ("Font.cpp(611)") u8[file.length()];
        OS_GetTick();
        file.read(file.length(), font_glyphs16);
        DC_FlushRange(font_glyphs16, file.length());
    }
    font_load_common();
    font_index_loaded = 1;
}

/* Free the palettes and the two code tables. */
void font_free(void)
{
    int i;

    for (i = 0; i < ARRAY_COUNT(font_palettes); i++) {
        palette_cache_release_by_vram_key(font_palettes[i]->vram_key);
        delete font_palettes[i];
    }
    delete font_codes16;
    delete font_codes8;
}

/* Close FontIndex.bin, free the 8x16 glyphs and the rest. */
void font_unload_streamed(void)
{
    font_index_file.close();
    delete[] font_glyphs8;
    font_free();
}

/* Free both glyph indexes and the rest, and mark the index as not in memory. */
void font_unload_all(void)
{
    delete[] font_glyphs16;
    delete[] font_glyphs8;
    font_free();
    font_index_loaded = 0;
}

/* Never used. Many files have such a word: docs/architecture.md, "Memory". */
static u32 s_unk_021151a0;
