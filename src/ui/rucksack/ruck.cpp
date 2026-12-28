/* ruck.cpp: the rucksack console, the rucksack pages and the equipment page with the two side
 * buttons and the detail panel. */
#include "ui/rucksack/ruck.hpp"

#include "common/heap.h"
#include "common/message_ids.hpp"
#include "common/sound_labels.hpp"

#include "game/field/Game.hpp"
#include "game/items/item_containers.hpp"
#include "game/player/PlayerUser.hpp"

#include "system/filesystem/xbb_file.hpp"
#include "system/input/input.hpp"
#include "system/sound/sound.hpp"

#include "ui/rucksack/BoxTrunkEquip.hpp"
#include "ui/rucksack/BoxTrunkRuck.hpp"
#include "ui/rucksack/console_kind.hpp"
#include "ui/rucksack/console_return_button.hpp"
#include "ui/rucksack/console_touch_keys.hpp"
#include "ui/rucksack/item_cell.hpp"
#include "ui/rucksack/ruck_cell.hpp"
#include "ui/rucksack/ruck_drag_cell.hpp"
#include "ui/rucksack/RuckButton.hpp"

// --------------------
// DATA
// --------------------

/* The rucksack's return button. */
static const ConsoleReturnButtonDesc sRuckReturnButton = {5, CONSOLE_TOUCH_KEY_RETURN, 220, 164};

// --------------------
// FUNCTIONS
// --------------------

/* The player eats the item `stack`. */
void Ruck::eat_item(ItemStack *stack)
{
    scene_get()->player->eat_item_apply(stack);
}

Ruck::Ruck(FieldScene *scene) : ConsoleBase(scene, CONSOLE_KIND_RUCKSACK)
{
    trunk_set(new ("ruck.cpp(53)") BoxTrunkRuck(this, 0));
    partner_trunk_set(new ("ruck.cpp(56)") BoxTrunkEquip(this));
    buttons = RuckButton::array_create(this);
    return_button_create(this, &sRuckReturnButton);
    detail = new (g_object_manager.pool[POOL_SUB_ITEM_DETAIL]) SubItemDetail(scene);
}

Ruck::~Ruck()
{
    delete detail;
    delete[] buttons;
}

/* The message, the keys, ConsoleBase's update, then the side buttons. */
bool Ruck::update()
{
    int i;

    message_run();
    handle_keys();
    ConsoleBase::update();
    for (i = 0; i < RUCK_BUTTON_COUNT; i++) {
        buttons[i].update();
    }
    return true;
}

/* The side buttons too. */
void Ruck::input_enabled_set(int enabled)
{
    int i;

    ConsoleBase::input_enabled_set(enabled);
    for (i = 0; i < RUCK_BUTTON_COUNT; i++) {
        buttons[i].enabled_set(enabled);
    }
}

/* Keys for the held cell: A moves its item across, B drops it, R, L, X or Y toggle the hold. Not
 * while a drag runs. */
void Ruck::handle_keys()
{
    ItemCell *held;
    unsigned short keys;

    held = held_get();
    if (held == 0) {
        return;
    }
    if (drag_get() != 0) {
        return;
    }
    keys = g_keys_pressed;
    if ((keys & PAD_BUTTON_A) != 0) {
        /* A moves only an equipment cell's item, into the rucksack: for a RuckItem
         * held_move_across() is RuckCell's, which does nothing. */
        static_cast<RuckCell *>(held)->held_move_across();
        return;
    }
    if ((keys & PAD_BUTTON_B) != 0) {
        if (!drop_held(0, 1)) {
            return;
        }
        sound_play(SEQ_CANCEL, SOUND_VOICE_SE);
        return;
    }
    if ((keys & (PAD_BUTTON_R | PAD_BUTTON_L | PAD_BUTTON_X | PAD_BUTTON_Y)) != 0) {
        held->hold_toggle();
    }
}

/* The rucksack changed: write the equipment page's cells back to the tool slots and recompute the
 * player's accessory effects. */
void Ruck::contents_changed()
{
    static_cast<BoxTrunkEquip *>(partner_trunk_get())->cells_commit();
    scene_get()->player->accessory_effects_recompute();
}

/* The drag cell of `cell`'s item. */
ItemCell *Ruck::make_drag(ItemCell *cell)
{
    return new ("ruck.cpp(172)") RuckDragCell(cell);
}

/* A cell dropped on side button `button` (or the button pressed with none): a
 * RuckButtonKind. */
bool Ruck::button_drop(int button, ItemCell *cell)
{
    bool result = false;

    switch (button) {
    case RUCK_BUTTON_EAT:
        result = eat_drop(cell);
        break;
    case RUCK_BUTTON_DISCARD:
        result = discard_drop(cell);
        break;
    }
    return result;
}

/* The discard button (the lower one): the cell, or the held one, is thrown away; with neither,
 * MSG_FIELD_CHOOSE_DISCARD_FIRST. */
bool Ruck::discard_drop(ItemCell *cell)
{
    if (cell == 0 && held_get() == 0) {
        sound_play(SEQ_WARNING, SOUND_VOICE_SE);
        message_show(MSG_FIELD_CHOOSE_DISCARD_FIRST);
        return false;
    }
    if (cell != 0) {
        return RuckCell::discard(cell);
    }
    return RuckCell::discard(held_get());
}

/* The eat button (the upper one): the cell, or the held one, is eaten; with neither,
 * MSG_FIELD_CHOOSE_FOOD_FIRST. */
bool Ruck::eat_drop(ItemCell *cell)
{
    if (cell == 0 && held_get() == 0) {
        sound_play(SEQ_WARNING, SOUND_VOICE_SE);
        message_show(MSG_FIELD_CHOOSE_FOOD_FIRST);
        return false;
    }
    if (cell != 0) {
        return RuckCell::eat(cell);
    }
    return RuckCell::eat(held_get());
}

/* Clear the detail panel. */
void Ruck::detail_clear()
{
    detail->clear_item();
}

/* Show the held cell's stack in the detail panel, as a tool (ITEM_CLASS_TOOL) or as an item. */
void Ruck::detail_show(ItemCell *cell)
{
    if (cell->item_class_get() != ITEM_CLASS_TOOL) {
        ItemStack *stack = cell->item_stack();
        SubItemDetail *detail = this->detail;

        detail->set_item_stack(stack);
    } else {
        ItemStack *stack = cell->item_stack();
        SubItemDetail *detail = this->detail;

        detail->set_tool_stack(stack);
    }
}

/* Two halfwords after the return button, 0xF00 and 0; unused: no code reads them,
 * purpose unknown. */
static const u16 s_unk_0219f274[] = {0xF00, 0};
