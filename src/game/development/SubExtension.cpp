/* SubExtension.cpp: the upper screen ("sub") of the ranch-building pages: what each building
 * has. */
#include "system/filesystem/File.hpp" /* first: the order decides how the constants lie in memory */
#include "game/development/SubExtension.hpp"

#include <nitro/gx/struct_2d.h>
#include <nitro/gx/gx.h>
#include <nitro/gx/gx_bgcnt.h>
#include <nitro/gx/gx_load.h>
#include <nitro/mi/memory.h>

#include "common/game_stat_ids.hpp"
#include "common/heap.h"
#include "common/language.hpp"

#include "game/game_state/game_state.hpp"

#include "system/sprite/screen_entries_copy.hpp"

#include "ui/sub_screen_base.hpp"

// --------------------
// DATA
// --------------------

/* The page .bin per language (only the first is read). */
static const char *s_gfx_paths[LANGUAGE_COUNT] = {
    /* LANGUAGE_ENGLISH */ "rom/console/SubExtension_Eng.bin",
    /* LANGUAGE_FRENCH */ "rom/console/SubExtension_Fre.bin",
    /* LANGUAGE_GERMAN */ "rom/console/SubExtension_Ger.bin",
    /* LANGUAGE_ITALIAN */ "rom/console/SubExtension_Ita.bin",
    /* LANGUAGE_SPANISH */ "rom/console/SubExtension_Spa.bin",
};

// --------------------
// FUNCTIONS
// --------------------

/* The sub screen's BG setup, the .bin and its XBB table. */
SubExtension::SubExtension() : SubScreenBase(SUB_SCREEN_BG1 | SUB_SCREEN_BG3)
{
    XbbTable *handle;
    const GXScrFmtText *screen;
    int size;

    game_state = GameState::instance();
    unk_44 = 0;
    draw_pending = 0;
    page = -1;
    G2S_SetBG1Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x2000,
                      GX_BG_CHARBASE_0x10000, GX_BG_EXTPLTT_01);
    G2S_SetBG1Priority(1);
    G2S_SetBG3ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x3000,
                          GX_BG_CHARBASE_0x10000);
    G2S_SetBG3Priority(2);
    File loader;
    gfx = (u8 *)loader.load_all(s_gfx_paths[LANGUAGE_ENGLISH]);
    handle = new ("SubExtension.cpp(95)") XbbTable(gfx);
    gfx_table = handle;
    GXS_LoadBG1Char(gfx_table->data_by_name("menu_up08.kncg"), 0,
                    gfx_table->size_by_name("menu_up08.kncg"));
    GXS_LoadBGPltt(gfx_table->data_by_name("menu_up08.kncl"), 0x80,
                   gfx_table->size_by_name("menu_up08.kncl"));
    size = gfx_table->size_by_name("zouchiku_up.knsc");
    MIi_CpuCopy32(gfx_table->data_by_name("zouchiku_up.knsc"), bg_screen_buffers[SUB_LAYER_BG1],
                  size);
    size = gfx_table->size_by_name("zouchiku_up_bg.knsc");
    MIi_CpuCopy32(gfx_table->data_by_name("zouchiku_up_bg.knsc"), bg_screen_buffers[SUB_LAYER_BG3],
                  size);
    screen = static_cast<const GXScrFmtText *>(gfx_table->data_by_name("zouchiku_up_bg.knsc"));
    GXS_LoadBG3Scr(screen, 0, gfx_table->size_by_name("zouchiku_up_bg.knsc"));
}

/* The XBB table and the .bin, then the base classes; deleting returns the object to its pool
 * (ObjectNode's operator delete). */
SubExtension::~SubExtension()
{
    delete gfx_table;
    delete gfx;
}

/* Show BG0, BG1, BG3 and OBJ on the sub screen, reset the BG screens (BG1 gets
 * the upgrade frame) and draw the title and the size of page `new_page` (0..6); the next update
 * adds the rows (the stable's page is drawn whole). */
void SubExtension::open(int new_page)
{
    u16 *background;
    u16 *bg2_screen;
    int size;

    GXS_SetVisiblePlane(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1 | GX_PLANEMASK_BG3 | GX_PLANEMASK_OBJ);
    glyph_cursor = 0;
    MIi_CpuClearFast(0, bg_screen_buffers[SUB_LAYER_BG0], BG_SCREEN_VISIBLE_BYTES);
    GXS_LoadBG0Scr(bg_screen_buffers[SUB_LAYER_BG0], 0, BG_SCREEN_VISIBLE_BYTES);
    background = bg_screen_buffers[SUB_LAYER_BG1];
    MIi_CpuClearFast(0, background, BG_SCREEN_VISIBLE_BYTES);
    size = gfx_table->size_by_name("zouchiku_up.knsc");
    MIi_CpuCopy32(gfx_table->data_by_name("zouchiku_up.knsc"), background, size);
    bg2_screen = bg_screen_buffers[SUB_LAYER_BG2];
    MIi_CpuClearFast(0, bg2_screen, BG_SCREEN_VISIBLE_BYTES);
    GXS_LoadBG2Scr(bg2_screen, 0, BG_SCREEN_VISIBLE_BYTES);
    GXS_LoadBG3Scr(bg_screen_buffers[SUB_LAYER_BG3], 0, BG_SCREEN_VISIBLE_BYTES);
    if (page == -1 && draw_pending == 0) {
        page = new_page;
        draw_pending = 1;
    }
    switch (new_page) {
    case EXTENSION_PAGE_COOP:
        page_coop(1);
        break;
    case EXTENSION_PAGE_GREENHOUSE:
        page_greenhouse(1);
        break;
    case EXTENSION_PAGE_STABLE:
        page_stable();
        break;
    case EXTENSION_PAGE_MAKER_SHED:
        page_maker_shed(1);
        break;
    case EXTENSION_PAGE_SUPPLY_SHED:
        page_supply_shed(1);
        break;
    case EXTENSION_PAGE_HOUSE:
        page_house(1);
        break;
    case EXTENSION_PAGE_BARN:
        page_barn(1);
        break;
    }
    GXS_LoadBG1Scr(background, 0, BG_SCREEN_VISIBLE_BYTES);
}

