/* PlayerUser.cpp: what the user's buttons and stylus make the player do: the toolbar's slots,
 * picking up, throwing and using items, talking to things, the walk after the stylus; also the
 * scripts' walks and the throw hint. */
#include "game/player/PlayerUser.hpp"

#include <nitro/fx/fx.h>
#include <nitro/fx/fx_trig.h>
#include <nitro/fx/fx_vec.h>

#include "common/event_ids.hpp"
#include "common/facing.hpp"
#include "common/heap.h"
#include "common/item_ids.hpp"
#include "common/message_ids.hpp"
#include "common/object_manager.hpp"
#include "common/sound_labels.hpp"

#include "game/animals/animal_behavior.hpp"
#include "game/animals/animal_manager.hpp"
#include "game/animals/animal_record.hpp"
#include "game/animals/Egg.hpp"
#include "game/field/forage_manager.hpp"
#include "game/field/Game.hpp"
#include "game/field/ground.hpp"
#include "game/field/map3d.hpp"
#include "game/field/scene_request.hpp"
#include "game/game_state/game_state.hpp"
#include "game/items/Item.hpp"
#include "game/items/item_containers.hpp"
#include "game/items/item_stack.hpp"
#include "game/player/player.hpp"

#include "system/input/input.hpp"
#include "system/render/Effect.hpp"
#include "system/render/effect_manager.hpp"
#include "system/render/world_to_screen.hpp"
#include "system/sound/sound.hpp"
#include "system/sprite/brightness_fade.hpp"
#include "system/sprite/cell.hpp"
#include "system/text/MsgTalk.hpp"

#include "ui/field/PlayerEquipmentIcon.hpp"
#include "ui/field/PlayerMenuIcon.hpp"

// --------------------
// CONSTANTS
// --------------------

#define SCREEN_CENTER_X 128
#define SCREEN_CENTER_Y 96

/* How far from the player an event target under the stylus may be on the screen, in pixels: a throw
 * takes any in sight. */
#define INTERACT_TOUCH_RADIUS 85
#define THROW_TOUCH_RADIUS 1000

/* How far the player reaches for an item on the ground, from a point a little up-screen of the
 * feet. */
#define PICKUP_REACH FX32_CONST(8)
#define PICKUP_CENTER_BACK FX32_CONST(1.7)

#define LONG_IDLE_FRAMES 210 /* standing still this long plays ACTION_IDLE_LONG */

// --------------------
// FUNCTIONS
// --------------------

PlayerUser::PlayerUser(FieldScene *scene) : Player(scene)
{
    touch_ticks = 0;
    idle_frames = 0;
    input_enabled = 1;
    toolbar_shown = 1;
    unk_642 = 0;
    shoulder_button_latch = 0;
    touch_tap_dispatched = 0;
    touch_blocked_latch = 0;
    throw_hint = 0;
    menu_icon = new ("PlayerUser.cpp(36)") PlayerMenuIcon(scene, this);
    throw_hint_create();
    pickup_request.reset();
}

PlayerUser::~PlayerUser()
{
    delete menu_icon;
    throw_hint_retire();
}

/* One frame: the menu bar, an equip or take-out that was waiting for the hands, else the input;
 * then the facing, the open menu's touched row or the toolbar, and Player::update. */
bool PlayerUser::update()
{
    if (!field_scene_ptr->text_box->is_active()) {
        if (!action_busy()) {
            if (!is_tool_charging()) {
                if (!field_scene_ptr->is_running()) {
                    int riding = on_horseback();
                    if (riding == 0) {
                        menu_icon->update();
                    }
                }
            }
        }
        if (not_at_station_event()) {
            menu_icon->animate();
        }
    }

    if (pending_equip == PENDING_EQUIP_READY) {
        if (animal_in_flight == 0 && !action_busy()) {
            pending_equip = PENDING_EQUIP_NONE;
            GameState::instance()->toolbar_slot_selected_set(toolbar_ctx.equipped_slot);
            exec_mode_run(PLAYER_EXEC_EQUIP);
        }
    } else if (pending_take_out != 0) {
        if (animal_in_flight == 0 && !action_busy()) {
            pending_take_out = 0;
            GameState::instance()->toolbar_slot_selected_set(toolbar_ctx.equipped_slot);
            exec_mode_run(PLAYER_EXEC_TAKE_OUT);
        }
    } else {
        input_handler();
    }

    if (input_enabled != 0 && !menu_icon->is_active() && !action_busy() &&
        !field_scene_ptr->text_box->is_active()) {
        touch_facing_update();
        idle_timer_update();
    }

    if (menu_icon->is_active()) {
        if (!field_scene_ptr->text_box->is_active()) {
            menu_row_dispatch();
            action_state = PLAYER_TAP_NONE;
        }
    } else {
        if (toolbar_shown != 0) {
            int riding;
            if (!field_scene_ptr->text_box->is_active()) {
                riding = on_horseback();
                if (riding == 0 && !is_minigame_active()) {
                    toolbar_ctx.circles_place();
                    toolbar_ctx.count_digits_update();
                }
            }
        }
        if (field_scene_ptr->map3d != 0) {
            toolbar_ctx.on_area_map = field_scene_ptr->map3d->type <= MAP_AREA_LAST;
        }
    }

    Player::update();
    throw_hint_update();
    return true;
}

/* Place the toolbar's icons; there are none in a menu, a text box, an animal minigame or on
 * horseback. */
void PlayerUser::render()
{
    if (menu_icon->is_active()) {
        return;
    }
    if (toolbar_shown == 0) {
        return;
    }
    if (field_scene_ptr->text_box->is_active()) {
        return;
    }
    if (on_horseback()) {
        return;
    }
    if (is_minigame_active()) {
        return;
    }
    toolbar_ctx.item_icons_place();
}

bool PlayerUser::touched()
{
    int x;
    int y;
    if (g_touch_flags == 0) {
        return false;
    }
    if (world_to_screen(pos(), &x, &y) < 0) {
        return false;
    }

    u16 touch_x = g_touch_x;
    u16 touch_y = g_touch_y;
    u16 offset = on_horseback() ? PLAYER_HIT_HORSEBACK_RAISE : 0;
    return x - PLAYER_HIT_LEFT <= touch_x && touch_x <= x + PLAYER_HIT_RIGHT &&
           y - PLAYER_HIT_ABOVE - offset <= touch_y && touch_y <= y + PLAYER_HIT_BELOW - offset;
}

/* Whether the menu bar's icon is on the screen and moves: not on horseback, nor in the event of
 * a machine or a container that opens a screen of its own, nor while fishing. */
bool PlayerUser::not_at_station_event()
{
    if (field_scene_ptr->is_running()) {
        switch (field_scene_ptr->event_id) {
        case EVENT_SHIPPING_BIN:
        case EVENT_TRASH_CAN_HOUSE:
        case EVENT_CHEESE_MAKER:
        case EVENT_YARN_MAKER:
        case EVENT_MAYONNAISE_MAKER:
        case EVENT_YOGURT_MAKER:
        case EVENT_BUTTER_MAKER:
        case EVENT_SEED_MAKER:
        case EVENT_THRESHER:
        case EVENT_FLOUR_MILL:
        case EVENT_TRASH_CAN_OUTDOORS:
        case EVENT_PET_FOOD_DISPENSER:
        case EVENT_FODDER_DISPENSER:
        case EVENT_BIRD_FEED_DISPENSER:
        case EVENT_SUPPLY_SHED:
        case EVENT_FISHING:
            return false;
        }
    }
    return !on_horseback();
}

/* One frame's input, unless something else has it: a text box, the menu bar, an animal minigame
 * or a change of scene. A new touch goes to touch_press_handler, its end to
 * touch_release_handler, and a face button, or the same direction of the D-pad, to
 * slot_key_press and slot_key_release. L or R drops a pending tap; held without one, it makes
 * the player run. SELECT turns the target marks on and off. */
