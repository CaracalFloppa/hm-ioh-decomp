/* BoxSutekiWeapon.hpp: Charlie's Wonderful-fitting screen for a tool, one of BoxSuteki's two views.
 * The "weapon" of the class's name is the tool. */
#ifndef IOH_BOX_SUTEKI_WEAPON_HPP
#define IOH_BOX_SUTEKI_WEAPON_HPP

#include "common/types.h"

#include "game/items/item_stack.hpp"

#include "system/sprite/cell.hpp"
#include "system/sprite/sprite_types.hpp"

#include "ui/rucksack/BoxItemSuteki.hpp"
#include "ui/rucksack/suteki_background.hpp"

struct BoxSuteki;

/* A tool's Wonderful counters over the first four bytes of its ItemStack, one per color (Blue,
 * Green, Red, Yellow, Orange, Purple, Indigo), then the stack's grades (quality, size,
 * freshness) and water. */
struct SutekiToolStack {
    u8 purple_count : 6;
    u8 green_count : 2;
    u8 red_count : 4;
    u8 blue_count : 4;
    u8 yellow_count : 4;
    u8 orange_count : 4;
    u8 indigo_count : 4;
    u8 slots : 4; /* the tool's base Wonderful slot count (BoxSutekiWeapon::slots_left) */
    u8 grade[ITEM_GRADE_COUNT]; /* averaged with each fitted Wonderful's */
    /* the Watering Can's (capped by the Oranges still fitted when one comes off) */
    u8 water;
};

IOH_CHECK_SIZE(SutekiToolStack, 0x08);

/* BoxSutekiWeapon: the Wonderful console's view of one tool. It shows the tool's stack, its seven
 * Wonderful color slots and the glitter of a fitting. */
struct BoxSutekiWeapon {
    BoxSutekiWeapon(BoxSuteki *console);
    virtual ~BoxSutekiWeapon();

    void release();
    bool update();
    void render();
    void fit_wonderful(ItemCell *cell);
    void remove_ask(BoxItemSuteki *slot, ItemCell *cell);
    void remove_cancel();
    void remove_apply();
    CellSprite *picture_create();
    void stack_read();
    void stack_write();
    void fitted_digits_refresh();
    int wonderful_count_get(int item_id);
    u8 slots_left();
    bool is_below_limit(int item_id);
    int item_id_get();
    BoxSuteki *console_get();
    ItemStack *stack_get();

    static void wonderful_add(SutekiToolStack *tool, ItemStack *item, int count);
    static int fitted_count(SutekiToolStack *tool);
    static u8 picture_index(int id);
    static u8 digit_x(int index);

    u8 tool_page; /* the tool's rucksack page (or TOOL_PAGE_TOOLBAR) */
    u8 tool_slot;
    u8 glitter_timer; /* frames left of the fitting glitter */
    union {
        ItemStack stack; /* container_stack_read/_write */
        SutekiToolStack tool;
    };
    BoxSuteki *console;
    BoxItemSuteki *slots; /* the seven color slots, Blue to Indigo */
    SutekiBackground *background;
    BoxItemSuteki *remove_slot; /* remove_ask: the Wonderful being taken off */
    ItemCell *remove_cell;      /* the rucksack cell it goes to */
    CellSprite *picture;        /* the tool's picture */
    Cell *fitted_digits[2];     /* the slot-count digits */
    Cell *glitter;              /* rom/effect/GLITTER cell */
};

IOH_CHECK_OFFSET(BoxSutekiWeapon, tool_page, 0x04);
IOH_CHECK_OFFSET(BoxSutekiWeapon, glitter_timer, 0x06);
IOH_CHECK_OFFSET(BoxSutekiWeapon, stack, 0x08);
IOH_CHECK_OFFSET(BoxSutekiWeapon, tool, 0x08);
IOH_CHECK_OFFSET(BoxSutekiWeapon, console, 0x14);
IOH_CHECK_OFFSET(BoxSutekiWeapon, slots, 0x18);
IOH_CHECK_OFFSET(BoxSutekiWeapon, background, 0x1C);
IOH_CHECK_OFFSET(BoxSutekiWeapon, remove_slot, 0x20);
IOH_CHECK_OFFSET(BoxSutekiWeapon, remove_cell, 0x24);
IOH_CHECK_OFFSET(BoxSutekiWeapon, picture, 0x28);
IOH_CHECK_OFFSET(BoxSutekiWeapon, fitted_digits, 0x2C);
IOH_CHECK_OFFSET(BoxSutekiWeapon, glitter, 0x34);
IOH_CHECK_SIZE(BoxSutekiWeapon, 0x38);

#endif
