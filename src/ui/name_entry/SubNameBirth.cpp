/* SubNameBirth.cpp: the upper screen of the name and birthday entry screens: the frame, the caption
 * and the picture of the chosen type.
 *
 * The class is in ui/name_entry/SubNameBirth.hpp.
 */
#include "system/filesystem/File.hpp"
#include "ui/name_entry/SubNameBirth.hpp"

#include <nitro/gx/struct_2d.h>
#include <nitro/gx/g2.h>
#include <nitro/gx/gx.h>
#include <nitro/gx/gx_bgcnt.h>
#include <nitro/gx/gx_load.h>
#include <nitro/mi/memory.h>

#include "common/heap.h"
#include "common/language.hpp"

#include "game/game_state/game_state.hpp"

#include "system/debug/debug_print.hpp"
#include "system/filesystem/xbb_file.hpp"
#include "system/sprite/screen_entries_copy.hpp"

#include "ui/sub_screen_base.hpp"

// --------------------
// CONSTANTS
// --------------------

/* The BG tile row of the frame's corner piece, and of the caption ("Enter Name" or "Enter
 * Birthday") on it. */
#define FRAME_TILE_ROW 21

/* The animals' animation: its frames, and the updates each is shown. */
#define PICTURE_FRAMES 8
#define PICTURE_FRAME_TIME 10

// --------------------
// TYPES
// --------------------

/* Per picture type, a place on the BG1 screen, or a size there (in tiles). */
struct SubNameBirthCells {
    BgTilePos by_type[SUB_NAME_BIRTH_TYPE_COUNT];
};

// --------------------
// DATA
// --------------------

/* Per picture type (hero, heroine, dog, horse, small / large cow, hen and sheep): its XBB
 * characters, screen and palette, and its .bin. */
static const char *picture_characters[SUB_NAME_BIRTH_TYPE_COUNT] = {
    /* SUB_NAME_BIRTH_HERO */ "event_up_hero.kncg",
    /* SUB_NAME_BIRTH_HEROINE */ "event_up_heroine.kncg",
    /* SUB_NAME_BIRTH_DOG */ "name_dog.kncg",
    /* SUB_NAME_BIRTH_HORSE */ "name_horse.kncg",
    /* SUB_NAME_BIRTH_COW_S */ "name_cow_s.kncg",
    /* SUB_NAME_BIRTH_COW_L */ "name_cow_l.kncg",
    /* SUB_NAME_BIRTH_HEN_S */ "name_hen_s.kncg",
    /* SUB_NAME_BIRTH_HEN_L */ "name_hen_l.kncg",
    /* SUB_NAME_BIRTH_SHEEP_S */ "name_sheep_s.kncg",
    /* SUB_NAME_BIRTH_SHEEP_L */ "name_sheep_l.kncg",
};
IOH_CHECK_COUNT(picture_characters, SUB_NAME_BIRTH_TYPE_COUNT);
static const char *picture_screens[SUB_NAME_BIRTH_TYPE_COUNT] = {
    /* SUB_NAME_BIRTH_HERO */ "event_up_hero.knsc",
    /* SUB_NAME_BIRTH_HEROINE */ "event_up_heroine.knsc",
    /* SUB_NAME_BIRTH_DOG */ "name_dog_00.knsc",
    /* SUB_NAME_BIRTH_HORSE */ "name_horse_00.knsc",
    /* SUB_NAME_BIRTH_COW_S */ "name_cow_s_00.knsc",
    /* SUB_NAME_BIRTH_COW_L */ "name_cow_l_00.knsc",
    /* SUB_NAME_BIRTH_HEN_S */ "name_hen_s_00.knsc",
    /* SUB_NAME_BIRTH_HEN_L */ "name_hen_l_00.knsc",
    /* SUB_NAME_BIRTH_SHEEP_S */ "name_sheep_s_00.knsc",
    /* SUB_NAME_BIRTH_SHEEP_L */ "name_sheep_l_00.knsc",
};
IOH_CHECK_COUNT(picture_screens, SUB_NAME_BIRTH_TYPE_COUNT);
static const char *picture_palettes[SUB_NAME_BIRTH_TYPE_COUNT] = {
    /* SUB_NAME_BIRTH_HERO */ "event_up_hero.kncl",
    /* SUB_NAME_BIRTH_HEROINE */ "event_up_heroine.kncl",
    /* SUB_NAME_BIRTH_DOG */ "name_dog.kncl",
    /* SUB_NAME_BIRTH_HORSE */ "name_horse.kncl",
    /* SUB_NAME_BIRTH_COW_S */ "name_cow_s.kncl",
    /* SUB_NAME_BIRTH_COW_L */ "name_cow_l.kncl",
    /* SUB_NAME_BIRTH_HEN_S */ "name_hen_s.kncl",
    /* SUB_NAME_BIRTH_HEN_L */ "name_hen_l.kncl",
    /* SUB_NAME_BIRTH_SHEEP_S */ "name_sheep_s.kncl",
    /* SUB_NAME_BIRTH_SHEEP_L */ "name_sheep_l.kncl",
};
IOH_CHECK_COUNT(picture_palettes, SUB_NAME_BIRTH_TYPE_COUNT);
static const char *picture_files[SUB_NAME_BIRTH_TYPE_COUNT] = {
    /* SUB_NAME_BIRTH_HERO */ "rom/console/SubNameBirth_Hero.bin",
    /* SUB_NAME_BIRTH_HEROINE */ "rom/console/SubNameBirth_Heroine.bin",
    /* SUB_NAME_BIRTH_DOG */ "rom/console/SubNameBirth_Dog.bin",
    /* SUB_NAME_BIRTH_HORSE */ "rom/console/SubNameBirth_Horse.bin",
    /* SUB_NAME_BIRTH_COW_S */ "rom/console/SubNameBirth_CowS.bin",
    /* SUB_NAME_BIRTH_COW_L */ "rom/console/SubNameBirth_CowL.bin",
    /* SUB_NAME_BIRTH_HEN_S */ "rom/console/SubNameBirth_HenS.bin",
    /* SUB_NAME_BIRTH_HEN_L */ "rom/console/SubNameBirth_HenL.bin",
    /* SUB_NAME_BIRTH_SHEEP_S */ "rom/console/SubNameBirth_SheepS.bin",
    /* SUB_NAME_BIRTH_SHEEP_L */ "rom/console/SubNameBirth_SheepL.bin",
};
IOH_CHECK_COUNT(picture_files, SUB_NAME_BIRTH_TYPE_COUNT);

