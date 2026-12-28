/* DSFarmScriptPlayer.cpp: the script player: the object that loads rom/script/Script.bin and runs
 * its scripts on the script VM (Friends of Mineral Town's engine, docs/systems/script-vm.md).
 *
 * The player is derived from the script VM (game/script/script_vm.hpp); the file defines its
 * constructor, destructor, the virtual functions it overrides and the start of an event. */

#include "game/script/DSFarmScriptPlayer.hpp"

#include <nitro/gx/gx.h>
#include <nitro/math/math.h>
#include <nitro/mi/dma.h>
#include <nitro/os/ARM9/cache.h>
#include <limits.h>
#include <string.h>

#include "common/event_ids.hpp"
#include "common/facing.hpp"
#include "common/game_stat_ids.hpp"
#include "common/heap.h"
#include "common/types.h"

#include "game/game_state/game_state.hpp"
#include "game/items/item_containers.hpp"
#include "game/items/item_stack.hpp"
#include "game/script/script_commands.hpp"
#include "game/script/script_item_list.hpp"

#include "system/math/random.hpp"
#include "system/sprite/brightness_fade.hpp"
#include "system/sprite/fade_overlay.hpp"
#include "system/sprite/sprite_types.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* FieldScene's constructor calls it: the empty object list, no scripted mode, the bank over
 * rom/script/Script.bin, the event buffer and cleared item stacks. */
DSFarmScriptPlayer::DSFarmScriptPlayer()
    : placed_items(new ScriptItemList), field_mode(FIELD_MODE_NONE), skip_inhabitant_load(0),
      skip_inhabitant_release(0), skip_animal_load(0), skip_animal_release(0),
      force_record_write(0), list_count(0), ranking_count(0), updates_waited(0), wait_updates(-1),
      script_bank("rom/script/Script.bin")
{
    unsigned int i;
    unsigned int j;

    script_byte = 0;
    script_flag = false;
    close_fade = 1;
    spouse_gift_shown = 0;
    event_script = new ("DSFarmScriptPlayer.cpp(48)") u8[MATH_ROUNDUP(script_buffer_size, 4)];
    script_stack.reset();
    for (i = 0; i < RUCKSACK_PAGE_MAX * ITEM_SLOTS_PER_PAGE; i++)
        saved_rucksack[i].reset();
    for (j = 0; j < TOOLBAR_SLOT_COUNT; j++)
        saved_toolbar[j].reset();
}

/* Free the object list and the script buffer. */
DSFarmScriptPlayer::~DSFarmScriptPlayer()
{
    delete placed_items;
    delete[] event_script;
}

/* Start the script event id: keep its seven arguments, read its segment of Script.bin
 * into the cleared buffer and parse it. */
void DSFarmScriptPlayer::start_event(EventId id, int arg0, int arg1, int arg2, int arg3, int arg4,
                                     int arg5, int arg6)
{
    u32 size;

    event_args[EVENT_ARG_0] = arg0;
    event_args[EVENT_ARG_1] = arg1;
    event_args[EVENT_ARG_2] = arg2;
    event_args[EVENT_ARG_3] = arg3;
    event_args[EVENT_ARG_4] = arg4;
    event_args[EVENT_ARG_5] = arg5;
    event_args[EVENT_ARG_6] = arg6;
    size = MATH_ROUNDUP(script_buffer_size, 4);
    MI_DmaFill32(3, event_script, 0, size);
    DC_FlushRange(event_script, size);
    script_bank.read(id, size, event_script);
    DC_FlushRange(event_script, size);
    event_id = id;
    event_start_hook();
    /* A script running here is replaced without close(): its close fade setting, skip flags,
     * records and ranking carry into this event. */
    parse(event_script, 0);
}

/* Nothing to do when an event starts. */
void DSFarmScriptPlayer::event_start_hook()
{
}

/* Close the player: unless the script turned the close fade off (SCRIPT_CMD_SET_CLOSE_FADE) or
 * the event is EVENT_SLEEP, fade each screen whose master brightness is not 0 back (when its
 * layer is idle) and end the color fade over the field (FadeOverlay) if it still shows; then
 * clear what the script left: its list and ranking, the event's id and the skip flags, and turn
 * the close fade back on. */