/* Draw the opened page's rows, once (open drew the title only), scroll BG3 and keep BG0, BG1, BG3
 * and OBJ shown. */
bool SubExtension::update()
{
    if (draw_pending != 0) {
        if (page != -1) {
            switch (page) {
            case EXTENSION_PAGE_COOP:
                page_coop(0);
                break;
            case EXTENSION_PAGE_GREENHOUSE:
                page_greenhouse(0);
                break;
            case EXTENSION_PAGE_STABLE:
                page_stable();
                break;
            case EXTENSION_PAGE_MAKER_SHED:
                page_maker_shed(0);
                break;
            case EXTENSION_PAGE_SUPPLY_SHED:
                page_supply_shed(0);
                break;
            case EXTENSION_PAGE_HOUSE:
                page_house(0);
                break;
            case EXTENSION_PAGE_BARN:
                page_barn(0);
                break;
            }
        }
        draw_pending = 0;
        page = -1;
    }
    SubBgScroll::update();
    GXS_SetVisiblePlane(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1 | GX_PLANEMASK_BG3 | GX_PLANEMASK_OBJ);
    return true;
}

/* Nothing to render. */
void SubExtension::render()
{
}

/* Sets BG3's scroll and uploads this screen's BG buffers. */
void SubExtension::vblank()
{
    SubBgScroll::vblank();
    if (bg_mask & SUB_SCREEN_BG0)
        GXS_LoadBG0Scr(bg_screen_buffers[SUB_LAYER_BG0], 0, BG_SCREEN_VISIBLE_BYTES);
    if (bg_mask & SUB_SCREEN_BG1)
        GXS_LoadBG1Scr(bg_screen_buffers[SUB_LAYER_BG1], 0, BG_SCREEN_VISIBLE_BYTES);
    if (bg_mask & SUB_SCREEN_BG2)
        GXS_LoadBG2Scr(bg_screen_buffers[SUB_LAYER_BG2], 0, BG_SCREEN_VISIBLE_BYTES);
    if (bg_mask & SUB_SCREEN_BG3)
        GXS_LoadBG3Scr(bg_screen_buffers[SUB_LAYER_BG3], 0, BG_SCREEN_VISIBLE_BYTES);
}

/* The chicken coop page (`title_only`: only the title and the coop's size). */
void SubExtension::page_coop(bool title_only)
{
    static const char *title_label[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "Chicken Coop",
        /* LANGUAGE_FRENCH */ "Poulailler",
        /* LANGUAGE_GERMAN */ "H\xa2hnerst",
        /* LANGUAGE_ITALIAN */ "Stia per polli",
        /* LANGUAGE_SPANISH */ "Gallinero",
    };
    static const char *dispenser_label[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "Dispenser",
        /* LANGUAGE_FRENCH */ "Silo",
        /* LANGUAGE_GERMAN */ "Futtersilo",
        /* LANGUAGE_ITALIAN */ "Area nutr.",
        /* LANGUAGE_SPANISH */ "Espac com",
    };
    static const char *incubator_label[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "Incubator",
        /* LANGUAGE_FRENCH */ "Incubateur",
        /* LANGUAGE_GERMAN */ "Brutkasten",
        /* LANGUAGE_ITALIAN */ "Incubatrice",
        /* LANGUAGE_SPANISH */ "Incubadora",
    };
    static const char *feeders_label[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "Feeders",
        /* LANGUAGE_FRENCH */ "Mangeoire",
        /* LANGUAGE_GERMAN */ "Futtertrog",
        /* LANGUAGE_ITALIAN */ "Mangiatoia",
        /* LANGUAGE_SPANISH */ "Comedero",
    };
    static const char *shipping_bin_label[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "Shipng Bin",
        /* LANGUAGE_FRENCH */ "Conteneur",
        /* LANGUAGE_GERMAN */ "Lieferkiste",
        /* LANGUAGE_ITALIAN */ "Capanno prod.",
        /* LANGUAGE_SPANISH */ "Caja env\xbeo",
    };
    SubFontManager &font = *this;
    int stat_value;

    font.draw_text(title_label[LANGUAGE_ENGLISH], 2, 1, SUB_FONT_MENU_WHITE, SUB_FONT_ROW_TEXT_ALT,
                   1);
    if (title_only) {
        stat_value = game_state_get()->stat_get(STAT_COOP_SIZE);
        if (stat_value == COOP_SIZE_XL) {
            level_meter_draw(17, 1, SIZE_METER_MAXIMUM, 1);
        } else {
            stat_value = game_state_get()->stat_get(STAT_COOP_SIZE);
            level_meter_draw(17, 1, stat_value + 1, 1);
        }
        return;
    }
    font.draw_text(dispenser_label[LANGUAGE_ENGLISH], 4, 4, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT,
                   1);
    stat_value = game_state_get()->stat_get(STAT_COOP_DISPENSER_STAGE);
    if (stat_value == DISPENSER_STAGE_2) {
        level_meter_draw(17, 4, SIZE_METER_MAXIMUM, 0);
    } else {
        stat_value = game_state_get()->stat_get(STAT_COOP_DISPENSER_STAGE);
        level_meter_draw(17, 4, stat_value + 1, 0);
    }
    font.draw_text(incubator_label[LANGUAGE_ENGLISH], 4, 7, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT,
                   1);
    stat_value = game_state_get()->stat_get(STAT_COOP_INCUBATOR_COUNT);
    font.draw_value(stat_value, 18, 7, 0, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT);
    font.draw_text(feeders_label[LANGUAGE_ENGLISH], 4, 9, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT,
                   1);
    stat_value = game_state_get()->stat_get(STAT_COOP_FEEDER_COUNT);
    font.draw_value(stat_value, 18, 9, 0, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT);
    font.draw_text(shipping_bin_label[LANGUAGE_ENGLISH], 4, 12, SUB_FONT_MENU_YELLOW,
                   SUB_FONT_ROW_TEXT, 1);
    stat_value = game_state_get()->stat_get(STAT_COOP_BIN);
    yes_no_draw(17, 12, stat_value, 0);
}

