/* TitleBack.cpp: the title screen's background, the people and animals that fade in, and the
 * three menu labels. */
#include "ui/title/TitleBack.hpp"

#include "common/heap.h"

#include "system/filesystem/xbb_file.hpp"
#include "system/render/widget_list.hpp"
#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/cell.hpp"
#include "system/sprite/cell_files.hpp"
#include "system/sprite/sprite.hpp"
#include "system/sprite/sprite_types.hpp"

#include "ui/title/title_fade.hpp"
#include "ui/title/TitleLabel.hpp"
#include "ui/title/TitleMain.hpp"

// --------------------
// CONSTANTS
// --------------------

/* frames between the fades' waves: the alpha grows by 1 a frame, and a wave starts when the one
 * before it is opaque */
#define TITLE_FADE_STAGGER CELL_ALPHA_OPAQUE

// --------------------
// TYPES
// --------------------

/* The two background sprites' positions and depths. */
struct TitleBackSprites {
    s16 pos[2][2];
    s32 z[2];
};

// --------------------
// DATA
// --------------------

/* The cells' and sprites' files in TitleMain's Title_*.bin: the menu labels' title_wifi_rogo
 * cells, the grass (kusa) and the sky, and the inhabitants of title_zyunin_01 and
 * title_zyunin_02, with the depth tables. */
static const char *s_wifi_palette = "title_wifi_rogo.NCLR";
static const s32 title_back_inhabitants_01_z[] = {
    /* TITLE_INHABITANTS_01_ELLIOT */ 18,
    /* TITLE_INHABITANTS_01_JULIA */ 14,
    /* TITLE_INHABITANTS_01_VAUGHN */ 15,
    /* TITLE_INHABITANTS_01_CHEN */ 16,
    /* TITLE_INHABITANTS_01_NATALIE */ 17,
    /* TITLE_INHABITANTS_01_FELICIA */ 19,
    /* TITLE_INHABITANTS_01_CHARLIE */ 20,
    /* TITLE_INHABITANTS_01_TARO */ 21,
};
IOH_CHECK_COUNT(title_back_inhabitants_01_z, TITLE_INHABITANTS_01_CELLS);
static const char *s_wifi_tiles = "title_wifi_rogo.NCBR";
static TileFiles s_kusa_files = {"title_bottom_kusa.NCBR", "title_bottom_kusa.NCLR"};
static TileFiles s_zyunin01_files = {"title_zyunin_01.NCBR", "title_zyunin_01.NCLR"};
static const s32 title_back_cells_z[] = {
    /* TITLE_CELL_TOUCH_PROMPT */ 24,
    /* TITLE_CELL_LABEL: New Game */ 24,
    /* Continue */ 24,
    /* Nintendo WFC */ 24,
    /* TITLE_CELL_LABEL_PRESSED: New Game */ 24,
    /* Continue */ 24,
    /* Nintendo WFC */ 24,
    /* TITLE_CELL_SHADOW_PLAYERS */ 13,
    /* TITLE_CELL_SHADOW_INHABITANTS_01: Elliot */ 8,
    /* Julia */ 4,
    /* Vaughn */ 5,
    /* Chen */ 7,
    /* Natalie */ 6,
    /* Felicia */ 9,
    /* Charlie */ 10,
    /* Taro */ 11,
    /* TITLE_CELL_SHADOW_ELIZA */ 12,
};
IOH_CHECK_COUNT(title_back_cells_z, TITLE_CELLS);
static CellAnimFiles s_wifi_cell = {"title_wifi_rogo.NCER", "title_wifi_rogo.NANR"};
static CellFiles s_zyunin02_files = {"title_zyunin_02.NCBR", "title_zyunin_02.NCLR",
                                     "title_zyunin_02.NCER", "title_zyunin_02.NANR"};
