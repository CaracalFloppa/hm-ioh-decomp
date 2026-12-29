/* SubFishing.cpp: the fish book page's upper screen: the shown fish's best size, and a map with an
 * icon on each water it lives in.
 *
 * The class is in ui/assets_book/SubFishing.hpp.
 */
#include "system/filesystem/File.hpp"
#include "ui/assets_book/SubFishing.hpp"

#include <nitro/gx/g2.h>
#include <nitro/gx/gx_load.h>
#include <nitro/mi/memory.h>
#include <nitro/gx/gx_bgcnt.h>
#include <nitro/fx/fx.h>

#include "common/heap.h"
#include "common/language.hpp"

#include "game/fishing/FishDataBase.hpp"
#include "game/game_state/game_state.hpp"

#include "system/render/gx_display_init.hpp"
#include "system/sprite/sprite_engine.hpp"

#include "ui/sub_screen_base.hpp"

// --------------------
// DATA
// --------------------

/* The .bin's path and the size caption, by language (only the first is read). */
static const char *const sub_fishing_resource_table[LANGUAGE_COUNT] = {
    /* LANGUAGE_ENGLISH */ "rom/console/SubFishing_Eng.bin",
    /* LANGUAGE_FRENCH */ "rom/console/SubFishing_Fre.bin",
    /* LANGUAGE_GERMAN */ "rom/console/SubFishing_Ger.bin",
    /* LANGUAGE_ITALIAN */ "rom/console/SubFishing_Ita.bin",
    /* LANGUAGE_SPANISH */ "rom/console/SubFishing_Spa.bin",
};
static const char *const sub_fishing_caption[LANGUAGE_COUNT] = {
    /* LANGUAGE_ENGLISH */ "  Current Record                ",
    /* LANGUAGE_FRENCH */ "  Taille max.                   ",
    /* LANGUAGE_GERMAN */
    "  Maximale Gr\xb6\xcc"
    "e                ",
    /* LANGUAGE_ITALIAN */ "  Dimensioni max                ",
    /* LANGUAGE_SPANISH */ "  Tama\xc1o m\xbdximo                 ",
};

// --------------------
// FUNCTIONS
// --------------------

/* The sub screen's BG setup, the .bin and its gfx table, the icon and the
 * caption. */
SubFishing::SubFishing() : SubScreenBase(SUB_SCREEN_BG1 | SUB_SCREEN_BG2)
{
    XbbTable *new_table;
    int size;

    game_state = GameState::instance();
    fish = -1;
    gx_planes_enable_and_bg_scroll_reset(0);
    G2S_SetBG1Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x2000,
                      GX_BG_CHARBASE_0x10000, GX_BG_EXTPLTT_01);
    G2S_SetBG1Priority(1);
    G2S_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x3000,
                          GX_BG_CHARBASE_0x10000);
    G2S_SetBG2Priority(2);
    File loader;
    gfx = (u8 *)loader.load_all(sub_fishing_resource_table[LANGUAGE_ENGLISH]);
    new_table = new ("SubFishing.cpp(94)") XbbTable(gfx);
    gfx_table = new_table;
    GXS_LoadBG1Char(gfx_table->data_by_name("menu_up00.kncg"), 0,
                    gfx_table->size_by_name("menu_up00.kncg"));
    GXS_LoadBGPltt(gfx_table->data_by_name("menu_up00.kncl"), 0,
                   gfx_table->size_by_name("menu_up00.kncl"));
    size = gfx_table->size_by_name("minimap_up00.knsc");
    MIi_CpuCopy32(gfx_table->data_by_name("minimap_up00.knsc"), bg_screen_buffers[SUB_LAYER_BG2],
                  size);
    size = gfx_table->size_by_name("fishing_up00.knsc");
    MIi_CpuCopy32(gfx_table->data_by_name("fishing_up00.knsc"), bg_screen_buffers[SUB_LAYER_BG1],
                  size);
    load_habitat_icon();
    G2S_SetBG0Offset(0, 4);
    G2S_SetBlendAlpha(GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_BG1,
                      GX_BLEND_PLANEMASK_BG2 | GX_BLEND_PLANEMASK_BG3, 16, 4);
    draw_text(sub_fishing_caption[LANGUAGE_ENGLISH], 0, 22, SUB_FONT_BLACKBACK_WHITE,
              SUB_FONT_ROW_TEXT, 1);
}

/* show_fish's size caption, by language (the constructor's text again). */
static const char *const sub_fishing_show_fish_caption[LANGUAGE_COUNT] = {
    /* LANGUAGE_ENGLISH */ "  Current Record                ",
    /* LANGUAGE_FRENCH */ "  Taille max.                   ",
    /* LANGUAGE_GERMAN */
    "  Maximale Gr\xb6\xcc"
    "e                ",
    /* LANGUAGE_ITALIAN */ "  Dimensioni max                ",
    /* LANGUAGE_SPANISH */ "  Tama\xc1o m\xbdximo                 ",
};

/* Reset BG0's offset and the blending, then delete the gfx table and the .bin, then the base
 * classes; delete returns the object to its pool (ObjectNode's operator delete). */
SubFishing::~SubFishing()
{
    G2S_SetBG0Offset(0, 0);
    G2S_BlendNone();
    delete gfx_table;
    delete gfx;
}

/* Show fish `fish_index` (-1: none): the size caption and, for a fish, its best size in meters and
 * centimeters (highlighted when it is the species' maximum). */