void PlayerUser::input_handler()
{
    PlayerExecMode mode;
    unsigned int k;
    force_touch_move = false;
    if (field_scene_ptr->text_box->is_active()) {
        touch_ticks = 0;
        touch_blocked_latch = 1;
    }
    /* The latch outlives the text box until the stylus lifts, so the touch that closes a box
     * does not also act on the field. */
    if (touch_blocked_latch != 0 && !field_scene_ptr->text_box->is_active()) {
        if (!(g_touch_flags & TOUCH_DOWN))
            touch_blocked_latch = 0;
    }
    if (touch_blocked_latch != 0)
        return;
    /* BUG: letting go of the button or the stylus is what ends a tool's charge, and this
     * function no longer looks for it once the input is off. An event that starts right after
     * the press turns it off (event_pump starts a milestone's event without asking whether the
     * player is busy). The tool then stays raised, and no button, touch or menu ends it; only
     * the sleep at 06:00 does. */
    if (input_enabled == 0)
        return;
    if (field_scene_ptr->text_box->is_active())
        return;
    if (menu_icon->is_active())
        return;
    if (is_minigame_active())
        return;
    if (!SceneRequest::keeps_world(SceneRequest::built_scene()))
        return;
    if (!SceneRequest::ready())
        return;
    mode = PLAYER_EXEC_NONE;
    if (g_touch_flags & TOUCH_RELEASED) {
        mode = touch_release_handler();
    } else if (g_touch_flags & TOUCH_DOWN) {
        if (touch_tap_dispatched == 0 && !menu_icon->tab->hold_check()) {
            touch_tap_dispatched = 1;
            mode = touch_press_handler();
        }
        /* Nothing sets PLAYER_TAP_UNK_2: never taken. */
        if (action_state == PLAYER_TAP_UNK_2 && !touched()) {
            action_state = PLAYER_TAP_NONE;
            touch_ticks = 1;
        }
        if (touch_ticks > 0) {
            if (touch_ticks < TAP_MOVE_TICKS)
                touch_ticks = touch_ticks + 1;
        }
        idle_frames = 0;
    }
    if (mode == PLAYER_EXEC_NONE) {
        if (g_keys_pressed & (PAD_KEY_UP | PAD_BUTTON_X))
            mode = slot_key_press(TOOLBAR_SLOT_X);
        else if (g_keys_pressed & (PAD_BUTTON_A | PAD_KEY_RIGHT))
            mode = slot_key_press(TOOLBAR_SLOT_A);
        else if (g_keys_pressed & (PAD_BUTTON_B | PAD_KEY_DOWN))
            mode = slot_key_press(TOOLBAR_SLOT_B);
        else if (g_keys_pressed & (PAD_KEY_LEFT | PAD_BUTTON_Y))
            mode = slot_key_press(TOOLBAR_SLOT_Y);
        else if (g_keys_released & (PAD_KEY_UP | PAD_BUTTON_X))
            mode = slot_key_release(TOOLBAR_SLOT_X);
        else if (g_keys_released & (PAD_BUTTON_A | PAD_KEY_RIGHT))
            mode = slot_key_release(TOOLBAR_SLOT_A);
        else if (g_keys_released & (PAD_BUTTON_B | PAD_KEY_DOWN))
            mode = slot_key_release(TOOLBAR_SLOT_B);
        else if (g_keys_released & (PAD_KEY_LEFT | PAD_BUTTON_Y))
            mode = slot_key_release(TOOLBAR_SLOT_Y);
        else if (g_keys_pressed & (PAD_BUTTON_R | PAD_BUTTON_L)) {
            if (action_state != PLAYER_TAP_NONE) {
                shoulder_button_latch = true;
                mode = PLAYER_EXEC_CANCEL;
                if (action_state == PLAYER_TAP_ANIMAL_PICK) {
                    AnimalActorBase *object = animal;
                    if (object)
                        object->let_go(1);
                    animal_set(0);
                }
                action_state = PLAYER_TAP_NONE;
            }
        } else if (g_keys_held & (PAD_BUTTON_R | PAD_BUTTON_L)) {
            if (action_state == PLAYER_TAP_NONE && !shoulder_button_latch)
                force_touch_move = true;
        }
        if (g_keys_held)
            idle_frames = 0;
        if (g_keys_released & (PAD_BUTTON_R | PAD_BUTTON_L))
            shoulder_button_latch = false;
    }
    if (!(g_touch_flags & TOUCH_DOWN)) {
        touch_ticks = 0;
        touch_tap_dispatched = 0;
    }
    if (g_keys_pressed & PAD_BUTTON_SELECT) {
        int vis = GameState::instance()->is_target_preview_visible() ? 1 : 0;
        GameState::instance()->target_preview_visible_set((vis ^ 1) != 0);
        sound_play(SEQ_TOUCH, SOUND_VOICE_SELECT);
    }
    exec_mode_run(mode);
}

/* A button is pressed on a toolbar slot: it swaps with a slot already picked, else it is picked
 * itself. Nothing while the player is busy or rides, nor a pick while a tool is charged. */
PlayerExecMode PlayerUser::slot_key_press(ToolbarSlot slot)
{
    PlayerExecMode mode;

    if (action_state == PLAYER_TAP_ANIMAL_PICK) {
        AnimalActorBase *object = animal;

        if (object != 0) {
            object->let_go(1);
        }
        animal_set(0);
    }
    idle_frames = 0;
    mode = PLAYER_EXEC_NONE;
    if (action_busy() || on_horseback()) {
        return PLAYER_EXEC_NONE;
    }
    if (action_state <= PLAYER_TAP_SLOT_TOUCH) {

        toolbar_ctx.swap_second_slot = slot;
        action_state = PLAYER_TAP_NONE;
        mode = PLAYER_EXEC_SLOT_SWAP;
        sound_play(SEQ_TOUCH, SOUND_VOICE_SE);
    } else if (!is_tool_raising() && !is_tool_charging()) {
        mode = slot_press_handler(slot, 0);
    }
    return mode;
}

/* The button is let go: act on its slot when the press had picked one. */
PlayerExecMode PlayerUser::slot_key_release(ToolbarSlot slot)
{
    idle_frames = 0;
    if (action_state != PLAYER_TAP_SLOT_KEY) {
        return PLAYER_EXEC_NONE;
    }
    action_state = PLAYER_TAP_NONE;
    return slot_release_resolve(slot);
}

/* What a new touch starts, in this order: nothing while a tool is up; an animal in front; the
 * held item; the carried animal; the horse; the rider; a toolbar slot; an animal to pick up;
 * forage or an egg; a ground item; an event target; else the player turns to the stylus. An
 * animal's talk or minigame acts at once, the rest when the stylus is let go: a toolbar slot is
 * only picked here, raises the selected tool or swaps with a slot picked before. */
PlayerExecMode PlayerUser::touch_press_handler()
{
    int slot;

    if (is_tool_raising() || is_tool_charging()) {
        touch_ticks = 1;
        return PLAYER_EXEC_NONE;
    }
    if (animal_touch_poll()) {
        face_touch_point();
        touch_ticks = 1;
        return PLAYER_EXEC_NONE;
    }
    if (held_item_touched()) {
        if (!action_busy()) {
            action_state = PLAYER_TAP_HELD_ITEM;
            toolbar_ctx.pressed_slot = GameState::instance()->toolbar_slot_selected();
        }
    } else if (carried_animal_touched()) {
        if (!action_busy()) {
            action_state = PLAYER_TAP_CARRIED_ANIMAL;
        }
    } else if (can_mount_horse()) {
        action_state = PLAYER_TAP_HORSE_MOUNT;
        face_touch_point();
    } else if (animal != 0 && anim == PLAYER_ANIM_HORSE_IDLE && touched()) {
        action_state = PLAYER_TAP_RIDING;
    } else if (!action_busy() && !on_horseback() && toolbar_ctx.slot_hit_test() >= 0) {
        slot = toolbar_ctx.slot_hit_test();
        if (action_state == PLAYER_TAP_SLOT_KEY) {
            toolbar_ctx.swap_second_slot = slot;
            action_state = PLAYER_TAP_NONE;
            return PLAYER_EXEC_SLOT_SWAP;
        }
        return slot_press_handler(slot, 1);
    } else if (can_pick_up_animal()) {
        action_state = PLAYER_TAP_ANIMAL_PICK;
        face_touch_point();
    } else if (touched_forage_find()) {
        action_state = PLAYER_TAP_FORAGE;
        face_touch_point();
    } else if (touched_ground_item_find()) {
        action_state = PLAYER_TAP_PICKUP;
        face_touch_point();
    } else if (interact_event_find()) {
        action_state = PLAYER_TAP_INTERACT;
        face_touch_point();
    } else {
        if (!action_busy()) {
            face_touch_point();
        }
        touch_ticks = 1;
    }
    return PLAYER_EXEC_NONE;
}

