/* ShisanMineralLabel.cpp: one row of the mineral list on the mineral page (assets book): the
 * mineral's name, its count and its item icon once collected, sliding one row per scroll step.
 *
 * The class is in ui/assets_book/ShisanMineralLabel.hpp, the list in
 * ui/assets_book/shisan_mineral_list.hpp.
 */
#include "ui/assets_book/ShisanMineralLabel.hpp"

#include <nnsys/g2d/fmt/g2d_Common_data.h>

#include "common/heap.h"

#include "game/game_state/game_state.hpp"
#include "game/items/ItemDataBase.hpp"

#include "system/filesystem/xbb_file.hpp"
#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/sprite.hpp"
#include "system/text/Font.hpp"
#include "system/text/FontManager.hpp"
#include "system/text/FontNode.hpp"

#include "ui/assets_book/shisan_mineral_list.hpp"
#include "ui/assets_book/ShisanMineral.hpp"

// --------------------
// FUNCTIONS
// --------------------

ShisanMineralLabel::ShisanMineralLabel()
{
    int i;
    visible = 1;
    timer = 0;
    for (i = 0; i < ARRAY_COUNT(backgrounds); i++) {
        backgrounds[i] = 0;
    }
    for (i = 0; i < ARRAY_COUNT(texts); i++) {
        texts[i] = 0;
    }
    background = 0;
}

ShisanMineralLabel::~ShisanMineralLabel()
{
    int i;
    for (i = 0; i < ARRAY_COUNT(backgrounds); i++) {
        if (backgrounds[i] != 0) {
            CellSprite::destroy(backgrounds[i]);
        }
    }
    for (i = 0; i < ARRAY_COUNT(texts); i++) {
        if (texts[i] != 0) {
            texts[i]->deactivate();
        }
    }
}

/* While a slide runs, move the row's backgrounds, icon and texts one step; the
 * last step tells the list. */
bool ShisanMineralLabel::update()
{
    int i;
    if (timer == 0) {
        return true;
    }
    top_y += velocity;
    for (i = 0; i < ARRAY_COUNT(backgrounds); i++) {
        if (backgrounds[i] != 0) {
            backgrounds[i]->rect.y += velocity;
        }
    }
    if (icon != 0) {
        icon->rect.y += velocity;
    }
    for (i = 0; i < ARRAY_COUNT(texts); i++) {
        if (texts[i] != 0) {
            texts[i]->y_move(velocity);
        }
    }
    velocity += accel;
    timer--;
    if (timer == 0) {
        list->slide_end(slot);
    }
    return true;
}

/* Render a visible row's background and its icon. */
void ShisanMineralLabel::render()
{
    BillboardDrawList *draw_list = BillboardDrawList::instance();
    if (visible == 0) {
        return;
    }
    draw_list->submit(background);
    if (icon == 0) {
        return;
    }
    draw_list->submit(icon);
}

/* The four rows of `list`. */
ShisanMineralLabel *ShisanMineralLabel::array_create(ShisanMineralList *list)
{
    unsigned char i = 0;
    ShisanMineralLabel *rows =
        new ("ShisanMineralLabel.cpp(176)") ShisanMineralLabel[MINERAL_LIST_ROWS];
    for (i = 0; i < MINERAL_LIST_ROWS; i++) {
        rows[i].init(list, i);
    }
    return rows;
}

/* The row backgrounds' tiles and palettes: [0] a collected mineral, [1] an uncollected one. */
static const char *s_tiles[] = {"mineral_frame00.NCBR", "mineral_frame01.NCBR"};
static const char *s_palettes[] = {"mineral_frame00.NCLR", "mineral_frame01.NCLR"};

/* Place row `slot` and build both backgrounds. */
void ShisanMineralLabel::init(ShisanMineralList *list, int slot)
{
    XbbTable *gfx_table;
    int i;
    const char *palette_name;
    CellSprite *sprite;
    this->list = list;
    this->slot = slot;
    top_y = row_y(this->slot);
    gfx_table = this->list->page_get()->gfx_table_get();
    for (i = 0; i < ARRAY_COUNT(s_tiles); i++) {
        palette_name = s_palettes[i];
        NNSG2dBinaryFileHeader *tiles =
            static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(s_tiles[i]));
        sprite = sprite_create_screen_named(tiles, gfx_table->data_by_name(palette_name), 128,
                                            (s16)(top_y + 32), s_tiles[i], palette_name, 0, 0);
        backgrounds[i] = sprite;
        sprite->set_depth(1);
    }
}

/* Show mineral `mineral`: an uncollected one gets the plain background; a
 * collected one its name, its count and the page's item icon. */
void ShisanMineralLabel::set_mineral(short mineral)
{
    int i;
    int count;
    FontManager *fonts;
    this->mineral = mineral;
    for (i = 0; i < ARRAY_COUNT(texts); i++) {
        if (texts[i] != 0) {
            texts[i]->deactivate();
            texts[i] = 0;
        }
    }
    icon = 0;
    count = GameState::instance()->minerals_dug_get(this->mineral);
    if (count == 0) {
        background = backgrounds[1];
        background->rect.y = top_y + 32;
        return;
    }
    background = backgrounds[0];
    background->rect.y = top_y + 32;
    fonts = list->page_get()->fonts_get();
    texts[0] = fonts->add_text((ItemDataBase::instance())->record(this->mineral)->name, 56, 0, 2, 1,
                               FONT_MENU_YELLOW);
    texts[0]->y_set(top_y + 16);
    texts[1] = fonts->add_number(count, 176, 0, 2, 1, FONT_MENU_YELLOW);
    texts[1]->y_set(top_y + 32);
    icon = list->page_get()->item_sprite(this->mineral);
    icon->set_position(32, (s16)(top_y + 24));
}

/* Slide up one row (four frames). */
void ShisanMineralLabel::slide_up_begin()
{
    velocity = -15;
    accel = 2;
    timer = 4;
}

/* Slide down one row (four frames). */
void ShisanMineralLabel::slide_down_begin()
{
    velocity = 15;
    accel = -2;
    timer = 4;
}

/* Put the row above the first visible one. */
void ShisanMineralLabel::y_above_set()
{
    top_y = row_y(-1);
}

/* Put the row below the last visible one. */
void ShisanMineralLabel::y_below_set()
{
    top_y = row_y(MINERAL_LIST_VISIBLE);
}

/* Show or hide the row. */
void ShisanMineralLabel::visible_set(u8 visible)
{
    this->visible = visible;
}

/* The position of row `index`. */
short ShisanMineralLabel::row_y(int index)
{
    return index * MINERAL_LABEL_ROW_HEIGHT + MINERAL_LABEL_FIRST_Y;
}