/* The game state. */
GameState *game_state_get(void)
{
    return GameState::instance();
}

/* The greenhouse page. */
void SubExtension::page_greenhouse(bool title_only)
{
    static const char *title_label[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "Greenhouse",
        /* LANGUAGE_FRENCH */ "Serre",
        /* LANGUAGE_GERMAN */
        "Gew\xa6"
        "chsh",
        /* LANGUAGE_ITALIAN */ "Serra",
        /* LANGUAGE_SPANISH */ "Invernadero",
    };
    static const char *shipping_bin_label[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "Shipng Bin",
        /* LANGUAGE_FRENCH */ "Conteneur",
        /* LANGUAGE_GERMAN */ "Lieferkiste",
        /* LANGUAGE_ITALIAN */ "Capanno prod.",
        /* LANGUAGE_SPANISH */ "Caja env\xbeo",
    };
    static const char *water_spigot_label[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "Watr Spigt",
        /* LANGUAGE_FRENCH */ "Point d'eau",
        /* LANGUAGE_GERMAN */ "Wasserver.",
        /* LANGUAGE_ITALIAN */ "Fontana",
        /* LANGUAGE_SPANISH */ "Cascada",
    };
    int stat_value;

    draw_text(title_label[LANGUAGE_ENGLISH], 2, 1, SUB_FONT_MENU_WHITE, SUB_FONT_ROW_TEXT_ALT, 1);
    if (title_only) {
        stat_value = game_state_get()->stat_get(STAT_GREENHOUSE_ENLARGED);
        if (stat_value == 1) {
            level_meter_draw(17, 1, SIZE_METER_MAXIMUM, 1);
        } else {
            stat_value = game_state_get()->stat_get(STAT_GREENHOUSE_ENLARGED);
            level_meter_draw(17, 1, stat_value + 1, 1);
        }
        return;
    }
    draw_text(shipping_bin_label[LANGUAGE_ENGLISH], 4, 4, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT,
              1);
    stat_value = game_state_get()->stat_get(STAT_GREENHOUSE_BIN);
    yes_no_draw(17, 4, stat_value, 0);
    draw_text(water_spigot_label[LANGUAGE_ENGLISH], 4, 6, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT,
              1);
    stat_value = game_state_get()->stat_get(STAT_GREENHOUSE_WATER_SPIGOT_BUILT);
    yes_no_draw(17, 6, stat_value, 0);
}

/* The stable page. */
void SubExtension::page_stable()
{
    static const char *title_label[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "Stable",
        /* LANGUAGE_FRENCH */ "Refuge",
        /* LANGUAGE_GERMAN */ "Tierhaus",
        /* LANGUAGE_ITALIAN */ "Casa per animali",
        /* LANGUAGE_SPANISH */ "Centro de mascotas",
    };
    static const char *dispenser_label[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "Dispenser",
        /* LANGUAGE_FRENCH */ "Silo",
        /* LANGUAGE_GERMAN */ "Futtersilo",
        /* LANGUAGE_ITALIAN */ "Area nutr.",
        /* LANGUAGE_SPANISH */ "Espac com",
    };
    int stat_value;

    draw_text(title_label[LANGUAGE_ENGLISH], 2, 1, SUB_FONT_MENU_WHITE, SUB_FONT_ROW_TEXT_ALT, 1);
    draw_text(dispenser_label[LANGUAGE_ENGLISH], 4, 4, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT, 1);
    stat_value = game_state_get()->stat_get(STAT_STABLE_DISPENSER_STAGE);
    if (stat_value == DISPENSER_STAGE_2) {
        level_meter_draw(17, 4, SIZE_METER_MAXIMUM, 0);
        return;
    }
    stat_value = game_state_get()->stat_get(STAT_STABLE_DISPENSER_STAGE);
    level_meter_draw(17, 4, stat_value + 1, 0);
}

