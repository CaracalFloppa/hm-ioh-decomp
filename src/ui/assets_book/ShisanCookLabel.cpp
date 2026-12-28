/* ShisanCookLabel.cpp: one row of the recipe list on the cooking page (assets book): the
 * recipe's name, its item icon and the touch widget that selects it, sliding one row per scroll
 * step.
 */
#include "ui/assets_book/ShisanCookLabel.hpp"

#include <nnsys/g2d/fmt/g2d_Common_data.h>

#include "common/heap.h"
#include "common/types.h"

#include "game/cooking/SubRecipe.hpp"
#include "game/game_state/game_state.hpp"
#include "game/items/ItemDataBase.hpp"

#include "system/filesystem/xbb_arc_entry.hpp"
#include "system/filesystem/xbb_file.hpp"
#include "system/filesystem/XbbArcManager.hpp"
#include "system/input/TouchManager.hpp"
#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/cell_files.hpp"
#include "system/sprite/sprite.hpp"
#include "system/sprite/sprite_types.hpp"
#include "system/text/Font.hpp"
#include "system/text/FontManager.hpp"
#include "system/text/FontNode.hpp"

#include "ui/assets_book/shisan_cursor.hpp"
#include "ui/assets_book/shisan_touch_keys.hpp"
#include "ui/assets_book/ShisanCookList.hpp"

// --------------------
// FUNCTIONS
// --------------------

ShisanCookLabel::ShisanCookLabel()
{
    int i;
    visible = 1;
    name_text = 0;
    icon = 0;
    cursor = 0;
    for (i = 0; i < ARRAY_COUNT(icon_parts); i++) {
        icon_parts[i] = 0;
    }
    timer = 0;
}

ShisanCookLabel::~ShisanCookLabel()
{
    int i;
    if (name_text != 0) {
        name_text->deactivate();
    }
    CellSprite::destroy(background);
    touch_row->deactivate();
    if (icon != 0) {
        CellSprite::destroy(icon);
        for (i = 0; i < ARRAY_COUNT(icon_parts); i++) {
            icon_parts[i]->release();
        }
    }
}

/* A press on a visible row goes to the list. */
void ShisanCookLabel::press()
{
    if (visible == 0) {
        return;
    }
    if (!press_gate()) {
        return;
    }
    list->press_row(this);
}

/* Draw the cursor and, while a slide runs, move the row, its icon, name and cursor one step;
 * the last step tells the list and moves the touch row. */
bool ShisanCookLabel::update()
{
    if (cursor != 0) {
        cursor->draw();
    }
    if (timer == 0) {
        return true;
    }
    top_y += velocity;
    background->rect.y += velocity;
    if (icon != 0) {
        icon->rect.y += velocity;
    }
    if (name_text != 0) {
        name_text->y_move(velocity);
    }
    if (cursor != 0) {
        cursor->y_set(top_y);
    }
    velocity += accel;
    timer--;
    if (timer == 0) {
        list->slide_end(slot);
        set_y(top_y + 4);
    }
    return true;
}

/* Render a visible row and its icon. */
void ShisanCookLabel::render()
{
    BillboardDrawList *draw_list;
    if (visible == 0) {
        return;
    }
    draw_list = BillboardDrawList::instance();
    draw_list->submit(background);
    if (icon == 0) {
        return;
    }
    draw_list->submit(icon);
}

/* The five rows of `list`. */
ShisanCookLabel *ShisanCookLabel::array_create(ShisanCookList *list)
{
    unsigned char i;
    ShisanCookLabel *rows = new ("ShisanCookLabel.cpp(210)") ShisanCookLabel[COOK_LIST_ROWS];
    for (i = 0; i < COOK_LIST_ROWS; i++) {
        rows[i].init(list, i);
    }
    return rows;
}

/* The row background's tiles and palette. */
static TileFiles s_background = {"cooking_01.NCBR", "cooking_01.NCLR"};

/* Place row `slot`, build its background and add its touch row to the list's
 * touch manager. */
