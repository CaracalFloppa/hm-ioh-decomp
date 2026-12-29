/* RuckItem.cpp: the rucksack screen's item cells, a RuckCell.
 *
 * The class is in ui/rucksack/RuckItem.hpp.
 */
#include "ui/rucksack/RuckItem.hpp"

#include "common/heap.h"
#include "common/message_ids.hpp"

#include "game/items/item_containers.hpp"
#include "game/items/item_helpers.hpp"

#include "ui/rucksack/BoxPageRuck.hpp"
#include "ui/rucksack/ConsoleBase.hpp"
#include "ui/rucksack/ConsolePage.hpp"
#include "ui/rucksack/ConsoleTrunk.hpp"
#include "ui/rucksack/item_cell.hpp"
#include "ui/rucksack/item_circle.hpp"
#include "ui/rucksack/ruck.hpp"

// --------------------
// FUNCTIONS
// --------------------

RuckItem::RuckItem()
{
}

RuckItem::~RuckItem()
{
}

/* The page's twelve cells, bound to the rucksack page `page`. */
RuckItem *RuckItem::array_create(BoxPageRuck *page)
{
    u8 i;
    RuckItem *cells = new ("RuckItem.cpp(43)") RuckItem[ITEM_SLOTS_PER_PAGE];
    for (i = 0; i < ITEM_SLOTS_PER_PAGE; i++) {
        cells[i].bind_page(page, i);
    }
    return cells;
}

u8 RuckItem::slot_x()
{
    return rucksack_slot_x(index_get());
}

u8 RuckItem::slot_y()
{
    return rucksack_slot_y(index_get());
}

/* The cell's stack from the rucksack page. */
ItemStack *RuckItem::stack_read(ItemStack *stack)
{
    return static_cast<BoxPageRuck *>(page_get())->stack_read(stack, index_get());
}

/* Write the cell's stack back to the rucksack page. */
void RuckItem::stack_write()
{
    static_cast<BoxPageRuck *>(page_get())->stack_write(item_stack(), index_get());
}

Cell *RuckItem::circle_create()
{
    u8 x = slot_x();
    return rucksack_circle_create(x, slot_y());
}

void RuckItem::circle_refresh()
{
    circle_get()->rucksack_circle_play(item_class_get(), hold_state_get());
}

/* Only storable items go in the rucksack. */
bool RuckItem::accepts(u8 item_class)
{
    return item_class_is_storable(item_class);
}

/* A tap on the held cell. If one of a stack is held, it goes to the rucksack's first empty cell, on
 * any page (MSG_FIELD_NO_ROOM_IN_RUCKSACK without one). If the whole stack is held, it goes to the
 * equipment page, joining its stacks of the same item when it has no empty cell
 * (MSG_FIELD_EQUIP_SLOTS_FULL). */
void RuckItem::tap()
{
    ConsoleBase *console;
    ItemCell *cell;
    ConsoleTrunk *other;
    int item_id;
    ItemClass item_class;

    console = console_get();
    switch (hold_state_get()) {
    case ITEM_HOLD_ONE:
        cell = page_get()->trunk_get()->first_empty_cell();
        if (cell == 0) {
            console->message_show(MSG_FIELD_NO_ROOM_IN_RUCKSACK);
            return;
        }
        cell->take_one(this);
        return;
    case ITEM_HOLD_ALL:
        break;
    default:
        return;
    }
    item_class = item_class_get();
    if (item_class == ITEM_CLASS_NONE) {
        console->drop_held(0, 1);
        return;
    }
    other = console->partner_trunk_get();
    cell = other->first_empty_cell();
    if (cell != 0) {
        cell->take_all(this);
        console->drop_held(0, 1);
        contents_changed();
        return;
    }
    if (item_class_is_single(item_class)) {
        console->message_show(MSG_FIELD_EQUIP_SLOTS_FULL);
        return;
    }
    item_id = item_id_get();
    cell = other->find_cell_by_item_id(item_id, 1);
    if (cell == 0) {
        console->message_show(MSG_FIELD_EQUIP_SLOTS_FULL);
        return;
    }
    /* With every same-item stack at ITEM_STACK_MAX nothing joins and the item is just put down,
     * with no message. */
    while (cell != 0) {
        cell->stack_merge(this, 0);
        if (item_stack()->is_empty())
            break;
        cell = other->find_cell_by_item_id(item_id, 0);
    }
    console->drop_held(0, 1);
    contents_changed();
}

/* The rucksack console's notice of a moved item. */
void RuckItem::contents_changed()
{
    static_cast<Ruck *>(console_get())->contents_changed();
}