/* The maker shed page. */
void SubExtension::page_maker_shed(bool title_only)
{
    static const char *title_label[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "Maker Shed",
        /* LANGUAGE_FRENCH */ "Atelier",
        /* LANGUAGE_GERMAN */ "Werkst",
        /* LANGUAGE_ITALIAN */ "Capanno prod.",
        /* LANGUAGE_SPANISH */ "Taller",
    };
    static const char *shipping_bin_label[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "Shipng Bin",
        /* LANGUAGE_FRENCH */ "Conteneur",
        /* LANGUAGE_GERMAN */ "Lieferkiste",
        /* LANGUAGE_ITALIAN */ "Capanno prod.",
        /* LANGUAGE_SPANISH */ "Caja env\xbeo",
    };
    static const char *mayonnaise_maker_label[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "Mayonnaise Maker",
        /* LANGUAGE_FRENCH */ "Machine \xa7 mayo.",
        /* LANGUAGE_GERMAN */ "Mayomaschine",
        /* LANGUAGE_ITALIAN */ "Macch. maionese",
        /* LANGUAGE_SPANISH */ "M\xbdquina mayonesa",
    };
    static const char *cheese_maker_label[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "Cheese Maker",
        /* LANGUAGE_FRENCH */ "Faisselle",
        /* LANGUAGE_GERMAN */ "K\xa6semaschine",
        /* LANGUAGE_ITALIAN */ "Macch. formaggio",
        /* LANGUAGE_SPANISH */ "M\xbdquina queso",
    };
    static const char *yogurt_maker_label[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "Yogurt Maker",
        /* LANGUAGE_FRENCH */ "Yaourti\xacre",
        /* LANGUAGE_GERMAN */ "Joghurtmaschine",
        /* LANGUAGE_ITALIAN */ "Macchina yogurt",
        /* LANGUAGE_SPANISH */ "M\xbdquina yogur",
    };
    static const char *butter_maker_label[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "Butter Maker",
        /* LANGUAGE_FRENCH */ "Baratte",
        /* LANGUAGE_GERMAN */ "Buttermaschine",
        /* LANGUAGE_ITALIAN */ "Macchina burro",
        /* LANGUAGE_SPANISH */ "M\xbdqu. Manteq.",
    };
    static const char *yarn_maker_label[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "Yarn Maker",
        /* LANGUAGE_FRENCH */ "Rouet",
        /* LANGUAGE_GERMAN */ "Garnmaschine",
        /* LANGUAGE_ITALIAN */ "Macchina filati",
        /* LANGUAGE_SPANISH */ "M\xbdquina hilo",
    };
    static const char *seed_maker_label[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "Seed Maker",
        /* LANGUAGE_FRENCH */ "Egraineuse",
        /* LANGUAGE_GERMAN */ "Samenmaschine",
        /* LANGUAGE_ITALIAN */ "Macchina semi",
        /* LANGUAGE_SPANISH */ "M\xbdquina  semi.",
    };
    static const char *thresher_label[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "Thresher",
        /* LANGUAGE_FRENCH */ "Batteuse",
        /* LANGUAGE_GERMAN */ "Dreschmaschine",
        /* LANGUAGE_ITALIAN */ "Trebbiatrice",
        /* LANGUAGE_SPANISH */ "Trilladora",
    };
    static const char *flour_mill_label[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "Flour Mill",
        /* LANGUAGE_FRENCH */ "Moulin \xa7 farine",
        /* LANGUAGE_GERMAN */ "Kornm\xa2hle",
        /* LANGUAGE_ITALIAN */ "Mulino",
        /* LANGUAGE_SPANISH */ "Molino harina",
    };
    static const char *quality_improver_label[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "Quality Improver",
        /* LANGUAGE_FRENCH */ "Bonificateur",
        /* LANGUAGE_GERMAN */ "G\xa2teoptimierer",
        /* LANGUAGE_ITALIAN */ "Macc. Aum. qual.",
        /* LANGUAGE_SPANISH */ "Mejorador calid.",
    };
    SubFontManager &font = *this;
    int stat_value;

    font.draw_text(title_label[LANGUAGE_ENGLISH], 2, 1, SUB_FONT_MENU_WHITE, SUB_FONT_ROW_TEXT_ALT,
                   1);
    if (title_only) {
        stat_value = game_state_get()->stat_get(STAT_MAKER_SHED_ENLARGED);
        if (stat_value == 1) {
            level_meter_draw(17, 1, SIZE_METER_MAXIMUM, 1);
        } else {
            stat_value = game_state_get()->stat_get(STAT_MAKER_SHED_ENLARGED);
            stat_value += 1;
            level_meter_draw(17, 1, stat_value, 1);
        }
        return;
    }
    font.draw_text(shipping_bin_label[LANGUAGE_ENGLISH], 4, 3, SUB_FONT_MENU_YELLOW,
                   SUB_FONT_ROW_TEXT, 1);
    stat_value = game_state_get()->stat_get(STAT_MAKER_SHED_BIN);
    yes_no_draw(23, 3, stat_value, 0);
    font.draw_text(mayonnaise_maker_label[LANGUAGE_ENGLISH], 4, 5, SUB_FONT_MENU_YELLOW,
                   SUB_FONT_ROW_TEXT, 1);
    stat_value = game_state_get()->stat_get(STAT_MAYONNAISE_MAKER_OWNED);
    yes_no_draw(23, 5, stat_value, 0);
    font.draw_text(cheese_maker_label[LANGUAGE_ENGLISH], 4, 7, SUB_FONT_MENU_YELLOW,
                   SUB_FONT_ROW_TEXT, 1);
    stat_value = game_state_get()->stat_get(STAT_CHEESE_MAKER_OWNED);
    yes_no_draw(23, 7, stat_value, 0);
    font.draw_text(yogurt_maker_label[LANGUAGE_ENGLISH], 4, 9, SUB_FONT_MENU_YELLOW,
                   SUB_FONT_ROW_TEXT, 1);
    stat_value = game_state_get()->stat_get(STAT_YOGURT_MAKER_OWNED);
    yes_no_draw(23, 9, stat_value, 0);
    font.draw_text(butter_maker_label[LANGUAGE_ENGLISH], 4, 11, SUB_FONT_MENU_YELLOW,
                   SUB_FONT_ROW_TEXT, 1);
    stat_value = game_state_get()->stat_get(STAT_BUTTER_MAKER_OWNED);
    yes_no_draw(23, 11, stat_value, 0);
    font.draw_text(yarn_maker_label[LANGUAGE_ENGLISH], 4, 13, SUB_FONT_MENU_YELLOW,
                   SUB_FONT_ROW_TEXT, 1);
    stat_value = game_state_get()->stat_get(STAT_YARN_MAKER_OWNED);
    yes_no_draw(23, 13, stat_value, 0);
    font.draw_text(seed_maker_label[LANGUAGE_ENGLISH], 4, 15, SUB_FONT_MENU_YELLOW,
                   SUB_FONT_ROW_TEXT, 1);
    stat_value = game_state_get()->stat_get(STAT_SEED_MAKER_OWNED);
    yes_no_draw(23, 15, stat_value, 0);
    font.draw_text(thresher_label[LANGUAGE_ENGLISH], 4, 17, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT,
                   1);
    stat_value = game_state_get()->stat_get(STAT_THRESHER_OWNED);
    yes_no_draw(23, 17, stat_value, 0);
    font.draw_text(flour_mill_label[LANGUAGE_ENGLISH], 4, 19, SUB_FONT_MENU_YELLOW,
                   SUB_FONT_ROW_TEXT, 1);
    stat_value = game_state_get()->stat_get(STAT_FLOUR_MILL_OWNED);
    yes_no_draw(23, 19, stat_value, 0);
    font.draw_text(quality_improver_label[LANGUAGE_ENGLISH], 4, 21, SUB_FONT_MENU_YELLOW,
                   SUB_FONT_ROW_TEXT, 1);
    stat_value = game_state_get()->stat_get(STAT_QUALITY_IMPROVER_OWNED);
    yes_no_draw(23, 21, stat_value, 0);
}

