/* shisan_syushi_list.cpp: ShisanSyushiList, the balance sheet's day list: the
 * recorded days of the month, five shown on a ring of six, scrolled one day per step.
 */
#include "ui/assets_book/shisan_syushi_list.hpp"

#include "common/types.h"

#include "game/calendar/game_clock.hpp"

#include "system/input/TouchManager.hpp"

#include "ui/assets_book/shisan_list_base.hpp"
#include "ui/assets_book/shisan_touch_keys.hpp"
#include "ui/assets_book/ShisanArrow.hpp"
#include "ui/assets_book/ShisanSyushi.hpp"
#include "ui/assets_book/ShisanSyushiLabel.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* Today's date by value. */
static inline GameDate game_date()
{
    GameDate date;
    game_date_get(&date);
    return date;
}

/* The rows up to today (all 30 before 6:00 on the first), the last five shown
 * with the spare hidden and the down arrow on when there are six. */
ShisanSyushiList::ShisanSyushiList(ShisanSyushi *page)
{
    this->page = page;
    sliding = 0;
    GameDate today = game_date();
    s8 day = today.day;
    /* Before 06:00 on any day but the season's first the top row is today's and stays empty:
     * ledger_day_add books those hours to the day before. */
    if (day != 0 || game_clock_get()->hour >= DAY_START_HOUR) {
        day_count = day + 1;
        top_day = day;
    } else {
        day_count = SEASON_DAY_COUNT;
        top_day = SEASON_DAY_COUNT - 1;
    }
    if (day_count > SYUSHI_LIST_ROWS)
        count = SYUSHI_LIST_ROWS;
    else
        count = day_count;
    rows = ShisanSyushiLabel::array_create(this);
    if (count == SYUSHI_LIST_ROWS) {
        for (int i = 0; i < SYUSHI_LIST_VISIBLE; i++)
            rows[i].set_day((s8)(top_day - i));
        spare = SYUSHI_LIST_VISIBLE;
        rows[spare].visible_set(0);
        create_arrows(8, SHISAN_TOUCH_KEY_BUTTON, 204, 28, 140);
        arrow_get(SHISAN_ARROW_DOWN)->active_set(1);
    } else {
        for (int i = 0; i < count; i++)
            rows[i].set_day((s8)(top_day - i));
        spare = 0xff;
    }
}

ShisanSyushiList::~ShisanSyushiList()
{
    delete[] rows;
}

/* Update the arrows, then the rows. */
bool ShisanSyushiList::update()
{
    int i;
    ShisanListBase::update();
    for (i = 0; i < count; i++) {
        rows[i].update();
    }
    return true;
}

/* Render the rows. */
void ShisanSyushiList::draw()
{
    int i;
    for (i = 0; i < count; i++) {
        rows[i].render();
    }
}

/* Scroll one row, a ShisanArrowDirection; ignored while a scroll is running (slide_end ends it). */
void ShisanSyushiList::scroll(int direction)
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

/* One day later (the list runs newest first): the spare row takes the day after the top row and
 * every row slides down; the up arrow stays while later days are left. */
void ShisanSyushiList::scroll_back()
{
    ShisanSyushiLabel *spare_row = &rows[spare];
    int i;
    bool later;
    ShisanArrow *arrow;
    spare_row->y_above_set();
    spare_row->set_day((s8)(top_day + 1));
    spare_row->visible_set(1);
    for (i = 0; i < SYUSHI_LIST_ROWS; i++)
        rows[i].slide_down_begin();
    spare = (spare + SYUSHI_LIST_ROWS - 1) % SYUSHI_LIST_ROWS;
    top_day = top_day + 1;
    later = top_day < day_count - 1;
    arrow = arrow_get(SHISAN_ARROW_UP);
    arrow->active_set(later);
    arrow = arrow_get(SHISAN_ARROW_DOWN);
    arrow->active_set(1);
}

/* One day earlier: the spare row takes the day below the bottom row and every row slides up; the
 * down arrow stays while earlier days are left. */
void ShisanSyushiList::scroll_forward()
{
    ShisanSyushiLabel *spare_row = &rows[spare];
    int i;
    bool earlier;
    ShisanArrow *arrow;
    spare_row->y_below_set();
    spare_row->set_day((s8)(top_day - SYUSHI_LIST_VISIBLE));
    spare_row->visible_set(1);
    for (i = 0; i < SYUSHI_LIST_ROWS; i++)
        rows[i].slide_up_begin();
    spare = (spare + 1) % SYUSHI_LIST_ROWS;
    top_day = top_day - 1;
    earlier = top_day - SYUSHI_LIST_VISIBLE >= 0;
    arrow = arrow_get(SHISAN_ARROW_DOWN);
    arrow->active_set(earlier);
    arrow = arrow_get(SHISAN_ARROW_UP);
    arrow->active_set(1);
}

/* The row in ring slot `slot` finished sliding; once it is the spare row it is
 * hidden and the scroll is over. */
void ShisanSyushiList::slide_end(int slot)
{
    u8 spare = this->spare;
    if (spare != slot)
        return;
    rows[spare].visible_set(0);
    sliding = false;
}

TouchManager *ShisanSyushiList::touch_get()
{
    return page->touch_get();
}

ShisanSyushi *ShisanSyushiList::page_get()
{
    return page;
}

int ShisanSyushiList::count_get()
{
    return count;
}