void DSFarmScriptPlayer::close()
{
    int layers[2];
    int i;
    int level;

    if (close_fade && event_id != EVENT_SLEEP) {
        layers[0] = GX_GetMasterBrightness();
        layers[1] = GXS_GetMasterBrightness();

        for (i = 0; i < ARRAY_COUNT(layers); i++) {
            level = layers[i];
            if (level != 0 &&
                !brightness_fade_active(i == 0 ? FADE_SCREEN_MAIN : FADE_SCREEN_SUB)) {
                if (level < 0) {
                    brightness_fade_start(BRIGHTNESS_FADE_FROM_BLACK, 0,
                                          i == 0 ? FADE_SCREEN_MAIN : FADE_SCREEN_SUB);
                } else if (level > 0) {
                    brightness_fade_start(BRIGHTNESS_FADE_FROM_WHITE, 0,
                                          i == 0 ? FADE_SCREEN_MAIN : FADE_SCREEN_SUB);
                }
            }
        }

        u8 brightness;
        if (FadeOverlay::instance()->fade != 0) {
            brightness = FadeOverlay::instance()->fade->sprite->rect.alpha;
        } else {
            brightness = 0;
        }
        if (brightness != 0) {
            FadeOverlay::instance()->stop_fade();
        }
    }

    list_count = 0;
    ranking_count = 0;
    closed();
    event_id = EVENT_NONE;
    skip_inhabitant_load = false;
    skip_inhabitant_release = false;
    skip_animal_load = false;
    skip_animal_release = false;
    force_record_write = 0;
    close_fade = true;
}

/* Nothing to do when a script ends. */
void DSFarmScriptPlayer::closed()
{
}

/* One field update: the tick hook, then either count a wait up (updates_waited against
 * wait_updates, -1 when none) or step the script; 1 while running. */
bool DSFarmScriptPlayer::tick()
{
    tick_hook();
    if (wait_updates != -1) {
        int waited = updates_waited;

        updates_waited = waited + 1;
        /* The update that ends a wait does not step: a wait of n holds the script for n + 1
         * updates. */
        if (wait_updates <= waited) {
            wait_updates = -1;
            updates_waited = 0;
        }
        return true;
    }
    return ScriptVm::step() == SCRIPT_VM_RUNNING;
}

/* The tick hook, empty here. */
void DSFarmScriptPlayer::tick_hook()
{
}

/* 1 while a script owns the player (the field input gates test it). */
bool DSFarmScriptPlayer::is_running()
{
    return get_state() == SCRIPT_VM_RUNNING;
}

/* Pop the operand stack; an empty stack still reads stack[-1] and keeps depth 0. */
int DSFarmScriptPlayer::pop()
{
    int value = stack.top();

    stack.pop();
    return value;
}

/* Push onto the operand stack; dropped when full (100). */
void DSFarmScriptPlayer::push(int value)
{
    stack.push(value);
}

/* The player's own script commands (game/script/script_commands.hpp), the ones no FieldScene
 * group takes: the close fade, waiting, start_event with 0..7 popped arguments; the player's
 * variables, random numbers, the script string and stack; saving and restoring the rucksack and
 * the toolbar around a script. The first ten return SCRIPT_RESULT_WAIT, the rest
 * SCRIPT_RESULT_CONTINUE. */
