/* shop_enlarge_row.hpp: one row of the shop's enlarge list, ShopEnlargeRow. ShopMain keeps the
 * rows in enlarge_rows and builds each with ShopMain::enlarge_row_create from a record of
 * ShopMain::enlarge. */
#ifndef IOH_SHOP_ENLARGE_ROW_HPP
#define IOH_SHOP_ENLARGE_ROW_HPP

#include "common/types.h"

#include "game/shops/ShopMain.hpp"

#include "ui/menu_widget.hpp"

struct Cell;
struct Msg;
struct ShopMain;
struct XbbTable;
struct TouchManagerRow;

/* One record of the shop's enlarge table: ShopMain::enlarge, read from
 * shop_enlarge_menu_files. `words` is there only so that a record copies word by word. */
typedef union ShopEnlargeRecord {
    struct {
        char label[36]; /* the row's text */
        /* SCRIPT_CMD_SHOP_ENLARGE_MATERIAL_COUNT (ShopMain::enlarge_row_material_count) */
        s32 material_count;
        s32 prices[SHOP_ENLARGE_COLUMNS]; /* by ShopEnlargeColumn (SCRIPT_CMD_SHOP_ENLARGE_VALUE) */
    };
    u32 words[15];
} ShopEnlargeRecord;
IOH_CHECK_SIZE(ShopEnlargeRecord, 0x3C);
IOH_CHECK_OFFSET(ShopEnlargeRecord, label, 0x00);
IOH_CHECK_OFFSET(ShopEnlargeRecord, material_count, 0x24);
IOH_CHECK_OFFSET(ShopEnlargeRecord, prices, 0x28);

/* ShopEnlargeRow::widget_flags' bits. */
enum ShopEnlargeRowState {
    SHOP_ENLARGE_ROW_BUILT = 1,  /* the cell and text exist (the first look_set) */
    SHOP_ENLARGE_ROW_HIDDEN = 2, /* visible_set(0): not drawn */
    /* the first tap: in the focused look, and shown in the upper screen's panel
     * (enlarge_row_choose) */
    SHOP_ENLARGE_ROW_FOCUSED = 0x04,
    SHOP_ENLARGE_ROW_DISABLED = 8,   /* enabled_set(0): the touch handlers ignore it */
    SHOP_ENLARGE_ROW_CONFIRMED = 16, /* a second tap on the focused row */
};

/* A touch row of the enlarge list: a frame cell and a text, built by the first look_set. A first
 * tap focuses it (the focused look, SHOP_ENLARGE_ROW_FOCUSED) and hands it to the owner's
 * ShopMain::enlarge_row_choose; a second tap confirms it (SHOP_ENLARGE_ROW_CONFIRMED), which
 * not_touching reports to the owner again. */
struct ShopEnlargeRow : MenuWidget {
    ShopEnlargeRow(ShopMain *owner, XbbTable *gfx_table, ShopEnlargeEntry index,
                   ShopEnlargeRecord record, int x, int y, u8 z);
    virtual ~ShopEnlargeRow();
    virtual bool update();       /* none */
    virtual void render();       /* draw the cell unless hidden */
    virtual void press();        /* the first tap focuses the row, the second confirms it */
    virtual void outside();      /* deselect */
    virtual void not_touching(); /* report a confirmed row to the owner */

    void release();                /* the cell, the text and the touch row, once */
    void visible_set(int visible); /* the text and SHOP_ENLARGE_ROW_HIDDEN */
    void focus_set(int focused);   /* the focused look, FOCUSED | CONFIRMED */
    int index_get();
    int material_count_get();
    int column_get(ShopEnlargeColumn column); /* record.prices, 0 for any other */
    void enabled_set(int enabled);            /* SHOP_ENLARGE_ROW_DISABLED */
    bool is_focused();                        /* FOCUSED or CONFIRMED */
    void look_set(u16 look); /* build the cell once, in `look`'s sequence, rebuild the text */

    ShopMain *owner;
    XbbTable *gfx_table; /* the shop's console table the cell files come from */
    Cell *cell;
    Msg *text;
    ShopEnlargeEntry index; /* the record's index in ShopMain::enlarge */
    ShopEnlargeRecord record;
    s16 x;
    s16 y;
    u8 z;
    u8 widget_flags; /* ShopEnlargeRowState bits */
    TouchManagerRow *touch_row;
};
IOH_CHECK_OFFSET(ShopEnlargeRow, owner, 0x10);
IOH_CHECK_OFFSET(ShopEnlargeRow, record, 0x24);
IOH_CHECK_OFFSET(ShopEnlargeRow, x, 0x60);
IOH_CHECK_OFFSET(ShopEnlargeRow, widget_flags, 0x65);
IOH_CHECK_OFFSET(ShopEnlargeRow, touch_row, 0x68);
IOH_CHECK_SIZE(ShopEnlargeRow, 0x6C);

#endif /* IOH_SHOP_ENLARGE_ROW_HPP */