/* The stylus is let go: finish what the touch started when its target is still under it. The
 * selected slot dragged off the toolbar uses its item: a tool is used, anything else is thrown. */
PlayerExecMode PlayerUser::touch_release_handler()
{
    PlayerExecMode mode = PLAYER_EXEC_NONE;
    int state;

    idle_frames = 0;
    if (action_state == PLAYER_TAP_HELD_ITEM && !held_item_touched()) {
        mode = held_item_drag_resolve();
        action_state = PLAYER_TAP_NONE;
    } else if (action_state == PLAYER_TAP_CARRIED_ANIMAL && !carried_animal_touch_release_test()) {
        action_state = PLAYER_TAP_NONE;
        mode = PLAYER_EXEC_THROW;
    } else if (action_state == PLAYER_TAP_HORSE_MOUNT && horse_mount_resolve() != 0) {
        /* horse_mount_resolve never returns 0 (PLAYER_EXEC_EQUIP), so the test above always passes
         * and the function runs twice. */
        mode = horse_mount_resolve();
    } else if (action_state == PLAYER_TAP_RIDING && touched()) {
        action_state = PLAYER_TAP_NONE;
        mode = PLAYER_EXEC_HORSE_DISMOUNT;
    } else if (action_state == PLAYER_TAP_SLOT_TOUCH) {
        int slot = toolbar_ctx.slot_hit_test();
        if (slot >= 0) {
            mode = slot_release_resolve(slot);
        } else {
            int slot = toolbar_ctx.pressed_slot;
            if (slot == GameState::instance()->toolbar_slot_selected()) {
                ItemStack stack = *GameState::instance()->toolbar_slot(toolbar_ctx.pressed_slot);
                if (stack_uses_tool_equip(&stack)) {
                    if (is_charge_tool(&stack)) {
                        mode = PLAYER_EXEC_CHARGE_RELEASE;
                    } else {
                        mode = PLAYER_EXEC_FRONT_ACTION;
                    }
                } else if (is_throw_target_touched()) {
                    mode = PLAYER_EXEC_THROW_AT_TARGET;
                } else {
                    mode = PLAYER_EXEC_THROW;
                }
            }
        }
        action_state = PLAYER_TAP_NONE;
    } else if (action_state == PLAYER_TAP_ANIMAL_PICK && can_pick_up_animal()) {
        mode = pick_up_animal();
        action_state = PLAYER_TAP_NONE;
    } else if (action_state == PLAYER_TAP_FORAGE && touched_forage_find()) {
        mode = map_forage_pick_up();
        action_state = PLAYER_TAP_NONE;
    } else if (action_state == PLAYER_TAP_PICKUP && touched_ground_item_find()) {
        mode = ground_item_pick_up();
        action_state = PLAYER_TAP_NONE;
    } else if (action_state == PLAYER_TAP_INTERACT && interact_event_find()) {
        mode = interact_event_release_resolve();
        action_state = PLAYER_TAP_NONE;
    } else {
        state = action_state;
        if (state == PLAYER_TAP_HELD_ITEM || state == PLAYER_TAP_CARRIED_ANIMAL ||
            state == PLAYER_TAP_INTERACT ||
            (unsigned int)(state - PLAYER_TAP_PICKUP) <= PLAYER_TAP_FORAGE - PLAYER_TAP_PICKUP) {
            action_state = PLAYER_TAP_NONE;
        } else if (state == PLAYER_TAP_SLOT_TOUCH) {
            action_state = PLAYER_TAP_NONE;
        }
    }
    return mode;
}

/* The stylus is let go on the horse: mount it. */
PlayerExecMode PlayerUser::horse_mount_resolve()
{
    AnimalActorBase *object;

    if (on_horseback()) {
        action_state = PLAYER_TAP_NONE;
        return PLAYER_EXEC_NONE;
    }
    object = animal;
    if (object != 0 && object->type == ANIMAL_HORSE) {
        /* A mount leaves action_state at PLAYER_TAP_HORSE_MOUNT; the next stylus release, on
         * horseback, resets it. */
        return PLAYER_EXEC_HORSE_MOUNT;
    }
    action_state = PLAYER_TAP_NONE;
    return PLAYER_EXEC_NONE;
}

/* The held item is dragged and let go: onto the player it goes into the rucksack, onto something
 * that takes items the whole stack is thrown there, elsewhere an item is thrown and a tool stays
 * in the hand. */
PlayerExecMode PlayerUser::held_item_drag_resolve()
{
    if (touched()) {
        return PLAYER_EXEC_PUT_IN;
    }
    if (is_throw_target_touched()) {
        return PLAYER_EXEC_THROW_AT_TARGET;
    }
    ItemStack stack = *GameState::instance()->toolbar_slot(toolbar_ctx.pressed_slot);
    if (!stack_uses_tool_equip(&stack)) {
        return PLAYER_EXEC_THROW;
    }
    action_state = PLAYER_TAP_NONE;
    return PLAYER_EXEC_NONE;
}

/* The stylus is let go on a ground item: take it into the hand when the rucksack or the toolbar
 * has room for it, else say that there is none. */
PlayerExecMode PlayerUser::ground_item_pick_up()
{
    PlayerExecMode result = PLAYER_EXEC_NONE;
    int crop_type;
    if (GameState::instance()->held_item.holds_item() || on_horseback() || action_busy())
        return PLAYER_EXEC_NONE;
    crop_type = field_scene_ptr->ground->cell_type(pending_cell_index);
    if (is_grass_or_grain(crop_type))
        return PLAYER_EXEC_NONE;
    if (pickup_request.item_id != -1) {
        if (pickup_request.room_in(CONTAINER_RUCKSACK, 1) > 0 ||
            pickup_request.room_in(CONTAINER_TOOLBAR, 1) > 0) {
            field_scene_ptr->ground->take_requested = true;
            field_scene_ptr->ground->item_take(pending_cell_index, &pickup_request);
            held_stack_store(pickup_request, 0);
            result = PLAYER_EXEC_PICK_UP;
        } else {
            crop_type = field_scene_ptr->ground->cell_type(pending_cell_index);
            if (crop_type <= CROP_BUCKWHEAT)
                message_queue(MSG_FIELD_CANNOT_HARVEST_FULL);
            else
                message_queue(MSG_FIELD_CANNOT_PICK_UP_FULL);
        }
    }
    return result;
}

/* The crops the player cannot pick by hand: the Sickle cuts them. */
bool PlayerUser::is_grass_or_grain(int type)
{
    switch (type) {
    case CROP_GRASS:
    case CROP_RICE:
    case CROP_WHEAT:
    case CROP_SOYBEAN:
    case CROP_BUCKWHEAT:
        return true;
    default:
        return false;
    }
}

/* Pick up a chick, a chicken or the dog: the animal goes into the hands and, as an item, into
 * the first free toolbar slot. */
PlayerExecMode PlayerUser::pick_up_animal()
{
    ItemStack stack;
    s8 index;
    u8 slot;

    if (GameState::instance()->held_item.holds_item() || on_horseback()) {
        return PLAYER_EXEC_NONE;
    }

    index = toolbar_ctx.first_empty_slot();
    if (index < 0) {
        return PLAYER_EXEC_NONE;
    }
    stack.count = 1;
    switch (animal->type) {
    case ANIMAL_CHICK:
        stack.item_id = ITEM_CHICK;
        break;
    case ANIMAL_CHICKEN:
        stack.item_id = ITEM_CHICKEN;
        break;
    case ANIMAL_DOG:
        stack.item_id = ITEM_DOG;
        break;
    }
    held_stack_store(stack, 0);
    slot = index & 0xff;
    GameState::instance()->toolbar_slot_selected_set(slot);
    GameState::instance()->toolbar_slot_store(&stack, slot);
    toolbar_ctx.slot_install(&stack, index);
    toolbar_ctx.circle_sequences_set();
    toolbar_ctx.equipped_slot = index;
    return PLAYER_EXEC_ITEM_RAISE;
}

/* The stylus is let go on forage or an egg: take it into the hand when it is near and there is
 * room, else say that there is none. The first ForageManager::pickup only reads the item
 * (take_requested), the second takes it. */
