/* ShisanInhabitantList.cpp: the inhabitant list of the inhabitant page (assets book): the
 * inhabitants of rom/shisan/inhabitant.bin on a ring of five rows, scrolled one row per step.
 *
 * The class is in ui/assets_book/ShisanInhabitantList.hpp, the rows in
 * ui/assets_book/ShisanInhabitantLabel.hpp.
 */
#include "system/filesystem/File.hpp"
#include "ui/assets_book/ShisanInhabitantList.hpp"

#include "common/heap.h"
#include "common/types.h"

#include "game/game_state/game_state.hpp"

#include "system/input/TouchManager.hpp"

#include "ui/assets_book/shisan_cursor.hpp"
#include "ui/assets_book/shisan_list_base.hpp"
#include "ui/assets_book/shisan_touch_keys.hpp"
#include "ui/assets_book/ShisanArrow.hpp"
#include "ui/assets_book/ShisanBasePart.hpp"
#include "ui/assets_book/ShisanInhabitantLabel.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* Starts at the first known inhabitant, at most INHABITANT_LIST_VISIBLE - 1 rows before the end
 * (the scroll down tests a full INHABITANT_LIST_VISIBLE rows). */
ShisanInhabitantList::ShisanInhabitantList(ShisanBasePart *page)
{
    int i;
    this->page = page;
    sliding = 0;
    {
        File file;
        bin = (s16 *)file.load_all("rom/shisan/inhabitant.bin");
    }
    ids = bin + 1;
    count = *bin;
    first = first_arrived(ids, count);
    /* The limit is one too high: a `first` three from the end stays, and the fourth row reads the
     * id past the list. That can't happen: NPC_ELLIOT, second in inhabitant.bin, is on the island
     * from a new game. */
    if (first + (INHABITANT_LIST_VISIBLE - 1) > count)
        first = count - (INHABITANT_LIST_VISIBLE - 1);
    rows = ShisanInhabitantLabel::array_create(this);
    for (i = 0; i < INHABITANT_LIST_VISIBLE; i++) {
        rows[i].set_inhabitant((ids + first)[i]);
    }
    spare = INHABITANT_LIST_VISIBLE;
    rows[spare].visible_set(0);
    create_arrows(8, SHISAN_TOUCH_KEY_BUTTON, 204, 28, 140);
    if (first != 0)
        arrow_get(SHISAN_ARROW_UP)->active_set(1);
    if (first + (INHABITANT_LIST_VISIBLE - 1) < count)
        arrow_get(SHISAN_ARROW_DOWN)->active_set(1);
    cursor_row = 0;
    cursor = new ("ShisanInhabitantList.cpp(68)")
        ShisanCursor(SHISAN_CURSOR_INHABITANTS, this->page->gfx_table_get());
}

ShisanInhabitantList::~ShisanInhabitantList()
{
    delete cursor;
    delete[] rows;
    delete[] bin;
}

/* Update the arrows, then the five rows. */
bool ShisanInhabitantList::update()
{
    int i;
    ShisanListBase::update();
    for (i = 0; i < INHABITANT_LIST_ROWS; i++) {
        rows[i].update();
    }
    return true;
}

/* Render the five rows. */
void ShisanInhabitantList::draw()
{
    int i;
    for (i = 0; i < INHABITANT_LIST_ROWS; i++) {
        rows[i].render();
    }
}

/* Scroll one row, a ShisanArrowDirection; ignored while a scroll is running (slide_end ends it). */
void ShisanInhabitantList::scroll(int direction)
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

/* Scroll back one inhabitant: the spare row takes the one before the first
 * above the list and every row slides down. */
void ShisanInhabitantList::scroll_back()
{
    int i;
    ShisanInhabitantLabel *row;
    unsigned char slot;
    rows[spare].y_above_set();
    rows[spare].set_inhabitant((ids + first)[-1]);
    rows[spare].visible_set(1);
    for (i = 0; i < INHABITANT_LIST_ROWS; i++)
        rows[i].slide_down_begin();
    spare = (spare + INHABITANT_LIST_ROWS - 1) % INHABITANT_LIST_ROWS;
    row = &rows[spare & 0xff];
    if (row == cursor_row) {
        cursor_row->cursor_clear();
        slot = (spare + INHABITANT_LIST_ROWS - 1) % INHABITANT_LIST_ROWS;
        row = &rows[slot & 0xff];
        cursor_row = row;
        row->cursor_show(cursor);
    }
    first = first - 1;
    if (first != 0) {
        arrow_get(SHISAN_ARROW_UP)->active_set(1);
    } else {
        arrow_get(SHISAN_ARROW_UP)->active_set(0);
    }
    arrow_get(SHISAN_ARROW_DOWN)->active_set(1);
}

/* Scroll forward one inhabitant: the spare row takes the one after the last
 * below the list and every row slides up. */
void ShisanInhabitantList::scroll_forward()
{
    int i;
    ShisanInhabitantLabel *row;
    unsigned char slot;
    rows[spare].y_below_set();
    rows[spare].set_inhabitant((ids + first)[INHABITANT_LIST_VISIBLE]);
    rows[spare].visible_set(1);
    for (i = 0; i < INHABITANT_LIST_ROWS; i++)
        rows[i].slide_up_begin();
    spare = (spare + 1) % INHABITANT_LIST_ROWS;
    row = &rows[spare & 0xff];
    if (row == cursor_row) {
        cursor_row->cursor_clear();
        slot = (spare + 1) % INHABITANT_LIST_ROWS;
        row = &rows[slot & 0xff];
        cursor_row = row;
        row->cursor_show(cursor);
    }
    first = first + 1;
    /* This tests a full page, but the constructor tests one row less. */
    if (first + INHABITANT_LIST_VISIBLE < count) {
        arrow_get(SHISAN_ARROW_DOWN)->active_set(1);
    } else {
        arrow_get(SHISAN_ARROW_DOWN)->active_set(0);
    }
    arrow_get(SHISAN_ARROW_UP)->active_set(1);
}

/* The row in ring slot `slot` finished sliding; once it is the spare row it is
 * hidden and the scroll is over. */
void ShisanInhabitantList::slide_end(int slot)
{
    if (spare != slot)
        return;
    rows[spare].visible_set(0);
    sliding = false;
}

/* Put the cursor on `row`. */
void ShisanInhabitantList::select_row(ShisanInhabitantLabel *row)
{
    cursor_clear();
    cursor_row = row;
    row->cursor_show(cursor);
}

/* Take the cursor off its row (cursor_row stays). */
void ShisanInhabitantList::cursor_clear()
{
    if (cursor_row != 0)
        cursor_row->cursor_clear();
}

TouchManager *ShisanInhabitantList::touch_get()
{
    return page->touch_get();
}

ShisanBasePart *ShisanInhabitantList::page_get()
{
    return page;
}

/* The index of the first inhabitant who has come to the island, or 0. */
unsigned int ShisanInhabitantList::first_arrived(s16 *ids, int count)
{
    GameState *game_state = GameState::instance();
    unsigned char i;

    for (i = 0; i < count; i++) {
        /* The ids go in unresolved: NPC_OTHER_PROTAGONIST and NPC_CHILD would index past the
         * inhabitant records (only the rows call inhabitant_resolve). The loop never gets that far,
         * as NPC_ELLIOT, second in the list, is present. */
        if (game_state->inhabitant_state_get(ids[i]) != INHABITANT_NOT_COME) {
            return i;
        }
    }
    return 0;
}
