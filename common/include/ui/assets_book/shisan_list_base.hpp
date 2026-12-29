/* shisan_list_base.hpp: the base of the assets book lists. */
#ifndef IOH_SHISAN_LIST_BASE_HPP
#define IOH_SHISAN_LIST_BASE_HPP

#include "common/types.h"
#include "ui/assets_book/ShisanArrow.hpp"

struct ShisanArrow;
struct TouchManager;

/* The base of the assets book lists: the pair of scroll arrows. Each list supplies its own scroll()
 * and touch_get().
 *
 * The lists work alike, each with its own copy of the code. A list shows some rows and has one
 * more, the spare, hidden; the rows form a ring, so a scroll moves no contents: the spare takes the
 * entry that comes into view, stands just outside the list on that side (y_above_set, y_below_set),
 * and every row slides one row on (slide_down_begin, slide_up_begin). The row that leaves is the
 * new spare, and slide_end hides it when its slide is over. When the cursor's row leaves, the
 * cursor goes to its neighbor. */
struct ShisanListBase {
    ShisanListBase();
    virtual ~ShisanListBase();
    virtual void scroll(int direction) = 0; /* an arrow was pressed */
    virtual bool update();                  /* the two arrows */
    virtual TouchManager *touch_get() = 0;  /* the page's touch rows */
    void create_arrows(int z, u16 touch_key, u8 x, u8 y, u8 step);
    ShisanArrow *arrow_get(ShisanArrowDirection index);

    ShisanArrow *arrows; /* the two scroll arrows (ShisanArrow::array_create) */
};

IOH_CHECK_OFFSET(ShisanListBase, arrows, 0x04);
IOH_CHECK_SIZE(ShisanListBase, 0x08);

#endif
