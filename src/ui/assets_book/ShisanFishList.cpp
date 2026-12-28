/* ShisanFishList.cpp: the fish list of the fish page (assets book): the 58 catches (51 fish and 7
 * junk items) on a ring of four rows, scrolled one row per step.
 *
 * The class is in ui/assets_book/ShisanFishList.hpp, the rows in
 * ui/assets_book/ShisanFishLabel.hpp. */
#include "ui/assets_book/ShisanFishList.hpp"

#include "common/heap.h"

#include "game/fishing/FishDataBase.hpp"
#include "game/game_state/game_state.hpp"

#include "system/input/TouchManager.hpp"

#include "ui/assets_book/shisan_cursor.hpp"
#include "ui/assets_book/shisan_list_base.hpp"
#include "ui/assets_book/shisan_touch_keys.hpp"
#include "ui/assets_book/ShisanArrow.hpp"
#include "ui/assets_book/ShisanFish.hpp"
#include "ui/assets_book/ShisanFishLabel.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* Starts at the first caught fish (at most the last three's first). */
ShisanFishList::ShisanFishList(ShisanFish *page)
{
    int i;
    this->page = page;
    sliding = 0;
    panel = this->page->panel_get();
    first = first_caught();
    if (first + FISH_LIST_VISIBLE > FISH_SPECIES_COUNT)
        first = FISH_SPECIES_COUNT - FISH_LIST_VISIBLE;
    rows = ShisanFishLabel::array_create(this);
    for (i = 0; i < FISH_LIST_VISIBLE; i++) {
        rows[i].set_fish(first + i);
    }
    spare = FISH_LIST_VISIBLE;
    rows[spare].visible_set(0);
    create_arrows(6, SHISAN_TOUCH_KEY_BUTTON, 204, 28, 140);
    if (first != 0)
        arrow_get(SHISAN_ARROW_UP)->active_set(1);
    if (first + FISH_LIST_VISIBLE < FISH_SPECIES_COUNT)
        arrow_get(SHISAN_ARROW_DOWN)->active_set(1);
    cursor_row = 0;
    cursor = new ("ShisanFishList.cpp(62)")
        ShisanCursor(SHISAN_CURSOR_FISH, this->page->gfx_table_get());
}

ShisanFishList::~ShisanFishList()
{
    delete cursor;
    delete[] rows;
}

/* Update the arrows, then the four rows. */
bool ShisanFishList::update()
{
    int i;
    ShisanListBase::update();
    for (i = 0; i < FISH_LIST_ROWS; i++) {
        rows[i].update();
    }
    return true;
}

/* Render the four rows. */
void ShisanFishList::draw()
{
    int i;
    for (i = 0; i < FISH_LIST_ROWS; i++) {
        rows[i].render();
    }
}

/* Scroll one row, a ShisanArrowDirection; ignored while a scroll is running (slide_end ends it). */
void ShisanFishList::scroll(int direction)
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

/* Scroll back one fish: the spare row takes the fish before the first above the
 * list and every row slides down. */
void ShisanFishList::scroll_back()
{
    int i;
    ShisanFishLabel *row;
    unsigned char slot;
    rows[spare].y_above_set();
    rows[spare].set_fish(first - 1);
    rows[spare].visible_set(1);
    for (i = 0; i < FISH_LIST_ROWS; i++)
        rows[i].slide_down_begin();
    spare = (spare + FISH_LIST_ROWS - 1) % FISH_LIST_ROWS;
    row = &rows[spare];
    if (row == cursor_row) {
        cursor_row->cursor_clear();
        slot = (spare + FISH_LIST_ROWS - 1) % FISH_LIST_ROWS;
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

/* Scroll forward one fish: the spare row takes the fish after the last below
 * the list and every row slides up. */
void ShisanFishList::scroll_forward()
{
    int i;
    ShisanFishLabel *row;
    unsigned char slot;
    rows[spare].y_below_set();
    rows[spare].set_fish(first + FISH_LIST_VISIBLE);
    rows[spare].visible_set(1);
    for (i = 0; i < FISH_LIST_ROWS; i++)
        rows[i].slide_up_begin();
    spare = (spare + 1) % FISH_LIST_ROWS;
    row = &rows[spare];
    if (row == cursor_row) {
        cursor_row->cursor_clear();
        slot = (spare + 1) % FISH_LIST_ROWS;
        row = &rows[slot];
        cursor_row = row;
        row->cursor_show(cursor, panel);
    }
    first = first + 1;
    if (first + FISH_LIST_VISIBLE < FISH_SPECIES_COUNT) {
        arrow_get(SHISAN_ARROW_DOWN)->active_set(1);
    } else {
        arrow_get(SHISAN_ARROW_DOWN)->active_set(0);
    }
    arrow_get(SHISAN_ARROW_UP)->active_set(1);
}

/* The row in ring slot `slot` finished sliding; once it is the spare row it is
 * hidden and the scroll is over. */
void ShisanFishList::slide_end(int slot)
{
    if (spare != slot)
        return;
    rows[spare].visible_set(0);
    sliding = false;
}

/* Put the cursor on `row`. */
void ShisanFishList::select_row(ShisanFishLabel *row)
{
    cursor_clear();
    cursor_row = row;
    row->cursor_show(cursor, panel);
}

/* Take the cursor off its row (cursor_row stays). */
void ShisanFishList::cursor_clear()
{
    if (cursor_row != 0)
        cursor_row->cursor_clear();
}

TouchManager *ShisanFishList::touch_get()
{
    return page->touch_get();
}

XbbArcManager *ShisanFishList::item_bank_get()
{
    return page->item_bank_get();
}

XbbTable *ShisanFishList::gfx_table_get()
{
    return page->gfx_table_get();
}

FontManager *ShisanFishList::fonts_get()
{
    return page->fonts_get();
}

/* The first fish the player has caught, or 0. */
int ShisanFishList::first_caught()
{
    GameState *game_state;
    unsigned char i;
    game_state = GameState::instance();
    for (i = 0; i < FISH_BOOK_COUNT; i++) {
        if (game_state->fish_catches_get(i) != 0)
            return i;
    }
    return 0;
}