ScriptResult DSFarmScriptPlayer::dispatch(ScriptCommand command)
{
    /* a command's operands, the last pushed first */
    int arg1, arg2, arg3, arg4, arg5, arg6, arg7;
    EventId next_event;
    int i;

    switch (command) {
    case SCRIPT_CMD_SET_CLOSE_FADE:
        close_fade = pop() != 0;
        break;
    case SCRIPT_CMD_WAIT_UPDATES:
        wait_updates = pop();
        updates_waited = 0;
        break;
    case SCRIPT_CMD_START_EVENT_0:
        start_event((EventId)pop(), 0, 0, 0, 0, 0, 0, 0);
        break;
    case SCRIPT_CMD_START_EVENT_1:
        arg1 = pop();
        next_event = (EventId)pop();
        start_event(next_event, arg1, 0, 0, 0, 0, 0, 0);
        break;
    case SCRIPT_CMD_START_EVENT_2:
        arg1 = pop();
        arg2 = pop();
        next_event = (EventId)pop();
        start_event(next_event, arg2, arg1, 0, 0, 0, 0, 0);
        break;
    case SCRIPT_CMD_START_EVENT_3:
        arg1 = pop();
        arg2 = pop();
        arg3 = pop();
        next_event = (EventId)pop();
        start_event(next_event, arg3, arg2, arg1, 0, 0, 0, 0);
        break;
    case SCRIPT_CMD_START_EVENT_4:
        arg1 = pop();
        arg2 = pop();
        arg3 = pop();
        arg4 = pop();
        next_event = (EventId)pop();
        start_event(next_event, arg4, arg3, arg2, arg1, 0, 0, 0);
        break;
    case SCRIPT_CMD_START_EVENT_5:
        arg1 = pop();
        arg2 = pop();
        arg3 = pop();
        arg4 = pop();
        arg5 = pop();
        next_event = (EventId)pop();
        start_event(next_event, arg5, arg4, arg3, arg2, arg1, 0, 0);
        break;
    case SCRIPT_CMD_START_EVENT_6:
        arg1 = pop();
        arg2 = pop();
        arg3 = pop();
        arg4 = pop();
        arg5 = pop();
        arg6 = pop();
        next_event = (EventId)pop();
        start_event(next_event, arg6, arg5, arg4, arg3, arg2, arg1, 0);
        break;
    case SCRIPT_CMD_START_EVENT_7:
        arg1 = pop();
        arg2 = pop();
        arg3 = pop();
        arg4 = pop();
        arg5 = pop();
        arg6 = pop();
        arg7 = pop();
        next_event = (EventId)pop();
        start_event(next_event, arg7, arg6, arg5, arg4, arg3, arg2, arg1);
        break;
    case SCRIPT_CMD_GET_FIELD_MODE:
        push(field_mode);
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_SET_FIELD_MODE:
        field_mode = pop();
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_GET_SCRIPT_BYTE:
        push(script_byte);
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_SET_SCRIPT_BYTE:
        script_byte = pop();
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_SET_SPOUSE_GIFT_SHOWN:
        spouse_gift_shown = pop() != 0;
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_GET_SPOUSE_GIFT_SHOWN:
        push(spouse_gift_shown);
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_GET_FORCE_RECORD_WRITE:
        push(force_record_write);
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_GET_EVENT_ARG:
        push(event_args[pop()]);
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_RANDOM:
        push(rand_u32() & INT_MAX);
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_RANDOM_RANGE:
        arg1 = pop();
        arg2 = pop();
        push(rand_range(arg1, arg2) & INT_MAX);
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_SHUFFLE_VARS_4: {
        /* A taken slot passes to the next free one, so the orders are not equally likely (some
         * six times likelier than others; SHUFFLE_VARS_3 too, two to one). */
        int values[4];
        s8 slots[4];

        for (i = 0; i < ARRAY_COUNT(values); i++) {
            values[i] = pop();
            slots[i] = -1;
        }
        for (i = 0; i < ARRAY_COUNT(slots); i++) {
            s8 pick = rand_up_to(ARRAY_COUNT(slots) - 1);
            int j;
            for (j = 0; j < ARRAY_COUNT(slots); j++) {
                if (pick == slots[j]) {
                    pick = pick + 1;
                    j = -1;
                }
                if (pick >= ARRAY_COUNT(slots))
                    pick = 0;
            }
            slots[i] = pick;
        }
        for (i = 0; i < ARRAY_COUNT(slots); i++)
            script_vars[slots[i] + 1] = values[i];
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_SHUFFLE_VARS_3: {
        s8 slots[3];
        int values[3];

        for (int index = 0; index < ARRAY_COUNT(values); index++) {
            values[index] = pop();
            slots[index] = -1;
        }
        for (i = 0; i < ARRAY_COUNT(slots); i++) {
            s8 pick = rand_up_to(ARRAY_COUNT(slots) - 1);
            int j;
            for (j = 0; j < ARRAY_COUNT(slots); j++) {
                if (pick == slots[j]) {
                    pick = pick + 1;
                    j = -1;
                }
                if (pick >= ARRAY_COUNT(slots))
                    pick = 0;
            }
            slots[i] = pick;
        }
        for (i = 0; i < ARRAY_COUNT(slots); i++)
            script_vars[slots[i] + 1] = values[i];
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_GET_SCRIPT_VAR:
        push(script_vars[pop()]);
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_SET_SCRIPT_FLAG:
        script_flag = pop() != 0;
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_GET_SCRIPT_FLAG:
        push(script_flag);
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_FACING_OPPOSITE:
        push(facing_opposite(pop()));
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_SET_SKIP_INHABITANT_LOAD:
        skip_inhabitant_load = pop() != 0;
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_SET_SKIP_INHABITANT_RELEASE:
        skip_inhabitant_release = pop() != 0;
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_SET_SKIP_ANIMAL_LOAD:
        skip_animal_load = pop() != 0;
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_SET_SKIP_ANIMAL_RELEASE:
        skip_animal_release = pop() != 0;
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_SET_SCRIPT_STRING:
        strcpy(script_string, (const char *)pop());
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_GET_SCRIPT_STRING:
        push((int)script_string);
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_SET_SCRIPT_STACK:
        arg1 = pop();
        arg2 = pop();
        arg3 = pop();
        arg4 = pop();
        script_stack.quality = arg3;
        script_stack.size = arg2;
        script_stack.freshness = arg1;
        script_stack.item_id = arg4;
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_GET_SCRIPT_STACK_ITEM:
        /* BUG: the stack lives in this player, and every new FieldScene starts with it reset (item
         * -1). The Cooking Festival keeps the player's entry only here, and a later talk to the
         * host starts the judging without setting it again: with a diary load between the hand-in
         * and that talk, the judging puts item -1 on the table and the game stops. */
        push(script_stack.item_id);
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_GET_SCRIPT_STACK_QUALITY:
        push(script_stack.quality);
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_GET_SCRIPT_STACK_SIZE:
        push(script_stack.size);
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_GET_SCRIPT_STACK_FRESHNESS:
        push(script_stack.freshness);
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_SAVE_RUCKSACK:
        for (i = 0; i < (unsigned int)GameState::instance()->stat_get(STAT_RUCKSACK_PAGES) *
                            ITEM_SLOTS_PER_PAGE;
             i++) {
            int page = (u8)(i / ITEM_SLOTS_PER_PAGE);
            int slot = (u8)(i % ITEM_SLOTS_PER_PAGE);
            saved_rucksack[i] = *GameState::instance()->rucksack_stack(page, slot);
            GameState::instance()->rucksack_stack_reset(page, slot);
        }
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_RESTORE_RUCKSACK:
        for (i = 0; i < (unsigned int)GameState::instance()->stat_get(STAT_RUCKSACK_PAGES) *
                            ITEM_SLOTS_PER_PAGE;
             i++) {
            GameState::instance()->rucksack_stack_store(
                &saved_rucksack[i], (u8)(i / ITEM_SLOTS_PER_PAGE), (u8)(i % ITEM_SLOTS_PER_PAGE));
        }
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_SAVE_TOOLBAR:
        for (i = 0; i < TOOLBAR_SLOT_COUNT; i++) {
            saved_toolbar[i] = *GameState::instance()->toolbar_slot((u8)i);
            GameState::instance()->toolbar_slot_clear((u8)i);
        }
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_RESTORE_TOOLBAR: {
        for (int slot = 0; slot < TOOLBAR_SLOT_COUNT; slot++)
            GameState::instance()->toolbar_slot_store(&saved_toolbar[slot], (u8)slot);
        return SCRIPT_RESULT_CONTINUE;
    }
    /* A command id no group takes lands here and is skipped: the script runs on with its
     * arguments still on the stack. */
    default:
        return SCRIPT_RESULT_CONTINUE;
    }
    return SCRIPT_RESULT_WAIT;
}

/* The size of event_script and of the event segment start_event reads. */
const s32 script_buffer_size = 19456;
