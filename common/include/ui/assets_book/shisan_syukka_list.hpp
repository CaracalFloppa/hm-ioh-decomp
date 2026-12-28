/* shisan_syukka_list.hpp: the shipping page's list. The rows are in
 * ui/assets_book/ShisanSyukkaLabel.hpp, the menu in ui/assets_book/ShisanSyukkaMenu.hpp. */
#ifndef IOH_SHISAN_SYUKKA_LIST_HPP
#define IOH_SHISAN_SYUKKA_LIST_HPP

#include "common/types.h"

#include "ui/assets_book/shisan_list_base.hpp"

struct FontManager;
struct ShisanCursor;
struct ShisanSyukkaLabel;
struct ShisanSyukkaMenu;
struct SubItemDetail;
struct TouchManager;
struct XbbArcManager;

/* The shipping list's ring of rows, SYUKKA_LIST_VISIBLE of them shown; the spare one slides in on a
 * scroll. */
#define SYUKKA_LIST_ROWS 4
#define SYUKKA_LIST_VISIBLE 3
/* A row's y on the page (ShisanSyukkaLabel::row_y): the first row's, and the step to the next. */
#define SYUKKA_LABEL_FIRST_Y 41
#define SYUKKA_LABEL_ROW_HEIGHT 48

/* The shipping page's list: the items of the selected category's .bin on the menu's ring of
 * four rows, three visible, scrolled one row per step. */
struct ShisanSyukkaList : ShisanListBase {
    ShisanSyukkaList(ShisanSyukkaMenu *menu);
    virtual ~ShisanSyukkaList();
    virtual void scroll(int direction); /* a ShisanArrowDirection */
    virtual bool update();              /* the arrows, then the rows */
    virtual TouchManager *touch_get();  /* the page's touch rows */
    void draw();                        /* the four rows */
    void scroll_back();
    void scroll_forward();
    void slide_end(int slot);                      /* a row finished sliding */
    void select_row(ShisanSyukkaLabel *row);       /* the cursor goes to `row` */
    FontManager *fonts_get();                      /* the assets book's fonts */
    XbbArcManager *item_bank_get();                /* the menu's item_bank */
    static int first_shipped(s16 *ids, int count); /* the first shipped, or 0 */

    bool sliding; /* a scroll is running */
    u8 spare;     /* ring slot of the hidden row */
    u8 first;     /* first visible item index */
    s16 count;    /* items in the category's .bin */
    s16 *bin;     /* the category's .bin: count, then item ids */
    s16 *ids;     /* bin + 1 */
    ShisanSyukkaMenu *menu;
    ShisanSyukkaLabel *rows;       /* the menu's ring of rows */
    ShisanSyukkaLabel *cursor_row; /* the row that has the cursor, or 0 */
    ShisanCursor *cursor;          /* the menu's cursor */
    SubItemDetail *panel;          /* the menu's item detail panel */
};

IOH_CHECK_OFFSET(ShisanSyukkaList, arrows, 0x04);
IOH_CHECK_OFFSET(ShisanSyukkaList, sliding, 0x08);
IOH_CHECK_OFFSET(ShisanSyukkaList, spare, 0x09);
IOH_CHECK_OFFSET(ShisanSyukkaList, first, 0x0A);
IOH_CHECK_OFFSET(ShisanSyukkaList, count, 0x0C);
IOH_CHECK_OFFSET(ShisanSyukkaList, bin, 0x10);
IOH_CHECK_OFFSET(ShisanSyukkaList, ids, 0x14);
IOH_CHECK_OFFSET(ShisanSyukkaList, menu, 0x18);
IOH_CHECK_OFFSET(ShisanSyukkaList, rows, 0x1C);
IOH_CHECK_OFFSET(ShisanSyukkaList, cursor_row, 0x20);
IOH_CHECK_OFFSET(ShisanSyukkaList, cursor, 0x24);
IOH_CHECK_OFFSET(ShisanSyukkaList, panel, 0x28);
IOH_CHECK_SIZE(ShisanSyukkaList, 0x2C);

#endif
