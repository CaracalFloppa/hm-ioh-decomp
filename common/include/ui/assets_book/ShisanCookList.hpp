/* ShisanCookList.hpp: the cooking page's recipe list. The rows are in
 * ui/assets_book/ShisanCookLabel.hpp, the course menu in ui/assets_book/ShisanCookMenu.hpp. */
#ifndef IOH_SHISANCOOKLIST_HPP
#define IOH_SHISANCOOKLIST_HPP

#include "common/types.h"

#include "ui/assets_book/shisan_list_base.hpp"

struct FontManager;
struct XbbArcManager;
struct ShisanCursor;
struct ShisanCookLabel;
struct ShisanCookMenu;
struct XbbTable;
struct TouchManager;

/* The recipe list's ring of rows, COOK_LIST_VISIBLE of them shown; the spare one slides in on a
 * scroll. */
#define COOK_LIST_ROWS 5
#define COOK_LIST_VISIBLE 4

/* The cooking page's recipe list: the recipes of the selected course, four rows at a time on a ring
 * of five, scrolled one row per step. */
struct ShisanCookList : ShisanListBase {
    ShisanCookList(ShisanCookMenu *menu, int first);
    virtual ~ShisanCookList();
    virtual void scroll(int direction); /* a ShisanArrowDirection */
    virtual bool update();              /* the rows, then the arrows */
    virtual TouchManager *touch_get();  /* the menu's touch rows */
    void draw();                        /* the five rows */
    void scroll_back();
    void scroll_forward();
    void slide_end(int slot); /* a row finished sliding */
    void press_row(ShisanCookLabel *row);
    void select_row(ShisanCookLabel *row); /* the cursor goes to `row` */
    void cursor_clear();
    int first_get();                             /* the first visible recipe */
    XbbTable *gfx_table_get();                   /* the page's gfx table */
    FontManager *fonts_get();                    /* the assets book's fonts */
    XbbArcManager *item_bank_get();              /* the menu's item_bank */
    static int first_known(s16 *ids, int count); /* the first known recipe, or 0 */

    bool sliding; /* a scroll is running */
    u8 spare;     /* ring slot of the hidden row */
    u8 first;     /* first visible recipe index */
    s16 count;    /* recipes in the course */
    s16 *bin;     /* the course .bin: count, then recipe ids */
    s16 *ids;     /* bin + 1 */
    ShisanCookMenu *menu;
    ShisanCookLabel *rows; /* the ring of rows */
    ShisanCookLabel *cursor_row;
    ShisanCursor *cursor; /* the cursor */
};

IOH_CHECK_OFFSET(ShisanCookList, arrows, 0x04);
IOH_CHECK_OFFSET(ShisanCookList, sliding, 0x08);
IOH_CHECK_OFFSET(ShisanCookList, spare, 0x09);
IOH_CHECK_OFFSET(ShisanCookList, first, 0x0A);
IOH_CHECK_OFFSET(ShisanCookList, count, 0x0C);
IOH_CHECK_OFFSET(ShisanCookList, bin, 0x10);
IOH_CHECK_OFFSET(ShisanCookList, ids, 0x14);
IOH_CHECK_OFFSET(ShisanCookList, menu, 0x18);
IOH_CHECK_OFFSET(ShisanCookList, rows, 0x1C);
IOH_CHECK_OFFSET(ShisanCookList, cursor_row, 0x20);
IOH_CHECK_OFFSET(ShisanCookList, cursor, 0x24);
IOH_CHECK_SIZE(ShisanCookList, 0x28);

#endif
