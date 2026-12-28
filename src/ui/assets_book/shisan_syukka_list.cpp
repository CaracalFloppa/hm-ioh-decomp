/* shisan_syukka_list.cpp: ShisanSyukkaList, the shipping page's list: the items of the selected
 * category's rom/shisan/syukka*.bin on the menu's ring of four rows, three visible, scrolled one
 * row per step.
 */
#include "system/filesystem/File.hpp"
#include "ui/assets_book/shisan_syukka_list.hpp"

#include "common/heap.h"

#include "game/game_state/game_state.hpp"

#include "system/filesystem/XbbArcManager.hpp"

#include "ui/assets_book/shisan_touch_keys.hpp"
#include "ui/assets_book/ShisanArrow.hpp"
#include "ui/assets_book/ShisanSyukkaLabel.hpp"
#include "ui/assets_book/ShisanSyukkaMenu.hpp"

// --------------------
// DATA
// --------------------

/* The categories' item lists, by tab. */
static const char *s_files[SHISAN_SYUKKA_CATEGORY_COUNT] = {
    /* SHISAN_SYUKKA_CROPS */ "rom/shisan/syukkacrop.bin",
    /* SHISAN_SYUKKA_COOKING */ "rom/shisan/syukkacook.bin",
    /* SHISAN_SYUKKA_ORE */ "rom/shisan/syukkaore.bin",
    /* SHISAN_SYUKKA_FISH */ "rom/shisan/syukkafish.bin",
    /* SHISAN_SYUKKA_ANIMAL */ "rom/shisan/syukkaanimal.bin",
    /* SHISAN_SYUKKA_OTHER */ "rom/shisan/syukkaother.bin",
};

// --------------------
// FUNCTIONS
// --------------------

/* Starts at the first shipped item (at most count - 3), takes the menu's four
 * rows and fills three. */
ShisanSyukkaList::ShisanSyukkaList(ShisanSyukkaMenu *menu)
{
    this->menu = menu;
    panel = menu->panel_get();
    cursor = this->menu->cursor_get();
    {
        File file;
        bin = (s16 *)file.load_all(s_files[this->menu->category_get()]);
    }
    ids = bin + 1;
    count = *bin;
    sliding = 0;
    cursor_row = 0;
    first = first_shipped(ids, count);
    if (first + SYUKKA_LIST_VISIBLE > count)
        first = count - SYUKKA_LIST_VISIBLE;
    rows = this->menu->rows_get();
    for (int i = 0; i < SYUKKA_LIST_ROWS; i++)
        rows[i].reset(this);
    for (int i = 0; i < SYUKKA_LIST_VISIBLE; i++)
        rows[i].set_item((ids + first)[i]);
    spare = SYUKKA_LIST_VISIBLE;
    rows[spare].visible_set(0);
    create_arrows(8, SHISAN_TOUCH_KEY_BUTTON, 204, 28, 140);
    if (first != 0)
        arrow_get(SHISAN_ARROW_UP)->active_set(1);
    if (first + SYUKKA_LIST_VISIBLE < count)
        arrow_get(SHISAN_ARROW_DOWN)->active_set(1);
}

/* The rows are the menu's. */
ShisanSyukkaList::~ShisanSyukkaList()
{
    delete[] bin;
}

/* Update the arrows, then the four rows. */
bool ShisanSyukkaList::update()
{
    int i;
    ShisanListBase::update();
    for (i = 0; i < SYUKKA_LIST_ROWS; i++) {
        rows[i].update();
    }
    return true;
}

/* Render the four rows. */
void ShisanSyukkaList::draw()
{
    int i;
    for (i = 0; i < SYUKKA_LIST_ROWS; i++)
        rows[i].render();
}

/* Scroll back one item: the spare row takes the item before the first above the
 * list and every row slides down; the cursor moves off a row that leaves. */
void ShisanSyukkaList::scroll_back()
{
    int i;
    ShisanSyukkaLabel *row;
    u8 slot;
    rows[spare].y_above_set();
    rows[spare].set_item((ids + first)[-1]);
    rows[spare].visible_set(1);
    for (i = 0; i < SYUKKA_LIST_ROWS; i++)
        rows[i].slide_down_begin();
    spare = (spare + SYUKKA_LIST_ROWS - 1) % SYUKKA_LIST_ROWS;
    row = &rows[spare];
    if (row == cursor_row) {
        cursor_row->cursor_clear();
        slot = (spare + SYUKKA_LIST_ROWS - 1) % SYUKKA_LIST_ROWS;
        row = &rows[slot];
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

/* Scroll forward one item: the spare row takes the item after the last visible one below the
 * list and every row slides up; the cursor moves off a row that leaves. */
void ShisanSyukkaList::scroll_forward()
{
    int i;
    ShisanSyukkaLabel *row;
    u8 slot;
    rows[spare].y_below_set();
    rows[spare].set_item((ids + first)[SYUKKA_LIST_VISIBLE]);
    rows[spare].visible_set(1);
    for (i = 0; i < SYUKKA_LIST_ROWS; i++)
        rows[i].slide_up_begin();
    spare = (spare + 1) % SYUKKA_LIST_ROWS;
    row = &rows[spare];
    if (row == cursor_row) {
        cursor_row->cursor_clear();
        slot = (spare + 1) % SYUKKA_LIST_ROWS;
        row = &rows[slot];
        cursor_row = row;
        row->cursor_show(cursor, panel);
    }
    first = first + 1;
    if (first + SYUKKA_LIST_VISIBLE < count) {
        arrow_get(SHISAN_ARROW_DOWN)->active_set(1);
    } else {
        arrow_get(SHISAN_ARROW_DOWN)->active_set(0);
    }
    arrow_get(SHISAN_ARROW_UP)->active_set(1);
}

/* The row in ring slot `slot` finished sliding; once it is the spare row it is
 * hidden and the scroll is over. */
void ShisanSyukkaList::slide_end(int slot)
{
    if (spare != slot)
        return;
    rows[spare].visible_set(0);
    sliding = false;
}

/* Scroll one row, a ShisanArrowDirection; ignored while a scroll is running (slide_end ends it). */
void ShisanSyukkaList::scroll(int direction)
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

/* Put the cursor on `row` and show its item in the panel. */
void ShisanSyukkaList::select_row(ShisanSyukkaLabel *row)
{
    if (cursor_row != 0) {
        cursor_row->cursor_clear();
    }
    cursor_row = row;
    row->cursor_show(cursor, panel);
}

FontManager *ShisanSyukkaList::fonts_get()
{
    return menu->fonts_get();
}

XbbArcManager *ShisanSyukkaList::item_bank_get()
{
    return menu->item_bank_get();
}

TouchManager *ShisanSyukkaList::touch_get()
{
    return menu->touch_get();
}

/* The index of the first item the player has shipped, or 0. */
int ShisanSyukkaList::first_shipped(s16 *ids, int count)
{
    GameState *game_state = GameState::instance();
    u8 i;
    /* i is a u8: a tab file of more than 255 ids loops forever when none of the first 256 has
     * been shipped. */
    for (i = 0; i < count; i++) {
        if (game_state->shipping_count_get(ids[i]) != 0) {
            return i;
        }
    }
    return 0;
}