/* Where the frame's corner goes in the BG1 screen. */
#pragma explicit_zero_data on
static s32 frame_corner_column = 0;
#pragma explicit_zero_data reset
static s32 frame_corner_row = FRAME_TILE_ROW;

/* The captions, their x and a per-language nudge, one entry per language (this build reads
 * entry 0). */
static const char *const name_text[LANGUAGE_COUNT] = {
    /* LANGUAGE_ENGLISH */ "Enter Name",
    /* LANGUAGE_FRENCH */ "Saisir nom",
    /* LANGUAGE_GERMAN */ "Namen eingeben",
    /* LANGUAGE_ITALIAN */ "Inserisci nome",
    /* LANGUAGE_SPANISH */ "Escribir nombre",
};
static const char *const birthday_text[LANGUAGE_COUNT] = {
    /* LANGUAGE_ENGLISH */ "Enter Birthday",
    /* LANGUAGE_FRENCH */ "Saisir date d'anniversaire",
    /* LANGUAGE_GERMAN */ "Geburtstag eingeben",
    /* LANGUAGE_ITALIAN */ "Inserisci compleanno",
    /* LANGUAGE_SPANISH */ "Fecha de nacimiento",
};
static const s32 name_dx[LANGUAGE_COUNT] = {
    /* LANGUAGE_ENGLISH */ 0,
    /* LANGUAGE_FRENCH */ 0,
    /* LANGUAGE_GERMAN */ -2,
    /* LANGUAGE_ITALIAN */ 0,
    /* LANGUAGE_SPANISH */ 0,
};
static const s32 birthday_dx[LANGUAGE_COUNT] = {
    /* LANGUAGE_ENGLISH */ 0,
    /* LANGUAGE_FRENCH */ 0,
    /* LANGUAGE_GERMAN */ -3,
    /* LANGUAGE_ITALIAN */ 0,
    /* LANGUAGE_SPANISH */ 0,
};
static const s32 name_x[LANGUAGE_COUNT] = {
    /* LANGUAGE_ENGLISH */ 11,
    /* LANGUAGE_FRENCH */ 11,
    /* LANGUAGE_GERMAN */ 9,
    /* LANGUAGE_ITALIAN */ 9,
    /* LANGUAGE_SPANISH */ 9,
};
static const s32 birthday_x[LANGUAGE_COUNT] = {
    /* LANGUAGE_ENGLISH */ 10,
    /* LANGUAGE_FRENCH */ 3,
    /* LANGUAGE_GERMAN */ 7,
    /* LANGUAGE_ITALIAN */ 6,
    /* LANGUAGE_SPANISH */ 7,
};

// --------------------
// FUNCTIONS
// --------------------

/* Load the frame and the type's picture into the sub screen's BG1 and BG2 and draw the caption: the
 * name entry's when `name_entry`, else the birthday entry's. */