static CellAnimFiles s_zyunin01_cell = {"title_zyunin_01.NCER", "title_zyunin_01.NANR"};
static TileFiles s_sky_files = {"title_bottom_sky.NCBR", "title_bottom_sky.NCLR"};
static const s32 title_back_inhabitants_02_z[] = {
    /* TITLE_INHABITANTS_02_ELIZA */ 22,
    /* TITLE_INHABITANTS_02_PLAYERS */ 23,
    /* TITLE_INHABITANTS_02_FENCE */ 3,
    /* TITLE_INHABITANTS_02_TREES */ 2,
};
IOH_CHECK_COUNT(title_back_inhabitants_02_z, TITLE_INHABITANTS_02_CELLS);
static const TitleBackSprites title_back_sprites = {{{128, 186}, {128, 64}}, {1, 0}};

// --------------------
// FUNCTIONS
// --------------------

/* Constructor: the two background sprites, the cells from TitleMain's Title_*.bin, the ten fades
 * (each piece with its shadow, staggered by 31 frames) and the three menu labels
 * (TitleLabel.cpp). */
TitleBack::TitleBack(TitleMain *main)
{
    XbbTable *gfx_table;
    u16 i;
    u16 k;
    u16 cell;
    int j;

    this->main = main;
    intro_frame = 0;
    gfx_table = this->main->gfx_table_get();

    background_sprites[0] = sprite_create_screen_named(
        gfx_table->data_by_name(s_kusa_files.tiles), gfx_table->data_by_name(s_kusa_files.palette),
        title_back_sprites.pos[0][0], title_back_sprites.pos[0][1], s_kusa_files.tiles,
        s_kusa_files.palette, 0, 0);
    background_sprites[0]->set_depth(title_back_sprites.z[0]);
    background_sprites[1] = sprite_create_screen_named(
        gfx_table->data_by_name(s_sky_files.tiles), gfx_table->data_by_name(s_sky_files.palette),
        title_back_sprites.pos[1][0], title_back_sprites.pos[1][1], s_sky_files.tiles,
        s_sky_files.palette, CELL_SPRITE_SCROLL, 0);
    background_sprites[1]->scroll_s_step = -1;
    background_sprites[1]->set_depth(title_back_sprites.z[1]);

    for (i = 0; i < TITLE_INHABITANTS_01_CELLS; i++) {
        inhabitants_01_cells[i] = cell_create_data_animated(
            gfx_table->data_by_name(s_zyunin01_files.tiles),
            gfx_table->data_by_name(s_zyunin01_files.palette),
            gfx_table->data_by_name(s_zyunin01_cell.cells),
            gfx_table->data_by_name(s_zyunin01_cell.anims), s_zyunin01_files.tiles,
            s_zyunin01_files.palette, s_zyunin01_cell.cells, s_zyunin01_cell.anims, 128, 96);
        inhabitants_01_cells[i]->set_depth(title_back_inhabitants_01_z[i]);
        inhabitants_01_cells[i]->sequence_set(i);
        inhabitants_01_cells[i]->alpha = 0;
    }
    for (k = 0; k < TITLE_INHABITANTS_02_CELLS; k++) {
        inhabitants_02_cells[k] = cell_create_data_animated(
            gfx_table->data_by_name(s_zyunin02_files.tiles),
            gfx_table->data_by_name(s_zyunin02_files.palette),
            gfx_table->data_by_name(s_zyunin02_files.cells),
            gfx_table->data_by_name(s_zyunin02_files.anims), s_zyunin02_files.tiles,
            s_zyunin02_files.palette, s_zyunin02_files.cells, s_zyunin02_files.anims, 128, 96);
        inhabitants_02_cells[k]->set_depth(title_back_inhabitants_02_z[k]);
        inhabitants_02_cells[k]->sequence_set(k);
        inhabitants_02_cells[k]->alpha = 0;
    }
    inhabitants_02_cells[TITLE_INHABITANTS_02_FENCE]->alpha = CELL_ALPHA_OPAQUE;
    inhabitants_02_cells[TITLE_INHABITANTS_02_TREES]->alpha = CELL_ALPHA_OPAQUE;
    for (cell = 0; cell < TITLE_CELLS; cell++) {
        cells[cell] = cell_create_data_animated(
            gfx_table->data_by_name(s_wifi_tiles), gfx_table->data_by_name(s_wifi_palette),
            gfx_table->data_by_name(s_wifi_cell.cells), gfx_table->data_by_name(s_wifi_cell.anims),
            s_wifi_tiles, s_wifi_palette, s_wifi_cell.cells, s_wifi_cell.anims, 128, 96);
        cells[cell]->set_depth(title_back_cells_z[cell]);
        cells[cell]->sequence_set(cell);
    }
    cells[TITLE_CELL_SHADOW_PLAYERS]->alpha = 0;
    for (j = TITLE_CELL_SHADOW_PLAYERS + 1; j < TITLE_CELLS; j++)
        cells[j]->alpha = 0;

    fades = new ("TitleBack.cpp(189)") TitleFade[TITLE_FADES];
    fades[TITLE_FADE_PLAYERS].init(inhabitants_02_cells[TITLE_INHABITANTS_02_PLAYERS],
                                   cells[TITLE_CELL_SHADOW_PLAYERS], 0);
    fades[TITLE_FADE_CHEN].init(inhabitants_01_cells[TITLE_INHABITANTS_01_CHEN],
                                cells[TITLE_CELL_SHADOW_INHABITANTS_01 + TITLE_INHABITANTS_01_CHEN],
                                -TITLE_FADE_STAGGER);
    fades[TITLE_FADE_VAUGHN].init(
        inhabitants_01_cells[TITLE_INHABITANTS_01_VAUGHN],
        cells[TITLE_CELL_SHADOW_INHABITANTS_01 + TITLE_INHABITANTS_01_VAUGHN], -TITLE_FADE_STAGGER);
    fades[TITLE_FADE_NATALIE].init(
        inhabitants_01_cells[TITLE_INHABITANTS_01_NATALIE],
        cells[TITLE_CELL_SHADOW_INHABITANTS_01 + TITLE_INHABITANTS_01_NATALIE],
        -2 * TITLE_FADE_STAGGER);
    fades[TITLE_FADE_JULIA].init(
        inhabitants_01_cells[TITLE_INHABITANTS_01_JULIA],
        cells[TITLE_CELL_SHADOW_INHABITANTS_01 + TITLE_INHABITANTS_01_JULIA],
        -2 * TITLE_FADE_STAGGER);
    fades[TITLE_FADE_ELLIOT].init(
        inhabitants_01_cells[TITLE_INHABITANTS_01_ELLIOT],
        cells[TITLE_CELL_SHADOW_INHABITANTS_01 + TITLE_INHABITANTS_01_ELLIOT],
        -3 * TITLE_FADE_STAGGER);
    fades[TITLE_FADE_FELICIA].init(
        inhabitants_01_cells[TITLE_INHABITANTS_01_FELICIA],
        cells[TITLE_CELL_SHADOW_INHABITANTS_01 + TITLE_INHABITANTS_01_FELICIA],
        -3 * TITLE_FADE_STAGGER);
    fades[TITLE_FADE_CHARLIE].init(
        inhabitants_01_cells[TITLE_INHABITANTS_01_CHARLIE],
        cells[TITLE_CELL_SHADOW_INHABITANTS_01 + TITLE_INHABITANTS_01_CHARLIE],
        -4 * TITLE_FADE_STAGGER);
    fades[TITLE_FADE_ELIZA].init(inhabitants_02_cells[TITLE_INHABITANTS_02_ELIZA],
                                 cells[TITLE_CELL_SHADOW_ELIZA], -4 * TITLE_FADE_STAGGER);
    fades[TITLE_FADE_TARO].init(inhabitants_01_cells[TITLE_INHABITANTS_01_TARO],
                                cells[TITLE_CELL_SHADOW_INHABITANTS_01 + TITLE_INHABITANTS_01_TARO],
                                -4 * TITLE_FADE_STAGGER);
    labels = TitleLabel::array_create(this);
}