void SubFishing::show_fish(int fish_index)
{
    SubFontManager &font = *this;
    int length;
    int centimeters;
    int x;
    SubFontPalette palette;
    SubFontRow row;

    glyph_cursor = 0;
    fish = fish_index;
    draw_text(sub_fishing_show_fish_caption[LANGUAGE_ENGLISH], 0, 22, SUB_FONT_BLACKBACK_WHITE,
              SUB_FONT_ROW_TEXT, 1);
    if (fish == -1)
        return;
    if (FishDataBase::instance()->species_kind(fish) < 0)
        return;
    if (FishDataBase::instance()->species_kind(fish) > FISH_KIND_COELACANTH)
        return;
    length = GameState::instance()->fish_best_size_get(fish);
    centimeters = GameState::instance()->fish_best_size_get(fish);
    if (length == FishDataBase::instance()->species_size_max(fish)) {
        palette = SUB_FONT_BLACKBACK_GOLD; /* the species' largest size: in gold */
        row = SUB_FONT_ROW_WINDOW;
    } else {
        palette = SUB_FONT_BLACKBACK_WHITE;
        row = SUB_FONT_ROW_TEXT;
    }
    x = 23;
    if (length >= 100) {
        length /= 100;
        font.draw_value(length, x, 22, 0, palette, (u8)row);
        draw_text("m", 24, 22, palette, row, 1);
        x += 4;
    } else {
        length = 0;
        x = 28;
    }
    centimeters -= length * 100;
    font.draw_value(centimeters, x, 22, 0, palette, (u8)row);
    draw_text("cm", x + 1, 22, palette, row, 1);
}

/* Advance the habitat icon. */
bool SubFishing::update()
{
    habitat_icon.advance(FX32_CONST(2));
    return true;
}

/* Reset the sprite layer and draw the habitat icons. */
void SubFishing::render()
{
    sprite_oam_shadow_clear(GX_DEFAULT_DMAID);
    sprite_screen_configure(sub_oam_shadow, ARRAY_COUNT(sub_oam_shadow), SPRITE_ENGINE_SUB);
    sprite_view_scroll_set(0, 0);
    draw_habitat();
    sprite_layer_drain();
}

/* Upload the BG screen buffers the base marked dirty and flush the sprites. */
void SubFishing::vblank()
{
    if (bg_mask & SUB_SCREEN_BG0)
        GXS_LoadBG0Scr(bg_screen_buffers[SUB_LAYER_BG0], 0, BG_SCREEN_VISIBLE_BYTES);
    if (bg_mask & SUB_SCREEN_BG1)
        GXS_LoadBG1Scr(bg_screen_buffers[SUB_LAYER_BG1], 0, BG_SCREEN_VISIBLE_BYTES);
    if (bg_mask & SUB_SCREEN_BG2)
        GXS_LoadBG2Scr(bg_screen_buffers[SUB_LAYER_BG2], 0, BG_SCREEN_VISIBLE_BYTES);
    if (bg_mask & SUB_SCREEN_BG3)
        GXS_LoadBG3Scr(bg_screen_buffers[SUB_LAYER_BG3], 0, BG_SCREEN_VISIBLE_BYTES);
    sprite_oam_shadow_flush(SPRITE_ENGINE_SUB);
}

/* Load the fishing_icon sprite set into the icon stream. */
void SubFishing::load_habitat_icon()
{
    sprite_obj_vram_offset_set(SPRITE_ENGINE_SUB, 0);
    sprite_obj_vram_upload((char *)gfx_table->data_by_name("fishing_icon.knch"), SPRITE_ENGINE_SUB,
                           sprite_obj_vram_offset_get(SPRITE_ENGINE_SUB), 0);
    habitat_icon.attach((char *)gfx_table->data_by_name("fishing_icon.knce"));
    habitat_icon.vram_offset = sprite_obj_vram_offset_get(SPRITE_ENGINE_SUB);
    habitat_icon.init(0);
    GXS_LoadOBJPltt(gfx_table->data_by_name("fishing_icon.kncl"), 0,
                    gfx_table->size_by_name("fishing_icon.kncl"));
}

/* Draw an icon on the map picture for each area the shown fish lives in. */
void SubFishing::draw_habitat()
{
    int i;

    if (fish == -1)
        return;
    /* The icons' places on the map picture; -127 is off the screen: the two mountain areas have
     * no icon. */
    s16 x[MAP_RICE_FIELD_AREA + 1] = {
        /* MAP_MOUNTAINTOP_AREA */ -127,
        /* MAP_MOUNTAIN_AREA */ -127,
        /* MAP_FOREST_AREA */ 39,
        /* MAP_WEST_TOWN_AREA */ 88,
        /* MAP_EAST_TOWN_AREA */ 214,
        /* MAP_BEACH_AREA */ 108,
        /* MAP_JUNGLE_AREA */ 154,
        /* MAP_MEADOW_AREA */ 214,
        /* MAP_RANCH_AREA */ 94,
        /* MAP_RICE_FIELD_AREA */ 94,
    };
    s16 y[MAP_RICE_FIELD_AREA + 1] = {
        /* MAP_MOUNTAINTOP_AREA */ -127,
        /* MAP_MOUNTAIN_AREA */ -127,
        /* MAP_FOREST_AREA */ 100,
        /* MAP_WEST_TOWN_AREA */ 96,
        /* MAP_EAST_TOWN_AREA */ 94,
        /* MAP_BEACH_AREA */ 149,
        /* MAP_JUNGLE_AREA */ 32,
        /* MAP_MEADOW_AREA */ 94,
        /* MAP_RANCH_AREA */ 61,
        /* MAP_RICE_FIELD_AREA */ 33,
    };
    for (i = 0; i <= MAP_RICE_FIELD_AREA; i++) {
        if (FishDataBase::instance()->lives_in_map(fish, i))
            sprite_layer_submit(1, 0, x[i] * FX32_ONE, y[i] * FX32_ONE, &habitat_icon);
    }
}