PlayerExecMode PlayerUser::map_forage_pick_up()
{
    int forage_item;
    Egg *egg;
    int index;
    VecFx32 *vector;
    if (GameState::instance()->held_item.holds_item() || on_horseback() || action_busy()) {
        return PLAYER_EXEC_NONE;
    }
    index = ForageManager::instance()->index_at_touch(&g_touch_x, &g_touch_y);
    forage_item = ForageManager::instance()->item_id(index);
    egg = AnimalManager::instance()->touched_egg;
    if (egg == 0 && forage_item == -1) {
        return PLAYER_EXEC_NONE;
    }
    if (reach_check_off != 1) {
        if (egg != 0) {
            vector = egg->pos();
        } else {
            vector = ForageManager::instance()->position(index);
        }
        VecFx32 point = *pos();
        point.z -= PICKUP_CENTER_BACK;
        if (VEC_Distance(vector, &point) > PICKUP_REACH) {
            return PLAYER_EXEC_NONE;
        }
    }
    ItemStack stack;
    if (forage_item != -1) {
        stack.reset();
        ForageManager::instance()->take_requested = 0;
        ForageManager::instance()->pickup(index, &stack);
    } else {
        stack.reset();
        stack.item_id = ITEM_EGG;
        stack.count = 1;
        stack.quality = egg->record->quality;
        stack.size = egg->record->size;
        stack.freshness = egg->record->freshness;
    }
    if (stack.item_id != -1) {
        if (stack.room_in(CONTAINER_RUCKSACK, 1) > 0 || stack.room_in(CONTAINER_TOOLBAR, 1) > 0) {
            if (forage_item != -1) {
                ForageManager::instance()->take_requested = 1;
                ForageManager::instance()->pickup(index, &stack);
            } else {
                AnimalManager::instance()->touched_egg_pick_up(&stack);
            }
            held_stack_store(stack, 0);
            return PLAYER_EXEC_PICK_UP;
        }
        message_queue(MSG_FIELD_CANNOT_PICK_UP_FULL);
    }
    return PLAYER_EXEC_NONE;
}

/* The stylus is let go on an event target: its event runs. */
PlayerExecMode PlayerUser::interact_event_release_resolve()
{
    action_state = PLAYER_TAP_NONE;
    return PLAYER_EXEC_EVENT;
}

/* Pick a toolbar slot unless it is empty; `immediate` for the stylus. A press on the selected
 * slot starts to raise a tool that charges. */
PlayerExecMode PlayerUser::slot_press_handler(int slot, bool immediate)
{
    PlayerExecMode mode = PLAYER_EXEC_NONE;
    u8 idx = slot;

    if (!toolbar_ctx.slot_is_empty(idx)) {
        if (slot_press_uses_item(slot)) {
            if (is_charge_tool(GameState::instance()->toolbar_slot(idx))) {
                mode = PLAYER_EXEC_FRONT_ACTION;
            }
        }
        toolbar_ctx.pressed_slot = slot;
        action_state = immediate ? PLAYER_TAP_SLOT_TOUCH : PLAYER_TAP_SLOT_KEY;
        sound_play(SEQ_TOUCH, SOUND_VOICE_SE);
    }
    return mode;
}

/* What a picked slot does when the button or the stylus is let go on it: the selected one uses
 * its tool or eats its food, another one is equipped or taken into the hand; on a different slot
 * the two swap. */
PlayerExecMode PlayerUser::slot_release_resolve(int slot)
{
    PlayerExecMode mode = PLAYER_EXEC_NONE;
    bool holding;

    if (slot == toolbar_ctx.pressed_slot) {
        ItemStack stack = *GameState::instance()->toolbar_slot(slot & 0xff);
        if (stack.item_id != -1) {
            if (stack_uses_tool_equip(&stack)) {
                if (slot_press_uses_item(slot)) {
                    mode = is_charge_tool(&stack) ? PLAYER_EXEC_CHARGE_RELEASE
                                                  : PLAYER_EXEC_FRONT_ACTION;
                } else {
                    toolbar_ctx.equipped_slot = slot;
                    mode = PLAYER_EXEC_EQUIP;
                }
            } else if (!action_busy()) {
                holding = GameState::instance()->held_item.holds_item();
                if (holding) {
                    if (slot == GameState::instance()->toolbar_slot_selected()) {
                        if (stack_is_food(&stack)) {
                            mode = PLAYER_EXEC_EAT;
                        } else {
                            message_queue(MSG_FIELD_NOT_EDIBLE);
                        }
                    } else if (!stack_uses_tool_equip(&stack)) {
                        toolbar_ctx.equipped_slot = slot;
                        mode = PLAYER_EXEC_TAKE_OUT;
                    }
                } else {
                    toolbar_ctx.equipped_slot = slot;
                    mode = PLAYER_EXEC_TAKE_OUT;
                }
            }
        }
    } else {
        toolbar_ctx.swap_second_slot = slot;
        mode = PLAYER_EXEC_SLOT_SWAP;
    }
    return mode;
}

