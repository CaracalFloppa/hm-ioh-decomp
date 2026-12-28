/* SubAnimal.cpp: the upper-screen panel of the assets book's animal page.
 *
 * show_animal draws the selected animal's name, class title, festival places, birthday and icon.
 * The class is in ui/assets_book/SubAnimal.hpp.
 */
#include "system/filesystem/File.hpp"
#include "ui/assets_book/SubAnimal.hpp"

#include <string.h>
#include <nitro/gx/gx_load.h>
#include <nitro/mi/memory.h>
#include <nitro/gx/gx_bgcnt.h>

#include "common/animal_types.hpp"
#include "common/heap.h"
#include "common/language.hpp"
#include "common/message_ids.hpp"

#include "game/calendar/game_clock.hpp"
#include "game/game_state/game_state.hpp"

#include "system/filesystem/xbb_file.hpp"
#include "system/sprite/sprite_engine.hpp"
#include "system/text/MessageManager.hpp"

#include "ui/sub_screen_base.hpp"

// --------------------
// DATA
// --------------------

/* The panel's .bin, per language (only the English one is read). */
static const char *const s_gfx_paths[LANGUAGE_COUNT] = {
    /* LANGUAGE_ENGLISH */ "rom/console/SubAnimal_Eng.bin",
    /* LANGUAGE_FRENCH */ "rom/console/SubAnimal_Fre.bin",
    /* LANGUAGE_GERMAN */ "rom/console/SubAnimal_Ger.bin",
    /* LANGUAGE_ITALIAN */ "rom/console/SubAnimal_Ita.bin",
    /* LANGUAGE_SPANISH */ "rom/console/SubAnimal_Spa.bin",
};

// --------------------
// FUNCTIONS
// --------------------

/* The panel: the game state, no icon, BG1 in 4-bit mode at priority 1, the .bin and its
 * table, BG1's characters, palette 4 and screen, then the streams and no animal. */
SubAnimal::SubAnimal() : SubScreenBase(SUB_SCREEN_BG1)
{
    int size;

    game_state = GameState::instance();
    icon_kind = -1;
    icon_sequence = -1;
    G2S_SetBG1Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x2000,
                      GX_BG_CHARBASE_0x10000, GX_BG_EXTPLTT_01);
    G2S_SetBG1Priority(1);
    File loader;
    gfx = (u8 *)loader.load_all(s_gfx_paths[LANGUAGE_ENGLISH]);
    {
        XbbTable *new_table = new ("SubAnimal.cpp(83)") XbbTable(gfx);
        gfx_table = new_table;
    }
    GXS_LoadBG1Char(gfx_table->data_by_name("menu_up04.kncg"), 0,
                    gfx_table->size_by_name("menu_up04.kncg"));
    GXS_LoadBGPltt(gfx_table->data_by_name("menu_up04.kncl"), 0x80,
                   gfx_table->size_by_name("menu_up04.kncl"));
    size = gfx_table->size_by_name("animal_up.knsc");
    MIi_CpuCopy32(gfx_table->data_by_name("animal_up.knsc"), bg_screen_buffers[SUB_LAYER_BG1],
                  size);
    white_digits = gfx_table->index_by_name("animal_num_w_0.knsc");
    icon_streams_load();
    show_animal(-1);
}

/* The gfx table, the .bin, then the base classes; delete returns the object to its pool
 * (ObjectNode's operator delete). */
SubAnimal::~SubAnimal()
{
    delete gfx_table;
    delete gfx;
}

/* The class title of an animal without an award, per language. */
static const char *const s_no_class_title[LANGUAGE_COUNT] = {
    /* LANGUAGE_ENGLISH */ "None",
    /* LANGUAGE_FRENCH */ "Non",
    /* LANGUAGE_GERMAN */ "Keine",
    /* LANGUAGE_ITALIAN */ "Assente",
    /* LANGUAGE_SPANISH */ "Cero",
};

