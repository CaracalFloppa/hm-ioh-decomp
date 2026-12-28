/* The item cell of the item boxes (rucksack, equipment, storage, cook and Wonderful consoles): one
 * touchable slot showing an item icon, a count and the slot's circle. The class is ItemCell, an
 * abstract MenuWidget (item_cell.cpp).
 *
 * The storage and rucksack cells add a virtual held_move_across(), the cook cells a virtual kind(),
 * and the suteki cells neither. Their bases StorageCell, RuckCell, CookCell and SutekiCell, and the
 * drag's DragBlock, each have their own header. */
#ifndef IOH_ITEM_CELL_H
#define IOH_ITEM_CELL_H

#include "common/types.h"

#include "game/items/item_stack.hpp"

#include "system/input/TouchManager.hpp"
#include "system/sprite/cell.hpp"
#include "system/sprite/sprite_types.hpp"

#include "ui/menu_widget.hpp"
#include "ui/rucksack/ConsoleBase.hpp"
#include "ui/rucksack/ConsolePage.hpp"

struct TouchManager;
struct TouchManagerRow;
struct XbbArcEntry;

/* ItemCell::hold_state: whether the cell's item is held, and how: one of the stack (picked by a
 * tap, hold_one) or the whole stack (hold_all). */
enum ItemHoldState {
    ITEM_HOLD_NONE = -1,
    ITEM_HOLD_ONE,
    ITEM_HOLD_ALL,
};

/* ItemCell::depth: the depth the sprites of a cell build on. */
enum ItemCellDepth {
    ITEM_CELL_DEPTH = 5,
    BOX_ITEM_DEPTH = 13,  /* a storage box's cell */
    DRAG_CELL_DEPTH = 17, /* a dragged cell */
};

struct ItemCell : MenuWidget {
    ItemCell();
    virtual ~ItemCell();
    virtual bool update();       /* queue the circle, digits and hold circle */
    virtual void render();       /* submit the icon */
    virtual void press();        /* touched: drop the held cell here */
    virtual void outside();      /* the touch left */
    virtual void not_touching(); /* released: hold this cell */
    virtual void tap();          /* press() with a hold circle */
    virtual void stack_write();  /* write the stack back */
    virtual void drag_finish();  /* the drag ended here */
    virtual void drop_refused(); /* a drop this cell refuses */
    virtual void bind_page(ConsolePage *page, int index);
    virtual void circle_refresh(); /* none */
    virtual Cell *circle_create(); /* none */
    virtual bool count_digits_are_red();
    virtual void contents_changed();                 /* a drop done */
    virtual ItemStack *stack_read(ItemStack *stack); /* the stack itself */
    virtual u16 count();
    virtual int depth(); /* an ItemCellDepth */
    virtual void deselect();
    virtual void on_select(); /* none */
    virtual u8 slot_x() = 0;  /* pixels */
    virtual u8 slot_y() = 0;
    virtual bool accepts(u8 item_class);

    void held_drop(ItemCell *other);       /* the held cell `other` dropped here */
    void held_stack_drop(ItemCell *other); /* a held whole stack tapped here: join or swap */
    void activate();                       /* shown: circle, icon, count, touch row */
    void deactivate();                     /* hidden: they go */
    void move_from(ItemCell *src);
    void swap_with(ItemCell *other);
    static void stacks_swap(ItemStack *first, ItemStack *second);
    void take_one(ItemCell *other);
    void stack_set_one(int item, u8 *grade);
    void take_all(ItemCell *src);
    void hold_one(Cell *circle); /* held, one of the stack */
    void hold_all(Cell *circle); /* held, the whole stack */
    void hold_end();
    void hold_toggle(); /* a held stack, one <-> all */
    void count_decrement();
    void clear();
    void stack_merge(ItemCell *other, int count);
    void count_digits_refresh();
    void count_digits_layout();
    void icon_build(); /* the icon sprite from the stack */
    void hold_circle_position();
    void count_digits_release();
    void icon_release();
    TouchManager *touch_get(); /* the console's */
    u8 index_get();
    void index_set(u8 index);
    s16 item_id_get();
    void enabled_set(int enabled); /* the console's input_enabled_set */
    u8 enabled_get();
    ItemStack *item_stack();
    ItemStack *slot_stack(); /* item_stack's copy for the slot cells */
    int item_class_get();
    CellSprite *icon_get();
    s8 hold_state_get();
    void touch_row_create(u16 key); /* centered on the cell */
    ConsoleBase *console_get();
    void console_set(ConsoleBase *console);
    u8 selected_get();
    void selected_set(u8 selected); /* a change calls on_select() */
    ConsolePage *page_get();
    void visible_set(bool visible);
    Cell *circle_get();
    void circle_set(Cell *circle);

    u8 index;                   /* index_get/_set */
    s8 hold_state;              /* an ItemHoldState; hold_state_get */
    u8 press_timer;             /* outside(); press() counts it to 5 */
    u8 enabled;                 /* 1 in the ctor; 0 refuses taps (enabled_get/_set) */
    u8 selected;                /* selected_get/_set */
    u8 visible;                 /* shown: activate / deactivate; visible_set */
    ItemStack stack;            /* the cell's working copy of its stack */
    Cell *count_digits[2];      /* count_digits_release */
    Cell *hold_circle;          /* console->hold_circle while this cell is held */
    Cell *circle;               /* circle_get/_set; Cell::release */
    CellSprite *icon;           /* icon_release, render */
    TouchManagerRow *touch_row; /* touch_row_create */
    ConsoleBase *console;       /* console_get/_set */
    ConsolePage *page;          /* page_get; bind_page */
    XbbArcEntry *icon_parts[2]; /* icon_release */
};

IOH_CHECK_OFFSET(ItemCell, press_started, 0x04);
IOH_CHECK_OFFSET(ItemCell, index, 0x0E);
IOH_CHECK_OFFSET(ItemCell, hold_state, 0x0F);
IOH_CHECK_OFFSET(ItemCell, press_timer, 0x10);
IOH_CHECK_OFFSET(ItemCell, enabled, 0x11);
IOH_CHECK_OFFSET(ItemCell, selected, 0x12);
IOH_CHECK_OFFSET(ItemCell, visible, 0x13);
IOH_CHECK_OFFSET(ItemCell, stack, 0x14);
IOH_CHECK_OFFSET(ItemCell, count_digits, 0x20);
IOH_CHECK_OFFSET(ItemCell, hold_circle, 0x28);
IOH_CHECK_OFFSET(ItemCell, circle, 0x2C);
IOH_CHECK_OFFSET(ItemCell, icon, 0x30);
IOH_CHECK_OFFSET(ItemCell, touch_row, 0x34);
IOH_CHECK_OFFSET(ItemCell, console, 0x38);
IOH_CHECK_OFFSET(ItemCell, page, 0x3C);
IOH_CHECK_OFFSET(ItemCell, icon_parts, 0x40);
IOH_CHECK_SIZE(ItemCell, 0x48);

/* The cell's size in pixels. */
extern const u8 item_cell_size;

#endif /* IOH_ITEM_CELL_H */