/* Do what the frame's input asked for, mostly by queueing commands of the action ring. */
void PlayerUser::exec_mode_run(PlayerExecMode mode)
{
    VecFx32 ahead;
    if (menu_icon->is_active())
        return;
    switch (mode) {
    case PLAYER_EXEC_EQUIP: {
        int sel;
        if (field_scene_ptr->is_running())
            return;
        if (menu_icon->is_active())
            return;
        if (is_carrying_animal(held_stack())) {
            action_ring_queue_command(ACTION_THROW, 0, 0, -1, 0, EVENT_NONE);
            pending_equip = PENDING_EQUIP_AFTER_THROW;
            return;
        }
        action_ring_queue_command(ACTION_CANCEL, 0, 0, -1, 0, EVENT_NONE);
        sel = GameState::instance()->toolbar_slot_selected();
        GameState::instance()->toolbar_slot_selected_set(toolbar_ctx.equipped_slot);
        if (!action_ring_queue_command(ACTION_EQUIP, 0, 0, -1, 0, EVENT_NONE)) {
            GameState::instance()->toolbar_slot_selected_set(sel);
        } else {
            GameState *game_state;
            equip_display_pending = true;
            game_state = GameState::instance();
            if (game_state->toolbar_slot(game_state->toolbar_slot_selected())->item_id ==
                ITEM_PEDOMETER) {
                field_scene_ptr->text_box->slot_set_int_font(
                    0, GameState::instance()->pedometer_steps);
                action_ring_queue_command(ACTION_MESSAGE, 0, 0, MSG_BANK_ITEMS, ITEM_PEDOMETER,
                                          EVENT_NONE);
            } else {
                game_state = GameState::instance();
                if (game_state->toolbar_slot(game_state->toolbar_slot_selected())->item_id ==
                    ITEM_TELEPORT_STONE) {
                    if (field_scene_ptr->field_mode != FIELD_MODE_NONE)
                        action_ring_queue_command(ACTION_MESSAGE, 0, 0, MSG_BANK_FIELD,
                                                  MSG_FIELD_CANNOT_MOVE_NOW, EVENT_NONE);
                    else
                        action_ring_queue_command(ACTION_EVENT, 0, 0, -1, 0, EVENT_TELEPORT_STONE);
                }
            }
        }
        toolbar_ctx.circle_sequences_set();
        return;
    }
    case PLAYER_EXEC_FRONT_ACTION: {
        if (field_scene_ptr->is_running())
            return;
        if (menu_icon->is_active())
            return;
        action_ring_queue_command(ACTION_CANCEL, 0, 0, -1, 0, EVENT_NONE);
        front_action_start(toolbar_stack_selected());
        return;
    }
    case PLAYER_EXEC_CHARGE_RELEASE:
        action_ring_queue_command(ACTION_CHARGE_RELEASE, 0, 0, -1, 0, EVENT_NONE);
        return;
    case PLAYER_EXEC_CANCEL:
        action_state = PLAYER_TAP_NONE;
        action_ring_queue_command(ACTION_CANCEL, 0, 0, -1, 0, EVENT_NONE);
        return;
    case PLAYER_EXEC_GO_TO_BED:
        input_enabled = 0;
        action_ring_queue_command(ACTION_GO_TO_BED, 0, 0, -1, 0, EVENT_NONE);
        return;
    case PLAYER_EXEC_SLOT_SWAP:
        action_ring_queue_command(ACTION_CANCEL, 0, 0, -1, 0, EVENT_NONE);
        toolbar_ctx.slots_swap(toolbar_ctx.swap_second_slot, toolbar_ctx.pressed_slot);
        toolbar_ctx.circle_sequences_set();
        sound_play(SEQ_RAISE, SOUND_VOICE_SE);
        return;
    case PLAYER_EXEC_TAKE_OUT: {
        if (is_carrying_animal(held_stack())) {
            /* BUG: update() takes the new item out as soon as the farmer is free, and the farmer is
             * free while the throw still waits (the wait of a cancelled pick-up, action_cancel). It
             * then comes here again with the new slot selected, and the throw empties that one: its
             * item is lost, the animal walks off, and the animal's own slot keeps it as an item. The
             * take-out that is still to come finds the emptied slot and freezes the game, unless the
             * menu is opened during the wait. */
            action_ring_queue_command(ACTION_THROW, 0, 0, -1, 0, EVENT_NONE);
            pending_take_out = 1;
            return;
        }
        {
            if (GameState::instance()->held_item.holds_item()) {
                action_ring_queue_command(ACTION_PUT_BACK, 0, 0, -1, 0, EVENT_NONE);
                GameState::instance()->toolbar_slot_selected();
                GameState::instance()->toolbar_slot_selected_set(toolbar_ctx.equipped_slot);
                held_stack_store(toolbar_stack_held(), 1);
            } else {
                int sel;
                action_ring_queue_command(ACTION_CANCEL, 0, 0, -1, 0, EVENT_NONE);
                sel = GameState::instance()->toolbar_slot_selected();
                GameState::instance()->toolbar_slot_selected_set(toolbar_ctx.equipped_slot);
                held_stack_store(toolbar_stack_held(), 0);
                if (!action_ring_queue_command(ACTION_TAKE_OUT, 0, 0, -1, 0, EVENT_NONE))
                    GameState::instance()->toolbar_slot_selected_set(sel);
            }
        }
        toolbar_ctx.circle_sequences_set();
        return;
    }
    case PLAYER_EXEC_THROW: {
        int idx;
        Ground *ground;
        VecFx32 *cell_position;
        if (held_stack()->item_id == -1)
            return;
        if (is_carrying_animal(held_stack())) {
            VEC_MultAdd(FX32_CONST(4), &facing, pos(), &ahead);
            if (is_point_blocked(pos(), &ahead))
                return;
        } else {
            if (held_stack()->item_id == ITEM_STONE ||
                held_stack()->item_id == ITEM_MATERIAL_STONE ||
                held_stack()->item_id == ITEM_BRANCH || held_stack()->item_id == ITEM_LUMBER ||
                held_stack()->item_id == ITEM_GOLD_LUMBER) {
                /* These lie down as objects: only on a cell with nothing on it, no animal and not
                 * the player. The cell is blocked at once, while the throw is still in the air. */
                ground = field_scene_ptr->ground;
                if (ground != 0) {
                    idx = ground->find_at_touch(&g_touch_x, &g_touch_y);
                    if (AnimalManager::instance()->has_animal_on_cell(idx))
                        return;
                    ground = field_scene_ptr->ground;
                    cell_position = ground->cell_position(idx);
                    if (cell_position != 0) {
                        if (ground->point_in_area(cell_position)) {
                            ground = field_scene_ptr->ground;
                            if (ground->cell_type(idx) != -1)
                                return;
                            if (idx == ground->index_at_point(pos()))
                                return;
                        }
                        ground = field_scene_ptr->ground;
                        if (idx < ground->cell_count && ground->map != MAP_RICE_FIELD_AREA &&
                            !ground->area_is_mine()) {
                            GroundCell *ground_cells = ground->cells;
                            ground_cells[idx].attr =
                                (signed char)(ground_cells[idx].attr | FIELD_ATTR_OBSTACLE);
                        }
                    }
                }
            }
        }
        action_ring_queue_command(ACTION_THROW, 0, 0, -1, 0, EVENT_NONE);
        if (toolbar_stack_selected().count > 1)
            action_ring_queue_command(ACTION_TAKE_OUT, 0, 0, -1, 0, EVENT_NONE);
        return;
    }
    case PLAYER_EXEC_PUT_IN:
        if (rucksack_has_free_slot()) {
            GameState::instance()->toolbar_slot_selected();
            GameState::instance()->toolbar_slot_selected_set(TOOLBAR_SLOT_NONE);
            GameState::instance()->toolbar_slot_clear(toolbar_ctx.equipped_slot);
            toolbar_ctx.slot_teardown(toolbar_ctx.equipped_slot);
            toolbar_ctx.circle_sequences_set();
            action_ring_queue_command(ACTION_PUT_IN, 0, 0, -1, 0, EVENT_NONE);
        } else {
            message_queue(MSG_FIELD_NO_ROOM_IN_RUCKSACK);
        }
        return;
    case PLAYER_EXEC_PICK_UP:
        action_ring_queue_command(ACTION_CANCEL, 0, 0, -1, 0, EVENT_NONE);
        action_ring_queue_command(ACTION_ITEM_RAISE, 0, 0, -1, 0, EVENT_NONE);
        action_ring_queue_command(ACTION_IDLE, 0, 0, -1, 0, EVENT_NONE);
        action_ring_queue_command(ACTION_WAIT, PICKUP_SHOW_FRAMES, 0, -1, 0, EVENT_NONE);
        action_ring_queue_command(ACTION_PUT_IN, 0, 0, -1, 0, EVENT_NONE);
        return;
    case PLAYER_EXEC_EAT: {
        action_ring_queue_command(ACTION_EAT, 0, 0, -1, 0, EVENT_NONE);
        if (toolbar_stack_selected().count > 1)
            action_ring_queue_command(ACTION_TAKE_OUT, 0, 0, -1, 0, EVENT_NONE);
        return;
    }
    case PLAYER_EXEC_EVENT:
        if (action_busy())
            return;
        field_scene_ptr->start_event(pending_interact_event_id, -1, 0, 0, 0, 0, 0, 0);
        return;
    case PLAYER_EXEC_THROW_AT_TARGET:
        if (held_stack()->item_class() != ITEM_CLASS_ANIMAL) {
            toss_empties_stack = 1;
            action_ring_queue_command(ACTION_THROW, 0, 0, -1, 0, EVENT_NONE);
        } else {
            message_queue(MSG_FIELD_CANNOT_MOVE_HERE);
        }
        return;
    case PLAYER_EXEC_HORSE_MOUNT:
        action_ring_queue_command(ACTION_HORSE_MOUNT, 0, 0, -1, 0, EVENT_NONE);
        return;
    case PLAYER_EXEC_HORSE_DISMOUNT:
        action_ring_queue_command(ACTION_HORSE_DISMOUNT, 0, 0, -1, 0, EVENT_NONE);
        return;
    case PLAYER_EXEC_ITEM_RAISE:
        action_ring_queue_command(ACTION_ITEM_RAISE, 0, 0, -1, 0, EVENT_NONE);
        return;
    }
}

/* Use the selected toolbar item in front of the player. An empty Watering Can does nothing,
 * except to be filled or with five Orange Wonderfuls. */