void SubAnimal::show_animal(int animal)
{
    glyph_cursor = 0;
    MI_CpuClearFast(bg_screen_buffers[SUB_LAYER_BG0], BG_SCREEN_VISIBLE_BYTES);
    GXS_LoadBG0Scr(bg_screen_buffers[SUB_LAYER_BG0], 0, BG_SCREEN_VISIBLE_BYTES);
    MI_CpuClearFast(bg_screen_buffers[SUB_LAYER_BG1], BG_SCREEN_VISIBLE_BYTES);
    int size = gfx_table->size_by_name("animal_up.knsc");
    MIi_CpuCopy32(gfx_table->data_by_name("animal_up.knsc"), bg_screen_buffers[SUB_LAYER_BG1],
                  size);

    if (animal == -1) {
        icon_kind = -1;
        icon_sequence = -1;
        return;
    }

    AnimalRecord *record = &GameState::instance()->animals[animal];
    switch (record->type) {
    case ANIMAL_CHICK:
        icon_kind = SUB_ANIMAL_ICON_HEN;
        icon_sequence = SUB_ANIMAL_SEQUENCE_YOUNG;
        break;
    case ANIMAL_CHICKEN:
        icon_kind = SUB_ANIMAL_ICON_HEN;
        icon_sequence = SUB_ANIMAL_SEQUENCE_GROWN;
        break;
    case ANIMAL_CALF:
        icon_kind = SUB_ANIMAL_ICON_COW;
        icon_sequence = SUB_ANIMAL_SEQUENCE_YOUNG;
        break;
    case ANIMAL_COW:
    case ANIMAL_COW_PREGNANT:
        icon_kind = SUB_ANIMAL_ICON_COW;
        icon_sequence = SUB_ANIMAL_SEQUENCE_GROWN;
        break;
    case ANIMAL_LAMB:
        icon_kind = SUB_ANIMAL_ICON_SHEEP;
        icon_sequence = SUB_ANIMAL_SEQUENCE_YOUNG;
        break;
    case ANIMAL_SHEEP:
    case ANIMAL_SHEEP_PREGNANT:
        icon_kind = SUB_ANIMAL_ICON_SHEEP;
        icon_sequence = SUB_ANIMAL_SEQUENCE_GROWN;
        break;
    case ANIMAL_SHEEP_NAKED:
        icon_kind = SUB_ANIMAL_ICON_SHEEP;
        icon_sequence = SUB_ANIMAL_SEQUENCE_NAKED;
        break;
    case ANIMAL_DOG:
        icon_kind = SUB_ANIMAL_ICON_PET;
        icon_sequence = SUB_ANIMAL_SEQUENCE_DOG;
        break;
    case ANIMAL_HORSE:
        icon_kind = SUB_ANIMAL_ICON_PET;
        icon_sequence = SUB_ANIMAL_SEQUENCE_HORSE;
        break;
    }

    char class_title[32];
    draw_text(record->name, 12, 3, SUB_FONT_MENU_WHITE, SUB_FONT_ROW_TEXT_ALT, 1);
    int rank = record->class_title_get();
    if (rank >= 0)
        MessageManager::instance()->copy_text(MSG_BANK_ANIMAL_CLASSES, rank, class_title,
                                              sizeof(class_title));
    else
        strcpy(class_title, s_no_class_title[LANGUAGE_ENGLISH]);
    draw_text(class_title, 10, 9, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT, 1);

    draw_number(record->counters[ANIMAL_COUNTER_FESTIVAL_WINS], 15, 15, 1, 2, gfx_table,
                white_digits, 1);
    draw_number(record->counters[ANIMAL_COUNTER_FESTIVAL_SECONDS], 21, 15, 1, 2, gfx_table,
                white_digits, 1);
    draw_number(record->counters[ANIMAL_COUNTER_FESTIVAL_THIRDS], 27, 15, 1, 2, gfx_table,
                white_digits, 1);

    GameDate birthday = record->birth_date;
    static const char *birthday_captions[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "DOB:",
        /* LANGUAGE_FRENCH */ "Anniv.",
        /* LANGUAGE_GERMAN */ "G.-tag",
        /* LANGUAGE_ITALIAN */ "Compl.",
        /* LANGUAGE_SPANISH */ "Fecha:",
    };
    static const char *year_captions[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "Year",
        /* LANGUAGE_FRENCH */ "an(s)",
        /* LANGUAGE_GERMAN */ ". Jahr",
        /* LANGUAGE_ITALIAN */ "anno",
        /* LANGUAGE_SPANISH */ "a\xc1o",
    };
    int x = 2;
    draw_text(birthday_captions[LANGUAGE_ENGLISH], x, 20, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT,
              1);
    x += strlen(birthday_captions[LANGUAGE_ENGLISH]) + 1;
    draw_text(year_captions[LANGUAGE_ENGLISH], x, 20, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT, 1);
    x += strlen(year_captions[LANGUAGE_ENGLISH]) + 1;
    unsigned int year = birthday.year + 1;
    draw_value(year < 255 ? year : 255, x, 20, 0, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT);
    static const char *season_names[] = {
        ", Spring", ", Summer",    ", Fall",    ", Winter", "Printemps", "Et\xa3",    "Automne",
        "Hiver",    "Fr\xa2hling", "Sommer",    "Herbst",   "Winter",    "Primavera", "Estate",
        "Autunno",  "Inverno",     "Primavera", "Verano",   "Oto\xc1o",  "Invierno",
    };
    ++x;
    draw_text(season_names[birthday.season], x, 20, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT, 1);
    x += strlen(season_names[birthday.season]) + 2;
    draw_value(birthday.day + 1, x, 20, 0, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT);

    const char *icons[SUB_ANIMAL_ICON_COUNT] = {
        /* SUB_ANIMAL_ICON_COW */ "animal_cow_icon",
        /* SUB_ANIMAL_ICON_HEN */ "animal_hen_icon",
        /* SUB_ANIMAL_ICON_PET */ "animal_pet_icon",
        /* SUB_ANIMAL_ICON_SHEEP */ "animal_sheep_icon",
    };
    char palette[64];
    strncpy(palette, icons[icon_kind], sizeof(palette));
    strncat(palette, ".kncl", 5);
    const GXRgb *data = static_cast<const GXRgb *>(gfx_table->data_by_name(palette));
    GXS_LoadOBJPltt(data, 0x60, gfx_table->size_by_name(palette));
}