TitleBack::~TitleBack()
{
    int i;

    delete[] labels;
    delete[] fades;
    for (i = 0; i < TITLE_BACKGROUND_SPRITES; i++)
        CellSprite::destroy(background_sprites[i]);
    for (i = 0; i < TITLE_INHABITANTS_01_CELLS; i++)
        Cell::release(inhabitants_01_cells[i], 1);
    for (i = 0; i < TITLE_INHABITANTS_02_CELLS; i++)
        Cell::release(inhabitants_02_cells[i], 1);
    for (i = 0; i < TITLE_CELLS; i++)
        Cell::release(cells[i], 1);
}

/* Update (TitleMain's update): run the fades; once the last one is up, start the logo, and 120
 * frames later let TitleMain wait for a touch. */
bool TitleBack::update()
{
    WidgetList *list;

    fades_update();
    if (intro_frame == 0 && fades[TITLE_FADES - 1].done != 0) {
        this->main->logo_intro_start();
        intro_frame++;
    } else if (intro_frame != 0 && intro_frame < TITLE_LOGO_WAIT_FRAMES) {
        if (++intro_frame == TITLE_LOGO_WAIT_FRAMES) {
            blink = 0;
            this->main->prompt_start();
        }
    }
    list = WidgetList::instance();
    list->add(inhabitants_02_cells[TITLE_INHABITANTS_02_FENCE]);
    list->add(inhabitants_02_cells[TITLE_INHABITANTS_02_TREES]);
    return true;
}