/* The supply shed page. */
void SubExtension::page_supply_shed(bool title_only)
{
    static const char *title_label[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "Supply Shed",
        /* LANGUAGE_FRENCH */ "Stock.",
        /* LANGUAGE_GERMAN */ "Vorratsk",
        /* LANGUAGE_ITALIAN */ "Magazzino",
        /* LANGUAGE_SPANISH */ "Almac\xa3n",
    };
    static const char *materials_label[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "Materials",
        /* LANGUAGE_FRENCH */ "Mat\xa3riaux",
        /* LANGUAGE_GERMAN */ "Material",
        /* LANGUAGE_ITALIAN */ "Materiali",
        /* LANGUAGE_SPANISH */ "Materiales",
    };
    SubFontManager &font = *this;
    int stat_value;

    font.draw_text(title_label[LANGUAGE_ENGLISH], 2, 1, SUB_FONT_MENU_WHITE, SUB_FONT_ROW_TEXT_ALT,
                   1);
    if (title_only) {
        stat_value = game_state_get()->stat_get(STAT_SUPPLY_SHED_ENLARGED);
        if (stat_value == 1) {
            level_meter_draw(17, 1, SIZE_METER_MAXIMUM, 1);
        } else {
            stat_value = game_state_get()->stat_get(STAT_SUPPLY_SHED_ENLARGED);
            level_meter_draw(17, 1, stat_value + 1, 1);
        }
        return;
    }
    font.draw_text(materials_label[LANGUAGE_ENGLISH], 4, 4, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT,
                   1);
    game_state_get()->stat_get(STAT_STORAGES_BUILT);
    material_icon_draw(20, 4, MATERIAL_LUMBER);
    stat_value = game_state_get()->stat_get(STAT_STORAGES_BUILT) & STORAGES_BUILT_STONE;
    if (stat_value == STORAGES_BUILT_STONE)
        material_icon_draw(22, 4, MATERIAL_STONE);
    stat_value = game_state_get()->stat_get(STAT_STORAGES_BUILT);
    if ((u32)stat_value < STORAGES_BUILT_GOLD)
        return;
    material_icon_draw(24, 4, MATERIAL_GOLD);
}

/* The house page: the furniture rows show the piece's material and its level (one step for each of
 * its three upgrades at BUILD_DONE; none while the piece is not there). The rooms and beds have a
 * yes/none row. */
