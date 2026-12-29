/* BoxSuteki.cpp: the console of Charlie's Wonderful fitting: the rucksack trunk and the equipment
 * trunk, switched to the tool's view and back by two phase functions. */
#include "ui/rucksack/BoxSuteki.hpp"

#include "common/heap.h"
#include "common/message_ids.hpp"
#include "common/npc_ids.hpp"

#include "game/items/item_containers.hpp"
#include "game/items/item_stack.hpp"

#include "system/input/input.hpp"
#include "system/sprite/brightness_fade.hpp"
#include "system/text/MsgTalk.hpp"

#include "ui/rucksack/BoxSutekiWeapon.hpp"
#include "ui/rucksack/BoxTrunkEquip.hpp"
#include "ui/rucksack/BoxTrunkRuck.hpp"
#include "ui/rucksack/console_kind.hpp"
#include "ui/rucksack/item_cell.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* The return button, the rucksack trunk, the equipment trunk and the detail panel. */
BoxSuteki::BoxSuteki(struct FieldScene *scene) : BoxBase(scene, CONSOLE_KIND_SUTEKI, 1)
{
    state = BOX_SUTEKI_CHOOSE_TOOL;
    weapon = 0;
    step = BOX_SUTEKI_STEP_NONE;
    gfx_load("rom/console/BoxSuteki.bin");

    trunk_set(new ("BoxSuteki.cpp(53)") BoxTrunkRuck(this, 0));
    partner_trunk_set(new ("BoxSuteki.cpp(54)") BoxTrunkEquip(this));

    detail = new (g_object_manager.pool[POOL_SUB_ITEM_DETAIL]) SubItemDetail(scene);
    phase = 0;
    anything_else_pending = 0;
    anything_else_timer = 0;
}

BoxSuteki::~BoxSuteki()
{
    delete detail;
    delete weapon;
}

/* The countdown to Charlie's question, the running phase, the console, then the tool's view. */
bool BoxSuteki::update()
{
    if (anything_else_pending) {
        if (anything_else_timer > 0) {
            if (anything_else_timer == 10)
                input_enabled_set(0);
            anything_else_timer--;
        } else {
            state_set(BOX_SUTEKI_ANYTHING_ELSE);
            charlie_message_show(MSG_CHARLIE_NEED_ANYTHING_ELSE);
            anything_else_pending = false;
        }
    }
    if (phase != 0)
        (this->*phase)();
    BoxBase::update();
    if (weapon != 0)
        weapon->update();
    return true;
}

/* The tool's view over the console. */
void BoxSuteki::render()
{
    ConsoleBase::render();
    if (weapon != 0) {
        weapon->render();
    }
}

/* When idle, B is the return button: from the tool's view back to the trunks, from the trunks
 * out. */
void BoxSuteki::handle_keys()
{
    if (!ready_get())
        return;
    if (phase != 0)
        return;
    if (state == BOX_SUTEKI_LEAVING)
        return;
    if ((g_keys_pressed & PAD_BUTTON_B) == 0)
        return;
    back();
}

/* Act on the message just closed. */
bool BoxSuteki::message_done()
{
    switch (state) {
    case BOX_SUTEKI_CHOOSE_TOOL:
        drop_held(1, 1);
        break;
    case BOX_SUTEKI_TOOL_CHOSEN:
        text_box_get()->finish();
        ready_set(1);
        step = BOX_SUTEKI_STEP_FADE_OUT;
        brightness_fade_start(BRIGHTNESS_FADE_TO_BLACK, 4, 1);
        brightness_fade_start(BRIGHTNESS_FADE_TO_BLACK, 4, 0);
        phase = &BoxSuteki::to_weapon;
        return false;
    case BOX_SUTEKI_ANYTHING_ELSE:
        text_box_get()->finish();
        ready_set(1);
        step = BOX_SUTEKI_STEP_FADE_OUT;
        brightness_fade_start(BRIGHTNESS_FADE_TO_BLACK, 4, 1);
        brightness_fade_start(BRIGHTNESS_FADE_TO_BLACK, 4, 0);
        phase = &BoxSuteki::from_weapon;
        break;
    case BOX_SUTEKI_FITTING:
        drop_held(1, 1);
        detail->set_tool_stack(weapon->stack_get());
        break;
    case BOX_SUTEKI_FIT_PROMPT:
        state = BOX_SUTEKI_FITTING;
        switch (text_box_get()->choice_cursor_get()) {
        case CHOICE_PICKED_YES:
            weapon->fit_wonderful(held_get());
            drop_held(1, 0);
            break;
        case CHOICE_PICKED_NO:
            drop_held(1, 1);
            detail->set_tool_stack(weapon->stack_get());
            break;
        }
        break;
    case BOX_SUTEKI_REMOVE_PROMPT:
        state = BOX_SUTEKI_FITTING;
        switch (text_box_get()->choice_cursor_get()) {
        case CHOICE_PICKED_YES:
            weapon->remove_apply();
            break;
        case CHOICE_PICKED_NO:
            weapon->remove_cancel();
            break;
        }
        drop_held(1, 1);
        detail->set_tool_stack(weapon->stack_get());
        break;
    case BOX_SUTEKI_NOT_A_WONDERFUL:
        drop_held(1, 0);
        state = BOX_SUTEKI_FITTING;
        break;
    }
    return true;
}

