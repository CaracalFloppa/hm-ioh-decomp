/* shisan_mineral_list.cpp: ShisanMineralList, the mineral page's list: the minerals of
 * rom/shisan/mineral.bin on a ring of four rows, three visible, scrolled one row per step.
 */
#include "system/filesystem/File.hpp"
#include "ui/assets_book/shisan_mineral_list.hpp"

#include "common/heap.h"
#include "common/types.h"

#include "game/game_state/game_state.hpp"

#include "system/input/TouchManager.hpp"

#include "ui/assets_book/shisan_list_base.hpp"
#include "ui/assets_book/shisan_mineral_background.hpp"
#include "ui/assets_book/shisan_touch_keys.hpp"
#include "ui/assets_book/ShisanArrow.hpp"
#include "ui/assets_book/ShisanMineral.hpp"
#include "ui/assets_book/ShisanMineralLabel.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* Starts at the first collected mineral (at most the last three's first). */
ShisanMineralList::ShisanMineralList(ShisanMineral *page)
{
    int i;
    this->page = page;
    sliding = 0;
    {
        File file;
        bin = (s16 *)file.load_all("rom/shisan/mineral.bin");
    }
    ids = bin + 1;
    count = *bin;
    first = first_collected(ids, count);
    if (first + MINERAL_LIST_VISIBLE > count)
        first = count - MINERAL_LIST_VISIBLE;
    rows = ShisanMineralLabel::array_create(this);
    for (i = 0; i < MINERAL_LIST_VISIBLE; i++) {
        rows[i].set_mineral((ids + first)[i]);
    }
    spare = MINERAL_LIST_VISIBLE;
    rows[spare].visible_set(0);
    create_arrows(4, SHISAN_TOUCH_KEY_BUTTON, 204, 28, 140);
    if (first != 0)
        arrow_get(SHISAN_ARROW_UP)->active_set(1);
    if (first + MINERAL_LIST_VISIBLE < count)
        arrow_get(SHISAN_ARROW_DOWN)->active_set(1);
}

ShisanMineralList::~ShisanMineralList()
{
    delete[] bin;
    delete[] rows;
}

/* Update the arrows, then the four rows. */
bool ShisanMineralList::update()
{
    int i;
    ShisanListBase::update();
    for (i = 0; i < MINERAL_LIST_ROWS; i++) {
        rows[i].update();
    }
    return true;
}

/* Render the four rows. */
void ShisanMineralList::draw()
{
    int i;
    for (i = 0; i < MINERAL_LIST_ROWS; i++) {
        rows[i].render();
    }
}

/* Scroll one row, a ShisanArrowDirection; ignored while a scroll is running (slide_end ends it). */
void ShisanMineralList::scroll(int direction)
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

/* Scroll back one mineral: the spare row takes the mineral before the first
 * above the list and every row slides down. */
void ShisanMineralList::scroll_back()
{
    int i;
    rows[spare].y_above_set();
    rows[spare].set_mineral((ids + first)[-1]);
    rows[spare].visible_set(1);
    for (i = 0; i < MINERAL_LIST_ROWS; i++)
        rows[i].slide_down_begin();
    spare = (spare + MINERAL_LIST_ROWS - 1) % MINERAL_LIST_ROWS;
    first = first - 1;
    if (first != 0) {
        arrow_get(SHISAN_ARROW_UP)->active_set(1);
    } else {
        arrow_get(SHISAN_ARROW_UP)->active_set(0);
    }
    arrow_get(SHISAN_ARROW_DOWN)->active_set(1);
}

/* Scroll forward one mineral: the spare row takes the mineral after the last
 * visible one below the list and every row slides up. */
void ShisanMineralList::scroll_forward()
{
    int i;
    rows[spare].y_below_set();
    rows[spare].set_mineral((ids + first)[MINERAL_LIST_VISIBLE]);
    rows[spare].visible_set(1);
    for (i = 0; i < MINERAL_LIST_ROWS; i++)
        rows[i].slide_up_begin();
    spare = (spare + 1) % MINERAL_LIST_ROWS;
    first = first + 1;
    if (first + MINERAL_LIST_VISIBLE < count) {
        arrow_get(SHISAN_ARROW_DOWN)->active_set(1);
    } else {
        arrow_get(SHISAN_ARROW_DOWN)->active_set(0);
    }
    arrow_get(SHISAN_ARROW_UP)->active_set(1);
}

/* The row in ring slot `slot` finished sliding; once it is the spare row it is
 * hidden and the scroll is over. */
void ShisanMineralList::slide_end(int slot)
{
    unsigned char spare = this->spare;
    if (spare != slot)
        return;
    rows[spare].visible_set(0);
    sliding = false;
}

TouchManager *ShisanMineralList::touch_get()
{
    return page->touch_get();
}

ShisanMineral *ShisanMineralList::page_get()
{
    return page;
}

/* The index of the first mineral the player has collected, or 0. */
int ShisanMineralList::first_collected(s16 *ids, int count)
{
    GameState *game_state = GameState::instance();
    int i;

    for (i = 0; i < count; i++, ids++) {
        if (game_state->minerals_dug_get(*ids) != 0) {
            return i;
        }
    }
    return 0;
}
