/* shisan_syushi_list.hpp: the balance sheet's day list. The rows are in
 * ui/assets_book/ShisanSyushiLabel.hpp, the page in ui/assets_book/ShisanSyushi.hpp. */
#ifndef IOH_SHISAN_SYUSHI_LIST_HPP
#define IOH_SHISAN_SYUSHI_LIST_HPP

#include "common/types.h"

#include "ui/assets_book/shisan_list_base.hpp"

struct ShisanSyushi;
struct ShisanSyushiLabel;
struct TouchManager;

/* The day list's ring of rows, SYUSHI_LIST_VISIBLE of them shown; the spare one slides in on a
 * scroll. */
#define SYUSHI_LIST_ROWS 6
#define SYUSHI_LIST_VISIBLE 5

/* The balance sheet's day list: the recorded days of the month, five shown on a
 * ring of six, scrolled one day per step. */
struct ShisanSyushiList : ShisanListBase {
    ShisanSyushiList(ShisanSyushi *page);
    virtual ~ShisanSyushiList();
    virtual void scroll(int direction); /* a ShisanArrowDirection */
    virtual bool update();              /* the arrows, then the rows */
    virtual TouchManager *touch_get();  /* the page's touch rows */
    void draw();                        /* the rows */
    void scroll_back();                 /* one day later: the list runs newest first */
    void scroll_forward();              /* one day earlier */
    void slide_end(int slot);           /* a row finished sliding */
    ShisanSyushi *page_get();
    int count_get(); /* the number of rows */

    bool sliding; /* a scroll is running */
    s8 top_day;   /* day of the top row */
    u8 spare;     /* ring slot of the hidden row, 0xFF when every day has a row */
    s8 day_count; /* rows the day allows, before the SYUSHI_LIST_ROWS cap */
    s8 count;     /* rows made */
    ShisanSyushi *page;
    ShisanSyushiLabel *rows; /* the ring of rows */
};

IOH_CHECK_OFFSET(ShisanSyushiList, arrows, 0x04);
IOH_CHECK_OFFSET(ShisanSyushiList, sliding, 0x08);
IOH_CHECK_OFFSET(ShisanSyushiList, top_day, 0x09);
IOH_CHECK_OFFSET(ShisanSyushiList, spare, 0x0A);
IOH_CHECK_OFFSET(ShisanSyushiList, day_count, 0x0B);
IOH_CHECK_OFFSET(ShisanSyushiList, count, 0x0C);
IOH_CHECK_OFFSET(ShisanSyushiList, page, 0x10);
IOH_CHECK_OFFSET(ShisanSyushiList, rows, 0x14);
IOH_CHECK_SIZE(ShisanSyushiList, 0x18);

#endif