void SubExtension::page_house(bool title_only)
{
    static const char *title_label[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "House",
        /* LANGUAGE_FRENCH */ "Maison",
        /* LANGUAGE_GERMAN */ "Haus",
        /* LANGUAGE_ITALIAN */ "Casa",
        /* LANGUAGE_SPANISH */ "Casa",
    };
    static const char *tool_box_label[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "Tool Box",
        /* LANGUAGE_FRENCH */ "B. outils",
        /* LANGUAGE_GERMAN */ "Werkzeugk.",
        /* LANGUAGE_ITALIAN */ "Cas. attr.",
        /* LANGUAGE_SPANISH */ "Caja herr.",
    };
    static const char *beauty_box_label[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "Beauty Box",
        /* LANGUAGE_FRENCH */ "Mallette",
        /* LANGUAGE_GERMAN */ "Schmuckk.",
        /* LANGUAGE_ITALIAN */ "Beauty-case",
        /* LANGUAGE_SPANISH */ "Est. maq.",
    };
    static const char *cabinet_label[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "Cabinet",
        /* LANGUAGE_FRENCH */ "Armoire",
        /* LANGUAGE_GERMAN */ "Regal",
        /* LANGUAGE_ITALIAN */ "Armadietto",
        /* LANGUAGE_SPANISH */ "Armario",
    };
    static const char *refrigerator_label[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "Fridge",
        /* LANGUAGE_FRENCH */ "Frigo",
        /* LANGUAGE_GERMAN */ "K\xa2hlschr.",
        /* LANGUAGE_ITALIAN */ "Frigo",
        /* LANGUAGE_SPANISH */
        "Frigor\xbe"
        "f.",
    };
    static const char *kitchen_label[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "Kitchen",
        /* LANGUAGE_FRENCH */ "Cuisine",
        /* LANGUAGE_GERMAN */
        "K\xa2"
        "che",
        /* LANGUAGE_ITALIAN */ "Cucina",
        /* LANGUAGE_SPANISH */ "Cocina",
    };
    static const char *bath_label[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "Bath",
        /* LANGUAGE_FRENCH */ "Sdb",
        /* LANGUAGE_GERMAN */ "Bad",
        /* LANGUAGE_ITALIAN */ "Bagno",
        /* LANGUAGE_SPANISH */ "Ba\xc1o",
    };
    static const char *restroom_label[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "Restroom",
        /* LANGUAGE_FRENCH */ "Toilettes",
        /* LANGUAGE_GERMAN */ "Toilette",
        /* LANGUAGE_ITALIAN */ "Toilette",
        /* LANGUAGE_SPANISH */ "Aseo",
    };
    static const char *wife_bed_label[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "Wife's Bed",
        /* LANGUAGE_FRENCH */ "Lit \xa3pouse",
        /* LANGUAGE_GERMAN */ "Bett Ehef.",
        /* LANGUAGE_ITALIAN */ "Letto mog.",
        /* LANGUAGE_SPANISH */ "Cama espsa",
    };
    static const char *husband_bed_label[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "Hbnd's Bed",
        /* LANGUAGE_FRENCH */ "Lit mari",
        /* LANGUAGE_GERMAN */ "Bett Ehem.",
        /* LANGUAGE_ITALIAN */ "Letto mar.",
        /* LANGUAGE_SPANISH */ "Cama espso",
    };
    static const char *kid_bed_label[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "Kid's Bed",
        /* LANGUAGE_FRENCH */ "Lit enfant",
        /* LANGUAGE_GERMAN */ "Kinderbett",
        /* LANGUAGE_ITALIAN */ "Letto bam.",
        /* LANGUAGE_SPANISH */ "Cama ni\xc1o",
    };
    SubFontManager &font = *this;
    int stat_value;
    int level;

    font.draw_text(title_label[LANGUAGE_ENGLISH], 2, 1, SUB_FONT_MENU_WHITE, SUB_FONT_ROW_TEXT_ALT,
                   1);
    if (title_only) {
        stat_value = game_state_get()->stat_get(STAT_HOUSE_SIZE);
        level_meter_draw(17, 1, stat_value + 1, 1);
        return;
    }
    /* The four storage pieces' rows are the same. */
    if (game_state_get()->stat_get(STAT_TOOL_BOX_OWNED) != 0)
        material_icon_draw(2, 4, game_state_get()->stat_get(STAT_TOOL_BOX_MATERIAL));
    font.draw_text(tool_box_label[LANGUAGE_ENGLISH], 4, 4, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT,
                   1);
    level = 1;
    if (GameState::instance()->stat_get(STAT_TOOL_BOX_UPGRADE_1) == BUILD_DONE)
        level++;
    if (GameState::instance()->stat_get(STAT_TOOL_BOX_UPGRADE_2) == BUILD_DONE)
        level++;
    if (GameState::instance()->stat_get(STAT_TOOL_BOX_UPGRADE_3) == BUILD_DONE)
        level++;
    if (game_state_get()->stat_get(STAT_TOOL_BOX_OWNED) == 0)
        level = 0;
    level_meter_draw(17, 4, level, 0);
    if (game_state_get()->stat_get(STAT_BEAUTY_BOX_OWNED) != 0)
        material_icon_draw(2, 6, game_state_get()->stat_get(STAT_BEAUTY_BOX_MATERIAL));
    font.draw_text(beauty_box_label[LANGUAGE_ENGLISH], 4, 6, SUB_FONT_MENU_YELLOW,
                   SUB_FONT_ROW_TEXT, 1);
    level = 1;
    if (GameState::instance()->stat_get(STAT_BEAUTY_BOX_UPGRADE_1) == BUILD_DONE)
        level++;
    if (GameState::instance()->stat_get(STAT_BEAUTY_BOX_UPGRADE_2) == BUILD_DONE)
        level++;
    if (GameState::instance()->stat_get(STAT_BEAUTY_BOX_UPGRADE_3) == BUILD_DONE)
        level++;
    if (game_state_get()->stat_get(STAT_BEAUTY_BOX_OWNED) == 0)
        level = 0;
    level_meter_draw(17, 6, level, 0);
    if (game_state_get()->stat_get(STAT_CABINET_OWNED) != 0)
        material_icon_draw(2, 8, game_state_get()->stat_get(STAT_CABINET_MATERIAL));
    font.draw_text(cabinet_label[LANGUAGE_ENGLISH], 4, 8, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT,
                   1);
    level = 1;
    if (GameState::instance()->stat_get(STAT_CABINET_UPGRADE_1) == BUILD_DONE)
        level++;
    if (GameState::instance()->stat_get(STAT_CABINET_UPGRADE_2) == BUILD_DONE)
        level++;
    if (GameState::instance()->stat_get(STAT_CABINET_UPGRADE_3) == BUILD_DONE)
        level++;
    if (game_state_get()->stat_get(STAT_CABINET_OWNED) == 0)
        level = 0;
    level_meter_draw(17, 8, level, 0);
    if (game_state_get()->stat_get(STAT_REFRIGERATOR_OWNED) != 0)
        material_icon_draw(2, 10, game_state_get()->stat_get(STAT_REFRIGERATOR_MATERIAL));
    font.draw_text(refrigerator_label[LANGUAGE_ENGLISH], 4, 10, SUB_FONT_MENU_YELLOW,
                   SUB_FONT_ROW_TEXT, 1);
    level = 1;
    if (GameState::instance()->stat_get(STAT_REFRIGERATOR_UPGRADE_1) == BUILD_DONE)
        level++;
    if (GameState::instance()->stat_get(STAT_REFRIGERATOR_UPGRADE_2) == BUILD_DONE)
        level++;
    if (GameState::instance()->stat_get(STAT_REFRIGERATOR_UPGRADE_3) == BUILD_DONE)
        level++;
    if (game_state_get()->stat_get(STAT_REFRIGERATOR_OWNED) == 0)
        level = 0;
    level_meter_draw(17, 10, level, 0);
    font.draw_text(kitchen_label[LANGUAGE_ENGLISH], 4, 12, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT,
                   1);
    stat_value = game_state_get()->stat_get(STAT_KITCHEN_OWNED);
    yes_no_draw(17, 12, stat_value, 0);
    font.draw_text(bath_label[LANGUAGE_ENGLISH], 4, 14, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT, 1);
    stat_value = game_state_get()->stat_get(STAT_BATH_OWNED);
    yes_no_draw(17, 14, stat_value, 0);
    font.draw_text(restroom_label[LANGUAGE_ENGLISH], 4, 16, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT,
                   1);
    stat_value = game_state_get()->stat_get(STAT_RESTROOM_OWNED);
    yes_no_draw(17, 16, stat_value, 0);
    if (game_state_get()->stat_get(STAT_PLAYER_IS_GIRL) == 0)
        font.draw_text(wife_bed_label[LANGUAGE_ENGLISH], 4, 18, SUB_FONT_MENU_YELLOW,
                       SUB_FONT_ROW_TEXT, 1);
    else
        font.draw_text(husband_bed_label[LANGUAGE_ENGLISH], 4, 18, SUB_FONT_MENU_YELLOW,
                       SUB_FONT_ROW_TEXT, 1);
    stat_value = game_state_get()->stat_get(STAT_SPOUSE_BED_OWNED);
    yes_no_draw(17, 18, stat_value, 0);
    font.draw_text(kid_bed_label[LANGUAGE_ENGLISH], 4, 20, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT,
                   1);
    stat_value = game_state_get()->stat_get(STAT_KIDS_BED_OWNED);
    yes_no_draw(17, 20, stat_value, 0);
}

