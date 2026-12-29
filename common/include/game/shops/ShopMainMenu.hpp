/* ShopMainMenu.hpp: the header of src/game/shops/ShopMainMenu.cpp: one row of the shop's item menu,
 * ShopMainMenu. Its owner, the shop screen ShopMain, is in game/shops/ShopMain.hpp. */
#ifndef IOH_SHOPMAINMENU_HPP
#define IOH_SHOPMAINMENU_HPP

#include "common/types.h"

#include "game/shops/ShopMain.hpp"

#include "ui/menu_widget.hpp"

struct Cell;
struct CellSprite;
struct Msg;
struct XbbTable;
struct XbbArcManager;

/* ShopMainMenu::widget_flags' bits. */
enum ShopRowState {
    SHOP_ROW_BUILT = 0x01,  /* the frame, icon and texts exist */
    SHOP_ROW_HIDDEN = 0x04, /* visible_set(0): not drawn */
    /* the first tap: drawn in the focused look with the cursor, its item in the panel
     * (ShopMain::row_choose) */
    SHOP_ROW_FOCUSED = 0x08,
    SHOP_ROW_DISABLED = 0x10,  /* enabled_set(0): the touch handlers ignore it */
    SHOP_ROW_CONFIRMED = 0x20, /* a second tap on the focused row; reported on release */
};

/* A row's looks (shop_row_looks: the frame's animation, the text's font color): idle by the line's
 * category, or focused. */
enum ShopRowLook {
    SHOP_ROW_LOOK_IDLE,
    SHOP_ROW_LOOK_BUILDING,          /* SHOP_CATEGORY_BUILDING */
    SHOP_ROW_LOOK_ROAD_OR_FURNITURE, /* SHOP_CATEGORY_ROAD, SHOP_CATEGORY_FURNITURE */
    SHOP_ROW_LOOK_FOCUSED,
    SHOP_ROW_LOOKS
};

/* One row of the shop's item menu: a touch widget (MenuWidget). A first tap shows the row's item
 * in the upper screen's panel (ShopMain::row_choose) and sets SHOP_ROW_FOCUSED; a second tap
 * confirms it (SHOP_ROW_CONFIRMED), which not_touching reports. */
struct ShopMainMenu : MenuWidget {
    ShopMainMenu(ShopMain *owner, XbbTable *gfx_table, ShopStockIndex index, int item_id,
                 ShopStockEntry stock_entry, int x, int y, u8 z);
    virtual ~ShopMainMenu();
    virtual bool update();       /* the cursor while first-tapped */
    virtual void render();       /* the frame and the item icon */
    virtual void press();        /* the first tap focuses the row, the second confirms it */
    virtual void outside();      /* back to the idle look */
    virtual void not_touching(); /* report a confirmed row to the owner */

    void release();                  /* the cells, the icon, the texts, once */
    void position_set(int x, int y); /* every part at x,y and the touch rectangle */
    void move(int dx, int dy);
    void visible_set(int visible); /* the texts and SHOP_ROW_HIDDEN */
    void enabled_set(int enabled); /* SHOP_ROW_DISABLED */
    void focus_set(int focused);   /* the focused look, FOCUSED | CONFIRMED */
    int y_get();
    ShopStockIndex index_get();
    int item_id_get();
    ShopItemGrade grade_get();
    char *name_get();
    int column_get(ShopRowColumn column);
    u8 wonderful_slots_get();
    bool is_focused();               /* FOCUSED or CONFIRMED */
    void look_set(ShopRowLook look); /* the frame's animation and the texts */

    ShopMain *owner;
    XbbTable *gfx_table; /* XBB table the cells are looked up in */
    Msg *name_text;      /* text sprites, retired through their release byte */
    Msg *price_text;
    Msg *extra_text;         /* never made */
    Cell *frame;             /* the row's cell, built by look_set */
    Cell *cursor;            /* shop_choice_cursor cell, drawn while first-tapped */
    XbbArcManager *item_gfx; /* item icon cells (rom/pics/item/item.bin), deleted with the row */
    CellSprite *icon;        /* the item icon sprite */
    s32 price;               /* stock price, times the tool's Wonderful slots for the tool rows */
    ShopStockIndex index;    /* the stock line's index in ShopMain::stock */
    s32 item_id;
    ShopStockEntry stock_entry; /* the stock line, copied */
    s16 x;                      /* the row's position (MenuWidget::x/y are its touch rectangle) */
    s16 y;
    ShopRowLook idle_look; /* when not focused */
    u8 z;
    u8 widget_flags;     /* ShopRowState bits */
    ShopItemGrade grade; /* the row item's grade (quality, size, freshness) */
    u8 wonderful_slots;  /* a tool row's Wonderful slots today (STAT_SHOP_*_SLOTS) */
};

IOH_CHECK_OFFSET(ShopMainMenu, owner, 0x10);
IOH_CHECK_OFFSET(ShopMainMenu, name_text, 0x18);
IOH_CHECK_OFFSET(ShopMainMenu, item_gfx, 0x2C);
IOH_CHECK_OFFSET(ShopMainMenu, price, 0x34);
IOH_CHECK_OFFSET(ShopMainMenu, stock_entry, 0x40);
IOH_CHECK_OFFSET(ShopMainMenu, x, 0x70);
IOH_CHECK_OFFSET(ShopMainMenu, idle_look, 0x74);
IOH_CHECK_OFFSET(ShopMainMenu, widget_flags, 0x79);
IOH_CHECK_OFFSET(ShopMainMenu, grade, 0x7A);
IOH_CHECK_OFFSET(ShopMainMenu, wonderful_slots, 0x7D);
IOH_CHECK_SIZE(ShopMainMenu, 0x80);

#endif
