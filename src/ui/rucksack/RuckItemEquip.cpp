/* RuckItemEquip.cpp: the rucksack screen's equipment cells, a RuckCell.
 *
 * The class is in ui/rucksack/RuckItemEquip.hpp.
 */
#include "ui/rucksack/RuckItemEquip.hpp"

#include "common/heap.h"
#include "common/message_ids.hpp"
#include "common/sound_labels.hpp"

#include "game/items/item_containers.hpp"
#include "game/items/item_helpers.hpp"

#include "system/sound/sound.hpp"

#include "ui/rucksack/ConsoleBase.hpp"
#include "ui/rucksack/ConsoleTrunk.hpp"
#include "ui/rucksack/equip_page.hpp"
#include "ui/rucksack/item_cell.hpp"
#include "ui/rucksack/item_circle.hpp"
#include "ui/rucksack/ruck.hpp"

// --------------------
// FUNCTIONS
// --------------------

RuckItemEquip::RuckItemEquip()
{
}

RuckItemEquip::~RuckItemEquip()
{
}

/* A tap moves one item to the rucksack (ITEM_HOLD_ONE) or drops the held one (ITEM_HOLD_ALL).
 * MSG_FIELD_NO_ROOM_IN_RUCKSACK when the rucksack is full. */
void RuckItemEquip::tap()
{
    ConsoleBase *console = console_get();
    int state = hold_state_get();
    ItemCell *cell;
    switch (state) {
    case ITEM_HOLD_ONE:
        cell = console->trunk_get()->first_empty_cell();
        if (cell == 0) {
            console->message_show(MSG_FIELD_NO_ROOM_IN_RUCKSACK);
            return;
        }
        cell->take_one(this);
        contents_changed();
        return;
    case ITEM_HOLD_ALL:
        console->drop_held(0, 1);
        return;
    }
}

/* Move the cell's item into the rucksack. A message says when it cannot be stored or the rucksack
 * is full. */
void RuckItemEquip::held_move_across()
{
    ItemClass item_class;
    ItemCell *cell;
    ConsoleBase *console;
    if (enabled_get() == 0) {
        return;
    }
    item_class = item_class_get();
    if (item_class == ITEM_CLASS_NONE) {
        return;
    }
    console = console_get();
    if (!item_class_is_storable(item_class)) {
        console->message_show(MSG_FIELD_NOT_FOR_RUCKSACK);
        return;
    }
    cell = console->trunk_get()->first_empty_cell();
    if (cell == 0) {
        console->message_show(MSG_FIELD_NO_ROOM_IN_RUCKSACK);
        return;
    }
    sound_play(SEQ_TOUCH, SOUND_VOICE_SE);
    switch (hold_state_get()) {
    case ITEM_HOLD_ONE:
        cell->take_one(this);
        break;
    case ITEM_HOLD_ALL:
        cell->take_all(this);
        break;
    }
    console->drop_held(0, 1);
    static_cast<Ruck *>(console)->contents_changed();
}

/* The page's four cells, bound to the equipment page `page`. */
RuckItemEquip *RuckItemEquip::array_create(EquipPage *page)
{
    u8 i;
    RuckItemEquip *cells = new ("RuckItemEquip.cpp(142)") RuckItemEquip[TOOLBAR_SLOT_COUNT];
    for (i = 0; i < TOOLBAR_SLOT_COUNT; i++) {
        cells[i].bind_page(page, i);
    }
    return cells;
}

/* The rucksack console's notice of a moved item. */
void RuckItemEquip::contents_changed()
{
    static_cast<Ruck *>(console_get())->contents_changed();
}

/* The page keeps the selected slot, and the circle shows it. */
void RuckItemEquip::on_select()
{
    EquipPage *page = static_cast<EquipPage *>(page_get());
    if (selected_get()) {
        page->slot_select(index_get());
    } else {
        page->slot_select(EQUIP_SLOT_NONE);
    }
    circle_refresh();
}

/* Deselect once the stack is empty. */
void RuckItemEquip::deselect()
{
    if (selected_get() != 0) {
        if (item_stack()->is_empty()) {
            selected_set(0);
        }
    }
}

Cell *RuckItemEquip::circle_create()
{
    u8 x = slot_x();
    u8 y = slot_y();
    return equip_circle_create(x, y);
}

void RuckItemEquip::circle_refresh()
{
    circle_get()->equip_circle_play(item_class_get(), hold_state_get(), selected_get());
}

u8 RuckItemEquip::slot_x()
{
    return equip_slot_x(index_get());
}

u8 RuckItemEquip::slot_y()
{
    return equip_slot_y(index_get(), CONSOLE_TRUNK_LOWER);
}

/* The cell's stack from the equipment page. */
ItemStack *RuckItemEquip::stack_read(ItemStack *stack)
{
    EquipPage *page = static_cast<EquipPage *>(page_get());
    u8 index = index_get();
    return page->stack_read(stack, index);
}

/* Write the cell's stack back to the equipment page. */
void RuckItemEquip::stack_write()
{
    EquipPage *page = static_cast<EquipPage *>(page_get());
    ItemStack *stack = item_stack();
    u8 index = index_get();
    page->stack_write(stack, index);
}
