/* item_circle.hpp: the circles behind the rucksack and equipment slots. */
#ifndef IOH_ITEM_CIRCLE_HPP
#define IOH_ITEM_CIRCLE_HPP

#include "common/types.h"

/* The rucksack circles' animations (rucksack_circle.NANR) by item class (ITEM_CLASS_SUPPLY as
 * ITEM_CLASS_TOOL, ITEM_CLASS_ANIMAL as none). */
enum RucksackCircleAnim {
    RUCKSACK_CIRCLE_EMPTY = 0,
    RUCKSACK_CIRCLE_TOOL = 1,
    RUCKSACK_CIRCLE_FOOD = 3,
    RUCKSACK_CIRCLE_GOODS = 5,
    RUCKSACK_CIRCLE_ACCESSORY = 7,
    RUCKSACK_CIRCLE_HELD = 9
};
/* The equipment circles' animations: equip_circle.NANR's 25 sequences come in five groups of five,
 * one group per kind of item (the developers' labels, equip_circle_NANR_LBLDEFS.h: CellAnime1-3 and
 * 16-17, 4-6 and 18-19, ...). An item class gives the first sequence of its group;
 * EQUIP_CIRCLE_SELECTED and EQUIP_CIRCLE_HELD are added to it. */
enum EquipCircleAnim {
    EQUIP_CIRCLE_EMPTY = 0,
    EQUIP_CIRCLE_SELECTED = 1,
    EQUIP_CIRCLE_HELD = 3,
    EQUIP_CIRCLE_TOOL = 5,
    EQUIP_CIRCLE_FOOD = 10,
    EQUIP_CIRCLE_GOODS = 15,
    EQUIP_CIRCLE_ACCESSORY = 20
};

/* The rucksack's slot grid: two rows of RUCKSACK_GRID_COLUMNS. */
#define RUCKSACK_GRID_COLUMNS 6
#define RUCKSACK_GRID_X 28
#define RUCKSACK_GRID_Y 36
#define RUCKSACK_SLOT_PITCH 40

/* The equipment slots, a diamond around (EQUIP_DIAMOND_X, EQUIP_DIAMOND_Y); in a
 * CONSOLE_TRUNK_LOWER trunk EQUIP_DIAMOND_LOW_Y lower. */
enum EquipSlot { EQUIP_SLOT_TOP, EQUIP_SLOT_RIGHT, EQUIP_SLOT_BOTTOM, EQUIP_SLOT_LEFT };
#define EQUIP_DIAMOND_X 131
#define EQUIP_DIAMOND_Y 51
#define EQUIP_DIAMOND_STEP 24
#define EQUIP_DIAMOND_LOW_Y 96

struct Cell;
/* The slots' circles, and the slots' places. */
Cell *rucksack_circle_create(short x, short y);
u8 rucksack_slot_x(int index);
u8 rucksack_slot_y(int index);
Cell *equip_circle_create(short x, short y);
u8 equip_slot_x(int index);
u8 equip_slot_y(int index, int position);
unsigned short equip_circle_sequence(int item_class, bool all_held, int selected);

u16 rucksack_circle_sequence(int item_class, bool all_held);

#endif
