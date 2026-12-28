/* shisan_mineral_list.hpp: the mineral page's list. The rows are in
 * ui/assets_book/ShisanMineralLabel.hpp, the page in ui/assets_book/ShisanMineral.hpp. */
#ifndef IOH_SHISAN_MINERAL_LIST_HPP
#define IOH_SHISAN_MINERAL_LIST_HPP

#include "common/types.h"

#include "ui/assets_book/shisan_list_base.hpp"

struct ShisanMineral;
struct ShisanMineralLabel;
struct TouchManager;

/* The mineral list's ring of rows, MINERAL_LIST_VISIBLE of them shown; the spare one slides in on a
 * scroll. */
#define MINERAL_LIST_ROWS 4
#define MINERAL_LIST_VISIBLE 3

/* The mineral page's list: the minerals of rom/shisan/mineral.bin on a ring of four rows, three
 * visible, scrolled one row per step. */
struct ShisanMineralList : ShisanListBase {
    ShisanMineralList(ShisanMineral *page);
    virtual ~ShisanMineralList();
    virtual void scroll(int direction); /* a ShisanArrowDirection */
    virtual bool update();              /* the arrows, then the rows */
    virtual TouchManager *touch_get();  /* the page's touch rows */
    void draw();                        /* the four rows */
    void scroll_back();
    void scroll_forward();
    void slide_end(int slot); /* a row finished sliding */
    ShisanMineral *page_get();
    static int first_collected(s16 *ids, int count); /* the first collected, or 0 */

    bool sliding; /* a scroll is running */
    u8 first;     /* first visible mineral index */
    u8 spare;     /* ring slot of the hidden row */
    s16 count;    /* minerals in mineral.bin */
    s16 *bin;     /* rom/shisan/mineral.bin: count, then item ids */
    s16 *ids;     /* bin + 1 */
    ShisanMineral *page;
    ShisanMineralLabel *rows; /* the ring of rows */
};

IOH_CHECK_OFFSET(ShisanMineralList, arrows, 0x04);
IOH_CHECK_OFFSET(ShisanMineralList, sliding, 0x08);
IOH_CHECK_OFFSET(ShisanMineralList, first, 0x09);
IOH_CHECK_OFFSET(ShisanMineralList, spare, 0x0A);
IOH_CHECK_OFFSET(ShisanMineralList, count, 0x0C);
IOH_CHECK_OFFSET(ShisanMineralList, bin, 0x10);
IOH_CHECK_OFFSET(ShisanMineralList, ids, 0x14);
IOH_CHECK_OFFSET(ShisanMineralList, page, 0x18);
IOH_CHECK_OFFSET(ShisanMineralList, rows, 0x1C);
IOH_CHECK_SIZE(ShisanMineralList, 0x20);

#endif
