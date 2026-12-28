/* ShisanInhabitantList.hpp: the inhabitant page's list. The rows are in
 * ui/assets_book/ShisanInhabitantLabel.hpp, the page in ui/assets_book/ShisanInhabitant.hpp. */
#ifndef IOH_SHISANINHABITANTLIST_HPP
#define IOH_SHISANINHABITANTLIST_HPP

#include "common/types.h"

#include "ui/assets_book/shisan_list_base.hpp"

struct ShisanBasePart;
struct ShisanCursor;
struct ShisanInhabitantLabel;
struct TouchManager;

/* The inhabitant page's list: the inhabitants of rom/shisan/inhabitant.bin on a ring of five rows,
 * scrolled one row per step. */
struct ShisanInhabitantList : ShisanListBase {
    ShisanInhabitantList(ShisanBasePart *page);
    virtual ~ShisanInhabitantList();
    virtual void scroll(int direction); /* a ShisanArrowDirection */
    virtual bool update();              /* the arrows, then the rows */
    virtual TouchManager *touch_get();  /* the page's touch rows */
    void draw();                        /* the five rows */
    void scroll_back();
    void scroll_forward();
    void slide_end(int slot);                    /* a row finished sliding */
    void select_row(ShisanInhabitantLabel *row); /* the cursor goes to `row` */
    void cursor_clear();                         /* the cursor only */
    ShisanBasePart *page_get();
    static unsigned int first_arrived(s16 *ids,
                                      int count); /* the first who has come to the island, or 0 */

    bool sliding;                /* a scroll is running */
    u8 first;                    /* first visible inhabitant index */
    u8 spare;                    /* ring slot of the hidden row */
    s16 count;                   /* entries in inhabitant.bin */
    s16 *bin;                    /* rom/shisan/inhabitant.bin: count, then ids */
    s16 *ids;                    /* bin + 1 */
    ShisanBasePart *page;        /* the inhabitant page */
    ShisanInhabitantLabel *rows; /* the ring of rows */
    ShisanInhabitantLabel *cursor_row;
    ShisanCursor *cursor; /* the cursor */
};

IOH_CHECK_OFFSET(ShisanInhabitantList, arrows, 0x04);
IOH_CHECK_OFFSET(ShisanInhabitantList, sliding, 0x08);
IOH_CHECK_OFFSET(ShisanInhabitantList, first, 0x09);
IOH_CHECK_OFFSET(ShisanInhabitantList, spare, 0x0A);
IOH_CHECK_OFFSET(ShisanInhabitantList, count, 0x0C);
IOH_CHECK_OFFSET(ShisanInhabitantList, bin, 0x10);
IOH_CHECK_OFFSET(ShisanInhabitantList, ids, 0x14);
IOH_CHECK_OFFSET(ShisanInhabitantList, page, 0x18);
IOH_CHECK_OFFSET(ShisanInhabitantList, rows, 0x1C);
IOH_CHECK_OFFSET(ShisanInhabitantList, cursor_row, 0x20);
IOH_CHECK_OFFSET(ShisanInhabitantList, cursor, 0x24);
IOH_CHECK_SIZE(ShisanInhabitantList, 0x28);

#endif