/* Phase: switch to the tool's view (BoxSutekiWeapon and the rucksack trunk with its equipment
 * page), fading both screens out and back in. */
void BoxSuteki::to_weapon()
{
    switch (step) {
    case BOX_SUTEKI_STEP_FADE_OUT:
        if (brightness_fade_active(1)) {
            return;
        }
        if (brightness_fade_active(0)) {
            return;
        }
        state_set(BOX_SUTEKI_FITTING);
        drop_held(1, 1);
        rebuild();
        input_enabled_set(0);
        gfx_load("rom/console/BoxSuteki.bin");
        /* After rebuild(), so the weapon reads its tool once the old pages wrote it back; before
         * the trunk, whose cells take weapon_get() in bind_page. */
        weapon = new ("BoxSuteki.cpp(290)") BoxSutekiWeapon(this);
        trunk_set(new ("BoxSuteki.cpp(292)") BoxTrunkRuck(this, 1));
        step = BOX_SUTEKI_STEP_SETTLE;
        settle_timer = 3;
        return;
    case BOX_SUTEKI_STEP_SETTLE:
        if (--settle_timer != 0) {
            return;
        }
        brightness_fade_start(BRIGHTNESS_FADE_FROM_BLACK, 4, 1);
        brightness_fade_start(BRIGHTNESS_FADE_FROM_BLACK, 4, 0);
        step = BOX_SUTEKI_STEP_FADE_IN;
        return;
    case BOX_SUTEKI_STEP_FADE_IN:
        if (brightness_fade_active(1)) {
            return;
        }
        if (brightness_fade_active(0)) {
            return;
        }
        input_enabled_set(1);
        phase = 0;
        step = BOX_SUTEKI_STEP_NONE;
        return;
    }
}

/* Phase: back from the tool's view to the two trunks. */
void BoxSuteki::from_weapon()
{
    switch (step) {
    case BOX_SUTEKI_STEP_FADE_OUT:
        if (brightness_fade_active(1)) {
            return;
        }
        if (brightness_fade_active(0)) {
            return;
        }
        state_set(BOX_SUTEKI_CHOOSE_TOOL);
        weapon->release();
        drop_held(1, 1);
        /* rebuild() first: the pages write back their unchanged copy of the tool, then the
         * weapon's destructor writes the fitted stack over it. */
        rebuild();
        delete weapon;
        weapon = 0;
        gfx_load("rom/console/BoxSuteki.bin");
        trunk_set(new ("BoxSuteki.cpp(352)") BoxTrunkRuck(this, 0));
        partner_trunk_set(new ("BoxSuteki.cpp(353)") BoxTrunkEquip(this));
        step = BOX_SUTEKI_STEP_SETTLE;
        settle_timer = 3;
        return;
    case BOX_SUTEKI_STEP_SETTLE:
        if (--settle_timer != 0) {
            return;
        }
        brightness_fade_start(BRIGHTNESS_FADE_FROM_BLACK, 4, 1);
        brightness_fade_start(BRIGHTNESS_FADE_FROM_BLACK, 4, 0);
        step = BOX_SUTEKI_STEP_FADE_IN;
        return;
    case BOX_SUTEKI_STEP_FADE_IN:
        if (brightness_fade_active(1)) {
            return;
        }
        if (brightness_fade_active(0)) {
            return;
        }
        input_enabled_set(1);
        phase = 0;
        step = BOX_SUTEKI_STEP_NONE;
        return;
    }
}