/* Render (TitleMain's render): the two background sprites. */
void TitleBack::render()
{
    BillboardDrawList &list = *BillboardDrawList::instance();
    int i;

    for (i = 0; i < TITLE_BACKGROUND_SPRITES; i++)
        list.submit(background_sprites[i]);
}

/* The three menu labels no longer pressed. */
void TitleBack::labels_pressed_clear()
{
    int i;

    for (i = 0; i < TITLE_CHOICE_COUNT; i++)
        labels[i].pressed_clear();
}

/* Update and draw the three menu labels (`input_enabled` 0: draw only). */
void TitleBack::labels_submit(bool input_enabled)
{
    int i;

    for (i = 0; i < TITLE_CHOICE_COUNT; i++)
        labels[i].submit(input_enabled);
}

/* Blink "touch the screen": drawn 29 of every 61 frames (the counter runs 1..61). */
void TitleBack::prompt_blink()
{
    if (++blink < TITLE_BLINK_SHOWN_FRAMES)
        WidgetList::instance()->add(cells[TITLE_CELL_TOUCH_PROMPT]);
    if (blink > TITLE_BLINK_LAST_FRAME)
        blink = 0;
}

/* Skip the intro: every fade straight to full, intro done. */
void TitleBack::intro_skip()
{
    int i;

    for (i = 0; i < TITLE_FADES; i++)
        fades[i].finish();
    intro_frame = TITLE_LOGO_WAIT_FRAMES;
}

/* Run the ten fades. */
void TitleBack::fades_update()
{
    int i;

    for (i = 0; i < TITLE_FADES; i++) {
        fades[i].shadow_show();
        fades[i].cell_show();
        fades[i].level_step();
    }
}

/* Whether a save exists (TitleMain's). */
bool TitleBack::has_save_get()
{
    return this->main->has_save_get();
}

/* The owning TitleMain. */
TitleMain *TitleBack::main_get()
{
    return main;
}

/* TitleMain's Title_*.bin table. */
XbbTable *TitleBack::gfx_table_get()
{
    return this->main->gfx_table_get();
}

/* The cell of `choice`'s menu label, normal or pressed. */
Cell *TitleBack::label_cell_get(int choice, int pressed)
{
    Cell *cell = 0;

    switch (choice) {
    case TITLE_CHOICE_NEW_GAME:
        cell = (pressed == 0) ? cells[TITLE_CELL_LABEL + TITLE_CHOICE_NEW_GAME]
                              : cells[TITLE_CELL_LABEL_PRESSED + TITLE_CHOICE_NEW_GAME];
        break;
    case TITLE_CHOICE_CONTINUE:
        cell = (pressed == 0) ? cells[TITLE_CELL_LABEL + TITLE_CHOICE_CONTINUE]
                              : cells[TITLE_CELL_LABEL_PRESSED + TITLE_CHOICE_CONTINUE];
        break;
    case TITLE_CHOICE_WIFI:
        cell = (pressed == 0) ? cells[TITLE_CELL_LABEL + TITLE_CHOICE_WIFI]
                              : cells[TITLE_CELL_LABEL_PRESSED + TITLE_CHOICE_WIFI];
        break;
    }
    return cell;
}
