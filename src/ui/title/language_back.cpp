/* language_back.cpp: the background of the language-select page (LanguageBack): the sky, the two
 * sprites and the five language labels. */
#include "ui/title/language_back.hpp"

#include <nitro/gx/gx.h>
#include <nitro/gx/gx_bgcnt.h>
#include <nitro/gx/gx_load.h>
#include <nitro/gx/g2.h>

#include "common/language.hpp"

#include "system/filesystem/xbb_file.hpp"
#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/cell.hpp"
#include "system/sprite/cell_files.hpp"
#include "system/sprite/sprite.hpp"
#include "system/sprite/sprite_types.hpp"

#include "ui/title/LanguageLabel.hpp"
#include "ui/title/LanguageMain.hpp"

// --------------------
// DATA
// --------------------

/* The background's two sprites: their sprite files and screen positions. */
static TileFiles language_background_files[] = {
    {"title_bottom_lan.NCBR", "title_bottom_lan.NCLR"},
    {"title_bottom_sky.NCBR", "title_bottom_sky.NCLR"},
};
static const struct {
    s16 x;
    s16 y;
} language_background_pos[] = {{128, 128}, {128, 64}};

/* The language cells' sprite files. */
static CellFiles language_label_files = {
    "title_lan_select.NCBR",
    "title_lan_select.NCLR",
    "title_lan_select.NCER",
    "title_lan_select.NANR",
};

// --------------------
// FUNCTIONS
// --------------------

/* Constructor: the sky in the sub screen's BG0, the two sprites (title_bottom_lan drawn
 * over title_bottom_sky), the languages' cells and the labels. */
LanguageBack::LanguageBack(LanguageMain *owner)
{
    XbbTable *gfx_table;
    u16 i;

    this->owner = owner;
    gfx_table = owner->gfx_table_get();
    GXS_SetVisiblePlane(GX_PLANEMASK_BG0);
    G2S_SetBG0Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x0000,
                      GX_BG_CHARBASE_0x04000, GX_BG_EXTPLTT_01);
    G2S_SetBG0Priority(0);
    GXS_LoadBG0Char(gfx_table->data_by_name("title_up_rogo.kncg"), 0,
                    gfx_table->size_by_name("title_up_rogo.kncg"));
    GXS_LoadBGPltt(gfx_table->data_by_name("title_up_rogo.kncl"), 0,
                   gfx_table->size_by_name("title_up_rogo.kncl"));
    GXS_LoadBG0Scr(gfx_table->data_by_name("title_up_sky.knsc"), 0,
                   gfx_table->size_by_name("title_up_sky.knsc"));

    background_sprites[0] = sprite_create_screen_named(
        gfx_table->data_by_name(language_background_files[0].tiles),
        gfx_table->data_by_name(language_background_files[0].palette), language_background_pos[0].x,
        language_background_pos[0].y, language_background_files[0].tiles,
        language_background_files[0].palette, 0, 0);
    background_sprites[0]->set_depth(1);
    background_sprites[1] = sprite_create_screen_named(
        gfx_table->data_by_name(language_background_files[1].tiles),
        gfx_table->data_by_name(language_background_files[1].palette), language_background_pos[1].x,
        language_background_pos[1].y, language_background_files[1].tiles,
        language_background_files[1].palette, CELL_SPRITE_SCROLL, 0);
    background_sprites[1]->set_depth(0);
    background_sprites[1]->scroll_s_step = -1;

    for (i = 0; i < ARRAY_COUNT(cells); i++) {
        cells[i] = cell_create_data_animated(
            gfx_table->data_by_name(language_label_files.tiles),
            gfx_table->data_by_name(language_label_files.palette),
            gfx_table->data_by_name(language_label_files.cells),
            gfx_table->data_by_name(language_label_files.anims), language_label_files.tiles,
            language_label_files.palette, language_label_files.cells, language_label_files.anims,
            128, 96);
        cells[i]->set_depth(2);
        cells[i]->sequence_set(i);
    }
    labels = LanguageLabel::array_create(this);
}

/* Destructor: the five labels, the two sprites, the ten label cells; the sub screen's BG0 scroll
 * back to 0. */
LanguageBack::~LanguageBack()
{
    int i;

    delete[] labels;
    for (i = 0; i < ARRAY_COUNT(background_sprites); i++) {
        CellSprite::destroy(background_sprites[i]);
    }
    for (i = 0; i < ARRAY_COUNT(cells); i++) {
        Cell::release(cells[i], 1);
    }
    G2S_SetBG0Offset(0, 0);
}

/* Queue the two sprites and step the sub screen's BG0 scroll. */
void LanguageBack::render()
{
    /* The sub screen's BG0 scroll: a screen's width (256) down to 1, then again. */
    static int sky_scroll = GX_LCD_SIZE_X;
    BillboardDrawList *list = BillboardDrawList::s_instance;
    int i;

    for (i = 0; i < ARRAY_COUNT(background_sprites); i++) {
        list->submit(background_sprites[i]);
    }
    if (sky_scroll <= 0) {
        sky_scroll = GX_LCD_SIZE_X;
    }
    G2S_SetBG0Offset(sky_scroll--, 0);
}

/* Queue the five language labels; `input_enabled` also runs their touch handling (LanguageMain
 * passes 0 while a confirmation window is open). */
void LanguageBack::labels_submit(int input_enabled)
{
    int i;

    for (i = 0; i < LANGUAGE_COUNT; i++)
        labels[i].submit(input_enabled);
}

LanguageMain *LanguageBack::owner_get()
{
    return owner;
}

/* The cell of `language`'s label: cells[language] normal, cells[LANGUAGE_COUNT + language]
 * pressed. */
Cell *LanguageBack::label_cell_get(int language, int pressed)
{
    Cell *cell = 0;
    switch (language) {
    case LANGUAGE_ENGLISH:
        if (!pressed)
            cell = cells[LANGUAGE_ENGLISH];
        else
            cell = cells[LANGUAGE_COUNT + LANGUAGE_ENGLISH];
        break;
    case LANGUAGE_FRENCH:
        if (!pressed)
            cell = cells[LANGUAGE_FRENCH];
        else
            cell = cells[LANGUAGE_COUNT + LANGUAGE_FRENCH];
        break;
    case LANGUAGE_GERMAN:
        if (!pressed)
            cell = cells[LANGUAGE_GERMAN];
        else
            cell = cells[LANGUAGE_COUNT + LANGUAGE_GERMAN];
        break;
    case LANGUAGE_ITALIAN:
        if (!pressed)
            cell = cells[LANGUAGE_ITALIAN];
        else
            cell = cells[LANGUAGE_COUNT + LANGUAGE_ITALIAN];
        break;
    case LANGUAGE_SPANISH:
        if (!pressed)
            cell = cells[LANGUAGE_SPANISH];
        else
            cell = cells[LANGUAGE_COUNT + LANGUAGE_SPANISH];
        break;
    }
    return cell;
}