/* The animal barn page. */
void SubExtension::page_barn(bool title_only)
{
    static const char *title_label[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "Animal Barn",
        /* LANGUAGE_FRENCH */ "Etable",
        /* LANGUAGE_GERMAN */ "Viehstall",
        /* LANGUAGE_ITALIAN */ "Stalla",
        /* LANGUAGE_SPANISH */ "Establo",
    };
    static const char *dispenser_label[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "Dispenser",
        /* LANGUAGE_FRENCH */ "Silo",
        /* LANGUAGE_GERMAN */ "Futtersilo",
        /* LANGUAGE_ITALIAN */ "Area nutr.",
        /* LANGUAGE_SPANISH */ "Espac com",
    };
    static const char *birthing_pens_label[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "Brthng Pns",
        /* LANGUAGE_FRENCH */ "Esp. gros.",
        /* LANGUAGE_GERMAN */ "Brutst\xa6tte",
        /* LANGUAGE_ITALIAN */ "Area gest.",
        /* LANGUAGE_SPANISH */ "Lugar emb.",
    };
    static const char *feeders_label[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "Feeders",
        /* LANGUAGE_FRENCH */ "Mangeoire",
        /* LANGUAGE_GERMAN */ "Futtertrog",
        /* LANGUAGE_ITALIAN */ "Mangiatoia",
        /* LANGUAGE_SPANISH */ "Comedero",
    };
    static const char *shipping_bin_label[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "Shipng Bin",
        /* LANGUAGE_FRENCH */ "Conteneur",
        /* LANGUAGE_GERMAN */ "Lieferkiste",
        /* LANGUAGE_ITALIAN */ "Capanno prod.",
        /* LANGUAGE_SPANISH */ "Caja env\xbeo",
    };
    SubFontManager &font = *this;
    int stat_value;

    font.draw_text(title_label[LANGUAGE_ENGLISH], 2, 1, SUB_FONT_MENU_WHITE, SUB_FONT_ROW_TEXT_ALT,
                   1);
    if (title_only) {
        stat_value = game_state_get()->stat_get(STAT_BARN_SIZE);
        if (stat_value == BARN_SIZE_XL) {
            level_meter_draw(17, 1, SIZE_METER_MAXIMUM, 1);
        } else {
            stat_value = game_state_get()->stat_get(STAT_BARN_SIZE);
            level_meter_draw(17, 1, stat_value + 1, 1);
        }
        return;
    }
    font.draw_text(dispenser_label[LANGUAGE_ENGLISH], 4, 4, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT,
                   1);
    stat_value = game_state_get()->stat_get(STAT_BARN_DISPENSER_STAGE);
    if (stat_value == DISPENSER_STAGE_2) {
        level_meter_draw(17, 4, SIZE_METER_MAXIMUM, 0);
    } else {
        stat_value = game_state_get()->stat_get(STAT_BARN_DISPENSER_STAGE);
        level_meter_draw(17, 4, stat_value + 1, 0);
    }
    font.draw_text(birthing_pens_label[LANGUAGE_ENGLISH], 4, 7, SUB_FONT_MENU_YELLOW,
                   SUB_FONT_ROW_TEXT, 1);
    stat_value = game_state_get()->stat_get(STAT_BARN_PEN_COUNT);
    font.draw_value(stat_value, 18, 7, 0, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT);
    font.draw_text(feeders_label[LANGUAGE_ENGLISH], 4, 9, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT,
                   1);
    stat_value = game_state_get()->stat_get(STAT_BARN_FEEDER_COUNT);
    font.draw_value(stat_value, 18, 9, 0, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT);
    font.draw_text(shipping_bin_label[LANGUAGE_ENGLISH], 4, 12, SUB_FONT_MENU_YELLOW,
                   SUB_FONT_ROW_TEXT, 1);
    stat_value = game_state_get()->stat_get(STAT_BARN_BIN);
    yes_no_draw(17, 12, stat_value, 0);
}

