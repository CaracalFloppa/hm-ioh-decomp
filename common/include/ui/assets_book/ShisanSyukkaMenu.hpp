/* ShisanSyukkaMenu.hpp: the shipping page's category menu. The tabs are in
 * ui/assets_book/ShisanSyukkaMenuTab.hpp, the rows in ui/assets_book/ShisanSyukkaLabel.hpp, the
 * list in ui/assets_book/shisan_syukka_list.hpp. */
#ifndef IOH_SHISANSYUKKAMENU_HPP
#define IOH_SHISANSYUKKAMENU_HPP

#include "common/types.h"

struct FontManager;
struct ShisanCursor;
struct ShisanSyukka;
struct ShisanSyukkaLabel;
struct ShisanSyukkaList;
struct ShisanSyukkaMenuTab;
struct SubItemDetail;
struct XbbTable;
struct TouchManager;
struct XbbArcManager;

/* The shipping page's tabs (its files rom/shisan/syukka<category>.bin and syukka_<category>*). */
enum ShisanSyukkaCategory {
    SHISAN_SYUKKA_CROPS,
    SHISAN_SYUKKA_COOKING,
    SHISAN_SYUKKA_ORE,
    SHISAN_SYUKKA_FISH,
    SHISAN_SYUKKA_ANIMAL,
    SHISAN_SYUKKA_OTHER,
    SHISAN_SYUKKA_CATEGORY_COUNT,
};

/* The shipping page's category menu: six category tabs, the four list rows, the list of the
 * selected category, its cursor and the item detail panel. */
struct ShisanSyukkaMenu {
    ShisanSyukkaMenu(ShisanSyukka *page);
    virtual ~ShisanSyukkaMenu();
    bool update();                      /* the item pictures, then the list */
    void draw();                        /* the tabs, then the list */
    void select_category(int category); /* a tab was pressed */
    SubItemDetail *panel_get();         /* the item detail panel */
    XbbTable *gfx_table_get();          /* the page's gfx table */
    FontManager *fonts_get();           /* the assets book's fonts */
    XbbArcManager *item_bank_get();     /* rom/pics/item/item.bin */
    ShisanSyukkaLabel *rows_get();
    ShisanCursor *cursor_get();
    TouchManager *touch_get(); /* the page's touch rows */
    u8 category_get();

    u8 category; /* the selected tab, a ShisanSyukkaCategory */
    ShisanSyukka *page;
    ShisanSyukkaMenuTab *tabs; /* the six tabs (new[]) */
    ShisanSyukkaList *list;    /* the selected category's list */
    ShisanSyukkaLabel *rows;   /* the four rows (new[]) */
    ShisanCursor *cursor;      /* the row cursor */
    SubItemDetail *panel;      /* the item detail panel */
    XbbArcManager *item_bank;  /* rom/pics/item/item.bin */
};

IOH_CHECK_OFFSET(ShisanSyukkaMenu, category, 0x04);
IOH_CHECK_OFFSET(ShisanSyukkaMenu, page, 0x08);
IOH_CHECK_OFFSET(ShisanSyukkaMenu, tabs, 0x0C);
IOH_CHECK_OFFSET(ShisanSyukkaMenu, list, 0x10);
IOH_CHECK_OFFSET(ShisanSyukkaMenu, rows, 0x14);
IOH_CHECK_OFFSET(ShisanSyukkaMenu, cursor, 0x18);
IOH_CHECK_OFFSET(ShisanSyukkaMenu, panel, 0x1C);
IOH_CHECK_OFFSET(ShisanSyukkaMenu, item_bank, 0x20);
IOH_CHECK_SIZE(ShisanSyukkaMenu, 0x24);

#endif