/* Nothing to update. */
bool SubAnimal::update()
{
    return true;
}

/* Reset the sprite layer and draw the icon. */
void SubAnimal::render()
{
    sprite_oam_shadow_clear(GX_DEFAULT_DMAID);
    sprite_screen_configure(sub_oam_shadow, ARRAY_COUNT(sub_oam_shadow), SPRITE_ENGINE_SUB);
    sprite_view_scroll_set(0, 0);
    icon_draw();
    sprite_layer_drain();
}

/* Upload the BG screen buffers the base marked dirty and flush the sprites. */
void SubAnimal::vblank()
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

/* The four icon streams (cow, hen, pet, sheep): each icon's .knch goes to OBJ VRAM after
 * the previous one, its .knce becomes the stream's animation file. */
void SubAnimal::icon_streams_load()
{
    int offset = 0;

    sprite_obj_vram_offset_set(SPRITE_ENGINE_SUB, offset);
    const char *icons[] = {"animal_cow_icon", "animal_hen_icon", "animal_pet_icon",
                           "animal_sheep_icon"};
    for (int i = 0; i < ARRAY_COUNT(icons); i++) {
        char cells[64];
        char anims[64];

        strncpy(cells, icons[i], sizeof(cells));
        strncat(cells, ".knch", 5);
        strncpy(anims, icons[i], sizeof(anims));
        strncat(anims, ".knce", 5);
        offset += sprite_obj_vram_upload((char *)gfx_table->data_by_name(cells), SPRITE_ENGINE_SUB,
                                         sprite_obj_vram_offset_get(SPRITE_ENGINE_SUB), 0);
        streams[i].attach((char *)gfx_table->data_by_name(anims));
        streams[i].vram_offset = sprite_obj_vram_offset_get(SPRITE_ENGINE_SUB);
        sprite_obj_vram_offset_set(SPRITE_ENGINE_SUB, offset);
    }
}
/* Draw the selected icon stream at (64, 32), when there is one. */
void SubAnimal::icon_draw()
{
    s8 frame;

    if (icon_kind == -1)
        return;
    frame = icon_sequence;
    if (frame == -1)
        return;
    streams[icon_kind].init(icon_sequence);
    sprite_layer_submit(1, 0, FX32_CONST(64), FX32_CONST(32), &streams[icon_kind]);
}

/* Unused: no code reads it. */
static const s32 s_unk_020cc9f0[] = {0x40, 0x40};