/* Idle, start leaving; in the tool's view, start the countdown to Charlie's "Do
 * you need anything else?" once. */
void BoxSuteki::back()
{
    switch (state) {
    case BOX_SUTEKI_CHOOSE_TOOL:
        input_enabled_set(0);
        state = BOX_SUTEKI_LEAVING;
        return;
    case BOX_SUTEKI_FITTING:
        if (!ready_get())
            return;
        if (anything_else_pending)
            return;
        anything_else_pending = true;
        anything_else_timer = 10;
        return;
    }
}

/* The tool chosen for fitting: its rucksack page (or TOOL_PAGE_TOOLBAR) and slot, set by the
 * page it is on. */
void BoxSuteki::tool_set(int page, int slot)
{
    tool_page = page;
    tool_slot = slot;
}

/* Clear the detail panel. */
void BoxSuteki::detail_clear()
{
    detail->clear_item();
}

/* Show the held cell's stack in the detail panel, as a tool (ITEM_CLASS_TOOL) or as an item. */
void BoxSuteki::detail_show(ItemCell *cell)
{
    if (cell->item_class_get() != ITEM_CLASS_TOOL) {
        ItemStack *stack = cell->item_stack();
        SubItemDetail *panel = detail;

        panel->set_item_stack(stack);
    } else {
        ItemStack *stack = cell->item_stack();
        SubItemDetail *panel = detail;

        panel->set_tool_stack(stack);
    }
}

/* A message of Charlie's and the expression on the portrait. */
struct CharlieMessage {
    CharlieMessageId id;
    FaceExpression expression;
};

static const CharlieMessage sCharlieMessages[] = {
    {MSG_CHARLIE_WHICH_WONDERFUL, EXPRESSION_NEUTRAL},
    {MSG_CHARLIE_CANNOT_EQUIP_THIS, EXPRESSION_SAD},
    {MSG_CHARLIE_NOT_A_WONDERFUL, EXPRESSION_NEUTRAL},
    {MSG_CHARLIE_WONT_GET_ANYWHERE, EXPRESSION_NEUTRAL},
    {MSG_CHARLIE_EQUIP_WONDERFUL_PROMPT, EXPRESSION_NEUTRAL},
    {MSG_CHARLIE_TOOL_HOLDS_NO_MORE, EXPRESSION_SAD},
    {MSG_CHARLIE_CANNOT_REMOVE_NOW, EXPRESSION_ANGRY},
    {MSG_CHARLIE_REMOVE_WONDERFUL_PROMPT, EXPRESSION_NEUTRAL},
    {MSG_CHARLIE_REMOVE_RUCKSACK_FULL, EXPRESSION_SAD},
    {MSG_CHARLIE_NEED_ANYTHING_ELSE, EXPRESSION_NEUTRAL},
};

/* Show message `id` with the expression its table entry gives Charlie; the console waits. */
void BoxSuteki::charlie_message_show(CharlieMessageId id)
{
    input_enabled_set(0);
    FaceExpression expression = EXPRESSION_NONE;
    for (unsigned int i = 0; i < ARRAY_COUNT(sCharlieMessages); i++) {
        if (sCharlieMessages[i].id == id) {
            expression = sCharlieMessages[i].expression;
            break;
        }
    }
    text_box_get()->character_place(0, NPC_CHARLIE, NPC_CHARLIE, expression);
    text_box_get()->tail_side_set(0, 1);
    text_box_get()->show_message_typed_fast(MSG_BANK_CHARLIE, id);
    ready_set(0);
}

BoxSutekiWeapon *BoxSuteki::weapon_get()
{
    return weapon;
}

u8 BoxSuteki::tool_page_get()
{
    return tool_page;
}

u8 BoxSuteki::tool_slot_get()
{
    return tool_slot;
}

SubItemDetail *BoxSuteki::detail_get()
{
    return detail;
}

u8 BoxSuteki::state_get()
{
    return state;
}

void BoxSuteki::state_set(u8 state)
{
    this->state = state;
}
