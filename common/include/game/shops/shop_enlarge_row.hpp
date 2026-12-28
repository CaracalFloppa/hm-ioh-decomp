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

/* The lines of the enlarge table (rom/shop/ShopEnlargeMenu<lang>.bin: ShopMain::enlarge,
 * ShopMain::enlarge_row_create and a row's index_get()), named for the building's page that lists
 * them (ShopMain::enlarge_page_*_build) and their English text. */
enum ShopEnlargeEntry {
    /* "Upgrade": the house's sizes 1..3 (the third only when married) */
    SHOP_ENLARGE_HOUSE_1 = 0,
    SHOP_ENLARGE_HOUSE_2 = 1,
    SHOP_ENLARGE_HOUSE_3 = 2,
    /* "Add a Bath" */
    SHOP_ENLARGE_HOUSE_BATH = 3,
    /* "Add a Restroom" */
    SHOP_ENLARGE_HOUSE_RESTROOM = 4,
    SHOP_ENLARGE_COOP_1 = 5,
    SHOP_ENLARGE_COOP_2 = 6,
    SHOP_ENLARGE_COOP_FEEDER = 7,
    SHOP_ENLARGE_COOP_INCUBATOR = 8,
    /* "Upgrade Feed Dispenser", twice */
    SHOP_ENLARGE_COOP_DISPENSER_1 = 9,
    SHOP_ENLARGE_COOP_DISPENSER_2 = 10,
    SHOP_ENLARGE_COOP_SHIPPING_BIN = 11,
    SHOP_ENLARGE_BARN_1 = 12,
    SHOP_ENLARGE_BARN_2 = 13,
    SHOP_ENLARGE_BARN_FEEDER = 14,
    SHOP_ENLARGE_BARN_BIRTHING_PEN = 15,
    SHOP_ENLARGE_BARN_DISPENSER_1 = 16,
    SHOP_ENLARGE_BARN_DISPENSER_2 = 17,
    SHOP_ENLARGE_BARN_SHIPPING_BIN = 18,
    SHOP_ENLARGE_STABLE_DISPENSER_1 = 19,
    SHOP_ENLARGE_STABLE_DISPENSER_2 = 20,
    /* "Upgrade Capacity" */
    SHOP_ENLARGE_SUPPLY_SHED_CAPACITY = 21,
    /* "Hold Material Stone" */
    SHOP_ENLARGE_SUPPLY_SHED_MATERIAL_STONE = 22,
    /* "Hold Gold Lumber" */
    SHOP_ENLARGE_SUPPLY_SHED_GOLD_LUMBER = 23,
    SHOP_ENLARGE_MAKER_SHED_1 = 24,
    SHOP_ENLARGE_MAKER_SHED_SHIPPING_BIN = 25,
    SHOP_ENLARGE_GREENHOUSE_1 = 26,
    SHOP_ENLARGE_GREENHOUSE_SHIPPING_BIN = 27,
    /* "Add a Water Spigot" */
    SHOP_ENLARGE_GREENHOUSE_WATER_SPIGOT = 28,
    /* the storage pieces: "Upgrade" x 3 and "Change Material" (the materials' window) each */
    SHOP_ENLARGE_TOOL_BOX_1 = 29,
    SHOP_ENLARGE_TOOL_BOX_2 = 30,
    SHOP_ENLARGE_TOOL_BOX_3 = 31,
    SHOP_ENLARGE_TOOL_BOX_MATERIAL = 32,
    SHOP_ENLARGE_REFRIGERATOR_1 = 33,
    SHOP_ENLARGE_REFRIGERATOR_2 = 34,
    SHOP_ENLARGE_REFRIGERATOR_3 = 35,
    SHOP_ENLARGE_REFRIGERATOR_MATERIAL = 36,
    SHOP_ENLARGE_CABINET_1 = 37,
    SHOP_ENLARGE_CABINET_2 = 38,
    SHOP_ENLARGE_CABINET_3 = 39,
    SHOP_ENLARGE_CABINET_MATERIAL = 40,
    SHOP_ENLARGE_BEAUTY_BOX_1 = 41,
    SHOP_ENLARGE_BEAUTY_BOX_2 = 42,
    SHOP_ENLARGE_BEAUTY_BOX_3 = 43,
    SHOP_ENLARGE_BEAUTY_BOX_MATERIAL = 44
};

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
    ShopEnlargeRow(ShopMain *owner, XbbTable *gfx_table, int index, ShopEnlargeRecord record, int x,
                   int y, u8 z);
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
    int column_get(int column);    /* record.prices by ShopEnlargeColumn, 0 for any other */
    void enabled_set(int enabled); /* SHOP_ENLARGE_ROW_DISABLED */
    bool is_focused();             /* FOCUSED or CONFIRMED */
    void look_set(u16 look);       /* build the cell once, in `look`'s sequence, rebuild the text */

    ShopMain *owner;
    XbbTable *gfx_table; /* the shop's console table the cell files come from */
    Cell *cell;
    Msg *text;
    s32 index; /* the record's index in ShopMain::enlarge */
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