void PlayerUser::front_action_start(const ItemStack &stack)
{
    short id = stack.item_id;

    switch (id) {
    case ITEM_SICKLE:
        action_ring_queue_command(ACTION_SICKLE_RAISE, 0, 0, -1, 0, EVENT_NONE);
        break;
    case ITEM_HOE:
        action_ring_queue_command(ACTION_HOE_RAISE, 0, 0, -1, 0, EVENT_NONE);
        break;
    case ITEM_AXE:
        action_ring_queue_command(ACTION_AXE_RAISE, 0, 0, -1, 0, EVENT_NONE);
        break;
    case ITEM_HAMMER:
        action_ring_queue_command(ACTION_HAMMER_RAISE, 0, 0, -1, 0, EVENT_NONE);
        break;
    case ITEM_WATERING_CAN:
        if (is_water_ahead()) {
            action_ring_queue_command(ACTION_WATERING_CAN_REFILL, 0, 0, -1, 0, EVENT_NONE);
            break;
        }
        if (toolbar_stack_selected().water == 0) {
            if (toolbar_stack_selected().orange != CAN_ORANGE_NO_DRAIN) {
                break;
            }
        }
        action_ring_queue_command(ACTION_WATERING_CAN_RAISE, 0, 0, -1, 0, EVENT_NONE);
        break;
    case ITEM_BRUSH:
        action_ring_queue_command(ACTION_BRUSH_RAISE, 0, 0, -1, 0, EVENT_NONE);
        break;
    case ITEM_MILKER:
        action_ring_queue_command(ACTION_MILKER_RAISE, 0, 0, -1, 0, EVENT_NONE);
        break;
    case ITEM_CLIPPER:
        action_ring_queue_command(ACTION_CLIPPER_RAISE, 0, 0, -1, 0, EVENT_NONE);
        break;
    case ITEM_BELL:
        action_ring_queue_command(ACTION_BELL_USE, 0, 0, -1, 0, EVENT_NONE);
        break;
    case ITEM_ANIMAL_MEDICINE:
        medicine_use();
        break;
    case ITEM_COW_MIRACLE_POTION:
    case ITEM_SHEEP_MIRACLE_POTION:
        miracle_potion_use();
        break;
    case ITEM_FISHING_ROD:
        if (!action_busy()) {
            field_scene_ptr->start_event(EVENT_FISHING, 0, 0, 0, 0, 0, 0, 0);
        }
        break;
    case ITEM_TURNIP_SEEDS:
    case ITEM_POTATO_SEEDS:
    case ITEM_CUCUMBER_SEEDS:
    case ITEM_STRAWBERRY_SEEDS:
    case ITEM_CABBAGE_SEEDS:
    case ITEM_TOMATO_SEEDS:
    case ITEM_CORN_SEEDS:
    case ITEM_ONION_SEEDS:
    case ITEM_PUMPKIN_SEEDS:
    case ITEM_PINEAPPLE_SEEDS:
    case ITEM_EGGPLANT_SEEDS:
    case ITEM_CARROT_SEEDS:
    case ITEM_YAM_SEEDS:
    case ITEM_SPINACH_SEEDS:
    case ITEM_BELL_PEPPER_SEEDS:
    case ITEM_PEACH_SEEDS:
    case ITEM_BANANA_SEEDS:
    case ITEM_ORANGE_SEEDS:
    case ITEM_APPLE_SEEDS:
    case ITEM_GRAPE_SEEDS:
    case ITEM_SHIITAKE_SEEDS:
    case ITEM_TOADSTOOL_SEEDS:
    case ITEM_MATSUTAKE_SEEDS:
    case ITEM_GRASS_SEEDS:
    case ITEM_RICE_SEEDS:
    case ITEM_WHEAT_SEEDS:
    case ITEM_SOYBEAN_SEEDS:
    case ITEM_BUCKWHEAT_SEEDS:
        action_ring_queue_command(ACTION_SEEDS_USE, 0, 0, -1, 0, EVENT_NONE);
        break;
    default:
        break;
    }
}

/* Whether a press on a slot uses its item instead of equipping it: only the selected slot, not
 * while an equipped item is still to be shown, and never the Teleport Stone or the Pedometer,
 * which speak when equipped. */
bool PlayerUser::slot_press_uses_item(int slot)
{
    if (equip_display_pending) {
        return false;
    }
    if (GameState::instance()->toolbar_slot_selected() <= slot) {
        ItemStack copy = toolbar_stack_selected();
        if (copy.item_id == ITEM_TELEPORT_STONE || copy.item_id == ITEM_PEDOMETER) {
            return false;
        }
    }
    return slot == GameState::instance()->toolbar_slot_selected();
}

bool PlayerUser::stack_is_food(ItemStack *stack)
{
    return stack->item_class() == ITEM_CLASS_FOOD;
}

/* Whether holding the button charges the item: the tools for the ground and the animals, but not
 * a Watering Can that would be filled. */
bool PlayerUser::is_charge_tool(ItemStack *stack)
{
    switch (stack->item_id) {
    case ITEM_SICKLE:
    case ITEM_HOE:
    case ITEM_AXE:
    case ITEM_HAMMER:
    case ITEM_BRUSH:
    case ITEM_MILKER:
    case ITEM_CLIPPER:
        return true;
    case ITEM_WATERING_CAN:
        return !is_water_ahead();
    }
    return false;
}

/* Whether the touch started an animal's talk or minigame; not on horseback or with an empty
 * gauge. */
bool PlayerUser::animal_touch_poll()
{
    if (action_busy() || animal_in_flight != 0 || on_horseback()) {
        return false;
    }
    if (GameState::instance()->stamina <= 0 || GameState::instance()->fullness <= 0) {
        return false;
    }
    return animal_pick_poll() == true;
}

/* Whether a touch can mount the horse: the hands are empty and the animal in front is the horse. */
bool PlayerUser::can_mount_horse()
{
    int holding = GameState::instance()->held_item.holds_item();
    AnimalActorBase *held_animal;

    if (holding || on_horseback()) {
        return false;
    }
    held_animal = animal;
    if (held_animal != 0) {
        return held_animal->type == ANIMAL_HORSE;
    }
    return false;
}

static inline bool is_chick_or_chicken(int type)
{
    bool active = true;
    if (type != ANIMAL_CHICK && type != ANIMAL_CHICKEN) {
        active = false;
    }
    return active;
}

/* Whether a touch can pick up the animal in front: a chick, a chicken or the dog, with empty
 * hands and a free toolbar slot. */
#pragma push
#pragma optimization_level 3
bool PlayerUser::can_pick_up_animal()
{
    AnimalActorBase *object;
    int state;

    if (action_busy() || animal_in_flight != 0 ||
        (state = GameState::instance()->held_item.holds_item()) != 0 || on_horseback() ||
        toolbar_ctx.first_empty_slot() < 0) {
        return false;
    }
    object = animal;
    if (object != 0) {
        bool result;
        state = object->type;
        result = true;
        if (!is_chick_or_chicken(state)) {
            if (state != ANIMAL_DOG) {
                result = false;
            }
        }
        return result;
    }
    return false;
}
#pragma pop

/* Whether the stylus is on the carried animal. */
bool PlayerUser::carried_animal_touched()
{
    AnimalActorBase *record;
    if (action_busy() || !is_carrying_animal(held_stack()) || animal_in_flight != 0) {
        return false;
    }
    record = animal;
    return record->touched();
}

/* Whether the stylus was let go on the carried animal. */
bool PlayerUser::carried_animal_touch_release_test()
{
    AnimalActorBase *object;

    if (action_busy() || !is_carrying_animal(held_stack()) || animal_in_flight != 0) {
        return false;
    }
    object = animal;
    return object->touch_release_test();
}

/* Whether the stylus is on the held item. */
bool PlayerUser::held_item_touched()
{
    ObjectPool *pool;
    ObjectNode *node;
    if (!GameState::instance()->held_item.holds_item()) {
        return false;
    }
    pool = g_object_manager.pool[POOL_ITEM];
    for (node = pool->live_head->next; node != pool->live_head; node = node->next) {
        if (static_cast<Item *>(node)->touched() && node == held_item_object) {
            return true;
        }
    }
    return false;
}

/* Whether there is a ground item to pick up under the stylus, near enough and not for the
 * Sickle; the hands must be empty. Keeps its cell and the item. */
bool PlayerUser::touched_ground_item_find()
{
    int index;
    int crop_type;

    Ground *ground;
    int holding = GameState::instance()->held_item.holds_item();
    if (holding || on_horseback() || action_busy()) {
        return false;
    }
    ground = field_scene_ptr->ground;
    if (ground == 0) {
        return false;
    }
    index = ground->find_at_touch(&g_touch_x, &g_touch_y);
    pending_cell_index = index;
    if (index < 0) {
        return false;
    }
    crop_type = field_scene_ptr->ground->cell_type(index);
    if (is_grass_or_grain(crop_type)) {
        return false;
    }
    field_scene_ptr->ground->picked_index = pending_cell_index;
    if (reach_check_off != 1) {
        VecFx32 item = *field_scene_ptr->ground->position_at_index(pending_cell_index);
        VecFx32 here = *pos();
        here.z -= PICKUP_CENTER_BACK;
        if (VEC_Distance(&item, &here) > PICKUP_REACH) {
            return false;
        }
    }
    pickup_request.reset();
    /* With take_requested false item_take only fills pickup_request; the cell keeps its item until
     * ground_item_pick_up takes it on the release. */
    field_scene_ptr->ground->take_requested = false;
    field_scene_ptr->ground->item_take(pending_cell_index, &pickup_request);
    return pickup_request.item_id != -1;
}