/* Draw the icon of `material` (a StorageMaterial) at tile (x, y) of BG1's screen. */
void SubExtension::material_icon_draw(int x, int y, int material)
{
    BgTilePos pos = {x, y};
    switch (material) {
    case MATERIAL_LUMBER:
        screen_entries_copy(gfx_table->data_by_name("zouchiku_wood.knsc"),
                            &bg_screen_buffers[SUB_LAYER_BG1][pos.screen_entry()], 2, 2);
        break;
    case MATERIAL_STONE:
        screen_entries_copy(gfx_table->data_by_name("zouchiku_stone.knsc"),
                            &bg_screen_buffers[SUB_LAYER_BG1][pos.screen_entry()], 2, 2);
        break;
    case MATERIAL_GOLD:
        screen_entries_copy(gfx_table->data_by_name("zouchiku_gold.knsc"),
                            &bg_screen_buffers[SUB_LAYER_BG1][pos.screen_entry()], 2, 2);
        break;
    case MATERIAL_MYTHIC_STONE:
        screen_entries_copy(gfx_table->data_by_name("zouchiku_sage.knsc"),
                            &bg_screen_buffers[SUB_LAYER_BG1][pos.screen_entry()], 2, 2);
        break;
    }
}

/* Draw a level meter at tile (x, y) of BG1's screen: the size bar and, for values 1..4,
 * the small/middle/large/maximum cap (`white`: white, else yellow); a value of 0 or less
 * draws the "None" label instead. */
void SubExtension::level_meter_draw(int x, int y, int size, bool white)
{
    static const char *none_label[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "None",
        /* LANGUAGE_FRENCH */ "Non",
        /* LANGUAGE_GERMAN */ "Keine",
        /* LANGUAGE_ITALIAN */ "Assente",
        /* LANGUAGE_SPANISH */ "Cero",
    };
    GXScrFmtText *picture;
    u16 *tbl;
    int idx;

    if (size > 0) {
        BgTilePos pos = {x, y};
        idx = pos.screen_entry();
        if (white == true)
            picture = static_cast<GXScrFmtText *>(gfx_table->data_by_name("zouchiku_size_w.knsc"));
        else
            picture = static_cast<GXScrFmtText *>(gfx_table->data_by_name("zouchiku_size_y.knsc"));
        tbl = bg_screen_buffers[SUB_LAYER_BG1];
        screen_entries_copy(picture, &tbl[idx], 8, 2);
        switch (size) {
        case SIZE_METER_SMALL:
            pos.x = x + 8;
            idx = pos.screen_entry();
            if (white == true)
                picture =
                    static_cast<GXScrFmtText *>(gfx_table->data_by_name("zouchiku_small_w.knsc"));
            else
                picture =
                    static_cast<GXScrFmtText *>(gfx_table->data_by_name("zouchiku_small_y.knsc"));
            screen_entries_copy(picture, &tbl[idx], 3, 2);
            return;
        case SIZE_METER_MIDDLE:
            pos.x = x + 8;
            idx = pos.screen_entry();
            if (white == true)
                picture =
                    static_cast<GXScrFmtText *>(gfx_table->data_by_name("zouchiku_middle_w.knsc"));
            else
                picture =
                    static_cast<GXScrFmtText *>(gfx_table->data_by_name("zouchiku_middle_y.knsc"));
            screen_entries_copy(picture, &tbl[idx], 3, 2);
            return;
        case SIZE_METER_LARGE:
            pos.x = x + 8;
            idx = pos.screen_entry();
            if (white == true)
                picture =
                    static_cast<GXScrFmtText *>(gfx_table->data_by_name("zouchiku_large_w.knsc"));
            else
                picture =
                    static_cast<GXScrFmtText *>(gfx_table->data_by_name("zouchiku_large_y.knsc"));
            screen_entries_copy(picture, &tbl[idx], 3, 2);
            return;
        case SIZE_METER_MAXIMUM:
            pos.x = x + 8;
            idx = pos.screen_entry();
            if (white == true)
                picture =
                    static_cast<GXScrFmtText *>(gfx_table->data_by_name("zouchiku_maximam_w.knsc"));
            else
                picture =
                    static_cast<GXScrFmtText *>(gfx_table->data_by_name("zouchiku_maximam_y.knsc"));
            screen_entries_copy(picture, &tbl[idx], 4, 2);
            return;
        }
    } else {
        if (white) {
            draw_text(none_label[LANGUAGE_ENGLISH], x, y, SUB_FONT_MENU_WHITE,
                      SUB_FONT_ROW_TEXT_ALT, 1);
            return;
        }
        draw_text(none_label[LANGUAGE_ENGLISH], x, y, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT, 1);
    }
}

/* Draw "Yes" at tile (x, y) when `value` is positive, else "None". */
void SubExtension::yes_no_draw(int x, int y, int value, int unused)
{
    static const char *yes_label[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "Yes",
        /* LANGUAGE_FRENCH */ "Oui",
        /* LANGUAGE_GERMAN */ "Vorhanden",
        /* LANGUAGE_ITALIAN */ "Presente",
        /* LANGUAGE_SPANISH */ "Colocado",
    };
    static const char *none_label[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "None",
        /* LANGUAGE_FRENCH */ "Non",
        /* LANGUAGE_GERMAN */ "Keine",
        /* LANGUAGE_ITALIAN */ "Assente",
        /* LANGUAGE_SPANISH */ "Cero",
    };
    if (value > 0)
        draw_text(yes_label[LANGUAGE_ENGLISH], x, y, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT, 1);
    else
        draw_text(none_label[LANGUAGE_ENGLISH], x, y, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT, 1);
}
