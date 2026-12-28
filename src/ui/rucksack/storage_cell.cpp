/* storage_cell.cpp: the cell of the storage screens, the base of BoxItem.cpp's, BoxItemRuck.cpp's
 * and BoxItemEquip.cpp's cells.
 *
 * tap() is the twin of RuckItem::tap, with four differences: it first asks the other trunk whether
 * it accepts the item's class (MSG_FIELD_NOT_FOR_BOX when not); one unit goes to the other trunk,
 * not to the cell's own trunk; its messages go through BoxTrunkStorage::box_message_show; it does
 * not call contents_changed() at the end. The hold state (ItemCell::hold_state_get) says what is
 * held: ITEM_HOLD_ONE one unit (ItemCell::hold_one), ITEM_HOLD_ALL the whole stack
 * (ItemCell::hold_all), ITEM_HOLD_NONE nothing. The class is in ui/rucksack/storage_cell.hpp. */
#include "ui/rucksack/storage_cell.hpp"

#include "common/message_ids.hpp"

#include "game/items/item_containers.hpp"
#include "game/items/item_helpers.hpp"

#include "ui/rucksack/box_trunk_storage.hpp"
#include "ui/rucksack/ConsoleBase.hpp"
#include "ui/rucksack/ConsoleTrunk.hpp"
#include "ui/rucksack/item_cell.hpp"

// --------------------
// FUNCTIONS
// --------------------

StorageCell::StorageCell()
{
}

StorageCell::~StorageCell()
{
}

/* Move what is held onto the other trunk: one unit to its first empty cell; the whole stack to
 * its first empty cell or, not a tool or animal, merged into the cells holding the same item (a
 * message when there is no room). */
void StorageCell::tap()
{
    BoxTrunkStorage *pane;
    ItemCell *other;

    pane = static_cast<BoxTrunkStorage *>(console_get()->partner_trunk_get());
    if (!pane->accepts(item_class_get())) {
        pane->box_message_show(MSG_FIELD_NOT_FOR_BOX);
        return;
    }
    switch (hold_state_get()) {
    case ITEM_HOLD_ONE:
        other = pane->first_empty_cell();
        if (other == 0) {
            pane->box_message_show(MSG_FIELD_NO_ROOM_IN_BOX);
            return;
        }
        other->take_one(this);
        return;
    case ITEM_HOLD_ALL:
        break;
    default:
        /* Never runs: ItemCell::press calls tap only for a cell with a hold circle, and such a cell
         * is in ITEM_HOLD_ONE (hold_one) or ITEM_HOLD_ALL (hold_all). */
        return;
    }
    if (item_class_get() == ITEM_CLASS_NONE) {
        console_get()->drop_held(0, 1);
        return;
    }
    other = pane->first_empty_cell();
    if (other != 0) {
        other->take_all(this);
        console_get()->drop_held(0, 1);
        return;
    }
    if (item_class_is_single(item_class_get())) {
        pane->box_message_show(MSG_FIELD_NO_ROOM_IN_BOX);
        return;
    }
    other = pane->find_cell_by_item_id(item_id_get(), 1);
    if (other == 0) {
        pane->box_message_show(MSG_FIELD_NO_ROOM_IN_BOX);
        return;
    }
    /* With every same-item stack at ITEM_STACK_MAX nothing joins and the item is just put down,
     * with no message. */
    while (other != 0) {
        other->stack_merge(this, 0);
        if (item_stack()->is_empty())
            break;
        other = pane->find_cell_by_item_id(item_id_get(), 0);
    }
    console_get()->drop_held(0, 1);
}

/* The A button with the cell held (BoxBase::handle_keys): what is held goes to the other trunk's
 * first empty cell, never onto a stack. */
void StorageCell::held_move_across()
{
    BoxTrunkStorage *pane;
    ItemCell *other;

    if (enabled_get() == 0) {
        return;
    }
    pane = static_cast<BoxTrunkStorage *>(console_get()->partner_trunk_get());
    if (!pane->accepts(item_class_get())) {
        pane->box_message_show(MSG_FIELD_NOT_FOR_BOX);
        return;
    }
    other = pane->first_empty_cell();
    if (other == 0) {
        pane->box_message_show(MSG_FIELD_NO_ROOM_IN_BOX);
        return;
    }
    switch (hold_state_get()) {
    case ITEM_HOLD_ONE:
        other->take_one(this);
        break;
    case ITEM_HOLD_ALL:
        other->take_all(this);
        break;
    }
    console_get()->drop_held(0, 1);
}

/* A drop this cell refuses. */
void StorageCell::drop_refused()
{
    static_cast<BoxTrunkStorage *>(console_get()->partner_trunk_get())
        ->box_message_show(MSG_FIELD_CANNOT_PUT_HERE);
}
