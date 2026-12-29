/* item_circle.cpp: the circles behind the rucksack and equipment slots: the circle's
 * animation for an item class, the rucksack circle's cell and its slots in the six-wide grid, the
 * equipment circle's cell and its slots in the four-slot diamond.
 */
#include "ui/rucksack/item_circle.hpp"

#include <nnsys/g2d/g2d_CellAnimation.h>
#include <nnsys/g2d/load/g2d_NAN_load.h>

#include "common/types.h"

#include "game/items/item_containers.hpp"

#include "system/sprite/cell.hpp"

#include "ui/rucksack/ConsoleTrunk.hpp"
#include "ui/rucksack/item_cell.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* The circle animation of an item class, or the one of a stack held whole. */
u16 rucksack_circle_sequence(int item_class, bool all_held)
{
    u16 value;

    if (all_held)
        return RUCKSACK_CIRCLE_HELD;
    value = RUCKSACK_CIRCLE_EMPTY;
    switch (item_class) {
    case ITEM_CLASS_TOOL:
    case ITEM_CLASS_SUPPLY:
        value = RUCKSACK_CIRCLE_TOOL;
        break;
    case ITEM_CLASS_FOOD:
        value = RUCKSACK_CIRCLE_FOOD;
        break;
    case ITEM_CLASS_GOODS:
        value = RUCKSACK_CIRCLE_GOODS;
        break;
    case ITEM_CLASS_ACCESSORY:
        value = RUCKSACK_CIRCLE_ACCESSORY;
        break;
    }
    return value;
}

/* The circle of the rucksack slots: a cell from its four files at (x, y). */
Cell *rucksack_circle_create(short x, short y)
{
    return cell_create_files("rom/pics/console/bin/rucksack_circle.NCBR",
                             "rom/pics/console/bin/rucksack_circle.NCLR",
                             "rom/pics/console/bin/rucksack_circle.NCER",
                             "rom/pics/console/bin/rucksack_circle.NANR", x, y);
}

/* Play the circle's animation for the item class and hold state (null circle: none). */
void Cell::rucksack_circle_play(ItemClass item_class, int hold_state)
{
    bool all_held;
    u16 result;

    if (this == 0) {
        return;
    }
    all_held = (hold_state == ITEM_HOLD_ALL);
    result = rucksack_circle_sequence(item_class & 0xff, all_held);
    NNS_G2dInitCellAnimation(cell_animation, NNS_G2dGetAnimSequenceByIdx(anim_bank, result),
                             cell_bank);
}

/* The slot's x: six columns. */
u8 rucksack_slot_x(int index)
{
    return ((index % RUCKSACK_GRID_COLUMNS) * RUCKSACK_SLOT_PITCH + RUCKSACK_GRID_X) & 0xff;
}

/* The slot's y: the first row of six, then the second. */
u8 rucksack_slot_y(int index)
{
    if (index < RUCKSACK_GRID_COLUMNS)
        return RUCKSACK_GRID_Y;
    return RUCKSACK_GRID_Y + RUCKSACK_SLOT_PITCH;
}

/* The circle of the equipment slots: a cell from its four files at (x, y). */
Cell *equip_circle_create(short x, short y)
{
    return cell_create_files(
        "rom/pics/console/bin/equip_circle.NCBR", "rom/pics/console/bin/equip_circle.NCLR",
        "rom/pics/console/bin/equip_circle.NCER", "rom/pics/console/bin/equip_circle.NANR", x, y);
}

/* Cell::rucksack_circle_play for an equipment slot: the animation also depends
 * on whether the cell is the selected slot. */
void Cell::equip_circle_play(ItemClass item_class, int hold_state, int selected)
{
    u16 result;

    if (this == 0) {
        return;
    }
    result = equip_circle_sequence(item_class & 0xff, (hold_state == ITEM_HOLD_ALL), selected);
    NNS_G2dInitCellAnimation(cell_animation, NNS_G2dGetAnimSequenceByIdx(anim_bank, result),
                             cell_bank);
}

/* The equipment circle's animation: the item class's, moved on while held whole and when
 * selected. */
unsigned short equip_circle_sequence(int item_class, bool all_held, int selected)
{
    int value;

    value = EQUIP_CIRCLE_EMPTY;
    if (all_held)
        value += EQUIP_CIRCLE_HELD;
    if (selected)
        value += EQUIP_CIRCLE_SELECTED;
    switch (item_class) {
    case ITEM_CLASS_TOOL:
    case ITEM_CLASS_SUPPLY:
        value += EQUIP_CIRCLE_TOOL;
        break;
    case ITEM_CLASS_FOOD:
        value += EQUIP_CIRCLE_FOOD;
        break;
    case ITEM_CLASS_GOODS:
        value += EQUIP_CIRCLE_GOODS;
        break;
    case ITEM_CLASS_ACCESSORY:
        value += EQUIP_CIRCLE_ACCESSORY;
        break;
    case ITEM_CLASS_ANIMAL:
        break;
    }
    return value;
}

/* The slot's x in the diamond: top and bottom in the middle. */
u8 equip_slot_x(int index)
{
    u8 value = 0;
    switch (index) {
    case EQUIP_SLOT_TOP:
    case EQUIP_SLOT_BOTTOM:
        value = EQUIP_DIAMOND_X;
        break;
    case EQUIP_SLOT_RIGHT:
        value = EQUIP_DIAMOND_X + EQUIP_DIAMOND_STEP;
        break;
    case EQUIP_SLOT_LEFT:
        value = EQUIP_DIAMOND_X - EQUIP_DIAMOND_STEP;
        break;
    }
    return value;
}

/* The slot's y in the diamond: the sides in the middle, all lower for a CONSOLE_TRUNK_LOWER
 * `position`. */
u8 equip_slot_y(int index, int position)
{
    int value = 0;

    switch (index) {
    case EQUIP_SLOT_TOP:
        value = EQUIP_DIAMOND_Y - EQUIP_DIAMOND_STEP;
        break;
    case EQUIP_SLOT_RIGHT:
    case EQUIP_SLOT_LEFT:
        value = EQUIP_DIAMOND_Y;
        break;
    case EQUIP_SLOT_BOTTOM:
        value = EQUIP_DIAMOND_Y + EQUIP_DIAMOND_STEP;
        break;
    }
    if (position == CONSOLE_TRUNK_LOWER)
        value += EQUIP_DIAMOND_LOW_Y;
    return value & 0xFF;
}
