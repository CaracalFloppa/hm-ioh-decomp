/* ShisanCookList.cpp: the recipe list of the cooking page (assets book): the recipes of
 * the selected course, four rows at a time on a ring of five, scrolled one row per step.
 *
 * The class is in ui/assets_book/ShisanCookList.hpp, the rows in
 * ui/assets_book/ShisanCookLabel.hpp.
 */
#include "system/filesystem/File.hpp"
#include "ui/assets_book/ShisanCookList.hpp"

#include "common/heap.h"
#include "common/sound_labels.hpp"
#include "common/types.h"

#include "game/cooking/SubRecipe.hpp"
#include "game/game_state/game_state.hpp"

#include "system/filesystem/XbbArcManager.hpp"
#include "system/input/TouchManager.hpp"
#include "system/sound/sound.hpp"

#include "ui/assets_book/shisan_cursor.hpp"
#include "ui/assets_book/shisan_list_base.hpp"
#include "ui/assets_book/shisan_touch_keys.hpp"
#include "ui/assets_book/ShisanArrow.hpp"
#include "ui/assets_book/ShisanCook.hpp"
#include "ui/assets_book/ShisanCookLabel.hpp"
#include "ui/assets_book/ShisanCookMenu.hpp"
#include "ui/assets_book/ShisanMain.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* The course's recipes from its .bin; `first` is the first visible recipe, 0 starts at the
 * first known recipe of the course (at most the last four's first). */
ShisanCookList::ShisanCookList(ShisanCookMenu *menu, int first)
{
    int i;

    this->menu = menu;
    sliding = 0;
    cursor_row = 0;
    {
        File file;
        bin = (s16 *)file.load_all(this->menu->course_path_get());
    }
    ids = bin + 1;
    count = *bin;
    /* A saved first of 0 reads as none: a course Cook left scrolled to its top reopens at its
     * first known recipe. */
    if (first == 0) {
        this->first = first_known(ids, count);
        if (this->first + COOK_LIST_VISIBLE > count)
            this->first = count - COOK_LIST_VISIBLE;
    } else {
        this->first = first;
    }
    rows = ShisanCookLabel::array_create(this);
    for (i = 0; i < COOK_LIST_VISIBLE; i++) {
        rows[i].set_recipe((ids + this->first)[i]);
    }
    spare = COOK_LIST_VISIBLE;
    rows[spare].visible_set(0);
    create_arrows(6, SHISAN_TOUCH_KEY_BUTTON, 204, 28, 140);
    if (this->first != 0)
        arrow_get(SHISAN_ARROW_UP)->active_set(1);
    if (this->first + COOK_LIST_VISIBLE < count)
        arrow_get(SHISAN_ARROW_DOWN)->active_set(1);
    cursor = new ("ShisanCookList.cpp(79)")
        ShisanCursor(SHISAN_CURSOR_COOKING, this->menu->gfx_table_get());
}

/* Clears the recipe panel. */
ShisanCookList::~ShisanCookList()
{
    menu->panel_get()->show_recipe(-1);
    delete cursor;
    delete[] rows;
    delete[] bin;
}

/* Update the five rows, then the arrows. */
bool ShisanCookList::update()
{
    int i;
    for (i = 0; i < COOK_LIST_ROWS; i++) {
        rows[i].update();
    }
    ShisanListBase::update();
    return true;
}

/* Render the five rows. */
void ShisanCookList::draw()
{
    int i;
    for (i = 0; i < COOK_LIST_ROWS; i++) {
        rows[i].render();
    }
}

/* Scroll one row, a ShisanArrowDirection; ignored while a scroll is running (slide_end ends it). */
void ShisanCookList::scroll(int direction)
{
    if (sliding)
        return;
    sliding = true;
    switch (direction) {
    case SHISAN_ARROW_UP:
        scroll_back();
        break;
    case SHISAN_ARROW_DOWN:
        scroll_forward();
        break;
    }
}

/* Scroll back one recipe: the spare row takes the recipe before the first one
 * above the list and every row slides down. */
void ShisanCookList::scroll_back()
{
    int i;
    ShisanCookLabel *row;
    SubRecipe *panel;
    unsigned char slot;
    rows[spare].y_above_set();
    rows[spare].set_recipe((ids + first)[-1]);
    rows[spare].visible_set(1);
    for (i = 0; i < COOK_LIST_ROWS; i++)
        rows[i].slide_down_begin();
    spare = (spare + COOK_LIST_ROWS - 1) % COOK_LIST_ROWS;
    row = &rows[spare & 0xff];
    if (row == cursor_row) {
        panel = menu->panel_get();
        cursor_row->cursor_clear();
        slot = (spare + COOK_LIST_ROWS - 1) % COOK_LIST_ROWS;
        row = &rows[slot & 0xff];
        cursor_row = row;
        row->cursor_show(cursor, panel);
    }
    first = first - 1;
    if (first != 0) {
        arrow_get(SHISAN_ARROW_UP)->active_set(1);
    } else {
        arrow_get(SHISAN_ARROW_UP)->active_set(0);
    }
    arrow_get(SHISAN_ARROW_DOWN)->active_set(1);
}

/* Scroll forward one recipe: the spare row takes the recipe after the last
 * visible one below the list and every row slides up. */
void ShisanCookList::scroll_forward()
{
    int i;
    ShisanCookLabel *row;
    SubRecipe *panel;
    unsigned char slot;
    rows[spare].y_below_set();
    rows[spare].set_recipe((ids + first)[COOK_LIST_VISIBLE]);
    rows[spare].visible_set(1);
    for (i = 0; i < COOK_LIST_ROWS; i++)
        rows[i].slide_up_begin();
    spare = (spare + 1) % COOK_LIST_ROWS;
    row = &rows[spare & 0xff];
    if (row == cursor_row) {
        panel = menu->panel_get();
        cursor_row->cursor_clear();
        slot = (spare + 1) % COOK_LIST_ROWS;
        row = &rows[slot & 0xff];
        cursor_row = row;
        row->cursor_show(cursor, panel);
    }
    first = first + 1;
    if (first + COOK_LIST_VISIBLE < count) {
        arrow_get(SHISAN_ARROW_DOWN)->active_set(1);
    } else {
        arrow_get(SHISAN_ARROW_DOWN)->active_set(0);
    }
    arrow_get(SHISAN_ARROW_UP)->active_set(1);
}

/* The row in ring slot `slot` finished sliding; once it is the spare row it is
 * hidden and the scroll is over. */
void ShisanCookList::slide_end(int slot)
{
    unsigned char spare = this->spare;
    if (spare != slot)
        return;
    rows[spare].visible_set(0);
    sliding = false;
}

/* A row was pressed. A new row takes the cursor. The cursor's row hands its recipe
 * to the cooking screen when it is known, else gives the warning sound; in the assets book it
 * does nothing. */
void ShisanCookList::press_row(ShisanCookLabel *row)
{
    if (cursor_row != row) {
        sound_play(SEQ_TOUCH, SOUND_VOICE_SE);
        select_row(row);
    } else {
        ShisanCook *page = menu->page_get();
        int recipe;
        if (page->screen_mode_get() == SHISAN_MODE_BOOK)
            return;
        recipe = row->recipe_get();
        if (GameState::instance()->recipe_known_get(recipe))
            page->recipe_choose(recipe);
        else
            sound_play(SEQ_WARNING, SOUND_VOICE_SE);
    }
}

/* Put the cursor on `row` and show its recipe on the panel. */
void ShisanCookList::select_row(ShisanCookLabel *row)
{
    SubRecipe *panel;
    cursor_clear();
    cursor_row = row;
    panel = menu->panel_get();
    cursor_row->cursor_show(cursor, panel);
}

/* Take the cursor off its row. */
void ShisanCookList::cursor_clear()
{
    if (cursor_row == 0)
        return;
    cursor_row->cursor_clear();
    cursor_row = 0;
}

int ShisanCookList::first_get()
{
    return first;
}

TouchManager *ShisanCookList::touch_get()
{
    return menu->touch_get();
}

XbbTable *ShisanCookList::gfx_table_get()
{
    return menu->gfx_table_get();
}

FontManager *ShisanCookList::fonts_get()
{
    return menu->fonts_get();
}

XbbArcManager *ShisanCookList::item_bank_get()
{
    return menu->item_bank_get();
}

/* The index of the first recipe the player knows, or 0. */
int ShisanCookList::first_known(s16 *ids, int count)
{
    unsigned char i;
    GameState *game_state = GameState::instance();
    for (i = 0; i < count; i++) {
        if (game_state->recipe_known_get(ids[i])) {
            return i;
        }
    }
    return 0;
}