/* Whether forage or an egg lies under the stylus, near enough to pick up. */
inline bool PlayerUser::touched_forage_in_reach()
{
    int index;
    VecFx32 *vector;
    Egg *egg;

    index = ForageManager::instance()->index_at_touch(&g_touch_x, &g_touch_y);
    AnimalManager::instance()->touched_egg_find();
    egg = AnimalManager::instance()->touched_egg;
    if (egg == 0) {
        if (index < 0) {
            return false;
        }
        if (ForageManager::instance()->item_id(index) == -1) {
            return false;
        }
    }
    if ((char)reach_check_off != 1) {
        if (egg != 0) {
            vector = egg->pos();
        } else {
            vector = ForageManager::instance()->position(index);
        }
        VecFx32 point = *pos();
        point.z -= PICKUP_CENTER_BACK;
        if (vector == 0 || VEC_Distance(vector, &point) > PICKUP_REACH) {
            return false;
        }
    }
    return true;
}

bool PlayerUser::touched_forage_find()
{
    if (GameState::instance()->held_item.holds_item() || on_horseback() || action_busy()) {
        return false;
    }
    return touched_forage_in_reach();
}

/* Whether something with an event is under the stylus; keeps the event. */
bool PlayerUser::interact_event_find()
{
    EventId id;

    if (field_scene_ptr->map3d == 0 || brightness_fade_active(1) || on_horseback()) {
        return false;
    }
    id = field_scene_ptr->map3d->target_under_screen_point(&g_touch_x, &g_touch_y,
                                                           INTERACT_TOUCH_RADIUS, 0);
    pending_interact_event_id = id;
    if ((id >= EVENT_ANIMAL_BARN_INFO && id <= EVENT_INCUBATOR_4) ||
        (id >= EVENT_SUN_SPOT && id <= EVENT_STABLE_INFO) ||
        (unsigned int)(id - EVENT_LARGE_ROCK_RANCH) <=
            EVENT_LARGE_ROCK_TOWN - EVENT_LARGE_ROCK_RANCH) {
        return true;
    }
    return false;
}

/* Whether the stylus is on something that takes a whole stack: the bins, the makers, the
 * dispensers and the supply shed. */
bool PlayerUser::is_throw_target_touched()
{
    Map3d *map3d = field_scene_ptr->map3d;
    if (map3d == 0) {
        return false;
    }

    EventId id = map3d->target_under_screen_point(&g_touch_x, &g_touch_y, THROW_TOUCH_RADIUS, 0);
    switch (id) {
    case EVENT_SHIPPING_BIN:
    case EVENT_TRASH_CAN_HOUSE:
    case EVENT_CHEESE_MAKER:
    case EVENT_YARN_MAKER:
    case EVENT_MAYONNAISE_MAKER:
    case EVENT_YOGURT_MAKER:
    case EVENT_BUTTER_MAKER:
    case EVENT_SEED_MAKER:
    case EVENT_THRESHER:
    case EVENT_FLOUR_MILL:
    case EVENT_TRASH_CAN_OUTDOORS:
    case EVENT_PET_FOOD_DISPENSER:
    case EVENT_FODDER_DISPENSER:
    case EVENT_BIRD_FEED_DISPENSER:
    case EVENT_SUPPLY_SHED:
        return true;
    }
    return false;
}

/* Whether there is water right in front of the player to fill the Watering Can from. */
bool PlayerUser::is_water_ahead()
{
    VecFx32 point;
    VecFx32 *pos;

    if (field_scene_ptr->map3d == 0) {
        return false;
    }
    VEC_Normalize(&facing, &point);
    pos = this->pos();
    VEC_MultAdd(FX32_CONST(5), &point, pos, &point);
    return field_scene_ptr->map3d->is_water_at(&point);
}

void PlayerUser::input_enable()
{
    input_enabled = 1;
    action_state = PLAYER_TAP_NONE;
    idle_frames = 0;
}

/* Turn the player to the stylus once a touch on open ground has lasted two ticks, or at once
 * with a charging tool or an item in the hand. From TAP_MOVE_TICKS on, or with L or R held, the
 * player walks. */
void PlayerUser::touch_facing_update()
{
    int x;
    int y;
    int state;

    x = g_touch_x - SCREEN_CENTER_X;
    y = g_touch_y - SCREEN_CENTER_Y;

    if (touch_ticks > 1 ||
        (toolbar_ctx.slot_hit_test() < 0 && is_tool_charging() &&
         (g_touch_flags & TOUCH_DOWN) != 0) ||
        (toolbar_ctx.slot_hit_test() < 0 &&
         (state = GameState::instance()->held_item.holds_item()) != 0 &&
         (g_touch_flags & TOUCH_DOWN) != 0)) {
        face_angle(FX_Atan2Idx(x, y));
    }
    /* With L or R held this runs without the stylus, towards the last point it touched. */
    if (touch_ticks < TAP_MOVE_TICKS && !force_touch_move) {
        return;
    }
    {
        VecFx32 point = {0, 0, 0};
        point.x = x;
        point.y = y;
        move_gait_set(VEC_Mag(&point));
    }
}

void PlayerUser::face_touch_point()
{
    if (anim == PLAYER_ANIM_IDLE_LONG) {
        action_ring_queue_command(ACTION_CANCEL, 0, 0, -1, 0, EVENT_NONE);
    }
    face_angle(FX_Atan2Idx(g_touch_x - SCREEN_CENTER_X, g_touch_y - SCREEN_CENTER_Y));
}

/* The menu bar's touched row: the diary, the rucksack, the assets book, or the bar's move to the
 * other side of the screen. */
void PlayerUser::menu_row_dispatch()
{
    switch (menu_icon->touched_row()) {
    case PLAYER_MENU_ROW_DIARY:
        SceneRequest::begin(SCENE_DIARY, 1);
        break;
    case PLAYER_MENU_ROW_RUCKSACK:
        if (field_scene_ptr->field_mode != FIELD_MODE_NONE) {
            SceneRequest::commit();
        }
        SceneRequest::begin(SCENE_RUCK, 1);
        break;
    case PLAYER_MENU_ROW_ASSETS:
        if (field_scene_ptr->field_mode != FIELD_MODE_NONE) {
            SceneRequest::commit();
        }
        SceneRequest::begin(SCENE_SHISAN_MAIN, 1);
        break;
    case PLAYER_MENU_ROW_SIDE:
        menu_icon->state = PLAYER_MENU_FLIP_OUT;
        break;
    }
}

/* Close the menu bar; the screens it opens call this when they close. */
void PlayerUser::menu_close_and_unlock()
{
    menu_icon->close();
    GameState::instance()->menu_lock = 0;
}

/* Apply the accessories again, after the toolbar or the rucksack has changed: those in the toolbar,
 * and the Pedometer in either. */
void PlayerUser::accessory_effects_recompute()
{
    pedometer_carried_update();
    godhand_reach_check_apply();
    h_goddess_earrings_regen_apply();
    kappa_earrings_regen_apply();
    witch_p_earrings_regen_apply();
    h_goddess_pendant_stamina_max_apply();
    kappa_pendant_fullness_max_apply();
    witch_princess_pendant_max_apply();
    turbo_shoes_speed_apply();
    friendship_pendant_points_scale_apply();
    time_ring_time_scale_apply();
}

/* The player looks around after standing still for a while with empty hands. */
void PlayerUser::idle_timer_update()
{
    if (action_busy()) {
        return;
    }
    if (is_tool_charging()) {
        return;
    }
    if (GameState::instance()->held_item.holds_item()) {
        return;
    }
    if (on_horseback()) {
        return;
    }
    if (idle_frames++ < LONG_IDLE_FRAMES) {
        return;
    }
    action_ring_queue_command(ACTION_IDLE_LONG, 0, 0, -1, 0, EVENT_NONE);
    idle_frames = 0;
}

/* Whether an item is equipped and used from the toolbar (tools, medicines, seeds, accessories)
 * rather than carried in the hand. */
bool PlayerUser::stack_uses_tool_equip(ItemStack *stack)
{
    int id = stack->item_id;

    return id < ITEM_TURNIP || (id >= ITEM_PEDOMETER && id < ITEM_RUCKSACK_MALE);
}

ItemStack PlayerUser::toolbar_stack_selected()
{
    u8 slot = GameState::instance()->toolbar_slot_selected();
    ItemStack *stack = GameState::instance()->toolbar_slot(slot);

    return *stack;
}

/* The same as toolbar_stack_selected. */
ItemStack PlayerUser::toolbar_stack_held()
{
    u8 slot = GameState::instance()->toolbar_slot_selected();
    ItemStack *stack = GameState::instance()->toolbar_slot(slot);

    return *stack;
}

/* Show a message of MSG_BANK_FIELD. */
void PlayerUser::message_queue(FieldMessageId message)
{
    field_scene_ptr->start_event(EVENT_FIELD_MESSAGE, MSG_BANK_FIELD, message, 0, 0, 0, 0, 0);
}

