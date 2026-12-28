/* ruck_cell.cpp: the cell of the rucksack screens, the base of RuckItem.cpp's and
 * RuckItemEquip.cpp's cells and the drag cell.
 *
 * After the constructor and destructors: the rucksack side buttons' discard and eat of a dropped
 * cell (static members the rucksack console calls) and the class's last two virtual members. The
 * class is in ui/rucksack/ruck_cell.hpp.
 */
#include "ui/rucksack/ruck_cell.hpp"

#include "common/message_ids.hpp"
#include "common/sound_labels.hpp"

#include "game/field/Game.hpp"
#include "game/items/item_containers.hpp"
#include "game/items/item_stack.hpp"
#include "game/items/ItemDataBase.hpp"
#include "game/script/DSFarmScriptPlayer.hpp"

#include "system/sound/sound.hpp"

#include "ui/rucksack/ConsoleBase.hpp"
#include "ui/rucksack/item_cell.hpp"
#include "ui/rucksack/ruck.hpp"

// --------------------
// FUNCTIONS
// --------------------

RuckCell::RuckCell()
{
}

RuckCell::~RuckCell()
{
}

/* `cell` dropped on the discard button: throw one unit (or the stack) away unless the item
 * cannot be thrown away (MSG_FIELD_CANNOT_DISCARD) or a tutorial runs
 * (MSG_FIELD_CANNOT_DISCARD_IN_TUTORIAL); true when discarded. */
bool RuckCell::discard(ItemCell *cell)
{
    ConsoleBase *console;
    ItemDataBase *items;
    int field_mode;
    bool in_tutorial;

    console = cell->console_get();
    if (cell->item_class_get() == ITEM_CLASS_NONE) {
        console->drop_held(0, 1);
        sound_play(SEQ_CANCEL, SOUND_VOICE_SE);
        return false;
    }
    items = ItemDataBase::instance();
    if (!items->is_discardable(cell->item_id_get())) {
        console->message_show(MSG_FIELD_CANNOT_DISCARD);
        return false;
    }
    field_mode = console->scene_get()->field_mode;
    in_tutorial = false;
    if (field_mode >= FIELD_MODE_TUTORIAL_FIRST)
        in_tutorial = field_mode <= FIELD_MODE_TUTORIAL_LAST;
    if (in_tutorial) {
        console->message_show(MSG_FIELD_CANNOT_DISCARD_IN_TUTORIAL);
        return false;
    }
    sound_play(SEQ_THROW, SOUND_VOICE_SE);
    if (cell->hold_state_get() == ITEM_HOLD_ONE) {
        cell->count_decrement();
    } else {
        cell->clear();
        console->drop_held(0, 1);
    }
    static_cast<Ruck *>(console)->contents_changed();
    return true;
}

/* `cell` dropped on the eat button: eat one unit (one held) or the whole stack;
 * a message when it cannot be eaten. */
bool RuckCell::eat(ItemCell *cell)
{
    ConsoleBase *console;
    int eat_kind;
    ItemDataBase *items;

    console = cell->console_get();
    if (cell->item_class_get() == ITEM_CLASS_NONE) {
        console->drop_held(0, 1);
        sound_play(SEQ_CANCEL, SOUND_VOICE_SE);
        return false;
    }
    items = ItemDataBase::instance();
    eat_kind = items->eat_kind(cell->item_id_get());
    switch (eat_kind) {
    case EAT_KIND_NONE:
        console->message_show(MSG_FIELD_NOT_EDIBLE);
        return false;
    case EAT_KIND_EAT:
        sound_stream_start(STRM_EAT, PLAYER_STRM01);
        break;
    case EAT_KIND_DRINK:
        sound_stream_start(STRM_DRINK, PLAYER_STRM01);
        break;
    }
    /* Unlike discard, no contents_changed() here: an equipment item eaten with the button
     * reaches GameState only when the page closes (a drop on the button gets it from
     * RuckDragCell::drag_finish). */
    if (cell->hold_state_get() == ITEM_HOLD_ONE) {
        ItemStack one_unit = *cell->item_stack();

        one_unit.count = 1;
        static_cast<Ruck *>(console)->eat_item(&one_unit);
        cell->count_decrement();
    } else {
        static_cast<Ruck *>(console)->eat_item(cell->item_stack());
        cell->clear();
        console->drop_held(0, 1);
    }
    return true;
}

/* A drop this cell refuses. */
void RuckCell::drop_refused()
{
    console_get()->message_show(MSG_FIELD_CANNOT_PUT_HERE);
}

void RuckCell::held_move_across()
{
}