SubNameBirth::SubNameBirth(u8 type_arg, int name_entry)
    : SubScreenBase(SUB_SCREEN_BG1 | SUB_SCREEN_BG2)
{
    const GXRgb *palette;
    const GXCharFmt16 *characters;
    const GXScrFmtText *screen;
    int size;
    int screen_entry;

    game_state = GameState::instance();
    type = type_arg;
    anim_frame = 0;
    anim_timer = 0;
    GXS_SetVisiblePlane(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2);
    debug_print_mode(1);

    G2S_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x2000,
                          GX_BG_CHARBASE_0x10000);
    G2S_SetBG2Priority(0);

    {
        File file;

        frame_gfx = (u8 *)file.load_all("rom/console/SubEvent_Normal.bin");
        frame_gfx_table = new ("SubNameBirth.cpp(99)") XbbTable(frame_gfx);

        palette = static_cast<const GXRgb *>(frame_gfx_table->data_by_name("event_up_normal.kncl"));
        size = frame_gfx_table->size_by_name("event_up_normal.kncl");
        GXS_LoadBGPltt(palette, 0x40, size);
        characters = static_cast<const GXCharFmt16 *>(
            frame_gfx_table->data_by_name("event_up_normal_bg.kncg"));
        size = frame_gfx_table->size_by_name("event_up_normal_bg.kncg");
        GXS_LoadBG2Char(characters, 0x2800, size);
        size = frame_gfx_table->size_by_name("event_up_normal_bg.knsc");
        screen = static_cast<const GXScrFmtText *>(
            frame_gfx_table->data_by_name("event_up_normal_bg.knsc"));
        MIi_CpuCopy32(screen, bg_screen_buffers[SUB_LAYER_BG2], size);
    }

    G2S_SetBG1Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x1000,
                      GX_BG_CHARBASE_0x10000, GX_BG_EXTPLTT_01);
    G2S_SetBG1Priority(0);
    {
        File file;

        picture_gfx = (u8 *)file.load_all(picture_files[type]);
        picture_gfx_table = new ("SubNameBirth.cpp(116)") XbbTable(picture_gfx);

        palette =
            static_cast<const GXRgb *>(picture_gfx_table->data_by_name(picture_palettes[type]));
        size = picture_gfx_table->size_by_name(picture_palettes[type]);
        GXS_LoadBGPltt(palette, 0xc0, size);
        characters = static_cast<const GXCharFmt16 *>(
            picture_gfx_table->data_by_name(picture_characters[type]));
        size = picture_gfx_table->size_by_name(picture_characters[type]);
        GXS_LoadBG1Char(characters, 0, size);
        if (type <= SUB_NAME_BIRTH_HEROINE) {
            size = picture_gfx_table->size_by_name(picture_screens[type]);
            screen = static_cast<const GXScrFmtText *>(
                picture_gfx_table->data_by_name(picture_screens[type]));
            MIi_CpuCopy32(screen, bg_screen_buffers[SUB_LAYER_BG1], size);
        }

        characters = static_cast<const GXCharFmt16 *>(
            frame_gfx_table->data_by_name("event_up_normal_waku.kncg"));
        size = frame_gfx_table->size_by_name("event_up_normal_waku.kncg");
        GXS_LoadBG1Char(characters, 0x6c00, size);
        screen_entry = bg_screen_entry(frame_corner_column, frame_corner_row);
        if (screen_entry > BG_SCREEN_ENTRIES)
            screen_entry = -1;
        size = frame_gfx_table->size_by_name("name_normal_waku.knsc");
        screen = static_cast<const GXScrFmtText *>(
            frame_gfx_table->data_by_name("name_normal_waku.knsc"));
        MIi_CpuCopy32(screen, bg_screen_buffers[SUB_LAYER_BG1] + screen_entry, size);
    }

    if (name_entry != 0)
        draw_text(name_text[LANGUAGE_ENGLISH], name_x[LANGUAGE_ENGLISH] + name_dx[LANGUAGE_ENGLISH],
                  FRAME_TILE_ROW, SUB_FONT_EVENT_TITLE, SUB_FONT_ROW_WINDOW, 1);
    else
        draw_text(birthday_text[LANGUAGE_ENGLISH],
                  birthday_x[LANGUAGE_ENGLISH] + birthday_dx[LANGUAGE_ENGLISH], FRAME_TILE_ROW,
                  SUB_FONT_EVENT_TITLE, SUB_FONT_ROW_WINDOW, 1);

    if (type == SUB_NAME_BIRTH_HERO) {
        delete[] picture_gfx;
        delete picture_gfx_table;
    }
    delete[] frame_gfx;
    delete frame_gfx_table;
}

/* The picture (the constructor already freed the hero's), then the base classes; delete returns
 * the object to its pool (ObjectNode's operator delete). */