/* SCRIPT_CMD_FISH_ROLL_CATCH: the fish on the line. */
void PlayerUser::fishing_line_set(const FishingLine *record)
{
    fishing_line = *record;
}

/* The scripts' walks along x or z; `pace` 0 shows the walk, else the run. Both move one unit a
 * frame: script_walk_start's face_angle replaces the shorter steps set for them, unless the player
 * is in the middle of an action. */
void PlayerUser::bound_walk_to_x(int x, int pace, bool unused)
{
    VecFx32 *target = pos();
    script_walk_start(x, target->z, pace, unused);
}

void PlayerUser::bound_walk_to_z(int z, int pace, bool unused)
{
    VecFx32 *target = pos();
    script_walk_start(target->x, z, pace, unused);
}

/* Start a walk to a point along one axis: x when it differs, else z. script_walk_step moves the
 * player each frame. `unused` is read only by the inhabitants' version. */
bool PlayerUser::script_walk_start(int x, int z, int pace, int unused)
{
    float step_length;
    PlayerActionRingEntry record;

    bound_x = x;
    bound_y = 0;
    bound_z = z;
    if (pace == 0) {
        step_length = 0.25f;
    } else {
        step_length = 0.5f;
    }
    /* face_angle below sets facing again, to length 1, unless the player is in the middle of an
     * action: then the short vectors stay, and those along z point the wrong way. */
    if (bound_x < pos()->x) {
        facing.x = FX_F32_TO_FX32(-step_length);
        facing.y = 0;
        facing.z = 0;
        face_angle(ANGLE_270);
        bound_direction = DIRECTION_LEFT;
    } else if (bound_x > pos()->x) {
        facing.x = FX_F32_TO_FX32(step_length);
        facing.y = 0;
        facing.z = 0;
        face_angle(ANGLE_90);
        bound_direction = DIRECTION_RIGHT;
    } else if (bound_z < pos()->z) {
        facing.x = 0;
        facing.y = 0;
        facing.z = FX_F32_TO_FX32(step_length);
        face_angle(ANGLE_180);
        bound_direction = DIRECTION_UP;
    } else if (bound_z > pos()->z) {
        facing.x = 0;
        facing.y = 0;
        facing.z = FX_F32_TO_FX32(-step_length);
        face_angle(0);
        bound_direction = DIRECTION_DOWN;
    }
    if (pace == 0) {
        action_ring_entry_init(&record, ACTION_WALK);
    } else {
        action_ring_entry_init(&record, ACTION_RUN);
    }
    action_ring_command_execute(&record);
    bound_walking = 1;
    return true;
}

/* One step of the scripted walk; whether it has arrived. */
bool PlayerUser::script_walk_step()
{
    VecFx32 next_pos;
    bool arrived = false;

    VEC_Add(pos(), &facing, &next_pos);
    switch (bound_direction) {
    case DIRECTION_DOWN:
        if (bound_z <= next_pos.z) {
            next_pos.z = bound_z;
            arrived = true;
        }
        break;
    case DIRECTION_RIGHT:
        if (bound_x <= next_pos.x) {
            next_pos.x = bound_x;
            arrived = true;
        }
        break;
    case DIRECTION_UP:
        if (bound_z >= next_pos.z) {
            next_pos.z = bound_z;
            arrived = true;
        }
        break;
    case DIRECTION_LEFT:
        if (bound_x >= next_pos.x) {
            next_pos.x = bound_x;
            arrived = true;
        }
        break;
    }
    set_pos(&next_pos);
    if (arrived) {
        action_ring_queue_command(ACTION_IDLE, 0, 0, -1, 0, EVENT_NONE);
        bound_walking = 0;
    }
    return arrived;
}

/* The throw hint, the icon over a target that the item can be thrown into: hidden until
 * throw_hint_update shows it. */
void PlayerUser::throw_hint_create()
{
    throw_hint = EffectManager::instance()->spawn(EFFECT_MENTALICON, 0, 0, 0, 2, 1, 0, 0);
    throw_hint->get_cell()->draw_flags_set(CELL_HIDDEN);
    throw_hint->set_owned(1);
}

void PlayerUser::throw_hint_retire()
{
    Effect *effect = throw_hint;

    if (effect != 0) {
        effect->release = 1;
    }
}

/* Show the throw hint while an item is dragged over something that takes it. */
void PlayerUser::throw_hint_update()
{
    VecFx32 point;
    int slot;

    if (action_state == PLAYER_TAP_HELD_ITEM ||
        action_state == PLAYER_TAP_SLOT_TOUCH &&
            (slot = toolbar_ctx.pressed_slot,
             slot == GameState::instance()->toolbar_slot_selected())) {
        if (throw_hint_point_get(&point)) {
            throw_hint->set_cell_position(&point);
            throw_hint->get_cell()->draw_flags_clear(CELL_HIDDEN);
            return;
        }
    }
    throw_hint->get_cell()->draw_flags_set(CELL_HIDDEN);
}

/* Whether something under the stylus takes the held item; `hit_pos` gets the point for the hint. */
bool PlayerUser::throw_hint_point_get(VecFx32 *hit_pos)
{
    EventId id;

    if (field_scene_ptr->map3d == 0) {
        return false;
    }
    if (brightness_fade_active(1)) {
        return false;
    }
    if (on_horseback()) {
        return false;
    }
    if (held_item_touched()) {
        return false;
    }
    {
        if (!GameState::instance()->held_item.holds_item()) {
            return false;
        }
    }
    if (is_carrying_animal(held_stack())) {
        return false;
    }
    id = field_scene_ptr->map3d->target_under_screen_point(&g_touch_x, &g_touch_y,
                                                           THROW_TOUCH_RADIUS, hit_pos);
    switch (id) {
    case EVENT_SHIPPING_BIN:
    case EVENT_TRASH_CAN_HOUSE:
    case EVENT_CHEESE_MAKER:
    case EVENT_YARN_MAKER:
    case EVENT_MAYONNAISE_MAKER:
    case EVENT_YOGURT_MAKER:
    case EVENT_BUTTER_MAKER:
    case EVENT_SEED_MAKER:
    case EVENT_THRESHER:
    case EVENT_FLOUR_MILL:
    case EVENT_TRASH_CAN_OUTDOORS:
    case EVENT_PET_FOOD_DISPENSER:
    case EVENT_PET_FEEDER_1:
    case EVENT_PET_FEEDER_2:
    case EVENT_FODDER_DISPENSER:
    case EVENT_FODDER_FEEDER_1:
    case EVENT_FODDER_FEEDER_2:
    case EVENT_FODDER_FEEDER_3:
    case EVENT_FODDER_FEEDER_4:
    case EVENT_FODDER_FEEDER_5:
    case EVENT_FODDER_FEEDER_6:
    case EVENT_FODDER_FEEDER_7:
    case EVENT_FODDER_FEEDER_8:
    case EVENT_FODDER_FEEDER_9:
    case EVENT_FODDER_FEEDER_10:
    case EVENT_FODDER_FEEDER_11:
    case EVENT_FODDER_FEEDER_12:
    case EVENT_BIRTHING_PEN_1:
    case EVENT_BIRTHING_PEN_2:
    case EVENT_BIRTHING_PEN_3:
    case EVENT_BIRTHING_PEN_4:
    case EVENT_BIRD_FEED_DISPENSER:
    case EVENT_BIRD_FEEDER_1:
    case EVENT_BIRD_FEEDER_2:
    case EVENT_BIRD_FEEDER_3:
    case EVENT_BIRD_FEEDER_4:
    case EVENT_BIRD_FEEDER_5:
    case EVENT_BIRD_FEEDER_6:
    case EVENT_BIRD_FEEDER_7:
    case EVENT_BIRD_FEEDER_8:
    case EVENT_BIRD_FEEDER_9:
    case EVENT_BIRD_FEEDER_10:
    case EVENT_BIRD_FEEDER_11:
    case EVENT_BIRD_FEEDER_12:
    case EVENT_INCUBATOR_1:
    case EVENT_INCUBATOR_2:
    case EVENT_INCUBATOR_3:
    case EVENT_INCUBATOR_4:
    case EVENT_SUN_SPOT:
    case EVENT_SUPPLY_SHED:
        hit_pos->y = FX32_CONST(8);
        break;
    default:
        return false;
    }
    return true;
}