void ShisanCookLabel::init(ShisanCookList *list, int slot)
{
    XbbTable *gfx_table;
    const char *palette_name;
    this->list = list;
    this->slot = slot;
    top_y = row_y(this->slot);
    gfx_table = this->list->gfx_table_get();
    palette_name = s_background.palette;
    NNSG2dBinaryFileHeader *tiles =
        static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(s_background.tiles));
    background =
        sprite_create_screen_named(tiles, gfx_table->data_by_name(palette_name), 128,
                                   (s16)(top_y + 16), s_background.tiles, palette_name, 0, 1);
    background->set_depth(2);
    touch_row = this->list->touch_get()->row_add(this, 8, (s16)(top_y + 4), 208, 24,
                                                 SHISAN_TOUCH_KEY_LABEL);
}

/* Show recipe `recipe_id`: its name, and its item icon when the player knows
 * it (the unknown name otherwise). */
void ShisanCookLabel::set_recipe(int recipe_id)
{
    FontManager *fonts;
    XbbArcManager *bank;
    CellSprite *old_icon;
    XbbArcEntry *old_parts[2];
    int i;
    this->recipe = recipe_id;
    if (name_text != 0) {
        name_text->deactivate();
        name_text = 0;
    }
    background->rect.y = top_y + 16;
    fonts = list->fonts_get();
    if (!GameState::instance()->recipe_known_get(this->recipe)) {
        if (icon != 0) {
            CellSprite::destroy(icon);
            icon = 0;
            for (i = 0; i < ARRAY_COUNT(icon_parts); i++) {
                icon_parts[i]->release();
                icon_parts[i] = 0;
            }
        }
        /* eleven full-width question marks */
        name_text = fonts->add_text("\x81\x48\x81\x48\x81\x48\x81\x48\x81\x48\x81\x48\x81\x48"
                                    "\x81\x48\x81\x48\x81\x48\x81\x48",
                                    40, 0, 3, 2, FONT_MENU_YELLOW);
        name_text->y_set(top_y + 16);
        return;
    }
    name_text = fonts->add_text((ItemDataBase::instance())->record(this->recipe)->name, 40, 0, 3, 1,
                                FONT_MENU_YELLOW);
    name_text->y_set(top_y + 16);
    old_icon = icon;
    for (i = 0; i < ARRAY_COUNT(old_parts); i++) {
        old_parts[i] = icon_parts[i];
    }
    bank = list->item_bank_get();
    icon_parts[0] = bank->entry(this->recipe * ITEM_ICON_SEGMENTS);
    icon_parts[1] = bank->entry(this->recipe * ITEM_ICON_SEGMENTS + 1);
    icon = item_icon_sprite_create(this->recipe, icon_parts[0]->segment_get(),
                                   icon_parts[1]->segment_get(), 28, (s16)(top_y + 16), 0, 1);
    icon->set_depth(3);
    if (old_icon == 0) {
        return;
    }
    CellSprite::destroy(old_icon);
    for (i = 0; i < ARRAY_COUNT(old_parts); i++) {
        old_parts[i]->release();
    }
}

/* Put the row below the last visible one. */
void ShisanCookLabel::y_below_set()
{
    top_y = row_y(COOK_LIST_VISIBLE);
}

/* Put the row above the first visible one. */
void ShisanCookLabel::y_above_set()
{
    top_y = row_y(-1);
}

/* Slide up one row (four frames). */
void ShisanCookLabel::slide_up_begin()
{
    velocity = -12;
    accel = 2;
    timer = 4;
}

/* Slide down one row (four frames). */
void ShisanCookLabel::slide_down_begin()
{
    velocity = 12;
    accel = -2;
    timer = 4;
}

/* The row loses the cursor. */
void ShisanCookLabel::cursor_clear()
{
    cursor = 0;
}

/* Give the row the cursor and show its recipe in the panel (-1 for an unknown
 * recipe). */
void ShisanCookLabel::cursor_show(ShisanCursor *cursor, SubRecipe *panel)
{
    this->cursor = cursor;
    cursor->y_set(top_y);
    if (GameState::instance()->recipe_known_get(recipe)) {
        panel->show_recipe(recipe);
    } else {
        panel->show_recipe(-1);
    }
}

/* Show or hide the row (a hidden row ignores a press). */
void ShisanCookLabel::visible_set(u8 visible)
{
    this->visible = visible;
}

/* The row's recipe. */
int ShisanCookLabel::recipe_get()
{
    return recipe;
}

/* The position of row `index`. */
short ShisanCookLabel::row_y(int index)
{
    return index * COOK_LABEL_ROW_HEIGHT + COOK_LABEL_FIRST_Y;
}
