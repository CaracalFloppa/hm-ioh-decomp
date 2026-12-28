/* suteki_cell.cpp: the cell of the Wonderful console's trunks, the base of BoxItemSutekiRuck.cpp's
 * and BoxItemSutekiEquip.cpp's cells.
 *
 * The class is in ui/rucksack/suteki_cell.hpp. */
#include "ui/rucksack/suteki_cell.hpp"

#include "common/item_ids.hpp"
#include "common/message_ids.hpp"

#include "game/items/item_containers.hpp"

#include "ui/rucksack/BoxSuteki.hpp"
#include "ui/rucksack/BoxSutekiWeapon.hpp"
#include "ui/rucksack/ConsoleBase.hpp"
#include "ui/rucksack/item_cell.hpp"

// --------------------
// FUNCTIONS
// --------------------

SutekiCell::SutekiCell()
{
}

SutekiCell::~SutekiCell()
{
}

/* Touched in the trunks, hold the item: a tool (ITEM_CLASS_TOOL) starts the fitting, anything
 * else gets MSG_CHARLIE_CANNOT_EQUIP_THIS; touched in the tool view, a Wonderful is offered for
 * fitting. */
void SutekiCell::press()
{
    BoxSuteki *box;

    if (!press_gate()) {
        return;
    }
    box = static_cast<BoxSuteki *>(console_get());
    switch (box->state_get()) {
    case BOX_SUTEKI_CHOOSE_TOOL:
        if (item_stack()->count > 1) {
            box->hold_one(this);
        } else {
            box->hold_all(this, 1, 1);
        }
        if (item_class_get() == ITEM_CLASS_TOOL) {
            box->state_set(BOX_SUTEKI_TOOL_CHOSEN);
            page_get()->tool_choose(index_get());
            box->charlie_message_show(MSG_CHARLIE_WHICH_WONDERFUL);
        } else {
            box->charlie_message_show(MSG_CHARLIE_CANNOT_EQUIP_THIS);
        }
        break;
    case BOX_SUTEKI_FITTING:
        if (item_stack()->item_id >= ITEM_BLUE_WONDERFUL &&
            item_stack()->item_id <= ITEM_INDIGO_WONDERFUL) {
            box->hold_all(this, 1, 1);
            fit_request();
        } else {
            box->hold_all(this, 1, 0);
            box->state_set(BOX_SUTEKI_NOT_A_WONDERFUL);
            box->charlie_message_show(MSG_CHARLIE_NOT_A_WONDERFUL);
        }
        break;
    }
}

void SutekiCell::outside()
{
}

void SutekiCell::not_touching()
{
}

/* Fit this Wonderful to the tool: refused when no slot is free or the tool is at its limit for
 * this color, else asked. */
void SutekiCell::fit_request()
{
    BoxSuteki *box = static_cast<BoxSuteki *>(console_get());

    if (weapon->slots_left() == 0) {
        box->charlie_message_show(MSG_CHARLIE_TOOL_HOLDS_NO_MORE);
        return;
    }
    if (!weapon->is_below_limit(item_id_get())) {
        box->charlie_message_show(MSG_CHARLIE_WONT_GET_ANYWHERE);
        return;
    }
    box->state_set(BOX_SUTEKI_FIT_PROMPT);
    box->question_show(MSG_CHARLIE_EQUIP_WONDERFUL_PROMPT, MSG_BANK_CHARLIE);
}

/* As ItemCell's; also keeps the console's tool view. */
void SutekiCell::bind_page(ConsolePage *page, int index)
{
    ItemCell::bind_page(page, index);
    weapon = static_cast<BoxSuteki *>(console_get())->weapon_get();
}

/* One unit of `cell` used up (BoxSutekiWeapon::fit_wonderful). */
void SutekiCell::count_consume(ItemCell *cell)
{
    if (cell->item_stack()->count >= 2) {
        cell->count_decrement();
    } else {
        cell->clear();
    }
}

/* One of `item` with the grade `grade` (quality, size, freshness) back into `cell`
 * (BoxSutekiWeapon::remove_apply). */
void SutekiCell::return_one(ItemCell *cell, int item, u8 *grade)
{
    cell->stack_set_one(item, grade);
}