SubNameBirth::~SubNameBirth()
{
    if (type != SUB_NAME_BIRTH_HERO) {
        delete[] picture_gfx;
        delete picture_gfx_table;
    }
    G2S_SetBG0Offset(0, 0);
}

/* The animals step through PICTURE_FRAMES frames, one every PICTURE_FRAME_TIME
 * updates, each copied into the BG1 screen. */
bool SubNameBirth::update()
{
    /* Where each animated picture goes, and its size. */
    SubNameBirthCells place = {{
        /* SUB_NAME_BIRTH_HERO */ {0, 0},
        /* SUB_NAME_BIRTH_HEROINE */ {0, 0},
        /* SUB_NAME_BIRTH_DOG */ {14, 10},
        /* SUB_NAME_BIRTH_HORSE */ {11, 8},
        /* SUB_NAME_BIRTH_COW_S */ {13, 9},
        /* SUB_NAME_BIRTH_COW_L */ {11, 8},
        /* SUB_NAME_BIRTH_HEN_S */ {15, 11},
        /* SUB_NAME_BIRTH_HEN_L */ {15, 11},
        /* SUB_NAME_BIRTH_SHEEP_S */ {14, 10},
        /* SUB_NAME_BIRTH_SHEEP_L */ {13, 9},
    }};
    SubNameBirthCells size = {{
        /* SUB_NAME_BIRTH_HERO */ {0, 0},
        /* SUB_NAME_BIRTH_HEROINE */ {0, 0},
        /* SUB_NAME_BIRTH_DOG */ {4, 4},
        /* SUB_NAME_BIRTH_HORSE */ {10, 8},
        /* SUB_NAME_BIRTH_COW_S */ {6, 6},
        /* SUB_NAME_BIRTH_COW_L */ {10, 7},
        /* SUB_NAME_BIRTH_HEN_S */ {2, 2},
        /* SUB_NAME_BIRTH_HEN_L */ {2, 2},
        /* SUB_NAME_BIRTH_SHEEP_S */ {4, 4},
        /* SUB_NAME_BIRTH_SHEEP_L */ {6, 5},
    }};
    BgTilePos *corner;
    int screen_entry;
    int picture_type;
    const char *name;

    switch (this->type) {
    case SUB_NAME_BIRTH_HERO:
    case SUB_NAME_BIRTH_HEROINE:
        break;
    case SUB_NAME_BIRTH_DOG:
    case SUB_NAME_BIRTH_HORSE:
    case SUB_NAME_BIRTH_COW_S:
    case SUB_NAME_BIRTH_COW_L:
    case SUB_NAME_BIRTH_HEN_S:
    case SUB_NAME_BIRTH_HEN_L:
    case SUB_NAME_BIRTH_SHEEP_S:
    case SUB_NAME_BIRTH_SHEEP_L:
        if (++anim_timer == PICTURE_FRAME_TIME) {
            if (++anim_frame > PICTURE_FRAMES - 1)
                anim_frame = 0;
            anim_timer = 0;
        }
        picture_type = this->type;
        corner = &place.by_type[picture_type];
        screen_entry = bg_screen_entry(corner->x, corner->y);
        screen_entry = (screen_entry > BG_SCREEN_ENTRIES) ? -1 : screen_entry;
        name = picture_screens[picture_type];
        screen_entries_copy(
            picture_gfx_table->data_at(anim_frame + picture_gfx_table->index_by_name(name)),
            bg_screen_buffers[SUB_LAYER_BG1] + screen_entry, size.by_type[picture_type].x,
            size.by_type[picture_type].y);
        break;
    }
    return true;
}

/* Nothing to render. */
void SubNameBirth::render()
{
}

/* Upload the screen's own BG layers; BG0, the caption, sits 6 lines lower. */
void SubNameBirth::vblank()
{
    if (bg_mask & SUB_SCREEN_BG0)
        GXS_LoadBG0Scr(bg_screen_buffers[SUB_LAYER_BG0], 0, BG_SCREEN_VISIBLE_BYTES);
    if (bg_mask & SUB_SCREEN_BG1)
        GXS_LoadBG1Scr(bg_screen_buffers[SUB_LAYER_BG1], 0, BG_SCREEN_VISIBLE_BYTES);
    if (bg_mask & SUB_SCREEN_BG2)
        GXS_LoadBG2Scr(bg_screen_buffers[SUB_LAYER_BG2], 0, BG_SCREEN_VISIBLE_BYTES);
    if (bg_mask & SUB_SCREEN_BG3)
        GXS_LoadBG3Scr(bg_screen_buffers[SUB_LAYER_BG3], 0, BG_SCREEN_VISIBLE_BYTES);
    G2S_SetBG0Offset(0, -6);
}
