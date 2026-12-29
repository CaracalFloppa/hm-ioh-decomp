/* player_base.cpp: the player in the field: the queue of actions and what each does, the walk
 * over the ground and the hop, the ride, the held item, the tools' marks and Stamina, sleep and
 * the day's payout, the two gauges, sounds and footsteps, and what the accessories change. */
#include "game/player/player_base.hpp"

#include <nitro/fx/fx_trig.h>
#include <nitro/fx/fx_vec.h>
#include <nitro/fx/fx_cp.h>
#include <string.h>

#include "common/event_ids.hpp"
#include "common/facing.hpp"
#include "common/fx.hpp"
#include "common/game_stat_ids.hpp"
#include "common/item_ids.hpp"
#include "common/message_ids.hpp"
#include "common/object_manager.hpp"
#include "common/sound_labels.hpp"

#include "game/animals/animal_actor.hpp"
#include "game/animals/animal_behavior.hpp"
#include "game/animals/animal_manager.hpp"
#include "game/animals/animal_record.hpp"
#include "game/calendar/game_clock.hpp"
#include "game/calendar/weather.hpp"
#include "game/field/crop_data.hpp"
#include "game/field/forage_manager.hpp"
#include "game/field/Game.hpp"
#include "game/field/ground.hpp"
#include "game/field/map3d.hpp"
#include "game/field/tool_range_grid.hpp"
#include "game/game_state/game_state.hpp"
#include "game/game_state/records_object.hpp"
#include "game/items/Item.hpp"
#include "game/items/item_containers.hpp"
#include "game/items/ItemDataBase.hpp"
#include "game/mines/mine_tables.hpp"
#include "game/player/player.hpp"
#include "game/player/player_collapse_handle.hpp"

#include "system/input/input.hpp"
#include "system/render/Effect.hpp"
#include "system/render/effect_manager.hpp"
#include "system/sound/sound.hpp"
#include "system/sprite/cell.hpp"

/* This include comes after the others: the includes' order decides how the constants lie in
 * memory. */
#include "common/region_box.hpp"

// --------------------
// DATA
// --------------------

/* What the hop (ACTION_JUMP) adds to the height of what the player holds, by the frames left in
 * jump_timer: the held item's, then the carried animal's. The animal is placed before jump_timer
 * counts down, so its table is one frame behind; in the end both rise and fall together. */
float Player::jump_height_table[PLAYER_JUMP_FRAMES] = {
    0.0f, 6.0f, 6.5f, 8.5f, 8.0f, 4.8f, 4.7f, 4.5f, 0.7f, 0.0f, 0.0f, 0.0f,
};
float Player::held_object_height_table[PLAYER_JUMP_FRAMES] = {
    0.0f, 0.0f, 6.0f, 6.5f, 8.5f, 8.0f, 4.8f, 4.7f, 4.5f, 0.7f, 0.0f, 0.0f,
};
s8 Player::collapsed;

// --------------------
// CONSTANTS
// --------------------

/* Sleep (night_sleep_apply): a night's sleep restores SLEEP_STAMINA_BASE plus
 * SLEEP_STAMINA_PER_HOUR for each hour slept or begun; a gauge that ran out instead refills by
 * COLLAPSE_REFILL (the other gauge by COLLAPSE_REFILL_OTHER). Low fullness makes the player sleep
 * in: below each fullness the wake time is that many hours later, and the extra hours restore
 * stamina like the night's. */
#define SLEEP_STAMINA_BASE 50
#define SLEEP_STAMINA_PER_HOUR 7
#define COLLAPSE_REFILL 50
#define COLLAPSE_REFILL_OTHER 2
#define SLEEP_IN_FULLNESS_2H 50 /* below this fullness: wake two hours late */
#define SLEEP_IN_FULLNESS_4H 30
#define SLEEP_IN_FULLNESS_6H 20
#define SLEEP_IN_2H 2
#define SLEEP_IN_4H 4
#define SLEEP_IN_6H 6

/* The late-night stamina checkpoints (night_stamina_drain_update): the clock hours after midnight
 * that drain stamina, each by more than the last. */
enum NightCheckpoint {
    NIGHT_CHECKPOINT_MIDNIGHT = 0,
    NIGHT_CHECKPOINT_2AM = 2,
    NIGHT_CHECKPOINT_4AM = 4,
    NIGHT_CHECKPOINT_6AM = 6,
};
#define NIGHT_DRAIN_MIDNIGHT 3
#define NIGHT_DRAIN_2AM 4
#define NIGHT_DRAIN_4AM 5
#define NIGHT_DRAIN_6AM 10

/* The Fullness drain (fullness_drain_update): the first is due FULLNESS_DRAIN_HOURS
 * (game_state.hpp) after waking. The first FULLNESS_DRAIN_RAMP_STEPS take 1, 2, 3, 4, and the next
 * one is due after the same time again; all later ones take FULLNESS_DRAIN_STEADY, an hour
 * apart. */
#define FULLNESS_DRAIN_RAMP_STEPS 4
#define FULLNESS_DRAIN_STEADY 5

/* The pendants' gauge-maximum bonus by size: the Harvest Goddess's and the Kappa's, the Witch
 * Princess's (both gauges). */
#define PENDANT_MAX_BONUS_S 30
#define PENDANT_MAX_BONUS_M 90
#define PENDANT_MAX_BONUS_L 150
#define WITCH_PRINCESS_PENDANT_MAX_BONUS_S 15
#define WITCH_PRINCESS_PENDANT_MAX_BONUS_M 45
#define WITCH_PRINCESS_PENDANT_MAX_BONUS_L 90

#define WALK_PROBE_RETRIES 5   /* ground_walk_resolve's further probes */
#define RUN_STYLUS_DISTANCE 74 /* the stylus this far from the player, in pixels: run */

/* How far in front of the player a tool takes effect, along the facing: a cell's width. */
#define FRONT_CELL_DISTANCE GROUND_CELL_WIDTH

/* move_gait_set's steps in units a frame, without the Turbo Shoes (they multiply them). */
#define RUN_STEP FX32_CONST(1.3)
#define WALK_STEP FX32_CONST(0.6)
#define WALK_OBSTRUCTED_STEP FX32_CONST(0.3)

/* How far in front of the player an item lands that was thrown at nothing, and one that the
 * script has the player toss (SCRIPT_CMD_PLAYER_TOSS_IN_FRONT). */
#define TOSS_DISTANCE FX32_CONST(11)
#define TOSS_IN_FRONT_DISTANCE FX32_CONST(13)
/* the frames a thrown item stays after it lands: on the ground, and at a target that takes it */
#define TOSS_LANDED_FRAMES 10
#define TOSS_TAKEN_FRAMES 1

/* How many frames into its animation the item in the hands shows: raised, taken out or put back;
 * and the same for the item just equipped, and how long that one stays. */
#define ITEM_RAISE_SHOW_DELAY 13
#define ITEM_TAKE_OUT_SHOW_DELAY 17
#define ITEM_PUT_BACK_SHOW_DELAY 20
#define EQUIPPED_ITEM_SHOW_DELAY 11
#define EQUIPPED_ITEM_SHOW_FRAMES 18

/* The rancher points for a mineral dug up, and the extra ones for the first of its kind. */
#define MINERAL_POINTS 5
#define MINERAL_FIRST_POINTS 15

/* How often the earrings refill a gauge, in frames, by size. */
#define STAMINA_REGEN_FRAMES_S 360
#define STAMINA_REGEN_FRAMES_M 180
#define STAMINA_REGEN_FRAMES_L 36
#define FULLNESS_REGEN_FRAMES_S 1440
#define FULLNESS_REGEN_FRAMES_M 720
#define FULLNESS_REGEN_FRAMES_L 360

/* The corners of the box ground_push_out moves the player out of, in quad_edge_cross's order. */
enum QuadCorner {
    QUAD_LEFT_TOP,
    QUAD_LEFT_BOTTOM,
    QUAD_RIGHT_BOTTOM,
    QUAD_RIGHT_TOP,
};

/* Where the water edge's sequences for each gait start (water_edge_spawn): one for each facing. */
enum WaterEdgeBank {
    WATER_EDGE_BANK_IDLE = 0,
    WATER_EDGE_BANK_WALK = 8,
    WATER_EDGE_BANK_RUN = 16,
};

// --------------------
// FUNCTIONS
// --------------------

inline PlayerAction &Player::requested_gait()
{
    return gait_requested;
}

/* The footstep timer: a step sound, a Pedometer step and the step effects every 9 frames
 * running, every 15 walking (gait_requested ACTION_WALK). */
inline void Player::footstep_timer_update()
{
    u32 timer;

    if (footstep_timer == 0) {
        action_sound_dispatch(ACTION_WALK);
        pedometer_step_increment();
        footstep_effects_spawn();
    }
    timer = footstep_timer;
    switch (gait_requested) {
    case ACTION_WALK:
        footstep_timer = timer + 1;
        if (timer > 13)
            footstep_timer = 0;
        break;
    default:
        footstep_timer = timer + 1;
        if (timer > 7)
            footstep_timer = 0;
        break;
    }
}

Player::Player(FieldScene *scene)
    : animal(0), toss_empties_stack(0), animal_in_flight(0), force_touch_move(0),
      action_state(PLAYER_TAP_NONE), field_scene_ptr(scene),
      prev_facing_direction(facing_direction), gait_current(ACTION_IDLE),
      gait_requested(ACTION_IDLE), moving(0), facing_quarter(0), action_in_progress(0),
      sleep_started(0), collapsing(0), early_release_pending(0), bed_walk_timer(0), jump_timer(0),
      horse_mount_timer(0), horse_dismount_timer(0), held_item_stashed(0), ring_wait(0),
      cell_pause_frames(0), pending_message_bank(-1), pending_message_id(0), pending_event(-1),
      cell_pause_phase(CELL_PAUSE_IDLE), footstep_timer(0), unk_565(0), held_from_script(0),
      toss_keeps_toolbar(0), stairs_latch(1), ladder_latch(1), pitfall_latch(1), pending_equip(0),
      pending_take_out(0), equip_display_pending(0), bound_walking(0), walk_scale(FX32_ONE),
      reach_check_off(0), picked_next(0), picked_count(0), charge_effect(0), water_edge_effect(0),
      unk_5DC(0), unk_5E0(0), unk_5E4(-1), script_event_under(-1), throw_point_is_set(0),
      swing_charged(0), footprint_foot(0), water_edge_stale(0), toss_drop_in_front(0)
{
    u8 slot;
    int anim;
    int sequence;
    int i;

    no_night_rest = 0;
    fullness_gauge_stepped = 0;
    facing.x = 0;
    facing.y = 0;
    facing.z = FX32_ONE;
    action_ring_clear();
    held_item_object_forget();
    pending_use = ACTION_NONE;
    pending_use_frames = 0;
    for (i = 0; i < ACCESSORY_SIZE_COUNT; i++) {
        stamina_regen_timer[i] = 0;
        fullness_regen_timer[i] = 0;
        stamina_regen[i] = 0;
        fullness_stamina_regen[i] = 0;
        fullness_regen[i] = 0;
    }
    toolbar_ctx.equipped_slot = GameState::s_instance->toolbar_slot_selected();
    set_pos(pos());
    if (GameState::s_instance->held_item.holds_item()) {
        if (!stack_is_animal(held_stack())) {
            held_item_object_create(0);
        }
    }
    if (GameState::s_instance->motion_set == MOTION_SET_HOLDING) {
        set_motion(PLAYER_MOTION_RAISE);
    } else if (GameState::s_instance->motion_set == MOTION_SET_HORSE) {
        set_motion(PLAYER_MOTION_HORSE);
    } else {
        slot = GameState::s_instance->toolbar_slot_selected();
        if (slot != TOOLBAR_SLOT_NONE) {
            ItemStack stack = *GameState::s_instance->toolbar_slot(slot);
            if (!stack.is_empty()) {
                set_motion(item_motion(stack.item_id));
            }
        }
    }
    while (load_state != MOTION_LOAD_DONE) {
        load_step();
    }
    anim = action_animation_select(ACTION_IDLE);
    sequence = motion_sequence((signed char)anim, 0, ACTION_IDLE);
    set_cell(anim, sequence);
    face_angle(GameState::s_instance->player_facing_angle);
    EffectManager::instance()->create_water_effects();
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
    tool_range_grid = new (g_object_manager.pool[POOL_BILLBOARD_EFFECT]) ToolRangeGrid;
}

/* The effects outlive the player: they end by themselves once released. */
Player::~Player()
{
    if (water_edge_effect != 0) {
        water_edge_effect->release = 1;
    }
    if (unk_5DC != 0) {
        unk_5DC->release = 1;
    }
    if (unk_5E0 != 0) {
        unk_5E0->release = 1;
    }
    EffectManager::instance()->release_water_effects();
    if (held_item_object != 0) {
        held_item_object->release = 1;
        held_item_object = 0;
    }
    tool_range_grid->release = 1;
}

/* One frame of the player. The order matters: the ring starts an action before the walk, and the
 * cells are placed last, where the walk has put the player. */
bool Player::update()
{
    active_cell_pause(false);
    action_ring_drain_execute();
    move_update();
    pending_use_update();
    if (swing_charged == 0) {
        if (gait_current != ACTION_RUN && !on_horseback() &&
            (GameState::s_instance->toolbar_flags & TOOLBAR_TARGET_PREVIEW) != 0 &&
            !tool_is_empty_watering_can()) {
            target_marks_update(1);
        } else {
            target_marks_hide();
        }
    }
    accessory_regen_tick();
    bed_walk_step();
    sleep_anim_end_check();
    jump_step();
    horse_mount_step();
    horse_dismount_step();
    animal_toss_update();
    tool_swing.tick(field_scene_ptr->ground);
    mine_floor_events_update();
    gauges_update();
    up_all_night_check();
    shipping_income_payout();
    if (GameState::s_instance->held_item.holds_item() && held_item_object != 0 &&
        field_scene_ptr->map3d != 0) {
        held_item_object->variant = (field_scene_ptr->map3d->type <= MAP_AREA_LAST);
    }
    water_edge_update();
    load_step();
    cells_place(pos());
    cells_layer_update(is_drawn_over_horse());
    return true;
}

/* The player's position lives in the save (GameState::player_pos). */
void Player::set_pos(VecFx32 *pos)
{
    GameState::s_instance->player_pos = *pos;
}

void Player::set_xyz(int x, int y, int z)
{
    GameState *game_state = GameState::s_instance;

    game_state->player_pos.x = x;
    game_state->player_pos.y = y;
    game_state->player_pos.z = z;
}

VecFx32 *Player::pos()
{
    return &GameState::s_instance->player_pos;
}

/* The player's position with the hop's height. On the hop's first frame jump_timer is still
 * PLAYER_JUMP_FRAMES, one past the table's end: that reads held_object_height_table's first entry,
 * which is 0. */
VecFx32 *Player::target_pos()
{
    VecFx32 *player_pos;
    int frame;

    static VecFx32 point;

    player_pos = pos();
    point = *player_pos;
    frame = jump_timer;
    if (frame > 0) {
        point.y = FX_F32_TO_FX32(jump_height_table[frame]);
    }
    return &point;
}

void Player::set_facing_direction(int dir)
{
    static const int angle_by_direction[FACING_COUNT] = {0,      0xe000, 0xc000, 0xa000,
                                                         0x8000, 0x6000, 0x4000, 0x2000};

    facing_direction = dir;
    face_angle(angle_by_direction[dir]);
}

/* Queue an action unless ACTION_CHARGE_RELEASE or ACTION_CANCEL takes it. While an action is in
 * progress only the strike and the cast's animations accept one. */
bool Player::action_ring_queue_command(int command, int ring_wait_frames, int pause_frames,
                                       int message_bank, int message_id, EventId event)
{
    if (action_cancel(command) || charge_release(command)) {
        return true;
    }
    if (action_in_progress != 0 && anim != PLAYER_ANIM_FISHING_STRIKE &&
        anim != PLAYER_ANIM_FISHING_ROD_USE) {
        return false;
    }
    {
        PlayerActionRingEntry record = {0};

        record.command = command;
        record.wait.frames[0] = ring_wait_frames;
        record.wait.frames[1] = pause_frames;
        record.message_bank = message_bank;
        record.message_id = message_id;
        record.event = event;
        action_ring_push(&record);
    }
    return true;
}

void Player::action_ring_clear()
{
    action_ring_write = 0;
    action_ring_read = action_ring_write;
}

/* Push one entry onto the ten-entry ring (dropped when full). */
void Player::action_ring_push(PlayerActionRingEntry *entry)
{
    int write_index = action_ring_write;
    PlayerActionRingEntry *ring;
    PlayerActionRingEntry *slot;

    /* One slot always stays empty to tell full from empty: nine entries fit, the tenth push is
     * dropped. */
    if (action_ring_read == (write_index + 1) % PLAYER_ACTION_RING_SIZE) {
        return;
    }
    ring = action_ring;
    ring[write_index].command = entry->command;
    slot = &ring[write_index];
    slot->wait = entry->wait;
    slot->message_bank = entry->message_bank;
    slot->message_id = entry->message_id;
    slot->event = entry->event;
    action_ring_write = (signed char)((action_ring_write + 1) % PLAYER_ACTION_RING_SIZE);
}

/* Pop one entry; 0 when the ring is empty. */
bool Player::action_ring_pop(PlayerActionRingEntry *entry)
{
    int read_index = action_ring_read;
    PlayerActionRingEntry *ring;

    if (read_index == action_ring_write) {
        return false;
    }
    ring = action_ring;
    entry->command = ring[read_index].command;
    entry->wait = ring[read_index].wait;
    entry->message_bank = ring[read_index].message_bank;
    entry->message_id = ring[read_index].message_id;
    entry->event = ring[read_index].event;
    action_ring_read = (signed char)((action_ring_read + 1) % PLAYER_ACTION_RING_SIZE);
    return true;
}

/* Fill an entry for action_ring_push: the command, no waits, no arguments (-1, 0, -1). */
int Player::action_ring_entry_init(PlayerActionRingEntry *entry, PlayerAction command)
{
    entry->command = command;
    entry->wait.frames[1] = 0;
    entry->wait.frames[0] = 0;
    entry->message_bank = -1;
    entry->message_id = 0;
    entry->event = -1;
    return -1;
}

/* Put what is left of `stack` back into toolbar slot `slot`: an emptied slot is deselected, else
 * the hand gets the rest of the stack. */
inline void Player::toolbar_slot_put_back(ItemStack *stack, u8 slot)
{
    GameState::s_instance->toolbar_slot_store(stack, slot);
    if (toolbar_ctx.slot_is_empty(slot)) {
        GameState::s_instance->toolbar_slot_selected_set(TOOLBAR_SLOT_NONE);
        GameState::s_instance->toolbar_slot_clear(slot);
        toolbar_ctx.slot_teardown((s8)slot);
        toolbar_ctx.circle_sequences_set();
        return;
    }
    held_stack_store(*GameState::s_instance->toolbar_slot(toolbar_ctx.equipped_slot), 0);
}

/* Show a picked-up stack over the player's head for a moment, then put it in. */
inline void Player::picked_stack_show(PlayerActionRingEntry &entry, const ItemStack &stack)
{
    held_stack_store(stack, 0);
    action_ring_entry_init(&entry, ACTION_ITEM_RAISE);
    action_ring_push(&entry);
    action_ring_entry_init(&entry, ACTION_IDLE);
    action_ring_push(&entry);
    action_ring_entry_init(&entry, ACTION_WAIT);
    entry.wait.frames[0] = PICKUP_SHOW_FRAMES;
    action_ring_push(&entry);
    action_ring_entry_init(&entry, ACTION_PUT_IN);
    action_ring_push(&entry);
}

/* Run one command of the ring; whether it started. ACTION_WAIT, ACTION_MESSAGE and ACTION_EVENT
 * only set what the ring does next. Any other: its animation and motion file (ACTION_IDLE
 * instead when the file has no such cell), its sound, its own work, the frames until it takes
 * effect, and the motion set it leaves the player in. */
bool Player::action_ring_command_execute(PlayerActionRingEntry *ring_entry)
{
    switch (ring_entry->command) {
    case ACTION_MESSAGE:
        pending_message_bank = ring_entry->message_bank;
        pending_message_id = ring_entry->message_id;
        ring_wait = ring_entry->wait.frames[0];
        return false;
    case ACTION_EVENT:
        pending_event = ring_entry->event;
        ring_wait = ring_entry->wait.frames[0];
        return false;
    case ACTION_WAIT:
        ring_wait = ring_entry->wait.frames[0];
        return false;
    case ACTION_AXE_USE:
    case ACTION_HAMMER_USE:
    case ACTION_HOE_USE:
    case ACTION_SICKLE_USE:
    case ACTION_WATERING_CAN_USE:
        if (ring_entry->wait.frames[0] != 0) {
            ring_wait = ring_entry->wait.frames[0];
            cell_pause_frames = ring_entry->wait.frames[1];
            cell_pause_phase = CELL_PAUSE_BEFORE;
        }
        break;
    }

    int anim = action_animation_select(ring_entry->command);

    if (collapsed == 0) {
        if (set_cell(anim, motion_sequence((s8)anim, facing_direction, ring_entry->command)) < 0) {
            action_ring_queue_command(ACTION_IDLE, 0, 0, -1, 0, EVENT_NONE);
            return false;
        }
    }
    action_sound_play(anim);
    int mode = action_command_motion(ring_entry->command);

    if (mode != -1) {
        MotionResult motion = set_motion(mode);

        if (motion == MOTION_BUSY || motion == MOTION_OUT_OF_RANGE) {
            return false;
        }
    }

    switch (ring_entry->command) {
    case ACTION_AXE_CHARGE:
    case ACTION_HAMMER_CHARGE:
    case ACTION_HOE_CHARGE:
    case ACTION_SICKLE_CHARGE:
    case ACTION_BRUSH_CHARGE:
    case ACTION_CLIPPER_CHARGE:
    case ACTION_MILKER_CHARGE:
    case ACTION_WATERING_CAN_CHARGE:
        target_marks_update(0);
        swing_charged = 1;
        break;
    case ACTION_EQUIP:
        if (is_carrying_animal(held_stack())) {
            held_item_toss_update();
        } else {
            if (GameState::s_instance->held_item.holds_item()) {
                hand_clear();
            }
            equipped_item_show();
        }
        break;
    case ACTION_WATERING_CAN_REFILL:
        watering_can_refill();
        break;
    case ACTION_GO_TO_BED:
        held_item_stow();
        bed_walk_start();
        break;
    case ACTION_ITEM_RAISE:
        if (!is_carrying_animal(held_stack())) {
            held_item_object_create(ITEM_RAISE_SHOW_DELAY);
        }
        break;
    case ACTION_TAKE_OUT:
        held_item_object_create(ITEM_TAKE_OUT_SHOW_DELAY);
        break;
    case ACTION_THROW:
        held_item_toss_update();
        break;
    case ACTION_PUT_BACK:
        hand_clear();
        held_item_object_create(ITEM_PUT_BACK_SHOW_DELAY);
        break;
    case ACTION_PUT_IN:
        if (GameState::s_instance->held_item.holds_item()) {
            ItemStack held = *held_stack();

            if (stack_is_coin(&held)) {
                u32 money = held.count + GameState::s_instance->money;

                if (money > GAME_COUNTER_MAX)
                    money = GAME_COUNTER_MAX;
                GameState::s_instance->money = money;
                GameState::s_instance->ledger_day_add(held.count, 0);
            } else {
                /* BUG: the units that fit nowhere (picked_stack_store returns true) are dropped
                 * with no message: when the rucksack and the tool slots have room for only part
                 * of a stack, such as a wide Sickle swing's crop, the rest is lost. */
                picked_stack_store(&held);
            }
            hand_clear();
        }
        /* A stack that no longer fits (an earlier one took the last room) is skipped and lost
         * with no message, as in the drain's filter. */
        while (picked_next < picked_count) {
            if (picked_stacks[picked_next].room_in(CONTAINER_RUCKSACK, 1) > 0 ||
                picked_stacks[picked_next].room_in(CONTAINER_TOOLBAR, 1) > 0) {
                PlayerActionRingEntry entry;

                picked_stack_show(entry, picked_stacks[picked_next]);
                picked_next++;
                break;
            }
            picked_next++;
        }
        break;
    case ACTION_EAT:
        hand_clear();
        if (held_from_script == 0) {
            u8 slot = GameState::s_instance->toolbar_slot_selected();
            ItemStack tool = *GameState::s_instance->toolbar_slot(slot);
            ItemStack one = tool;

            one.count = 1;
            eat_item_apply(&one);
            tool.count--;
            if (tool.count == 0) {
                tool.reset();
            }
            toolbar_slot_put_back(&tool, slot);
        }
        break;
    case ACTION_GIVE: {
        hand_clear();
        u8 slot = GameState::s_instance->toolbar_slot_selected();
        ItemStack tool = *GameState::s_instance->toolbar_slot(slot);

        tool.count--;
        if (tool.count == 0) {
            tool.reset();
        }
        toolbar_slot_put_back(&tool, slot);
        break;
    }
    case ACTION_HORSE_MOUNT:
        horse_mount_start();
        break;
    case ACTION_HORSE_DISMOUNT:
        horse_dismount_start();
        break;
    }

    pending_use_start(ring_entry->command);
    Effect *effect = action_effect_spawn(ring_entry->command);

    if (effect != 0) {
        charge_effect = effect;
    }
    switch (ring_entry->command) {
    case ACTION_COLLAPSE:
    case ACTION_TIRED_10:
    case ACTION_TIRED_20:
    case ACTION_TIRED_50:
        if (fullness_gauge_stepped) {
            fullness_gauge_stepped = false;
            EffectManager::instance()->spawn(EFFECT_MENTALICON_22, pos()->x, FX32_CONST(12),
                                             pos()->z, 2, 0, 0, 0);
        }
        break;
    }

    switch (ring_entry->command) {
    case ACTION_ITEM_RAISE:
    case ACTION_PUT_BACK:
    case ACTION_FISHING_REEL_IN_CATCH:
    case ACTION_TAKE_OUT:
        GameState::s_instance->motion_set = MOTION_SET_HOLDING;
        break;
    case ACTION_EAT:
        if (held_from_script != 0) {
            held_from_script = 0;
            GameState::s_instance->motion_set = MOTION_SET_ON_FOOT;
        } else {
            GameState::s_instance->motion_set =
                GameState::s_instance->toolbar_slot_selected() == TOOLBAR_SLOT_NONE
                    ? MOTION_SET_ON_FOOT
                    : MOTION_SET_HOLDING;
        }
        break;
    case ACTION_THROW:
    case ACTION_HORSE_DISMOUNT:
    case ACTION_GIVE:
        GameState::s_instance->motion_set = MOTION_SET_ON_FOOT;
        break;
    case ACTION_HORSE_MOUNT:
        GameState::s_instance->motion_set = MOTION_SET_HORSE;
        break;
    case ACTION_FISHING_ROD_USE:
        GameState::s_instance->motion_set = MOTION_SET_FISHING;
        break;
    case ACTION_FISHING_STRIKE:
    case ACTION_IDLE:
    case ACTION_WALK:
    case ACTION_RUN:
    case ACTION_JUMP:
        break;
    default:
        GameState::s_instance->motion_set = MOTION_SET_ON_FOOT;
        break;
    }
    GameState::s_instance->action_running = 1;
    action_sound_dispatch(ring_entry->command);
    return true;
}

/* SCRIPT_CMD_PLAYER_THROW_TO: the next throw goes to this point and takes the whole toolbar
 * stack. */
void Player::throw_point_set(int x, int z)
{
    throw_point_is_set = 1;
    throw_point.x = x;
    throw_point.y = 0;
    throw_point.z = z;
    toss_empties_stack = 1;
}

/* Let go of the held item. A carried animal is let down: it lands four units in front of the
 * player, or at their feet when something is there; animal_toss_update flies the rest of the
 * way. Anything else is thrown: to the point a script chose, in front of the player, onto the
 * ground cell or the target under the stylus, else straight ahead. Then the selected toolbar
 * stack loses one unit (all of it after a script's throw). */
void Player::held_item_toss_update()
{
    if (is_carrying_animal(held_stack())) {
        VecFx32 delta;

        animal->set_pos(pos());
        VEC_MultAdd(FX32_CONST(4), &facing, pos(), &toss_landing);
        if (is_point_blocked(pos(), &toss_landing)) {
            toss_landing = *pos();
        }
        VEC_Subtract(&toss_landing, pos(), &delta);
        toss_speed_x = (float)delta.x / 4096.0f / TOSS_FLIGHT_FRAMES;
        toss_speed_y = (float)delta.y / 4096.0f - TOSS_LIFT;
        toss_speed_z = (float)delta.z / 4096.0f / TOSS_FLIGHT_FRAMES;
        delta = *pos();
        for (int i = 0; i < TOSS_HEAD_START_FRAMES; i++) {
            toss_speed_y += TOSS_GRAVITY;
            delta.x += FX_F32_TO_FX32(toss_speed_x);
            delta.y -= FX_F32_TO_FX32(toss_speed_y);
            delta.z += FX_F32_TO_FX32(toss_speed_z);
        }
        animal->set_pos(&delta);
        /* BUG: held_item_object is left as it is, since a carried animal has none. An animal that is
         * an item (PlayerUser::exec_mode_run) has one, and is_carrying_animal takes it for a carried
         * one while the farmer has a real animal by the stylus. Thrown then, it lets the real animal
         * down, and its picture stays over the farmer's empty hands. */
        GameState::s_instance->held_item.reset();
        s8 slot = GameState::s_instance->toolbar_slot_selected();
        GameState::s_instance->toolbar_slot_selected_set(TOOLBAR_SLOT_NONE);
        GameState::s_instance->toolbar_slot_clear((u8)slot);
        toolbar_ctx.slot_teardown(slot);
        toolbar_ctx.circle_sequences_set();
        animal_in_flight = 1;
        if (pending_equip != PENDING_EQUIP_NONE) {
            pending_equip = PENDING_EQUIP_READY;
        }
        return;
    }

    VecFx32 point;
    bool on_tile = false;
    FieldScene *scene = field_scene_ptr;

    if (scene->map3d != 0) {
        MapId kind = scene->map3d->type;

        if ((kind == MAP_RANCH_AREA || kind == MAP_GREENHOUSE_SMALL_ROOM ||
             kind == MAP_GREENHOUSE_XL_ROOM) &&
            scene->ground != 0) {
            int index = scene->ground->find_at_touch(&g_touch_x, &g_touch_y);

            if (index >= 0) {
                point = *field_scene_ptr->ground->cell_position(index);
                if (field_scene_ptr->ground->point_in_area(&point)) {
                    on_tile = true;
                }
            }
        }
    }
    if (throw_point_is_set != 0) {
        throw_point_is_set = 0;
        held_item_toss_commit(false, &throw_point, TOSS_TAKEN_FRAMES, true, false);
    } else if (toss_drop_in_front != 0) {
        toss_drop_in_front = 0;
        VEC_Normalize(&facing, &point);
        VEC_MultAdd(TOSS_IN_FRONT_DISTANCE, &point, pos(), &point);
        held_item_toss_commit(false, &point, TOSS_LANDED_FRAMES, false, true);
    } else if (on_tile) {
        held_item_toss_commit(true, &point, TOSS_LANDED_FRAMES, false, false);
    } else if (throw_target_point_get(&point)) {
        held_item_toss_commit(false, &point, TOSS_TAKEN_FRAMES, false, false);
    } else {
        VEC_Normalize(&facing, &point);
        VEC_MultAdd(TOSS_DISTANCE, &point, pos(), &point);
        held_item_toss_commit(false, &point, TOSS_LANDED_FRAMES, false, false);
    }
    if (toss_keeps_toolbar != 0) {
        toss_keeps_toolbar = 0;
        return;
    }

    u8 slot = GameState::s_instance->toolbar_slot_selected();
    ItemStack stack = *GameState::s_instance->toolbar_slot(slot);

    if (toss_empties_stack != 0) {
        toss_empties_stack = 0;
        stack.count = 0;
    } else {
        stack.count--;
    }
    if (stack.count == 0) {
        stack.reset();
    }
    GameState::s_instance->toolbar_slot_store(&stack, slot);
    if (toolbar_ctx.slot_is_empty(slot)) {
        GameState::s_instance->toolbar_slot_selected_set(TOOLBAR_SLOT_NONE);
        GameState::s_instance->toolbar_slot_clear(slot);
        toolbar_ctx.slot_teardown((s8)slot);
        toolbar_ctx.circle_sequences_set();
        return;
    }
    held_stack_store(*GameState::s_instance->toolbar_slot(toolbar_ctx.equipped_slot), 0);
}

/* Whether an item can be thrown into what is under the stylus: Item::land's targets but the
 * Quality Improver, which an item cannot be aimed at. */
bool Player::throw_target_point_get(VecFx32 *hit_pos)
{
    EventId id;
    FieldScene *scene = field_scene_ptr;
    Map3d *map3d = scene->map3d;

    if (map3d == 0) {
        return false;
    }
    id = map3d->target_under_screen_point(&g_touch_x, &g_touch_y, 1000, hit_pos);
    if ((id >= EVENT_CHEESE_MAKER && id <= EVENT_FLOUR_MILL) ||
        (id >= EVENT_PET_FOOD_DISPENSER && id <= EVENT_PET_FEEDER_2) ||
        (id >= EVENT_FODDER_DISPENSER && id <= EVENT_BIRTHING_PEN_4) ||
        (id >= EVENT_BIRD_FEED_DISPENSER && id <= EVENT_INCUBATOR_4) || id == EVENT_SUPPLY_SHED ||
        id == EVENT_SHIPPING_BIN || id == EVENT_TRASH_CAN_HOUSE || id == EVENT_SUN_SPOT ||
        id == EVENT_TRASH_CAN_OUTDOORS) {
        return true;
    }
    return false;
}

/* ACTION_CANCEL: empty the ring, take a raised or charged tool (or the long idle) back to idle
 * and end the charge effect. False for any other command. */
bool Player::action_cancel(int command)
{
    PlayerActionRingEntry record;

    if (command != ACTION_CANCEL) {
        return false;
    }
    swing_charged = 0;
    /* BUG: this also cancels a pick-up half-way, and with it the ACTION_PUT_IN still waiting: the
     * item stays in the hand and belongs to no toolbar slot. (While the farmer picks something up,
     * touch a sign, a bin or a feeder and press L or R before the stylus is lifted.) Whatever is
     * done with the item is then charged to the slot in hand, or to the one used last: put away
     * with the Hoe in hand, it takes the Hoe with it; put away before any slot was used on the
     * map, it freezes the game; thrown on the ground or given to somebody with no slot in hand, it
     * leaves a copy of the last slot's stack in the hand. The other way round, a message or an
     * event the ring has just handed on (pending_message_bank, pending_event) is not cancelled:
     * the Teleport Stone's then waits, and starts with the next thing the farmer does. */
    action_ring_clear();
    switch (anim) {
    case PLAYER_ANIM_IDLE_LONG:
        action_in_progress = 0;
        GameState::s_instance->action_running = 0;
        /* fall through */
    case PLAYER_ANIM_AXE_RAISE:
    case PLAYER_ANIM_AXE_CHARGE:
    case PLAYER_ANIM_HAMMER_RAISE:
    case PLAYER_ANIM_HAMMER_CHARGE:
    case PLAYER_ANIM_HOE_RAISE:
    case PLAYER_ANIM_HOE_CHARGE:
    case PLAYER_ANIM_SICKLE_RAISE:
    case PLAYER_ANIM_SICKLE_CHARGE:
    case PLAYER_ANIM_BRUSH_RAISE:
    case PLAYER_ANIM_BRUSH_CHARGE:
    case PLAYER_ANIM_CLIPPER_RAISE:
    case PLAYER_ANIM_CLIPPER_CHARGE:
    case PLAYER_ANIM_MILKER_RAISE:
    case PLAYER_ANIM_MILKER_CHARGE:
    case PLAYER_ANIM_WATERING_CAN_RAISE:
    case PLAYER_ANIM_WATERING_CAN_CHARGE:
        target_marks_hide();
        action_ring_entry_init(&record, ACTION_IDLE);
        action_ring_command_execute(&record);
        break;
    }
    if (charge_effect != 0) {
        charge_effect->release = 1;
        charge_effect = 0;
    }
    return true;
}

/* ACTION_CHARGE_RELEASE: use the charged tool; one still being raised is used as soon as it is
 * up (early_release_use). False for any other command. */
bool Player::charge_release(int command)
{
    int animation;

    if (command != ACTION_CHARGE_RELEASE) {
        return false;
    }
    animation = anim;
    switch (animation) {
    case PLAYER_ANIM_AXE_CHARGE:
        tool_use_start(ACTION_AXE_USE);
        break;
    case PLAYER_ANIM_HAMMER_CHARGE:
        tool_use_start(ACTION_HAMMER_USE);
        break;
    case PLAYER_ANIM_HOE_CHARGE:
        tool_use_start(ACTION_HOE_USE);
        break;
    case PLAYER_ANIM_SICKLE_CHARGE:
        tool_use_start(ACTION_SICKLE_USE);
        break;
    case PLAYER_ANIM_BRUSH_CHARGE:
        tool_use_start(ACTION_BRUSH_USE);
        break;
    case PLAYER_ANIM_CLIPPER_CHARGE:
        tool_use_start(ACTION_CLIPPER_USE);
        break;
    case PLAYER_ANIM_MILKER_CHARGE:
        tool_use_start(ACTION_MILKER_USE);
        break;
    case PLAYER_ANIM_WATERING_CAN_CHARGE:
        tool_use_start(ACTION_WATERING_CAN_USE);
        break;
    default:
        early_release_pending = 1;
        break;
    }
    if (charge_effect != 0) {
        charge_effect->release = 1;
        charge_effect = 0;
    }
    return true;
}

/* Use a tool: its action now, the frames until it takes effect, and the idle after it. */
void Player::tool_use_start(PlayerAction action)
{
    PlayerActionRingEntry record;
    int angle;

    action_ring_entry_init(&record, action);
    action_ring_command_execute(&record);
    /* Only the call's side effect counts (it sets facing_quarter for the swing); offset is never
     * used. */
    angle = facing_quarter_set(GameState::s_instance->player_facing_angle);
    {
        VecFx32 offset = {0};
        VecFx32 *player_pos;

        offset.x = FX_SinCosTable_[(angle >> 4) * 2];
        offset.z = FX_SinCosTable_[(angle >> 4) * 2 + 1];
        player_pos = pos();
        VEC_MultAdd(FRONT_CELL_DISTANCE, &offset, player_pos, &offset);
    }
    switch (action) {
    case ACTION_AXE_USE:
        pending_use_set(action, 10);
        break;
    case ACTION_HAMMER_USE:
        pending_use_set(action, 10);
        break;
    case ACTION_HOE_USE:
        pending_use_set(action, 10);
        break;
    case ACTION_SICKLE_USE:
        pending_use_set(action, 5);
        break;
    case ACTION_WATERING_CAN_USE:
        pending_use_set(action, 10);
        break;
    }
    target_marks_hide();
    action_ring_clear();
    record.command = ACTION_IDLE;
    action_ring_push(&record);
}

/* The frames from an action's start until it takes effect (pending_use_update). */
void Player::pending_use_start(int action)
{
    switch (action) {
    case ACTION_BRUSH_USE:
        pending_use_set(action, 5);
        break;
    case ACTION_MILKER_USE:
        pending_use_set(action, 5);
        break;
    case ACTION_CLIPPER_USE:
        pending_use_set(action, 5);
        break;
    case ACTION_BELL_USE:
        pending_use_set(action, 8);
        break;
    case ACTION_SEEDS_USE:
        pending_use_set(action, 20);
        break;
    case ACTION_FISHING_ROD_USE:
        pending_use_set(action, 10);
        break;
    case ACTION_WATERING_CAN_REFILL:
        pending_use_set(action, 10);
        break;
    }
}

/* Run the queue of actions. First the pause of a cell, then what the Axe, the Hammer, the Hoe or
 * the Sickle has brought up once its animation ends: it is shown and put in, or a message says
 * that the rucksack is full. Then, when the ring's wait is over, the pending message or event,
 * or the next command and what follows it (a raised tool's charge, else ACTION_IDLE). */
void Player::action_ring_drain_execute()
{
    active_cell_pause(tool_swing.is_running());
    if (cell_pause_phase == CELL_PAUSE_BEFORE) {
        if (ring_wait != 0) {
            ring_wait--;
        } else {
            active_cell_pause(true);
            cell_pause_phase = CELL_PAUSE_RUNNING;
        }
    } else if (cell_pause_phase == CELL_PAUSE_RUNNING) {
        if (cell_pause_frames != 0) {
            cell_pause_frames--;
        } else {
            active_cell_pause(false);
            cell_pause_phase = CELL_PAUSE_IDLE;
        }
    }
    if (active_cell_animating() && !anim_state_allows_update())
        return;
    if (load_state != MOTION_LOAD_DONE)
        return;
    if (early_release_use())
        return;

    switch (anim) {
    case PLAYER_ANIM_AXE_USE:
    case PLAYER_ANIM_HAMMER_USE:
    case PLAYER_ANIM_HOE_USE: {
        ItemStack stacks[TOOL_SWING_YIELD_STACKS];
        int id;

        if (tool_swing.yield_flush(stacks) <= 0)
            break;
        id = stacks[0].item_id;
        /* Counted before the room test below: an ore the rucksack and tool slots cannot take is
         * lost, yet still earns its rancher points, its collected mark and its value. */
        if ((id >= ITEM_JUNK_ORE && id < ITEM_THE_SPRING_SUN) || id == ITEM_LITHOGRAPH) {
            if (GameState::s_instance->minerals_dug_get(id) == 0) {
                GameState::s_instance->stat_add_clamped(STAT_RANCHER_POINTS, MINERAL_FIRST_POINTS);
                GameState::s_instance->stat_add_clamped(STAT_RANCHER_POINTS, MINERAL_POINTS);
            } else {
                GameState::s_instance->stat_add_clamped(STAT_RANCHER_POINTS, MINERAL_POINTS);
            }
            GameState::s_instance->minerals_dug_add(stacks[0].item_id, stacks[0].count);
            RecordsObject::s_instance->mine_trip_value_add(
                (ItemDataBase::instance())
                    ->ship_value_scaled(stacks[0].item_id, SHIP_VALUE_PERCENT_FULL, 0, 0));
        }
        if (stack_is_coin(&stacks[0]) || stacks[0].room_in(CONTAINER_RUCKSACK, 1) > 0 ||
            stacks[0].room_in(CONTAINER_TOOLBAR, 1) > 0) {
            PlayerActionRingEntry entry;

            picked_stack_show(entry, stacks[0]);
        } else {
            PlayerActionRingEntry message;

            action_ring_entry_init(&message, ACTION_MESSAGE);
            message.message_bank = MSG_BANK_FIELD;
            switch (id) {
            case ITEM_MATERIAL_STONE:
                message.message_id = MSG_FIELD_RUCKSACK_FULL_STONE;
                break;
            case ITEM_LUMBER:
                message.message_id = MSG_FIELD_RUCKSACK_FULL_LUMBER;
                break;
            default:
                message.message_id = MSG_FIELD_RUCKSACK_FULL_CARRY;
                break;
            }
            action_ring_push(&message);
        }
        break;
    }
    case PLAYER_ANIM_SICKLE_USE: {
        ItemStack stacks[TOOL_SWING_YIELD_STACKS];
        PlayerActionRingEntry message;
        int count;
        int id;
        int i;

        count = tool_swing.yield_flush(stacks);
        if (count == YIELD_FLUSH_NEEDS_YELLOW) {
            action_ring_entry_init(&message, ACTION_MESSAGE);
            message.message_bank = MSG_BANK_FIELD;
            message.message_id = MSG_FIELD_REAP_NEEDS_YELLOW_SICKLE;
            action_ring_push(&message);
        } else if (count == YIELD_FLUSH_NEEDS_CHARGE) {
            action_ring_entry_init(&message, ACTION_MESSAGE);
            message.message_bank = MSG_BANK_FIELD;
            message.message_id = MSG_FIELD_REAP_NEEDS_CHARGE;
            action_ring_push(&message);
        } else if (count == 1) {
            id = stacks[0].item_id;
            if (stacks[0].room_in(CONTAINER_RUCKSACK, 1) > 0 ||
                stacks[0].room_in(CONTAINER_TOOLBAR, 1) > 0) {
                PlayerActionRingEntry entry;

                picked_stack_show(entry, stacks[0]);
            } else {
                PlayerActionRingEntry full;

                action_ring_entry_init(&full, ACTION_MESSAGE);
                full.message_bank = MSG_BANK_FIELD;
                switch (id) {
                case ITEM_FODDER:
                    full.message_id = MSG_FIELD_RUCKSACK_FULL_FODDER;
                    break;
                case ITEM_RAW_RICE:
                    full.message_id = MSG_FIELD_RUCKSACK_FULL_RICE;
                    break;
                case ITEM_RAW_WHEAT:
                    full.message_id = MSG_FIELD_RUCKSACK_FULL_WHEAT;
                    break;
                case ITEM_RAW_SOYBEANS:
                    full.message_id = MSG_FIELD_RUCKSACK_FULL_SOYBEANS;
                    break;
                case ITEM_RAW_BUCKWHEAT:
                    full.message_id = MSG_FIELD_RUCKSACK_FULL_BUCKWHEAT;
                    break;
                default:
                    full.message_id = MSG_FIELD_RUCKSACK_FULL_CARRY;
                    break;
                }
                action_ring_push(&full);
            }
        } else if (count > 0) {
            picked_next = 0;
            picked_count = 0;
            for (i = 0; i < count; i++) {
                /* BUG: a kind with no room is left out with no message (the message comes only
                 * when no kind fits): on a wide Sickle swing over two crops with room for one,
                 * the other is cut and lost silently. */
                if (stacks[i].room_in(CONTAINER_RUCKSACK, 1) > 0 ||
                    stacks[i].room_in(CONTAINER_TOOLBAR, 1) > 0) {
                    picked_stacks[picked_count++] = stacks[i];
                }
            }
            if (picked_count == 0) {
                PlayerActionRingEntry full;

                action_ring_entry_init(&full, ACTION_MESSAGE);
                full.message_bank = MSG_BANK_FIELD;
                full.message_id = MSG_FIELD_RUCKSACK_FULL_CARRY;
                action_ring_push(&full);
            } else {
                PlayerActionRingEntry entry;

                picked_stack_show(entry, picked_stacks[picked_next++]);
            }
        }
        break;
    }
    }

    if (action_ring_read == action_ring_write) {
        action_in_progress = 0;
        early_release_pending = 0;
        if (pending_equip == 0 && pending_take_out == 0)
            GameState::s_instance->action_running = 0;
        return;
    }
    if (ring_wait != 0) {
        ring_wait--;
        return;
    }
    if (pending_message_bank != -1) {
        field_scene_ptr->start_event(EVENT_FIELD_MESSAGE, pending_message_bank, pending_message_id,
                                     0, 0, 0, 0, 0);
        pending_message_bank = -1;
        return;
    }
    if (pending_event != -1) {
        s32 &event = pending_event;
        field_scene_ptr->start_event((EventId)event, 0, 0, 0, 0, 0, 0, 0);
        event = -1;
        return;
    }

    PlayerActionRingEntry entry;

    action_ring_pop(&entry);
    action_ring_command_execute(&entry);
    if (entry.command == ACTION_COLLAPSE) {
        collapsed = 1;
        action_ring_clear();
        Clock evening = {17, 0};
        Clock midnight = {24, 0};

        Clock *now = game_clock_get();
        now = game_clock_get();
        bool after = game_clock_hhmm_to_seconds(evening.v) < game_clock_hhmm_to_seconds(now->v);
        if (after) {
            bool before = game_clock_hhmm_to_seconds(game_clock_get()->v) <
                          game_clock_hhmm_to_seconds(midnight.v);
            /* After 17:00 the day's income is marked as paid. When the clock passes 17:00 in the
             * very frame of the fall, the payout hasn't run yet: the player gets that income at
             * 17:00 the next day. */
            if (before)
                GameState::s_instance->income_paid_set(1);
        }
    }
    if (entry.command != ACTION_IDLE_LONG)
        action_in_progress = 1;
    switch (entry.command) {
    case ACTION_COLLAPSE:
    case ACTION_GO_TO_BED:
    case ACTION_FISHING_STRIKE:
        return;
    case ACTION_AXE_RAISE:
        entry.command = ACTION_AXE_CHARGE;
        action_ring_push(&entry);
        return;
    case ACTION_HAMMER_RAISE:
        entry.command = ACTION_HAMMER_CHARGE;
        action_ring_push(&entry);
        return;
    case ACTION_HOE_RAISE:
        entry.command = ACTION_HOE_CHARGE;
        action_ring_push(&entry);
        return;
    case ACTION_SICKLE_RAISE:
        entry.command = ACTION_SICKLE_CHARGE;
        action_ring_push(&entry);
        return;
    case ACTION_BRUSH_RAISE:
        entry.command = ACTION_BRUSH_CHARGE;
        action_ring_push(&entry);
        return;
    case ACTION_CLIPPER_RAISE:
        entry.command = ACTION_CLIPPER_CHARGE;
        action_ring_push(&entry);
        return;
    case ACTION_MILKER_RAISE:
        entry.command = ACTION_MILKER_CHARGE;
        action_ring_push(&entry);
        return;
    case ACTION_WATERING_CAN_RAISE:
        entry.command = ACTION_WATERING_CAN_CHARGE;
        action_ring_push(&entry);
        return;
    case ACTION_IDLE:
        return;
    default:
        entry.command = ACTION_IDLE;
        action_ring_push(&entry);
        return;
    }
}

/* The button was let go while the tool was still being raised: now that the raise has ended, use
 * the tool uncharged. */
bool Player::early_release_use()
{
    PlayerAction tool_action;

    if (early_release_pending == 0) {
        return false;
    }
    tool_action = ACTION_NONE;
    switch (anim) {
    case PLAYER_ANIM_AXE_RAISE:
        tool_action = ACTION_AXE_USE;
        break;
    case PLAYER_ANIM_HAMMER_RAISE:
        tool_action = ACTION_HAMMER_USE;
        break;
    case PLAYER_ANIM_HOE_RAISE:
        tool_action = ACTION_HOE_USE;
        break;
    case PLAYER_ANIM_SICKLE_RAISE:
        tool_action = ACTION_SICKLE_USE;
        break;
    case PLAYER_ANIM_BRUSH_RAISE:
        tool_action = ACTION_BRUSH_USE;
        break;
    case PLAYER_ANIM_CLIPPER_RAISE:
        tool_action = ACTION_CLIPPER_USE;
        break;
    case PLAYER_ANIM_MILKER_RAISE:
        tool_action = ACTION_MILKER_USE;
        break;
    case PLAYER_ANIM_WATERING_CAN_RAISE:
        tool_action = ACTION_WATERING_CAN_USE;
        break;
    }
    if (tool_action == ACTION_NONE) {
        return false;
    }
    tool_use_start(tool_action);
    return true;
}

/* The animation of an action; the idle, the walk, the run and the hop depend on the motion set. */
int Player::action_animation_select(int action)
{
    static const s8 idle_anim[MOTION_SET_COUNT] = {
        /* MOTION_SET_ON_FOOT */ PLAYER_ANIM_IDLE,
        /* MOTION_SET_HOLDING */ PLAYER_ANIM_HOLDING_IDLE,
        /* MOTION_SET_HORSE */ PLAYER_ANIM_HORSE_IDLE,
        /* MOTION_SET_FISHING */ PLAYER_ANIM_FISHING_IDLE,
    };
    static const s8 walk_anim[MOTION_SET_COUNT] = {
        /* MOTION_SET_ON_FOOT */ PLAYER_ANIM_WALK,
        /* MOTION_SET_HOLDING */ PLAYER_ANIM_HOLDING_WALK,
        /* MOTION_SET_HORSE */ PLAYER_ANIM_HORSE_WALK,
        /* MOTION_SET_FISHING */ 0,
    };
    static const s8 run_anim[MOTION_SET_COUNT] = {
        /* MOTION_SET_ON_FOOT */ PLAYER_ANIM_RUN,
        /* MOTION_SET_HOLDING */ PLAYER_ANIM_HOLDING_RUN,
        /* MOTION_SET_HORSE */ PLAYER_ANIM_HORSE_RUN,
        /* MOTION_SET_FISHING */ 0,
    };
    static const s8 jump_anim[MOTION_SET_COUNT] = {
        /* MOTION_SET_ON_FOOT */ PLAYER_ANIM_JUMP,
        /* MOTION_SET_HOLDING */ PLAYER_ANIM_HOLDING_JUMP,
        /* MOTION_SET_HORSE */ 0,
        /* MOTION_SET_FISHING */ 0,
    };
    static const s8 command_anim[ACTION_RUN + 1] = {
        /* ACTION_EQUIP */ PLAYER_ANIM_EQUIP,
        /* ACTION_EAT */ PLAYER_ANIM_EAT,
        /* ACTION_COLLAPSE */ PLAYER_ANIM_COLLAPSE,
        /* ACTION_TIRED_10 */ PLAYER_ANIM_TIRED_10,
        /* ACTION_TIRED_20 */ PLAYER_ANIM_TIRED_20,
        /* ACTION_TIRED_50 */ PLAYER_ANIM_TIRED_50,
        /* ACTION_IDLE_LONG */ PLAYER_ANIM_IDLE_LONG,
        /* ACTION_WALK_BLOCKED */ PLAYER_ANIM_WALK_BLOCKED,
        /* ACTION_SICK */ PLAYER_ANIM_SICK,
        /* ACTION_GO_TO_BED */ PLAYER_ANIM_SLEEP,
        /* ACTION_ITEM_RAISE */ PLAYER_ANIM_ITEM_RAISE,
        /* ACTION_PUT_BACK */ PLAYER_ANIM_PUT_IN,
        /* ACTION_THROW */ PLAYER_ANIM_THROW,
        /* ACTION_HORSE_MOUNT */ PLAYER_ANIM_HORSE_MOUNT,
        /* ACTION_HORSE_DISMOUNT */ PLAYER_ANIM_HORSE_DISMOUNT,
        /* ACTION_AXE_RAISE */ PLAYER_ANIM_AXE_RAISE,
        /* ACTION_AXE_CHARGE */ PLAYER_ANIM_AXE_CHARGE,
        /* ACTION_AXE_USE */ PLAYER_ANIM_AXE_USE,
        /* ACTION_FISHING_ROD_USE */ PLAYER_ANIM_FISHING_ROD_USE,
        /* ACTION_FISHING_STRIKE */ PLAYER_ANIM_FISHING_STRIKE,
        /* ACTION_FISHING_REEL_IN_CATCH */ PLAYER_ANIM_FISHING_REEL_IN_CATCH,
        /* ACTION_FISHING_REEL_IN */ PLAYER_ANIM_FISHING_REEL_IN,
        /* ACTION_HAMMER_RAISE */ PLAYER_ANIM_HAMMER_RAISE,
        /* ACTION_HAMMER_CHARGE */ PLAYER_ANIM_HAMMER_CHARGE,
        /* ACTION_HAMMER_USE */ PLAYER_ANIM_HAMMER_USE,
        /* ACTION_HOE_RAISE */ PLAYER_ANIM_HOE_RAISE,
        /* ACTION_HOE_CHARGE */ PLAYER_ANIM_HOE_CHARGE,
        /* ACTION_HOE_USE */ PLAYER_ANIM_HOE_USE,
        /* ACTION_SICKLE_RAISE */ PLAYER_ANIM_SICKLE_RAISE,
        /* ACTION_SICKLE_CHARGE */ PLAYER_ANIM_SICKLE_CHARGE,
        /* ACTION_SICKLE_USE */ PLAYER_ANIM_SICKLE_USE,
        /* ACTION_BRUSH_RAISE */ PLAYER_ANIM_BRUSH_RAISE,
        /* ACTION_BRUSH_CHARGE */ PLAYER_ANIM_BRUSH_CHARGE,
        /* ACTION_BRUSH_USE */ PLAYER_ANIM_BRUSH_USE,
        /* ACTION_CLIPPER_RAISE */ PLAYER_ANIM_CLIPPER_RAISE,
        /* ACTION_CLIPPER_CHARGE */ PLAYER_ANIM_CLIPPER_CHARGE,
        /* ACTION_CLIPPER_USE */ PLAYER_ANIM_CLIPPER_USE,
        /* ACTION_MILKER_RAISE */ PLAYER_ANIM_MILKER_RAISE,
        /* ACTION_MILKER_CHARGE */ PLAYER_ANIM_MILKER_CHARGE,
        /* ACTION_MILKER_USE */ PLAYER_ANIM_MILKER_USE,
        /* ACTION_WATERING_CAN_RAISE */ PLAYER_ANIM_WATERING_CAN_RAISE,
        /* ACTION_WATERING_CAN_CHARGE */ PLAYER_ANIM_WATERING_CAN_CHARGE,
        /* ACTION_WATERING_CAN_USE */ PLAYER_ANIM_WATERING_CAN_USE,
        /* ACTION_WATERING_CAN_REFILL */ PLAYER_ANIM_WATERING_CAN_REFILL,
        /* ACTION_ANIMAL_DRUG_USE */ PLAYER_ANIM_ANIMAL_DRUG_USE,
        /* ACTION_BELL_USE */ PLAYER_ANIM_BELL_USE,
        /* ACTION_SEEDS_USE */ PLAYER_ANIM_SEEDS_USE,
        /* ACTION_CATTLE_SEED_USE */ PLAYER_ANIM_CATTLE_SEED_USE,
        /* ACTION_SHEEP_SEED_USE */ PLAYER_ANIM_SHEEP_SEED_USE,
        /* ACTION_IDLE */ 0,
        /* ACTION_WALK */ 0,
        /* ACTION_RUN */ 0,
    };

    switch (action) {
    case ACTION_IDLE:
        return idle_anim[GameState::s_instance->motion_set];
    case ACTION_WALK:
        return walk_anim[GameState::s_instance->motion_set];
    case ACTION_RUN:
        return run_anim[GameState::s_instance->motion_set];
    case ACTION_JUMP:
        return jump_anim[GameState::s_instance->motion_set];
    case ACTION_GIVE:
        return PLAYER_ANIM_THROW;
    case ACTION_PUT_BACK:
    case ACTION_PUT_IN:
    case ACTION_TAKE_OUT:
        return PLAYER_ANIM_PUT_IN;
    }
    return command_anim[action];
}

/* The motion file (PlayerMotionFile) with an action's animation, -1 to keep the loaded one. */
int Player::action_command_motion(int action)
{
    int result = -1;
    u8 slot;

    switch (action) {
    case ACTION_ITEM_RAISE:
    case ACTION_PUT_BACK:
    case ACTION_TAKE_OUT:
        result = PLAYER_MOTION_RAISE;
        break;
    case ACTION_HORSE_MOUNT:
        result = PLAYER_MOTION_HORSE;
        break;
    case ACTION_IDLE:
        if (GameState::s_instance->motion_set == MOTION_SET_HOLDING) {
            break;
        }
        if (on_horseback())
            break;
    /* fall through */
    case ACTION_EQUIP:
    case ACTION_HORSE_DISMOUNT: {
        slot = GameState::s_instance->toolbar_slot_selected();
        if (slot == TOOLBAR_SLOT_NONE) {
            break;
        }
        ItemStack stack = *GameState::s_instance->toolbar_slot(slot);
        if (stack.is_empty()) {
            break;
        }
        result = (signed char)item_motion(stack.item_id);
        break;
    }
    case ACTION_SICK:
        result = PLAYER_MOTION_SICK;
        break;
    }
    return result;
}

/* The motion file (PlayerMotionFile) of a tool's item id: the seeds share one, and any other item
 * gives the Hoe's. */
PlayerMotionFile Player::item_motion(unsigned int item)
{
    PlayerMotionFile result = PLAYER_MOTION_HOE;

    switch (item) {
    case ITEM_SICKLE:
        result = PLAYER_MOTION_SICKLE;
        break;
    case ITEM_HOE:
        result = PLAYER_MOTION_HOE;
        break;
    case ITEM_AXE:
        result = PLAYER_MOTION_AXE;
        break;
    case ITEM_HAMMER:
        result = PLAYER_MOTION_HAMMER;
        break;
    case ITEM_WATERING_CAN:
        result = PLAYER_MOTION_WATERING_CAN;
        break;
    case ITEM_FISHING_ROD:
        result = PLAYER_MOTION_FISHING_ROD;
        break;
    case ITEM_BRUSH:
        result = PLAYER_MOTION_BRUSH;
        break;
    case ITEM_MILKER:
        result = PLAYER_MOTION_MILK_MACHINE;
        break;
    case ITEM_CLIPPER:
        result = PLAYER_MOTION_HAIR_CLIP;
        break;
    case ITEM_BELL:
        result = PLAYER_MOTION_BELL;
        break;
    case ITEM_ANIMAL_MEDICINE:
        result = PLAYER_MOTION_ANIMAL_DRUG;
        break;
    case ITEM_COW_MIRACLE_POTION:
        result = PLAYER_MOTION_CATTLE_SEED;
        break;
    case ITEM_SHEEP_MIRACLE_POTION:
        result = PLAYER_MOTION_SHEEP_SEED;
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
        result = PLAYER_MOTION_SEED;
        break;
    }
    return result;
}

/* The cell sequence of an animation: its only one (0) for eating, collapsing, the tired and the
 * sleep animations; one of four by the facing for the tools; else `sequence`, one of the eight
 * facings. ACTION_GIVE and ACTION_TAKE_OUT use the file's second bank of sequences,
 * ACTION_PUT_BACK its third. */
int Player::motion_sequence(int animation, int sequence, int action)
{
    int angle;

    switch (animation) {
    case PLAYER_ANIM_EQUIP:
    case PLAYER_ANIM_EAT:
    case PLAYER_ANIM_COLLAPSE:
    case PLAYER_ANIM_TIRED_10:
    case PLAYER_ANIM_TIRED_20:
    case PLAYER_ANIM_TIRED_50:
    case PLAYER_ANIM_IDLE_LONG:
    case PLAYER_ANIM_SLEEP:
    case PLAYER_ANIM_SICK:
    case PLAYER_ANIM_SEEDS_USE:
        sequence = 0;
        break;
    case PLAYER_ANIM_WALK_BLOCKED:
    case PLAYER_ANIM_AXE_RAISE:
    case PLAYER_ANIM_AXE_CHARGE:
    case PLAYER_ANIM_AXE_USE:
    case PLAYER_ANIM_FISHING_STRIKE:
    case PLAYER_ANIM_FISHING_REEL_IN_CATCH:
    case PLAYER_ANIM_FISHING_REEL_IN:
    case PLAYER_ANIM_FISHING_IDLE:
    case PLAYER_ANIM_FISHING_ROD_USE:
    case PLAYER_ANIM_HAMMER_RAISE:
    case PLAYER_ANIM_HAMMER_CHARGE:
    case PLAYER_ANIM_HAMMER_USE:
    case PLAYER_ANIM_HOE_RAISE:
    case PLAYER_ANIM_HOE_CHARGE:
    case PLAYER_ANIM_HOE_USE:
    case PLAYER_ANIM_HORSE_RUN:
    case PLAYER_ANIM_HORSE_WALK:
    case PLAYER_ANIM_SICKLE_RAISE:
    case PLAYER_ANIM_SICKLE_CHARGE:
    case PLAYER_ANIM_SICKLE_USE:
    case PLAYER_ANIM_ANIMAL_DRUG_USE:
    case PLAYER_ANIM_BELL_USE:
    case PLAYER_ANIM_BRUSH_RAISE:
    case PLAYER_ANIM_BRUSH_CHARGE:
    case PLAYER_ANIM_BRUSH_USE:
    case PLAYER_ANIM_CATTLE_SEED_USE:
    case PLAYER_ANIM_CLIPPER_RAISE:
    case PLAYER_ANIM_CLIPPER_CHARGE:
    case PLAYER_ANIM_CLIPPER_USE:
    case PLAYER_ANIM_MILKER_RAISE:
    case PLAYER_ANIM_MILKER_CHARGE:
    case PLAYER_ANIM_MILKER_USE:
    case PLAYER_ANIM_SHEEP_SEED_USE:
    case PLAYER_ANIM_WATERING_CAN_RAISE:
    case PLAYER_ANIM_WATERING_CAN_CHARGE:
    case PLAYER_ANIM_WATERING_CAN_REFILL:
    case PLAYER_ANIM_WATERING_CAN_USE:
        angle = GameState::s_instance->player_facing_angle;
        if (angle > ANGLE_315 || angle <= ANGLE_45) {
            sequence = FACING_QUARTER_DOWN;
        } else if (angle <= ANGLE_135) {
            sequence = FACING_QUARTER_RIGHT;
        } else if (angle <= ANGLE_225) {
            sequence = FACING_QUARTER_UP;
        } else {
            sequence = FACING_QUARTER_LEFT;
        }
        break;
    }
    if (action == ACTION_GIVE) {
        return (signed char)(sequence + PLAYER_SEQUENCE_BANK_GIVE);
    }
    if (action == ACTION_TAKE_OUT) {
        return (signed char)(sequence + PLAYER_SEQUENCE_BANK_GIVE);
    }
    return action == ACTION_PUT_BACK ? (signed char)(sequence + PLAYER_SEQUENCE_BANK_PUT_BACK)
                                     : sequence;
}

/* Whether the player holds a charged tool up. */
bool Player::is_tool_charging()
{
    switch (anim) {
    case PLAYER_ANIM_AXE_CHARGE:
    case PLAYER_ANIM_HAMMER_CHARGE:
    case PLAYER_ANIM_HOE_CHARGE:
    case PLAYER_ANIM_SICKLE_CHARGE:
    case PLAYER_ANIM_BRUSH_CHARGE:
    case PLAYER_ANIM_CLIPPER_CHARGE:
    case PLAYER_ANIM_MILKER_CHARGE:
    case PLAYER_ANIM_WATERING_CAN_CHARGE:
        return true;
    default:
        return false;
    }
}

/* Whether the player is still raising a tool. */
bool Player::is_tool_raising()
{
    switch (anim) {
    case PLAYER_ANIM_AXE_RAISE:
    case PLAYER_ANIM_HAMMER_RAISE:
    case PLAYER_ANIM_HOE_RAISE:
    case PLAYER_ANIM_SICKLE_RAISE:
    case PLAYER_ANIM_BRUSH_RAISE:
    case PLAYER_ANIM_CLIPPER_RAISE:
    case PLAYER_ANIM_MILKER_RAISE:
    case PLAYER_ANIM_WATERING_CAN_RAISE:
        return true;
    default:
        return false;
    }
}

/* Whether the next command may start before the animation ends: the walks, the runs and the fishing
 * strike never end by themselves. */
bool Player::anim_state_allows_update()
{
    switch (anim) {
    case PLAYER_ANIM_WALK_BLOCKED:
    case PLAYER_ANIM_RUN:
    case PLAYER_ANIM_WALK:
    case PLAYER_ANIM_FISHING_STRIKE:
    case PLAYER_ANIM_HORSE_RUN:
    case PLAYER_ANIM_HORSE_WALK:
    case PLAYER_ANIM_HOLDING_RUN:
    case PLAYER_ANIM_HOLDING_WALK:
        return true;
    default:
        return false;
    }
}

/* Count down to the moment an action takes effect and then do its work once, in front of the
 * player: take its Stamina, start the tool's swing over the cells (the Axe, the Hammer, the
 * Sickle and the Hoe also hit the first animal in front; in the rice field only a charged Hoe with
 * a Yellow Wonderful tills), tend the animals or sow. The Fishing Rod and the refill have no such
 * work. Every use then earns a rancher point and the Purple Wonderfuls' pay, and makes its
 * sound. */
void Player::pending_use_update()
{
    int angle;

    if (pending_use == ACTION_NONE) {
        return;
    }
    pending_use_frames = pending_use_frames - 1;
    if (pending_use_frames > 0) {
        return;
    }
    action_stamina_cost(pending_use);
    angle = facing_quarter_set(GameState::s_instance->player_facing_angle);
    VecFx32 offset = {0};
    offset.x = FX_SinCosTable_[(angle >> 4) * 2];
    offset.z = FX_SinCosTable_[(angle >> 4) * 2 + 1];
    VEC_MultAdd(FRONT_CELL_DISTANCE, &offset, pos(), &offset);

    switch (pending_use) {
    case ACTION_FISHING_ROD_USE:
    case ACTION_WATERING_CAN_REFILL:
        break;
    case ACTION_AXE_USE:
    case ACTION_HAMMER_USE:
    case ACTION_SICKLE_USE:
        front_action_rect_scan();
        if (field_scene_ptr->ground != 0) {
            field_scene_ptr->ground->take_requested = true;
        }
    /* fall through */
    case ACTION_WATERING_CAN_USE:
        tool_swing.begin(&offset, GameState::s_instance->selected_tool(), facing_quarter,
                         swing_charged != 0);
        break;
    case ACTION_HOE_USE:
        front_action_rect_scan();
        if (field_scene_ptr->ground != 0 && field_scene_ptr->ground->point_in_area(&offset) &&
            field_scene_ptr->map3d != 0 && field_scene_ptr->map3d->type == MAP_RICE_FIELD_AREA) {
            s8 charged;

            field_scene_ptr->ground->take_requested = true;
            ItemStack stack = *GameState::s_instance->toolbar_slot(
                GameState::s_instance->toolbar_slot_selected());

            if (stack.yellow != 0 && (charged = swing_charged) != 0) {
                tool_swing.begin(&offset, GameState::s_instance->selected_tool(), facing_quarter,
                                 charged != 0);
            }
        } else {
            tool_swing.begin(&offset, GameState::s_instance->selected_tool(), facing_quarter,
                             swing_charged != 0);
        }
        break;
    case ACTION_BRUSH_USE:
        brush_use();
        break;
    case ACTION_MILKER_USE:
        milker_use();
        break;
    case ACTION_CLIPPER_USE:
        clipper_use();
        break;
    case ACTION_BELL_USE:
        bell_scan();
        break;
    case ACTION_SEEDS_USE:
        crop_plant_from_toolbar(&offset);
        break;
    }
    GameState::s_instance->stat_add_clamped(STAT_RANCHER_POINTS, 1);
    purple_wonderful_payout();
    tool_use_stream_play(pending_use);
    pending_use = ACTION_NONE;
    pending_use_frames = 0;
    swing_charged = 0;
}

void Player::pending_use_set(int action, char delay)
{
    pending_use = action;
    pending_use_frames = delay;
}

/* Turn the player to `angle`, on horseback to the nearest quarter; not in the middle of an
 * action. A new facing turns the cells and the charge effect, moves the charged tool's target
 * marks and renews the water's edge. */
void Player::face_angle(int angle)
{
    static const s8 facing_by_octant[FACING_COUNT] = {0, 7, 6, 5, 4, 3, 2, 1};
    switch (anim) {
    case PLAYER_ANIM_WALK_BLOCKED:
    case PLAYER_ANIM_RUN:
    case PLAYER_ANIM_IDLE:
    case PLAYER_ANIM_WALK:
    case PLAYER_ANIM_AXE_CHARGE:
    case PLAYER_ANIM_HAMMER_CHARGE:
    case PLAYER_ANIM_HOE_CHARGE:
    case PLAYER_ANIM_HORSE_RUN:
    case PLAYER_ANIM_HORSE_IDLE:
    case PLAYER_ANIM_HORSE_WALK:
    case PLAYER_ANIM_HOLDING_RUN:
    case PLAYER_ANIM_HOLDING_IDLE:
    case PLAYER_ANIM_HOLDING_WALK:
    case PLAYER_ANIM_SICKLE_CHARGE:
    case PLAYER_ANIM_BRUSH_CHARGE:
    case PLAYER_ANIM_CLIPPER_CHARGE:
    case PLAYER_ANIM_MILKER_CHARGE:
    case PLAYER_ANIM_WATERING_CAN_CHARGE:
        break;
    default:
        return;
    }

    if (MOTION_SET_HORSE == GameState::s_instance->motion_set) {
        angle = facing_quarter_set(angle);
    }
    s32 x = FX_SinCosTable_[(angle >> 4) * 2];
    s32 z = FX_SinCosTable_[(angle >> 4) * 2 + 1];
    int dir = facing_by_octant[((angle + ANGLE_22_5) & 0xffff) / ANGLE_45];
    GameState::s_instance->player_facing_angle = angle;
    facing.x = x;
    facing.y = 0;
    facing.z = z;
    facing_direction = dir;
    if (prev_facing_direction == facing_direction) {
        return;
    }
    cell_sequence_set(motion_sequence((s8)anim, facing_direction, ACTION_NONE));
    prev_facing_direction = facing_direction;
    if (is_tool_charging()) {
        target_marks_update(0);
    }
    if (charge_effect != 0) {
        charge_effect->set_cell_sequence(
            (u16)motion_sequence((s8)anim, facing_direction, ACTION_NONE));
    }
    water_edge_stale = 1;
}

/* This frame's walk by the stylus's distance from the player: a walk, slower against an
 * obstacle, or a run (always one under force_touch_move). A horse goes at the plain scale,
 * without the Turbo Shoes. */
void Player::move_gait_set(int stylus_distance)
{
    s32 scale;
    s32 step;

    if (action_in_progress != 0) {
        return;
    }
    scale = on_horseback() ? FX32_ONE : walk_scale;
    if (stylus_distance >= RUN_STYLUS_DISTANCE || force_touch_move) {
        step = FX_Mul(scale, RUN_STEP);
        move_step = step;
        gait_requested = ACTION_RUN;
    } else {
        gait_requested = ACTION_WALK;
        if (walk_obstructed()) {
            step = FX_Mul(scale, WALK_OBSTRUCTED_STEP);
            move_step = step;
        } else {
            step = FX_Mul(scale, WALK_STEP);
            move_step = step;
        }
    }
    moving = 1;
}

/* One frame of the walk: a step along the facing, 1.5 times as long on horseback, around the
 * map's walls and the ground's cells, taken back when an animal does not give way. Then the
 * footsteps, the ridden or carried animal, and the new gait's animation when the gait has
 * changed. */
void Player::move_update()
{
    VecFx32 start = *pos();
    VecFx32 next = *pos();
    int step;
    int i;
    int jump_frame;
    FieldScene *scene;

    /* Blocked by a field object, the player stays put but the footstep timer runs: step sounds
     * and Pedometer steps go on. */
    if (moving != 0 && inhabitant_in_front()) {
        footstep_timer_update();
    } else if (moving != 0 && !inhabitant_in_front()) {
        step =
            (int)(((long long)move_step * FX_F32_TO_FX32(on_horseback() ? 1.5f : 1.0f) + 0x800) >>
                  12);
        if ((s8)bound_walking == 0) {
            scene = field_scene_ptr;
            if (scene->ground == 0 ||
                (scene->ground != 0 && scene->map3d != 0 && !scene->ground->point_in_area(&next))) {
                VecFx32 at = *pos();
                at.y += FX32_CONST(0.5);
                field_scene_ptr->map3d->move_resolve(&at, &facing, step, &next);
                next.y = 0;
            } else {
                VEC_MultAdd(step, &facing, pos(), &next);
            }
            ground_walk_resolve(pos(), &next);
        } else {
            VEC_MultAdd(step, &facing, pos(), &next);
        }
        if (walk_obstructed()) {
            VecFx32 delta;

            VEC_Subtract(&next, &start, &delta);
            i = AnimalManager::instance()->animals_push_in_box(pick_box_build(false), &delta);
            if (i != WALK_STEP_MOVED) {
                next = start;
            }
            if (!GameState::s_instance->held_item.holds_item()) {
                gait_requested = ACTION_WALK_BLOCKED;
            }
        }
        set_pos(&next);
        footstep_timer_update();
    } else {
        footstep_timer = 0;
    }
    if (on_horseback()) {
        AnimalPoseId pose = ANIMAL_POSE_STAND;
        VecFx32 zero;

        memset(&zero, 0, sizeof(zero));
        switch (anim) {
        case PLAYER_ANIM_HORSE_RUN:
            pose = ANIMAL_POSE_RUN;
            break;
        case PLAYER_ANIM_HORSE_WALK:
            pose = ANIMAL_POSE_WALK;
            break;
        }
        animal->walk_step(&zero, pose);
        if (anim != PLAYER_ANIM_HORSE_DISMOUNT && anim != PLAYER_ANIM_HORSE_MOUNT) {
            animal->set_pos(pos());
        }
    }
    i = is_carrying_animal(held_stack());
    if (i != 0) {
        int x;
        int y;
        int z;
        VecFx32 held;

        memset(&held, 0, sizeof(held));
        animal->walk_step(&held, ANIMAL_POSE_STAND);
        z = pos()->z;
        y = pos()->y + FX32_CONST(10);
        x = pos()->x;
        held.x = x;
        held.y = y;
        held.z = z;
        /* On the hop's first frame jump_timer is still PLAYER_JUMP_FRAMES, one row past the
         * table's end; what lies there adds nothing. */
        jump_frame = jump_timer;
        if (jump_frame > 0) {
            held.y += FX_F32_TO_FX32(held_object_height_table[jump_frame]);
        }
        animal->set_pos(&held);
    }
    if (gait_current != requested_gait()) {
        if (action_in_progress == 0) {
            PlayerActionRingEntry record;

            action_ring_entry_init(&record, gait_requested);
            action_ring_command_execute(&record);
            gait_current = gait_requested;
            water_edge_spawn();
        }
        animal_pick_reset();
    }
    moving = 0;
    gait_requested = ACTION_IDLE;
}

/* Whether something on the ground keeps the player from landing at a point:
 * Ground::point_blocks_step's rules. */
inline bool Player::ground_blocks_landing(VecFx32 *point)
{
    Ground *ground = field_scene_ptr->ground;
    int index = ground->index_at_point(point);

    if (!ground->is_cell_index_at(index))
        return false;
    switch (ground->type_at_point(point)) {
    case CROP_GRASS:
    case CROP_WEEDS1:
    case CROP_WEEDS2:
        return false;
    case CROP_NONE:
        return (ground->cell_attr_at(index) & FIELD_ATTR_OBSTACLE);
    }
    if (ground->cell_stage_at(index) == 0 && ground->cell_hp_at_index(index) == 0)
        return false;
    if (ground->cell_stage_at(index) == 0 && crop_type_is_fruit_tree(ground->cell_type_at(index)))
        return false;
    return true;
}

/* A step on the ground's cells: slide along or push out of a blocking cell. If the step was
 * blocked, try to hop over the cell, else repeat until nothing blocks, at most
 * WALK_PROBE_RETRIES times. */
void Player::ground_walk_resolve(VecFx32 *from, VecFx32 *to)
{
    Ground *ground;
    VecFx32 probe_point = *to;
    s8 crop_type;
    int i;

    ground = field_scene_ptr->ground;
    if (ground == 0) {
        return;
    }
    if (!ground->point_in_area(&probe_point)) {
        return;
    }
    if (ground_step_resolve(from, to, to, &crop_type)) {
        if (obstacle_jump_try(crop_type)) {
            return;
        }
    }
    for (i = 0; i < WALK_PROBE_RETRIES; i++) {
        if (!ground_step_resolve(from, to, to, &crop_type)) {
            return;
        }
    }
}

/* Keep a step from `from` to `to` out of the blocking ground cells (Ground::point_blocks_step);
 * whether it moved `out`. *crop_type gets what stands on the cell at `to`. From a free cell the
 * step slides: along an axis that is blocked it stops 0.1 units short of the cell. From inside a
 * blocking cell the player is pushed out towards a free side (ground_push_out). */
bool Player::ground_step_resolve(VecFx32 *from, VecFx32 *to, VecFx32 *out, s8 *crop_type)
{
    u32 blocked_sides;
    u32 i;
    Ground *ground;
    VecFx32 point = *to;
    VecFx32 delta;

    ground = field_scene_ptr->ground;
    *crop_type = ground->cell_type(ground->index_at_point(&point));
    if (!ground->point_in_area(&point))
        return false;
    if (!ground->point_blocks_step(&point))
        return false;
    if (ground->index_at_point(&point) < 0)
        return false;
    VEC_Subtract(to, from, &delta);
    if (ground->point_in_area(from) && !ground->point_blocks_step(from)) {
        int dx = to->x - from->x;
        int dz = to->z - from->z;
        bool blocked_x;
        bool blocked_z;
        VecFx32 step_x = {0, 0, 0};

        step_x.x = to->x + dx / 2;
        step_x.z = from->z;
        VecFx32 step_z = {0, 0, 0};

        step_z.x = from->x;
        step_z.z = to->z + dz / 2;
        blocked_x = ground->point_in_area(&step_x);
        if (blocked_x)
            blocked_x = ground->point_blocks_step(&step_x);
        blocked_z = ground->point_in_area(&step_z);
        if (blocked_z)
            blocked_z = ground->point_blocks_step(&step_z);
        if (blocked_x || blocked_z) {
            if (blocked_x) {
                RegionBox region = ground_cell_region_at(&step_x);

                if (delta.x < 0)
                    out->x = region.right + FX32_CONST(0.1);
                else if (delta.x > 0)
                    out->x = region.left - FX32_CONST(0.1);
                else
                    out->x = from->x;
            }
            if (blocked_z) {
                RegionBox region = ground_cell_region_at(&step_z);

                if (delta.z < 0)
                    out->z = region.bottom + FX32_CONST(0.1);
                else if (delta.z > 0)
                    out->z = region.top - FX32_CONST(0.1);
                else
                    out->z = from->z;
            }
            return true;
        }
    }
    {
        /* the cells on the four sides of `to` */
        int side_x[] = {-1, 0, 1, 0};
        int side_z[] = {0, -1, 0, 1};
        u32 side_flags[] = {BLOCKED_SIDE_LEFT, BLOCKED_SIDE_TOP, BLOCKED_SIDE_RIGHT,
                            BLOCKED_SIDE_BOTTOM};
        blocked_sides = 0;
        VecFx32 side;

        for (i = 0; i < ARRAY_COUNT(side_x); i++) {
            side.x = to->x + FX_Mul(FX32_CONST(side_x[i]), GROUND_CELL_WIDTH);
            side.y = to->y;
            side.z = to->z + FX_Mul(FX32_CONST(side_z[i]), GROUND_CELL_DEPTH);
            if (ground->point_in_area(&side) && ground->point_blocks_step(&side))
                blocked_sides |= side_flags[i];
        }
        return ground_push_out(from, to, out, blocked_sides);
    }
}

/* ground_push_out: how far short of a blocking cell's edge it sets the point, the up vector, and
 * how far the box grows toward a blocked side. */
const fx32 Player::push_out_margin = FX32_CONST(0.1);
const VecFx32 Player::up_vector = {0, FX32_ONE, 0};
const fx32 Player::push_out_side_grow = FX32_CONST(20);

/* The box of the ground cell at a point. */
RegionBox Player::ground_cell_region_at(VecFx32 *point)
{
    return ground_cell_region(field_scene_ptr->ground->index_at_point(point));
}

/* The box of a ground cell; its position is the cell's middle. */
RegionBox Player::ground_cell_region(int index)
{
    VecFx32 *pos = field_scene_ptr->ground->cell_position(index);
    fx32 half_x = FX_Div(GROUND_CELL_WIDTH, FX32_CONST(2));
    fx32 half_z = FX_Div(GROUND_CELL_DEPTH, FX32_CONST(2));
    fx32 left = pos->x - half_x;
    fx32 top = pos->z - half_z;

    return RegionBox(left, top, left + GROUND_CELL_WIDTH, top + GROUND_CELL_DEPTH);
}

/* Push `to` out of its ground cell, across the edge that the way from `from` crosses; a side
 * whose neighbor blocks too (BlockedSide) is moved so far away that the way does not cross it. */
bool Player::ground_push_out(VecFx32 *from, VecFx32 *to, VecFx32 *out, u32 blocked_sides)
{
    RegionBox region = ground_cell_region_at(to);
    VecFx32 quad[QUAD_CORNERS];
    VecFx32 hit;
    VecFx32 edge_start;
    VecFx32 edge_end;
    VecFx32 edge;
    VecFx32 normal;
    VecFx32 delta;
    fx32 x0;
    fx32 top_z;
    fx32 x1;
    fx32 bottom_z;
    fx32 along_normal;

    x0 = region.left - ((blocked_sides & BLOCKED_SIDE_LEFT) ? push_out_side_grow : 0);
    top_z = region.top - ((blocked_sides & BLOCKED_SIDE_TOP) ? push_out_side_grow : 0);
    x1 = region.right + ((blocked_sides & BLOCKED_SIDE_RIGHT) ? push_out_side_grow : 0);
    bottom_z = region.bottom + ((blocked_sides & BLOCKED_SIDE_BOTTOM) ? push_out_side_grow : 0);

    quad[QUAD_LEFT_TOP].x = x0;
    quad[QUAD_LEFT_TOP].y = 0;
    quad[QUAD_LEFT_TOP].z = top_z;
    quad[QUAD_LEFT_BOTTOM].x = x0;
    quad[QUAD_LEFT_BOTTOM].y = 0;
    quad[QUAD_LEFT_BOTTOM].z = bottom_z;
    quad[QUAD_RIGHT_BOTTOM].x = x1;
    quad[QUAD_RIGHT_BOTTOM].y = 0;
    quad[QUAD_RIGHT_BOTTOM].z = bottom_z;
    quad[QUAD_RIGHT_TOP].x = x1;
    quad[QUAD_RIGHT_TOP].y = 0;
    quad[QUAD_RIGHT_TOP].z = top_z;

    if (quad_edge_cross(&hit, &edge_start, &edge_end, from, to, quad)) {
        VEC_Subtract(&edge_end, &edge_start, &edge);
        VEC_CrossProduct(&edge, &up_vector, &normal);
        VEC_Normalize(&normal, &normal);
        VEC_Subtract(&hit, to, &delta);
        along_normal = VEC_DotProduct(&normal, &delta);
        VEC_MultAdd(along_normal + push_out_margin, &normal, to, out);
        return true;
    }
    return false;
}

/* Start the walk to the bed: a tenth of the way each frame. */
void Player::bed_walk_start()
{
    static const VecFx32 bed = {FX32_CONST(-20.1), 0, FX32_CONST(-31.9)};
    const float steps = 10.0f;
    int distance;

    VEC_Subtract(&bed, pos(), &bed_walk_direction);
    bed_walk_speed = VEC_Mag(&bed_walk_direction);
    distance = bed_walk_speed;
    bed_walk_speed = FX_F32_TO_FX32(((float)distance) / 4096.0f / steps);
    VEC_Normalize(&bed_walk_direction, &bed_walk_direction);
    bed_walk_timer = PLAYER_SHORT_MOVE_FRAMES;
}

/* One step to the bed. */
void Player::bed_walk_step()
{
    VecFx32 next;

    if (bed_walk_timer <= 0) {
        return;
    }
    VEC_MultAdd(bed_walk_speed, &bed_walk_direction, pos(), &next);
    set_pos(&next);
    bed_walk_timer -= 1;
}

/* Go on when the player has fallen or lain down: the collapse's scene or the night. */
void Player::sleep_anim_end_check()
{
    if (active_cell_animating() || sleep_started != 0) {
        return;
    }
    if (is_minigame_active()) {
        return;
    }
    switch (anim) {
    case PLAYER_ANIM_COLLAPSE:
        sleep_started = 1;
        no_night_rest = false;
        player_collapse_handle();
        break;
    case PLAYER_ANIM_SLEEP:
        sleep_started = 1;
        no_night_rest = false;
        field_scene_ptr->start_event(EVENT_SLEEP, 0, 0, 0, 0, 0, 0, 0);
        break;
    }
}

/* Whether the player is still up at 06:00: the day has turned, they have not slept, and nothing
 * keeps them busy (fishing, a script of its own, does not count). */
bool Player::is_up_all_night()
{
    if (action_busy() || (field_scene_ptr->is_running() &&
                          (unsigned int)(anim - PLAYER_ANIM_FISHING_STRIKE) >
                              PLAYER_ANIM_FISHING_ROD_USE - PLAYER_ANIM_FISHING_STRIKE)) {
        return false;
    }
    static const Clock cutoff = {6, 0};

    if (calendar_day_advanced() && sleep_started == 0) {
        Clock *now = game_clock_get();
        int reached =
            game_clock_hhmm_to_seconds(cutoff.v) <= game_clock_hhmm_to_seconds(&now->hour);

        if (reached) {
            return true;
        }
    }
    return false;
}

/* Whether midnight has passed since the last sleep. */
bool calendar_day_advanced(void)
{
    GameDate saved;
    GameDate now;

    saved = GameState::s_instance->last_day_change_date;
    game_date_get(&now);
    return game_date_to_day_index(&saved) < game_date_to_day_index(&now);
}

/* A player still up at 06:00 falls asleep where they stand: off the horse or with the carried
 * animal put down first, then EVENT_SLEEP. Not while they are busy, in a script or in an animal
 * minigame. */
void Player::up_all_night_check()
{
    static const Clock cutoff = {6, 0};
    GameDate today;

    if (collapsing)
        return;
    if (action_busy())
        return;
    if (field_scene_ptr->is_running())
        return;
    game_date_get(&today);
    int day_advanced = game_date_to_day_index(&GameState::s_instance->last_day_change_date) <
                       game_date_to_day_index(&today);
    if (!day_advanced)
        return;
    if (sleep_started != 0)
        return;
    Clock *now = game_clock_get();
    int reached = game_clock_hhmm_to_seconds(cutoff.v) <= game_clock_hhmm_to_seconds(&now->hour);
    if (!reached)
        return;
    if (is_minigame_active())
        return;
    if (on_horseback()) {
        action_ring_queue_command(ACTION_HORSE_DISMOUNT, 0, 0, -1, 0, EVENT_NONE);
        return;
    }
    if (is_carrying_animal(held_stack())) {
        held_item_stow();
        return;
    }
    sleep_started = 1;
    no_night_rest = true;
    field_scene_ptr->start_event(EVENT_SLEEP, 0, 0, 0, 0, 0, 0, 0);
}

/* The shipping income, paid once a day at 17:00. */
void Player::shipping_income_payout()
{
    static const Clock payout_time = {17, 0};
    static const Clock midnight = {0, 0};
    Clock *now;
    int payout;
    bool reached;
    u32 money;

    if (GameState::s_instance->play_flags & PLAY_INCOME_PAID)
        return;

    now = game_clock_get();
    payout = game_clock_hhmm_to_seconds(payout_time.v);
    reached = payout <= game_clock_hhmm_to_seconds(&now->hour);
    if (!reached)
        return;

    GameState::s_instance->income_paid_set(1);

    /* Only the wallet clamps: the ledger and the records' shipment value still take the whole
     * pending_income, and the part over GAME_COUNTER_MAX is lost from the wallet. */
    /* BUG: with less money than a negative pending_income takes, the wallet jumps to
     * 1,000,000,000 G: the sum is unsigned, wraps, and is then clamped. The bin takes whatever is
     * thrown into it, and each piece of an item without a price (a seed bag) counts -1 G. The
     * payout in night_sleep_apply does the same. */
    money = GameState::s_instance->money + GameState::s_instance->pending_income;
    if (money > GAME_COUNTER_MAX)
        money = GAME_COUNTER_MAX;
    GameState::s_instance->money = money;
    GameState::s_instance->ledger_day_add(GameState::s_instance->pending_income, 0);
    RecordsObject::s_instance->shipment_value_add(GameState::s_instance->pending_income);
    GameState::s_instance->pending_income = 0;
}

/* Hop over the ground cell ahead while running: whether the player did. Trees, big stones and
 * rocks are too high, and there must be room to land just past the cell. Not on horseback, nor
 * while another action or a tap waits. */
bool Player::obstacle_jump_try(s8 crop_type)
{
    switch (crop_type) {
    case CROP_PEACH:
    case CROP_BANANA:
    case CROP_ORANGE:
    case CROP_APPLE:
    case CROP_GRAPE:
    case CROP_BIG_STONE:
    case CROP_ROCK:
        return false;
    }
    if (gait_requested == ACTION_WALK || on_horseback() || jump_timer > 0 ||
        action_ring_read != action_ring_write || action_state != PLAYER_TAP_NONE)
        return false;

    static const fx32 reach = FX_Mul(GROUND_CELL_DEPTH, FX32_CONST(1.1));
    VecFx32 point;

    VEC_MultAdd(reach, &facing, pos(), &point);
    if (!point_clear(pos(), &point))
        return false;
    jump_start(&point);
    action_ring_queue_command(ACTION_JUMP, 0, 0, -1, 0, EVENT_NONE);
    return true;
}

/* Start a hop to `destination`: a quarter of the way in each of its last four frames. */
void Player::jump_start(VecFx32 *destination)
{
    const float steps = 4.0f;
    int distance;

    VEC_Subtract(destination, pos(), &jump_direction);
    jump_speed = VEC_Mag(&jump_direction);
    distance = jump_speed;
    jump_speed = FX_F32_TO_FX32(((float)distance) / 4096.0f / steps);
    VEC_Normalize(&jump_direction, &jump_direction);
    jump_timer = PLAYER_JUMP_FRAMES;
}

/* One frame of the hop, which leaves the water. */
void Player::jump_step()
{
    const float moving_frames = 4.0f;
    VecFx32 next;

    if (jump_timer <= 0) {
        return;
    }
    if (collapsed != 0) {
        return;
    }
    if (((float)jump_timer) <= moving_frames) {
        VEC_MultAdd(jump_speed, &jump_direction, pos(), &next);
        set_pos(&next);
    }
    jump_timer -= 1;
    if (water_edge_effect != 0) {
        water_edge_effect->release = 1;
        water_edge_effect = 0;
    }
}

/* Start the move onto the horse: a tenth of the way each frame. */
void Player::horse_mount_start()
{
    const float steps = 10.0f;
    int distance;

    VEC_Subtract(animal->pos(), pos(), &horse_move_direction);
    horse_move_speed = VEC_Mag(&horse_move_direction);
    distance = horse_move_speed;
    if (distance > 0) {
        horse_move_speed = FX_F32_TO_FX32(((float)distance) / 4096.0f / steps);
        VEC_Normalize(&horse_move_direction, &horse_move_direction);
    } else {
        horse_move_direction.x = 0;
        horse_move_direction.y = 0;
        horse_move_direction.z = 0;
    }
    horse_mount_timer = PLAYER_SHORT_MOVE_FRAMES;
}

/* One step onto the horse. */
void Player::horse_mount_step()
{
    VecFx32 next;

    if (horse_mount_timer <= 0) {
        return;
    }
    VEC_MultAdd(horse_move_speed, &horse_move_direction, pos(), &next);
    set_pos(&next);
    horse_mount_timer -= 1;
}

/* Get off the horse: seven units behind the player, a sixteenth of the way each frame, or on the
 * spot when that point is blocked. With no animal, take the held mark off every animal. */
void Player::horse_dismount_start()
{
    const float steps = 16.0f;
    int quarter_angle = facing_quarter_set(GameState::s_instance->player_facing_angle);
    VecFx32 point = {0, 0, 0};
    int distance;

    point.x = FX_SinIdx(quarter_angle);
    point.z = FX_CosIdx(quarter_angle);
    VEC_MultAdd(FX32_CONST(-7), &point, pos(), &point);
    /* BUG: only the point is asked for, without the room a walking body keeps from a wall
     * (collision_push_out), so the rider can land closer to a wall than feet can walk. */
    if (animal != 0) {
        if (is_point_blocked(animal->pos(), &point)) {
            horse_move_direction.x = 0;
            horse_move_direction.y = 0;
            horse_move_direction.z = 0;
            horse_move_speed = 0;
        } else {
            VEC_Subtract(&point, pos(), &horse_move_direction);
            horse_move_speed = VEC_Mag(&horse_move_direction);
            distance = horse_move_speed;
            horse_move_speed = FX_F32_TO_FX32(((float)distance) / 4096.0f / steps);
            VEC_Normalize(&horse_move_direction, &horse_move_direction);
        }
    } else {
        horse_move_direction.x = 0;
        horse_move_direction.y = 0;
        horse_move_direction.z = 0;
        horse_move_speed = 0;
        GameState *game_state = GameState::s_instance;
        for (unsigned int i = 0; i < ANIMAL_RECORD_COUNT; i++)
            game_state->animals[i].clear_mark(ANIMAL_MARK_HELD);
    }
    horse_dismount_timer = PLAYER_DISMOUNT_FRAMES;
}

/* One step off the horse; at the end it is let go. */
void Player::horse_dismount_step()
{
    VecFx32 next;

    if (horse_dismount_timer <= 0) {
        return;
    }
    VEC_MultAdd(horse_move_speed, &horse_move_direction, pos(), &next);
    set_pos(&next);
    horse_dismount_timer -= 1;
    if (horse_dismount_timer == 0) {
        AnimalActorBase *held_animal = animal;

        if (held_animal != 0) {
            held_animal->let_go(0);
        }
        animal_set(0);
    }
}

/* Whether nothing stands at `point`. On the ground's cells neither the point nor those a little
 * farther along the way from `from` may lie on a blocking cell; elsewhere no forage may be near
 * and no inhabitant stand there. */
bool Player::point_clear(VecFx32 *from, VecFx32 *point)
{
    static const fx32 step = FX32_CONST(0.7);
    VecFx32 probe = *point;

    if (field_scene_ptr->ground != 0 && field_scene_ptr->ground->point_in_area(&probe)) {
        VecFx32 delta;

        if (ground_blocks_landing(&probe))
            return false;
        VEC_Subtract(point, from, &delta);
        VecFx32 along_x;
        along_x.x = delta.x;
        along_x.y = 0;
        along_x.z = 0;
        if (VEC_Mag(&along_x) > 0) {
            VecFx32 ahead;

            VEC_Normalize(&along_x, &along_x);
            VEC_MultAdd(step, &along_x, point, &ahead);
            if (ground_blocks_landing(&ahead))
                return false;
        }
        VecFx32 along_z;
        along_z.x = 0;
        along_z.y = 0;
        along_z.z = delta.z;
        if (VEC_Mag(&along_z) != 0) {
            VecFx32 ahead;

            VEC_Normalize(&along_z, &along_z);
            VEC_MultAdd(step, &along_z, point, &ahead);
            if (ground_blocks_landing(&ahead))
                return false;
        }
    } else {
        if (ForageManager::instance()->breakable_near(point, 0))
            return false;

        ObjectPool *pool = g_object_manager.pool[POOL_INHABITANT];
        ObjectNode *node;

        for (node = ((ObjectNode *)pool->live_head)->next; node != (ObjectNode *)pool->live_head;
             node = node->next) {
            if (((FieldObject *)node)->in_reach(point))
                return false;
        }
    }
    return true;
}

/* One frame of a carried animal's way down, a fall that ends at toss_landing. */
void Player::animal_toss_update()
{
    static const VecFx32 still = {0, 0, 0};

    if (animal_in_flight == 0)
        return;
    animal->walk_step(&still, ANIMAL_POSE_STAND);
    VecFx32 pos = *animal->pos();
    toss_speed_y += TOSS_GRAVITY;
    VecFx32 next = *animal->pos();
    next.y -= FX_F32_TO_FX32(toss_speed_y);
    if (next.y <= 0) {
        animal->set_pos(&toss_landing);
        animal->let_go(0);
        animal_set(0);
        animal_in_flight = 0;
        return;
    }
    pos.x += FX_F32_TO_FX32(toss_speed_x);
    pos.y -= FX_F32_TO_FX32(toss_speed_y);
    pos.z += FX_F32_TO_FX32(toss_speed_z);
    animal->set_pos(&pos);
}

/* The animal tools and medicines: each works on the animals in the box in front of the player. */
void Player::brush_use()
{
    RegionBox region = pick_box_build(false);

    AnimalManager::instance()->animals_brush_in_box(&region, swing_charged != 0);
}

void Player::milker_use()
{
    RegionBox region = pick_box_build(false);

    AnimalManager::instance()->animals_milk_in_box(&region, swing_charged != 0);
}

void Player::clipper_use()
{
    RegionBox region = pick_box_build(false);

    AnimalManager::instance()->animals_shear_in_box(&region, swing_charged != 0);
}

void Player::miracle_potion_use()
{
    RegionBox region = pick_box_build(false);

    AnimalManager::instance()->animals_miracle_potion_in_box(&region);
}

void Player::medicine_use()
{
    RegionBox region = pick_box_build(false);

    AnimalManager::instance()->animals_medicine_in_box(&region);
}

/* The bell: the animals that hear it come to the player. */
void Player::bell_scan()
{
    RegionBox region = pick_box_build(false);

    AnimalManager::instance()->animals_call_by_bell(&region);
}

void Player::front_action_rect_scan()
{
    RegionBox region = pick_box_build(false);

    AnimalManager::instance()->animals_tool_hit_in_box(&region, swing_charged != 0);
}

void Player::animal_set(AnimalActorBase *held_animal)
{
    animal = held_animal;
}

/* On a touch press, the touched animal near the player runs its action
 * (AnimalManager::animal_touch_poll); true when that started an event. */
bool Player::animal_pick_poll()
{
    RegionBox region = pick_box_build(true);

    return AnimalManager::instance()->animal_touch_poll(&region);
}

/* Whether an animal is in the way of a walking player. */
bool Player::walk_obstructed()
{
    VecFx32 delta;

    if (on_horseback()) {
        return false;
    }
    if (gait_requested != ACTION_WALK) {
        return false;
    }
    memset(&delta, 0, sizeof(delta));
    RegionBox box = pick_box_build(false);
    return AnimalManager::instance()->animals_push_in_box(box, &delta) != 0;
}

/* Stop pushing the animals in front. */
void Player::animal_pick_reset()
{
    AnimalManager::instance()->animals_push_stop();
}

/* The box in front of the player for the animals: the tools' and the push's. A charged animal
 * tool's Blue and Red Wonderfuls make it larger; the Axe's, the Hammer's, the Hoe's and the
 * Sickle's do not. */
RegionBox Player::pick_box_build(bool raw_angle)
{
    /* One byte for two uses: first whether to take the raw facing angle, then whether the box
     * grows. */
    u8 flag = raw_angle;
    static const fx32 half_width = FX_Div(GROUND_CELL_WIDTH, FX32_CONST(2));
    static const fx32 half_depth = FX_Div(GROUND_CELL_DEPTH, FX32_CONST(2));
    static const fx32 margin = FX32_ONE;
    /* No code reads these two; which function they belong to is not known. */
    static const fx32 unused_length = FX32_CONST(0.692);
    static const int unused_count = 7;
    static const int grow_scale = 2;
    int angle;
    s32 left, top, right, bottom;

    if (flag) {
        angle = GameState::s_instance->player_facing_angle;
    } else {
        angle = facing_quarter_set(GameState::s_instance->player_facing_angle);
    }
    s32 sin = FX_SinIdx(angle);
    s32 cos = FX_CosIdx(angle);
    VecFx32 ahead = {0, 0, 0};
    flag = 0;
    ahead.x = sin;
    ahead.z = cos;
    if (swing_charged != 0)
        flag = 1;
    VEC_MultAdd(FRONT_CELL_DISTANCE, &ahead, pos(), &ahead);
    left = ahead.x - half_width;
    right = ahead.x + half_width;
    top = ahead.z - half_depth;
    bottom = ahead.z + half_depth;
    switch (pending_use) {
    case ACTION_AXE_USE:
    case ACTION_HAMMER_USE:
    case ACTION_HOE_USE:
    case ACTION_SICKLE_USE:
        flag = 0;
        break;
    }
    if (flag && GameState::s_instance->toolbar_slot_selected() != TOOLBAR_SLOT_NONE) {
        GameState *game_state = GameState::s_instance;
        ItemStack *tool = game_state->toolbar_slot(game_state->toolbar_slot_selected());
        int ahead_grow = tool->red * grow_scale;
        int side_grow = tool->blue * grow_scale;

        switch (facing_quarter) {
        case FACING_QUARTER_DOWN:
            left -= side_grow * half_width;
            right += side_grow * half_width;
            bottom += ahead_grow * half_depth;
            break;
        case FACING_QUARTER_LEFT:
            left -= ahead_grow * half_width;
            top -= side_grow * half_depth;
            bottom += side_grow * half_depth;
            break;
        case FACING_QUARTER_UP:
            top -= ahead_grow * half_depth;
            left -= side_grow * half_width;
            right += side_grow * half_width;
            break;
        case FACING_QUARTER_RIGHT:
            right += ahead_grow * half_width;
            top -= side_grow * half_depth;
            bottom += side_grow * half_depth;
            break;
        }
    } else {
        left -= margin;
        top -= margin;
        right += margin;
        bottom += margin;
    }
    return RegionBox(left, top, right, bottom);
}

/* Whether the player carries the dog, a chick or a chicken in the hands (`animal` alone may be
 * the horse they ride). */
bool Player::is_carrying_animal(ItemStack *stack)
{
    if (animal != 0 && stack_is_animal(stack))
        return true;
    return false;
}

/* Whether a stack is an animal carried as an item. */
bool Player::stack_is_animal(ItemStack *stack)
{
    unsigned short id = stack->item_id;

    return (unsigned short)(id + (unsigned short)-ITEM_DOG) <=
           ITEM_CHICKEN - ITEM_DOG; /* ITEM_DOG to ITEM_CHICKEN, in 16 bits */
}

/* Does nothing. */
void Player::animal_follow_step_touch_noop()
{
}

/* Show the item just equipped above the player for a moment. */
void Player::equipped_item_show()
{
    u8 slot;

    slot = GameState::s_instance->toolbar_slot_selected();
    ItemStack stack = *GameState::s_instance->toolbar_slot(slot);
    VecFx32 at = *pos();
    at.y += FX32_CONST(11);
    new (g_object_manager.pool[POOL_ITEM])
        Item(stack, &at, 0, 0, EQUIPPED_ITEM_SHOW_DELAY, EQUIPPED_ITEM_SHOW_FRAMES);
    equip_display_pending = false;
}

void Player::watering_can_refill()
{
    static const u8 capacity_by_orange[] = {50, 100, 150, 200, 250, 250, 0, 0};
    u8 slot;

    slot = GameState::s_instance->toolbar_slot_selected();
    ItemStack stack = *GameState::s_instance->toolbar_slot(slot);
    stack.water = capacity_by_orange[stack.orange];
    GameState::s_instance->toolbar_slot_store(&stack, slot);
}

/* Sow the selected bag: around the player's own square, a mushroom spore on the square in front
 * (`point`). */
void Player::crop_plant_from_toolbar(VecFx32 *point)
{
    Ground *ground;
    u8 slot;
    int crop_type;

    /* BUG: Golden Lumber or a rock of the mine can come to lie on the ranch, sown out of a slot that
     * holds no seeds. The slot is read when the sowing takes effect, 19 game frames after the press,
     * and nothing asks whether it still holds seeds. The wait of a cancelled pick-up (action_cancel
     * leaves ring_wait as it is) puts the sowing off and lets another slot be selected before it.
     * The item's number then stands for the thing put on the farmer's own square: a Tomato gives
     * Golden Lumber, Seaweed the mine's copper rock. */
    slot = GameState::s_instance->toolbar_slot_selected();
    ItemStack stack = *GameState::s_instance->toolbar_slot(slot);
    crop_type = stack.item_id - ITEM_TURNIP_SEEDS;
    VecFx32 plant_point = *pos();
    plant_point.z -= FX32_CONST(1.5);
    ground = field_scene_ptr->ground;
    if (ground != 0) {
        if (crop_type >= CROP_WEEDS1) { /* not a seed: a thing to put down */
            int index = ground->index_at_point(&plant_point);
            ground->object_place_if_free(index, crop_type, false);
        } else if (crop_type >= CROP_SHIITAKE && crop_type <= CROP_MATSUTAKE) {
            ground->tool_op_run_at_point(point, FIELD_OP_PLANT, crop_type);
        } else {
            ground->tool_op_run_at_point(&plant_point, FIELD_OP_PLANT, crop_type);
        }
    }
    /* One bag is used whatever was sown: out of season, on untilled soil or on sown squares
     * nothing grows and the bag is still gone. */
    stack.count--;
    if (stack.count == 0) {
        stack.reset();
        target_marks_hide();
    }
    GameState::s_instance->toolbar_slot_store(&stack, slot);
    if (toolbar_ctx.slot_is_empty(slot)) {
        GameState::s_instance->toolbar_slot_selected_set(TOOLBAR_SLOT_NONE);
        GameState::s_instance->toolbar_slot_clear(slot);
        toolbar_ctx.slot_teardown((signed char)slot);
        toolbar_ctx.circle_sequences_set();
    }
}

/* Mark the squares the selected tool would reach: the animal tools with tool_range_grid where
 * animals live, once charged; the others with the ground's target marks. */
void Player::target_marks_update(bool preview)
{
    if (GameState::s_instance->toolbar_slot_selected() == TOOLBAR_SLOT_NONE)
        return;
    GameState *game = GameState::s_instance;
    ItemStack stack = *game->toolbar_slot(game->toolbar_slot_selected());

    switch (stack.item_id) {
    case ITEM_BRUSH:
    case ITEM_MILKER:
    case ITEM_CLIPPER: {
        bool placed = false;
        Map3d *map3d = field_scene_ptr->map3d;

        if (map3d != 0) {
            MapId type = map3d->type;

            if ((type == MAP_STABLE_ROOM || type == MAP_BARN_SMALL_ROOM ||
                 type == MAP_BARN_MEDIUM_ROOM || type == MAP_BARN_XL_ROOM ||
                 type == MAP_COOP_SMALL_ROOM || type == MAP_COOP_MEDIUM_ROOM ||
                 type == MAP_COOP_XL_ROOM || type == MAP_RANCH_AREA) &&
                !preview) {
                int angle = facing_quarter_set(GameState::s_instance->player_facing_angle);
                VecFx32 offset = {0, 0, 0};

                offset.x = FX_SinIdx(angle);
                offset.z = FX_CosIdx(angle);
                VEC_MultAdd(FRONT_CELL_DISTANCE, &offset, pos(), &offset);
                {
                    GameState *game = GameState::s_instance;

                    tool_range_grid->show(
                        &offset, game->toolbar_slot(game->toolbar_slot_selected()), facing_quarter);
                }
                placed = true;
            }
        }
        if (placed)
            return;
        target_marks_hide();
        break;
    }
    default: {
        if (field_scene_ptr->ground == 0)
            return;
        {
            int angle = facing_quarter_set(GameState::s_instance->player_facing_angle);
            VecFx32 offset = {0, 0, 0};

            offset.x = FX_SinIdx(angle);
            offset.z = FX_CosIdx(angle);
            VEC_MultAdd(FRONT_CELL_DISTANCE, &offset, pos(), &offset);
            {
                GameState *game = GameState::s_instance;
                Ground *ground = field_scene_ptr->ground;

                ground->target_marks_show(&offset,
                                          game->toolbar_slot(game->toolbar_slot_selected()),
                                          facing_quarter, preview);
            }
        }
        break;
    }
    }
}

void Player::target_marks_hide()
{
    if (field_scene_ptr->ground != 0)
        field_scene_ptr->ground->target_marks_hide();
    tool_range_grid->hide_all();
}

/* Whether a dug-up ladder or stairs (`find`) lies on the cell at a point. */
inline bool Player::mine_find_dug_up_at(VecFx32 *point, MineFind find)
{
    Ground *ground = field_scene_ptr->ground;
    int index = ground->index_at_point(point);

    if (ground->is_cell_index(index) && ground->has_buried(index) == 1 &&
        (ground->cell_attr(index) & FIELD_ATTR_TILLED) != 0 && ground->buried_find(index) == find)
        return true;
    return false;
}

/* Whether a pitfall lies at a point, with no rock on it. */
inline bool Player::pitfall_at(VecFx32 *point)
{
    Ground *ground = field_scene_ptr->ground;
    int index = ground->index_at_point(point);

    if (!ground->is_cell_index(index))
        return false;
    if (crop_type_is_mine_rock(ground->cell_type(index)))
        return false;
    return ground->has_buried(ground->index_at_point(point)) &&
           ground->buried_find(ground->index_at_point(point)) == MINE_FIND_HOLE;
}

/* What the player stands on in the mine. The ladder up, the stairs down and a pitfall (which opens)
 * each start their event once. The latch clears when the player has left the cell. */
void Player::mine_floor_events_update()
{
    if (action_busy()) {
        return;
    }
    if (field_scene_ptr->is_running()) {
        return;
    }
    if (field_scene_ptr->map3d == 0) {
        return;
    }
    if (field_scene_ptr->ground != 0 && field_scene_ptr->ground->area_is_mine()) {
        if (!action_busy()) {
            if (!ladder_latch) {
                if (mine_find_dug_up_at(pos(), MINE_FIND_LADDER)) {
                    ladder_latch = true;
                    action_ring_queue_command(ACTION_CANCEL, 0, 0, -1, 0, EVENT_NONE);
                    action_ring_clear();
                    field_scene_ptr->mine_ladder_event();
                }
            } else if (!mine_find_dug_up_at(pos(), MINE_FIND_LADDER)) {
                ladder_latch = false;
            }

            if (!pitfall_latch) {
                if (pitfall_at(pos())) {
                    action_ring_queue_command(ACTION_CANCEL, 0, 0, -1, 0, EVENT_NONE);
                    action_ring_clear();
                    VecFx32 *player_pos = pos();
                    Ground *ground = field_scene_ptr->ground;
                    ground->till(ground->index_at_point(player_pos), -1);
                    field_scene_ptr->mine_descend_event(true);
                    RecordsObject::s_instance->mine_pitfall_finder_add(1);
                }
            } else if (!pitfall_at(pos())) {
                pitfall_latch = false;
            }

            if (!stairs_latch) {
                if (mine_find_dug_up_at(pos(), MINE_FIND_STAIRS)) {
                    stairs_latch = true;
                    action_ring_queue_command(ACTION_CANCEL, 0, 0, -1, 0, EVENT_NONE);
                    action_ring_clear();
                    field_scene_ptr->mine_descend_event(false);
                }
            } else if (!mine_find_dug_up_at(pos(), MINE_FIND_STAIRS)) {
                stairs_latch = false;
            }
        }
        script_event_under_update();
    } else {
        script_event_under_update();
    }
}

/* Stepping onto one of the map's event targets runs its script event, once until the player
 * leaves it; not while the map is changing. */
void Player::script_event_under_update()
{
    Map3d *map3d = field_scene_ptr->map3d;
    int event = map3d->script_event_under(pos());

    if (script_event_under == event) {
        return;
    }
    script_event_under = event;
    if (event < 0) {
        return;
    }
    if (field_scene_ptr->map3d->change_map) {
        return;
    }
    action_ring_clear();
    field_scene_ptr->start_event((EventId)event, 0, 0, 0, 0, 0, 0, 0);
}

/* Whether an inhabitant stands right in front of the player. */
bool Player::inhabitant_in_front()
{
    VecFx32 point;
    VecFx32 *player_pos;
    ObjectPool *pool;
    ObjectNode *sentinel;
    ObjectNode *node;

    player_pos = pos();
    VEC_MultAdd(FX32_CONST(1.5), &facing, player_pos, &point);

    pool = g_object_manager.pool[POOL_INHABITANT];
    sentinel = (ObjectNode *)pool->live_head;
    for (node = sentinel->next; node != pool->live_head; node = node->next) {
        if (((FieldObject *)node)->in_reach(&point)) {
            return true;
        }
    }
    return false;
}

/* Set facing_quarter from an angle; returns the quarter's middle angle. */
int Player::facing_quarter_set(int angle)
{
    int quarter_angle;

    if (angle > ANGLE_315 || angle <= ANGLE_45) {
        facing_quarter = FACING_QUARTER_DOWN;
        quarter_angle = 0;
    } else if (angle <= ANGLE_135) {
        facing_quarter = FACING_QUARTER_RIGHT;
        quarter_angle = ANGLE_90;
    } else if (angle <= ANGLE_225) {
        facing_quarter = FACING_QUARTER_UP;
        quarter_angle = ANGLE_180;
    } else {
        facing_quarter = FACING_QUARTER_LEFT;
        quarter_angle = ANGLE_270;
    }
    return quarter_angle;
}

/* The player cannot start a new action. */
bool Player::action_busy()
{
    if (action_in_progress != 0 && !is_tool_charging() || collapsed != 0 || jump_timer > 0 ||
        animal_in_flight != 0) {
        return true;
    }
    return false;
}

/* The night: Stamina for the hours slept until 06:00, and more, with a later morning, for a
 * player who went to bed hungry; after a collapse only the empty gauge's refill and a little of the
 * other, and after a collapse past midnight neither of the two. Then the unpaid shipping income,
 * the next date and its weather, the animals' time outdoors, and the morning's clock. */
void Player::night_sleep_apply()
{
    int bonus;
    int hours;
    bool same_day = 0;

    /* up_all_night_check's 06:00 sleep has set no_night_rest already: a night up gets no sleep
     * stamina and no sleep-in, and the date (already turned) does not step again. */
    if (!no_night_rest) {
        GameDate today;
        game_date_get(&today);
        if (game_date_to_day_index(&GameState::s_instance->last_day_change_date) ==
            game_date_to_day_index(&today))
            same_day = 1;
    }
    bonus = SLEEP_STAMINA_BASE;
    if (GameState::s_instance->stat_get(STAT_COLLAPSED_AFTER_MIDNIGHT) != 0) {
        no_night_rest = true;
    } else if (GameState::s_instance->stamina <= 0) {
        GameState::s_instance->stamina_set(GameState::s_instance->stamina + COLLAPSE_REFILL);
        GameState::s_instance->fullness_set(GameState::s_instance->fullness +
                                            COLLAPSE_REFILL_OTHER);
        no_night_rest = true;
        bonus = 0;
    } else if (GameState::s_instance->fullness <= 0) {
        GameState::s_instance->stamina_set(GameState::s_instance->stamina + COLLAPSE_REFILL_OTHER);
        GameState::s_instance->fullness_set(GameState::s_instance->fullness + COLLAPSE_REFILL);
        no_night_rest = true;
        bonus = 0;
    }
    static const Clock wake_time = {6, 0};
    Clock slept = {0, 0};
    Clock wake = {6, 0};
    static const Clock end_time = {24, 0};
    hours = 0;
    if (!no_night_rest) {
        if (same_day) {
            const Clock *current = game_clock_get();
            int end_seconds = game_clock_hhmm_to_seconds(end_time.v);
            Clock remaining;
            remaining =
                game_clock_seconds_to_hhmm(end_seconds - game_clock_hhmm_to_seconds(current->v));
            slept.hm = remaining.hm;
            Clock total;
            total = game_clock_seconds_to_hhmm(game_clock_hhmm_to_seconds(slept.v) +
                                               game_clock_hhmm_to_seconds(wake_time.v));
            slept.hm = total.hm;
            hours = slept.hour + (slept.minute > 0 ? 1 : 0);
        } else {
            bool before_wake = game_clock_hhmm_to_seconds(game_clock_get()->v) <=
                               game_clock_hhmm_to_seconds(wake_time.v);
            if (before_wake) {
                const Clock *current = game_clock_get();
                int wake_seconds = game_clock_hhmm_to_seconds(wake_time.v);
                Clock remaining;
                remaining = game_clock_seconds_to_hhmm(wake_seconds -
                                                       game_clock_hhmm_to_seconds(current->v));
                slept.hm = remaining.hm;
                hours = slept.hour + (slept.minute > 0 ? 1 : 0);
            }
        }
        GameState::s_instance->stamina_set(GameState::s_instance->stamina +
                                           (s16)(bonus + hours * SLEEP_STAMINA_PER_HOUR));
        GameState *state = GameState::s_instance;
        s16 fullness = state->fullness;
        int extra;
        if (fullness >= SLEEP_IN_FULLNESS_2H) {
            extra = 0;
        } else if (fullness >= SLEEP_IN_FULLNESS_4H) {
            wake.hour = DAY_START_HOUR + SLEEP_IN_2H;
            extra = SLEEP_IN_2H * SLEEP_STAMINA_PER_HOUR;
        } else if (fullness >= SLEEP_IN_FULLNESS_6H) {
            wake.hour = DAY_START_HOUR + SLEEP_IN_4H;
            extra = SLEEP_IN_4H * SLEEP_STAMINA_PER_HOUR;
        } else {
            wake.hour = DAY_START_HOUR + SLEEP_IN_6H;
            extra = SLEEP_IN_6H * SLEEP_STAMINA_PER_HOUR;
        }
        state->stamina_set(extra + state->stamina);
    }
    if (!(GameState::s_instance->play_flags & PLAY_INCOME_PAID)) {
        u32 money = GameState::s_instance->money + GameState::s_instance->pending_income;
        if (money > GAME_COUNTER_MAX)
            money = GAME_COUNTER_MAX;
        GameState::s_instance->money = money;
        GameState::s_instance->ledger_day_add(GameState::s_instance->pending_income, 0);
        RecordsObject::s_instance->shipment_value_add(GameState::s_instance->pending_income);
        GameState::s_instance->pending_income = 0;
    }
    GameState::s_instance->income_paid_set(0);
    GameState::s_instance->ledger_season_add();
    if (GameState::s_instance->stat_get(STAT_COLLAPSED_AFTER_MIDNIGHT) == 0 && same_day)
        game_date_advance_days(1);
    weather_forecast_shift_day();
    animals_outdoor_time_add(game_clock_hhmm_to_seconds(slept.v));
    game_clock_set(&wake);
    GameDate today;
    game_date_get(&today);
    {
        GameDate *saved = &GameState::s_instance->last_day_change_date;

        saved->year = today.year;
        saved->season = today.season;
        saved->day = today.day;
        saved->weekday = today.weekday;
    }
    gauge_bars_reset();
}

/* Reset both gauge bars and the stamina drain checkpoint. */
void Player::gauge_bars_reset()
{
    Clock clock;
    Clock *drain_clock;

    stamina_gauge_reset();
    memset(&clock, 0, sizeof(clock));
    drain_clock = &GameState::s_instance->stamina_drain_clock;
    drain_clock->hour = clock.hour;
    drain_clock->minute = clock.minute;
    fullness_gauge_reset();
}

/* Where the Stamina bar's next step is. */
void Player::stamina_gauge_reset()
{
    GameState *game_state = GameState::s_instance;
    float ratio;

    ratio = ((float)game_state->stamina) /
            ((float)((unsigned short)(game_state->stamina_base + game_state->stamina_bonus)));
    if (0.5f < ratio)
        game_state->stamina_bar = 0.5f;
    else if (0.2f < ratio)
        game_state->stamina_bar = 0.2f;
    else if (0.1f < ratio)
        game_state->stamina_bar = 0.1f;
    else
        game_state->stamina_bar = 0.0f;
}

/* Where the Fullness bar's next step is. The Fullness drain starts again from its smallest step,
 * so eating puts it off. */
void Player::fullness_gauge_reset()
{
    GameState *game_state = GameState::s_instance;
    float ratio;

    ratio = ((float)game_state->fullness) /
            ((float)((unsigned short)(game_state->fullness_base + game_state->fullness_bonus)));
    /* BUG: no 0.1 level, unlike stamina_gauge_reset: with Fullness between 10 % and 20 % here
     * (after eating, or when the bars are reset) the bar starts at 0.0, so the Fullness 10 %
     * tired step (ACTION_TIRED_10) never plays before the collapse. */
    if (0.5f < ratio)
        game_state->fullness_bar = 0.5f;
    else if (0.2f < ratio)
        game_state->fullness_bar = 0.2f;
    else
        game_state->fullness_bar = 0.0f;
    fullness_drain_reset();
    GameState::s_instance->fullness_drain_steps = 0;
}

/* The next Fullness drain is due in FULLNESS_DRAIN_HOURS; the hours run on past 24 after
 * midnight. */
void fullness_drain_reset(void)
{
    Clock next_drain = *game_clock_get();
    Clock *due;

    if (calendar_day_advanced()) {
        next_drain.hour += HOURS_PER_DAY;
    }
    next_drain.hour += FULLNESS_DRAIN_HOURS;
    due = &GameState::s_instance->fullness_drain_clock;
    due->hour = next_drain.hour;
    due->minute = next_drain.minute;
}

/* Take an action's Stamina: a tool's, the Bell's, the seeds' or the refill's, less the tool's
 * Green Wonderfuls; more from 22:00 to 06:00, and outdoors by the weather, most in snow,
 * blizzards and typhoons (a sunny day costs one too). */
void Player::action_stamina_cost(int action)
{
    static const Clock night_start = {22, 0};
    static const Clock midnight = {0, 0};
    static const Clock night_end = {6, 0};
    static const s8 weather_cost[WEATHER_COUNT] = {
        /* WEATHER_SUNNY */ -1,
        /* WEATHER_CLEAR */ 0,
        /* WEATHER_CLOUDY */ 0,
        /* WEATHER_RAIN */ -2,
        /* WEATHER_DRIZZLE */ -1,
        /* WEATHER_SNOW */ -3,
        /* WEATHER_TYPHOON */ -3,
        /* WEATHER_BLIZZARD */ -3,
    };
    IOH_CHECK_COUNT(weather_cost, WEATHER_COUNT);
    Clock clock;
    short cost = 0;
    u8 slot;
    int change;

    switch (action) {
    /* Only pending_use_update and SCRIPT_CMD_FISH_STAMINA_COST come here, so the reel-in without
     * a catch, Medicine and the Miracle Potions cost no Stamina. */
    case ACTION_FISHING_REEL_IN_CATCH:
    case ACTION_FISHING_REEL_IN:
    case ACTION_WATERING_CAN_REFILL:
    case ACTION_ANIMAL_DRUG_USE:
    case ACTION_BELL_USE:
    case ACTION_SEEDS_USE:
    case ACTION_CATTLE_SEED_USE:
    case ACTION_SHEEP_SEED_USE:
        cost -= STAMINA_COST_LIGHT;
        break;
    case ACTION_AXE_USE:
    case ACTION_HAMMER_USE:
    case ACTION_HOE_USE:
    case ACTION_SICKLE_USE:
    case ACTION_BRUSH_USE:
    case ACTION_CLIPPER_USE:
    case ACTION_MILKER_USE:
    case ACTION_WATERING_CAN_USE:
        cost -= STAMINA_COST_TOOL;
        break;
    default:
        return;
    }

    slot = GameState::s_instance->toolbar_slot_selected();
    if (slot != TOOLBAR_SLOT_NONE) {
        ItemStack stack = *GameState::s_instance->toolbar_slot(slot);
        change = stack.green;
        if (change != 0) {
            cost = (short)(cost + change);
            if (cost > 0) {
                cost = 0;
            }
        }
    }

    /* The night and weather extras come after the Green clamp: three Greens make a use free only
     * by day and where the weather adds nothing. */
    clock = *game_clock_get();
    change = game_clock_hhmm_to_seconds(night_start.v) <= game_clock_hhmm_to_seconds(clock.v);
    if (change) {
        cost = (short)(cost - STAMINA_COST_EVENING);
    } else {
        change = game_clock_hhmm_to_seconds(clock.v) < game_clock_hhmm_to_seconds(night_end.v);
        if (change) {
            cost = (short)(cost - STAMINA_COST_LATE_NIGHT);
        }
    }

    if (field_scene_ptr->map3d != 0 && field_scene_ptr->map3d->type <= MAP_AREA_LAST) {
        cost = (short)(cost + weather_cost[weather_get(0)]);
    }

    GameState::s_instance->stamina_set(cost + GameState::s_instance->stamina);
}

/* The Stamina bar steps down when the Stamina has fallen to it: returns the action that shows
 * it, ACTION_NONE for none. */
PlayerAction Player::stamina_gauge_step_down()
{
    PlayerAction action = ACTION_NONE;
    GameState *game_state = GameState::s_instance;

    if (game_state->stamina > 0) {
        float ratio =
            ((float)game_state->stamina) /
            ((float)((unsigned short)(game_state->stamina_base + game_state->stamina_bonus)));

        if (ratio <= game_state->stamina_bar) {
            if (game_state->stamina_bar == 0.5f) {
                game_state->stamina_bar = 0.2f;
                action = ACTION_TIRED_50;
            } else if (game_state->stamina_bar == 0.2f) {
                game_state->stamina_bar = 0.1f;
                action = ACTION_TIRED_20;
            } else if (game_state->stamina_bar == 0.1f) {
                game_state->stamina_bar = 0.0f;
                action = ACTION_TIRED_10;
            }
        }
    } else {
        action = ACTION_COLLAPSE;
    }
    return action;
}

/* The same for the fullness bar; a step sets fullness_gauge_stepped. */
PlayerAction Player::fullness_gauge_step_down()
{
    PlayerAction action = ACTION_NONE;
    GameState *game_state = GameState::s_instance;

    if (game_state->fullness > 0) {
        float ratio =
            ((float)game_state->fullness) /
            ((float)((unsigned short)(game_state->fullness_base + game_state->fullness_bonus)));

        if (ratio <= game_state->fullness_bar) {
            if (game_state->fullness_bar == 0.5f) {
                game_state->fullness_bar = 0.2f;
                fullness_gauge_stepped = true;
                action = ACTION_TIRED_50;
            } else if (game_state->fullness_bar == 0.2f) {
                game_state->fullness_bar = 0.1f;
                fullness_gauge_stepped = true;
                action = ACTION_TIRED_20;
            } else if (game_state->fullness_bar == 0.1f) {
                game_state->fullness_bar = 0.0f;
                fullness_gauge_stepped = true;
                action = ACTION_TIRED_10;
            }
        }
    } else {
        fullness_gauge_stepped = true;
        action = ACTION_COLLAPSE;
    }
    return action;
}

/* What the gauges do each frame: they drain, and the player shows it when a bar has stepped
 * down, or collapses when a gauge is empty. */
void Player::gauges_update()
{
    PlayerActionRingEntry record;
    PlayerAction tired_action;
    PlayerAction fullness_action;

    if (action_busy()) {
        return;
    }
    if (field_scene_ptr->is_running()) {
        return;
    }
    night_stamina_drain_update();
    fullness_drain_update();
    tired_action = stamina_gauge_step_down();
    fullness_action = fullness_gauge_step_down();
    /* Keeps the worse step, the lower PlayerAction (ACTION_COLLAPSE, then ACTION_TIRED_10 ..
     * _50, ACTION_NONE last); both bars have stepped already, so the other step never plays. */
    if (tired_action >= fullness_action) {
        tired_action = fullness_action;
    }
    if (tired_action == ACTION_NONE) {
        return;
    }
    /* The bar has stepped already: a tired step taken while the hands hold something or while
     * riding never plays. */
    if (tired_action != ACTION_COLLAPSE) {
        if (GameState::s_instance->held_item.holds_item()) {
            return;
        }
        if (on_horseback()) {
            return;
        }
    }
    action_ring_clear();
    if (tired_action == ACTION_COLLAPSE) {
        collapsing = 1;
        held_item_stow();
        if (on_horseback()) {
            action_ring_queue_command(ACTION_HORSE_DISMOUNT, 0, 0, -1, 0, EVENT_NONE);
        } else if (is_tool_charging()) {
            action_ring_queue_command(ACTION_CANCEL, 0, 0, -1, 0, EVENT_NONE);
        }
    }
    action_ring_entry_init(&record, tired_action);
    action_ring_push(&record);
    if (tired_action == ACTION_COLLAPSE) {
        return;
    }
    action_ring_entry_init(&record, ACTION_IDLE);
    action_ring_push(&record);
}

/* A player up after midnight loses Stamina at 00:00, 02:00, 04:00 and 06:00. */
void Player::night_stamina_drain_update()
{
    Clock clock;
    GameDate date;
    Clock *drain_clock;
    int delta;

    game_date_get(&date);
    {
        bool later_day = game_date_to_day_index(&GameState::s_instance->last_day_change_date) <
                         game_date_to_day_index(&date);
        if (!later_day) {
            return;
        }
    }
    {
        Clock *now = game_clock_get();
        bool drain_due = game_clock_hhmm_to_seconds(GameState::s_instance->stamina_drain_clock.v) <=
                         game_clock_hhmm_to_seconds(&now->hour);
        if (!drain_due) {
            return;
        }
    }
    memset(&clock, 0, sizeof(clock));
    drain_clock = &GameState::s_instance->stamina_drain_clock;
    delta = 0;
    switch (GameState::s_instance->stamina_drain_clock.hour) {
    case NIGHT_CHECKPOINT_MIDNIGHT:
        clock.hour = NIGHT_CHECKPOINT_2AM;
        drain_clock->hour = clock.hour;
        drain_clock->minute = clock.minute;
        delta -= NIGHT_DRAIN_MIDNIGHT;
        break;
    case NIGHT_CHECKPOINT_2AM:
        clock.hour = NIGHT_CHECKPOINT_4AM;
        drain_clock->hour = clock.hour;
        drain_clock->minute = clock.minute;
        delta -= NIGHT_DRAIN_2AM;
        break;
    case NIGHT_CHECKPOINT_4AM:
        clock.hour = NIGHT_CHECKPOINT_6AM;
        drain_clock->hour = clock.hour;
        drain_clock->minute = clock.minute;
        delta -= NIGHT_DRAIN_4AM;
        break;
    /* The checkpoint wraps to 00:00, which the clock has passed: until the night is processed,
     * each further call drains again, -3, -4, -5, -10 in turn. */
    case NIGHT_CHECKPOINT_6AM:
        clock.hour = NIGHT_CHECKPOINT_MIDNIGHT;
        drain_clock->hour = clock.hour;
        drain_clock->minute = clock.minute;
        delta -= NIGHT_DRAIN_6AM;
        break;
    }
    GameState::s_instance->stamina_set(delta + GameState::s_instance->stamina);
}

/* Fullness falls by 1, 2, 3, 4 and FULLNESS_DRAIN_STEADY, two hours apart, then by
 * FULLNESS_DRAIN_STEADY every hour. */
void Player::fullness_drain_update()
{
    short change;
    short fullness;

    Clock now = *game_clock_get();
    if (calendar_day_advanced()) {
        now.hour += HOURS_PER_DAY;
    }
    Clock due = GameState::s_instance->fullness_drain_clock;
    {
        bool drain_due = game_clock_hhmm_to_seconds(due.v) <= game_clock_hhmm_to_seconds(now.v);
        if (!drain_due) {
            return;
        }
    }
    if (GameState::s_instance->fullness_drain_steps < FULLNESS_DRAIN_RAMP_STEPS) {
        due.hour += FULLNESS_DRAIN_HOURS;
        change = -1 - GameState::s_instance->fullness_drain_steps;
    } else {
        due.hour += 1;
        change = -FULLNESS_DRAIN_STEADY;
    }
    GameState *game_state = GameState::s_instance;
    game_state->fullness_drain_clock.hour = due.hour;
    game_state->fullness_drain_clock.minute = due.minute;
    GameState::s_instance->fullness_drain_steps++;
    fullness = GameState::s_instance->fullness;
    fullness = change + fullness;
    GameState::s_instance->fullness_set(fullness);
}

/* After a storage screen has changed the toolbar: a held item whose slot is no longer selected
 * leaves the hand; else the hand takes the slot's count. */
void Player::held_item_sync_from_toolbar()
{
    PlayerActionRingEntry entry;
    u8 slot;

    if (!GameState::s_instance->held_item.holds_item()) {
        return;
    }
    if (stack_is_animal(held_stack())) {
        return;
    }
    if (GameState::s_instance->toolbar_slot_selected() == TOOLBAR_SLOT_NONE) {
        held_item_object->release = 1;
        GameState::s_instance->motion_set = MOTION_SET_ON_FOOT;
        action_ring_entry_init(&entry, ACTION_IDLE);
        action_ring_command_execute(&entry);
        hand_clear();
    } else {
        slot = GameState::s_instance->toolbar_slot_selected();
        if (slot != TOOLBAR_SLOT_NONE) {
            ItemStack stack = *held_stack();

            /* BUG: only the count comes from the slot; the item and its grades stay the hand's, and
             * nothing checks that the slot still holds them. A storage screen (Tool Box,
             * Refrigerator, Cabinet, Beauty Box, Quality Improver) can close with the selected slot
             * emptied (its equipment cell deselects only while its page is shown,
             * BoxItemEquip::deselect): move the held stack by hand from the equipment page into the
             * rucksack, and whatever lies in the slot at the close lends the hand its count. With
             * the rucksack full, key A sends N seeds from the Tool Box into that emptied slot
             * (ConsoleTrunk::first_empty_cell): the hand holds N of its own item, up to 99 from
             * two. Put away, they are real, and the seeds are used up. If the slot stays empty, the
             * hand has the item with a count of 0 (known to speedrunners). N goods bought into the
             * slot ("Equipped" at Chen's) and the Rucksack opened and closed make N of it. Put into
             * the rucksack as it is, the stack of 0 is a free copy of one: Charlie fits it as one
             * Wonderful, and the cook screen makes up to 65535 of a dish from it
             * (CookWindow::count_step); both are known to speedrunners. Thrown, eaten or given, it
             * wraps to 65535 and the toolbar's count digits freeze the game
             * (PlayerEquipmentIcon::count_digits_place). The cook screen cannot leave the hand a
             * stack of 0 this way: the kitchen opens only with the hand empty. */
            stack.count = GameState::s_instance->toolbar_slot(slot)->count;
            held_stack_store(stack, 0);
            held_item_object->stack = stack;
        }
    }
    toolbar_ctx.equipped_slot = GameState::s_instance->toolbar_slot_selected();
}

void Player::eat_item_apply(ItemStack *stack)
{
    int stamina_value;
    int fullness_value;

    stamina_value = (ItemDataBase::instance())
                        ->stamina_scaled(stack->item_id, stack->quality, stack->freshness);
    stamina_value *= stack->count;
    GameState::s_instance->stamina_set(stamina_value + GameState::s_instance->stamina);

    fullness_value = (ItemDataBase::instance())->fullness_scaled(stack->item_id, stack->size);
    fullness_value *= stack->count;
    GameState::s_instance->fullness_set(fullness_value + GameState::s_instance->fullness);

    held_eat_kind = (ItemDataBase::instance())->eat_kind(stack->item_id);
    RecordsObject::s_instance->day_fullness_add(fullness_value);
    stamina_gauge_reset();
    fullness_gauge_reset();
}

void Player::held_eat_kind_update(int from_script)
{
    ItemDataBase *item_db;

    held_from_script = from_script;
    item_db = ItemDataBase::instance();
    held_eat_kind = item_db->eat_kind(held_stack()->item_id);
}

/* Off the horse at once, without the animation. */
void Player::horse_dismount_now()
{
    PlayerActionRingEntry record;

    if (!on_horseback()) {
        return;
    }
    GameState::s_instance->motion_set = MOTION_SET_ON_FOOT;
    action_ring_entry_init(&record, ACTION_IDLE);
    action_ring_command_execute(&record);
    {
        AnimalActorBase *held_animal = animal;

        held_animal->let_go(0);
    }
    animal_set(0);
}

/* Whether the player is drawn in front of the horse: riding, in the later part of mounting, and
 * in dismounting but for its end. */
bool Player::is_drawn_over_horse()
{
    switch (anim) {
    case PLAYER_ANIM_HORSE_RUN:
    case PLAYER_ANIM_HORSE_IDLE:
    case PLAYER_ANIM_HORSE_WALK:
        return true;
    case PLAYER_ANIM_HORSE_MOUNT:
        if (horse_mount_timer < PLAYER_MOUNT_OVER_HORSE_START)
            return true;
        break;
    case PLAYER_ANIM_HORSE_DISMOUNT:
        if (horse_dismount_timer > 1)
            return true;
        break;
    }
    return false;
}

/* Take a carried dog out of the hands and its toolbar slot, without setting it down on the map. */
void Player::held_dog_clear()
{
    ItemStack *stack = held_stack();
    signed char slot;

    if (stack->item_id != ITEM_DOG) {
        return;
    }
    GameState::s_instance->motion_set = MOTION_SET_ON_FOOT;
    GameState::s_instance->held_item.reset();
    slot = GameState::s_instance->toolbar_slot_selected();
    GameState::s_instance->toolbar_slot_selected_set(TOOLBAR_SLOT_NONE);
    GameState::s_instance->toolbar_slot_clear((unsigned char)slot);
    toolbar_ctx.slot_teardown(slot);
    toolbar_ctx.circle_sequences_set();
    animal_set(0);
}

void Player::held_item_object_forget()
{
    held_item_object = 0;
    held_item_is_staged = 0;
}

/* Put a stack in the hand (index 0), or stage it (1): it moves into the hand when the item is
 * next shown. */
void Player::held_stack_store(const ItemStack &stack, int index)
{
    GameState *game_state = GameState::s_instance;

    game_state->held_items[index] = stack;
    held_item_is_staged = (index != 0);
}

ItemStack *Player::held_stack()
{
    return &GameState::s_instance->held_item;
}

/* Show the held item above the player; a staged stack moves into the hand first. */
void Player::held_item_object_create(s8 delay)
{
    bool outdoors;
    Item *item;

    if (held_item_is_staged != 0) {
        GameState::s_instance->held_item = GameState::s_instance->held_item_staged;
        held_item_is_staged = 0;
        GameState::s_instance->held_item_staged.reset();
    }
    outdoors = false;
    if (field_scene_ptr->map3d != 0 && field_scene_ptr->map3d->type <= MAP_AREA_LAST) {
        outdoors = true;
    }
    item = new (g_object_manager.pool[POOL_ITEM])
        Item(*held_stack(), pos(), field_scene_ptr, outdoors, delay, 0);
    held_item_object = item;
    item->follow(this);
}

/* Empty the hand and take the item shown in it away. */
void Player::hand_clear()
{
    if (GameState::s_instance->held_item.holds_item()) {
        GameState::s_instance->held_item.reset();
        if (held_item_object != 0) {
            held_item_object->release = 1;
            held_item_object = 0;
        }
    }
}

/* Throw the held item out of the hand: onto the ground cell under the stylus, or to
 * `destination`. */
void Player::held_item_toss_commit(bool onto_touched_cell, VecFx32 *destination, int landed_life,
                                   bool no_landing, bool no_litter)
{
    if (GameState::s_instance->held_item.holds_item()) {
        if (onto_touched_cell) {
            int index = field_scene_ptr->ground->find_at_touch(&g_touch_x, &g_touch_y);
            Ground *ground = field_scene_ptr->ground;

            held_item_object->toss_onto(destination, ground, index, held_stack(), no_landing,
                                        no_litter);
            held_item_object = 0;
        } else {
            held_item_object->toss(destination, landed_life, no_landing, no_litter);
            held_item_object = 0;
        }
        GameState::s_instance->held_item.reset();
    }
}

void Player::held_item_stash(ItemStack *stack)
{
    stashed_held_item = *stack;
    held_item_stashed = 1;
}

ItemStack *Player::stashed_held_item_take()
{
    held_item_stashed = 0;
    return &stashed_held_item;
}

/* game_date_get into `date`, for use in an expression. */
static inline GameDate *date_now(GameDate *date)
{
    game_date_get(date);
    return date;
}

/* The action's sound. */
void Player::action_sound_dispatch(int id)
{
    switch (id) {
    case ACTION_EAT:
        if (held_eat_kind == EAT_KIND_EAT) {
            sound_stream_start(STRM_EAT, PLAYER_STRM01);
        } else {
            sound_stream_start(STRM_DRINK, PLAYER_STRM01);
        }
        return;
    case ACTION_JUMP:
        sound_play(SEQ_JUMP, SOUND_VOICE_SE);
        return;
    case ACTION_ITEM_RAISE:
        sound_play(SEQ_RAISE, SOUND_VOICE_SE);
        return;
    case ACTION_PUT_IN:
        sound_play(SEQ_PUTIN, SOUND_VOICE_SE);
        return;
    case ACTION_THROW:
        sound_play(SEQ_THROW, SOUND_VOICE_SE);
        return;
    case ACTION_WALK:
        if (sound_voice_is_used(SOUND_VOICE_SE)) {
            return;
        }
        if (map_is_indoor_room()) {
            sound_play(SEQ_WALK_HOUSE, SOUND_VOICE_SE);
            return;
        }
        if (map_is_ranch_building_or_mine()) {
            sound_play(SEQ_WALK, SOUND_VOICE_SE);
            return;
        }
        if (is_on_beach_pier()) {
            sound_play(SEQ_WALK_HOUSE, SOUND_VOICE_SE);
            return;
        }
        {
            GameDate winter;
            GameDate spring;

            /* Snow lies from Winter 1, 06:00, to Spring 1, 06:00: the hours after midnight still
             * count as the night before. The same test stands in footstep_raises_dust and
             * footstep_leaves_print. */
            if (game_date_season_get() == SEASON_WINTER &&
                    (date_now(&winter)->day != 0 || game_clock_get()->hour < 0 ||
                     game_clock_get()->hour >= DAY_START_HOUR) ||
                game_date_season_get() == SEASON_SPRING && date_now(&spring)->day == 0 &&
                    game_clock_get()->hour >= 0 && game_clock_get()->hour < DAY_START_HOUR) {
                if (!position_in_rice_field(pos())) {
                    sound_play(SEQ_WALK_SNOW, SOUND_VOICE_SE);
                    return;
                }
            }
        }
        sound_play(SEQ_WALK, SOUND_VOICE_SE);
        return;
    }
}

/* The sound of a tool as it takes effect; the Axe, the Hammer, the Hoe, the Sickle and the
 * Watering Can have another one for a charged use. The Brush, the Milker and the Clipper have
 * none. */
void Player::tool_use_stream_play(int action)
{
    switch (action) {
    case ACTION_SICKLE_USE:
        sound_stream_start(swing_charged ? STRM_USE_SICKLE_LV2 : STRM_USE_SICKLE, PLAYER_STRM01);
        break;
    case ACTION_HOE_USE:
        sound_stream_start(swing_charged ? STRM_USE_HOE_LV2 : STRM_USE_HOE, PLAYER_STRM01);
        break;
    case ACTION_HAMMER_USE:
        sound_stream_start(swing_charged ? STRM_USE_HAMMER_LV2 : STRM_USE_HAMMER, PLAYER_STRM01);
        break;
    case ACTION_AXE_USE:
        sound_stream_start(swing_charged ? STRM_USE_AXE_LV2 : STRM_USE_AXE, PLAYER_STRM01);
        break;
    case ACTION_WATERING_CAN_USE:
        sound_stream_start(swing_charged ? STRM_USE_WATERING_CAN_LV2 : STRM_USE_WATERING_CAN,
                           PLAYER_STRM01);
        break;
    case ACTION_WATERING_CAN_REFILL:
        sound_stream_start(STRM_WATERING_CAN_SUPPLY, PLAYER_STRM01);
        break;
    case ACTION_SEEDS_USE:
        sound_stream_start(STRM_USE_SEED, PLAYER_STRM01);
        break;
    case ACTION_ANIMAL_DRUG_USE:
    case ACTION_CATTLE_SEED_USE:
    case ACTION_SHEEP_SEED_USE:
        sound_stream_start(STRM_USE_ANIMAL_DRUG, PLAYER_STRM01);
        break;
    case ACTION_FISHING_ROD_USE:
        sound_stream_start(STRM_USE_FISHING_ROD, PLAYER_STRM01);
        break;
    case ACTION_BELL_USE:
        sound_stream_start(STRM_USE_BELL, PLAYER_STRM01);
        break;
    case ACTION_BRUSH_USE:
        break;
    }
}

/* The sound of a tool reaching its charged pose. */
void Player::action_sound_play(int anim)
{
    switch (anim) {
    case PLAYER_ANIM_AXE_CHARGE:
    case PLAYER_ANIM_HAMMER_CHARGE:
    case PLAYER_ANIM_HOE_CHARGE:
    case PLAYER_ANIM_SICKLE_CHARGE:
    case PLAYER_ANIM_BRUSH_CHARGE:
    case PLAYER_ANIM_CLIPPER_CHARGE:
    case PLAYER_ANIM_MILKER_CHARGE:
    case PLAYER_ANIM_WATERING_CAN_CHARGE:
        sound_play(SEQ_RAISE, SOUND_VOICE_SE);
        break;
    }
}

/* Whether the map is the inside of a house or shop, also the church, the tent and the player's
 * house; not the ranch's other buildings or the mines. */
bool Player::map_is_indoor_room()
{
    Map3d *map3d = field_scene_ptr->map3d;

    if (map3d != 0) {
        MapId type = map3d->type;

        if (type >= MAP_ROOM_FIRST && type <= MAP_MY04_ROOM)
            return true;
    }
    return false;
}

/* Whether the map is one of the ranch's buildings or a mine floor. */
bool Player::map_is_ranch_building_or_mine()
{
    Map3d *map3d = field_scene_ptr->map3d;

    if (map3d != 0 && map3d->type >= MAP_STABLE_ROOM)
        return true;
    return false;
}

/* The effect that goes with an action, at the player. A charge's effect runs until the button is
 * let go, so it is returned; 0 for the others. */
Effect *Player::action_effect_spawn(int id)
{
    int effect = -1;
    Effect *result = 0;
    unsigned char endless = 0;

    switch (id) {
    case ACTION_AXE_USE:
        effect = EFFECT_G_AXE_SWING_E;
        break;
    case ACTION_HAMMER_USE:
        effect = EFFECT_G_HAMMER_SWING_E;
        break;
    case ACTION_HOE_USE:
        effect = EFFECT_G_HOE_SWING_E;
        break;
    case ACTION_SICKLE_USE:
        effect = EFFECT_G_SICKLE_SWING_E;
        break;
    case ACTION_ANIMAL_DRUG_USE:
        effect = EFFECT_G_USE_ANIMAL_DRUG_E;
        break;
    case ACTION_CATTLE_SEED_USE:
        effect = EFFECT_G_USE_CATTLE_SEED_E;
        break;
    case ACTION_SHEEP_SEED_USE:
        effect = EFFECT_G_USE_SEEP_SEED_E;
        break;
    case ACTION_SEEDS_USE:
        effect = EFFECT_G_USE_SEED_E;
        break;
    case ACTION_WATERING_CAN_USE:
        effect = EFFECT_G_WATERING_CAN_SWING_E;
        break;
    case ACTION_BELL_USE:
        effect = EFFECT_G_USE_BELL_E;
        break;
    case ACTION_AXE_CHARGE:
        effect = EFFECT_G_AXE_ACCUMULATE_2E;
        endless = 1;
        break;
    case ACTION_HAMMER_CHARGE:
        effect = EFFECT_G_HAMMER_ACCUMULATE_2E;
        endless = 1;
        break;
    case ACTION_HOE_CHARGE:
        effect = EFFECT_G_HOE_ACCUMULATE_2E;
        endless = 1;
        break;
    case ACTION_SICKLE_CHARGE:
        effect = EFFECT_G_SICKLE_ACCUMULATE_2E;
        endless = 1;
        break;
    case ACTION_BRUSH_CHARGE:
        effect = EFFECT_G_BRUSH_ACCUMULATE_2E;
        endless = 1;
        break;
    case ACTION_CLIPPER_CHARGE:
        effect = EFFECT_G_HAIR_CLIP_ACCUMULATE_2E;
        endless = 1;
        break;
    case ACTION_WATERING_CAN_CHARGE:
        effect = EFFECT_G_WATERING_CAN_ACCUMULATE_2E;
        endless = 1;
        break;
    case ACTION_MILKER_CHARGE:
        effect = EFFECT_G_MILK_ACCUMULATE_2E;
        endless = 1;
        break;
    }
    if (effect != -1) {
        EffectManager *manager = EffectManager::instance();

        result = manager->spawn(
            effect, pos()->x, pos()->y, pos()->z, 2, endless, 0,
            (unsigned short)motion_sequence((signed char)anim, facing_direction, ACTION_NONE));
    }
    switch (id) {
    case ACTION_AXE_CHARGE:
    case ACTION_HAMMER_CHARGE:
    case ACTION_HOE_CHARGE:
    case ACTION_SICKLE_CHARGE:
    case ACTION_BRUSH_CHARGE:
    case ACTION_CLIPPER_CHARGE:
    case ACTION_MILKER_CHARGE:
    case ACTION_WATERING_CAN_CHARGE:
        return result;
    }
    return 0;
}

/* Note in the save whether the Pedometer is carried, in the rucksack or the toolbar
 * (TOOLBAR_PEDOMETER_CARRIED). */
void Player::pedometer_carried_update()
{
    static const int containers[] = {CONTAINER_RUCKSACK, CONTAINER_TOOLBAR};
    int container_index = -1;
    unsigned char page = 0;
    unsigned char slot = 0;

    GameState::s_instance->pedometer_carried_set(
        item_find_next_in_list(ITEM_PEDOMETER, containers, ARRAY_COUNT(containers),
                               &container_index, &page, &slot, 1) != false);
}

/* With the Godhand the player reaches anything on the screen. */
void Player::godhand_reach_check_apply()
{
    reach_check_off = container_count_units(ITEM_GODHAND, CONTAINER_TOOLBAR) > 0;
}

/* The Harvest Goddess Earrings refill Stamina: one unit each time their size's timer runs out. */
void Player::h_goddess_earrings_regen_apply()
{
    stamina_regen[ACCESSORY_S] = toolbar_item_count(ITEM_HARVEST_GODDESS_EARRINGS_S);
    stamina_regen[ACCESSORY_M] = toolbar_item_count(ITEM_HARVEST_GODDESS_EARRINGS_M);
    stamina_regen[ACCESSORY_L] = toolbar_item_count(ITEM_HARVEST_GODDESS_EARRINGS_L);
}

/* The Kappa Earrings refill Fullness. */
void Player::kappa_earrings_regen_apply()
{
    fullness_regen[ACCESSORY_S] = toolbar_item_count(ITEM_KAPPA_EARRINGS_S);
    fullness_regen[ACCESSORY_M] = toolbar_item_count(ITEM_KAPPA_EARRINGS_M);
    fullness_regen[ACCESSORY_L] = toolbar_item_count(ITEM_KAPPA_EARRINGS_L);
    fullness_stamina_regen[ACCESSORY_S] = 0;
    fullness_stamina_regen[ACCESSORY_M] = 0;
    fullness_stamina_regen[ACCESSORY_L] = 0;
}

/* The Witch Princess Earrings refill both, on the Fullness timers. */
void Player::witch_p_earrings_regen_apply()
{
    int delta;

    delta = toolbar_item_count(ITEM_WITCH_PRINCESS_EARRINGS_S);
    fullness_stamina_regen[ACCESSORY_S] += delta;
    fullness_regen[ACCESSORY_S] += delta;
    delta = toolbar_item_count(ITEM_WITCH_PRINCESS_EARRINGS_M);
    fullness_stamina_regen[ACCESSORY_M] += delta;
    fullness_regen[ACCESSORY_M] += delta;
    delta = toolbar_item_count(ITEM_WITCH_PRINCESS_EARRINGS_L);
    fullness_stamina_regen[ACCESSORY_L] += delta;
    fullness_regen[ACCESSORY_L] += delta;
}

/* The Friendship Pendants multiply the friendship points gained. */
void Player::friendship_pendant_points_scale_apply()
{
    float scale = 1.0f;
    int i;

    for (i = 0; i < toolbar_item_count(ITEM_FRIENDSHIP_PENDANT_S); i++)
        scale *= 1.2f;
    for (i = 0; i < toolbar_item_count(ITEM_FRIENDSHIP_PENDANT_M); i++)
        scale *= 1.5f;
    for (i = 0; i < toolbar_item_count(ITEM_FRIENDSHIP_PENDANT_L); i++)
        scale *= 2.0f;
    GameState::s_instance->friendship_scale = scale;
}

/* The Turbo Shoes make the player half as fast again. */
void Player::turbo_shoes_speed_apply()
{
    static const fx32 normal_scale = FX32_ONE;
    static const fx32 turbo_scale = FX32_CONST(1.5);

    walk_scale =
        container_count_units(ITEM_TURBO_SHOES, CONTAINER_TOOLBAR) > 0 ? turbo_scale : normal_scale;
}

/* time_scale is how long a game minute lasts: twice as long with the Time Slowing Ring, half
 * with the Time Quickening Ring, normal with both. */
void Player::time_ring_time_scale_apply()
{
    float mult = 1.0f;

    if (container_count_units(ITEM_TIME_SLOWING_RING, CONTAINER_TOOLBAR) > 0)
        mult *= 2.0f;
    if (container_count_units(ITEM_TIME_QUICKENING_RING, CONTAINER_TOOLBAR) > 0)
        mult *= 0.5f;
    GameState::s_instance->time_scale = mult;
}

/* The Harvest Goddess Pendants raise the Stamina maximum. */
void Player::h_goddess_pendant_stamina_max_apply()
{
    short value = 0;

    value += toolbar_item_count(ITEM_HARVEST_GODDESS_PENDANT_S) * PENDANT_MAX_BONUS_S;
    value += toolbar_item_count(ITEM_HARVEST_GODDESS_PENDANT_M) * PENDANT_MAX_BONUS_M;
    value += toolbar_item_count(ITEM_HARVEST_GODDESS_PENDANT_L) * PENDANT_MAX_BONUS_L;
    GameState::s_instance->stamina_max_bonus_set(value);
}

/* The Kappa Pendants raise the Fullness maximum. */
void Player::kappa_pendant_fullness_max_apply()
{
    short value = 0;

    value += toolbar_item_count(ITEM_KAPPA_PENDANT_S) * PENDANT_MAX_BONUS_S;
    value += toolbar_item_count(ITEM_KAPPA_PENDANT_M) * PENDANT_MAX_BONUS_M;
    value += toolbar_item_count(ITEM_KAPPA_PENDANT_L) * PENDANT_MAX_BONUS_L;
    GameState::s_instance->fullness_max_bonus_set(value);
}

/* The Witch Princess Pendants raise both maximums, after the others' bonuses; the gauges must
 * fit them again. */
void Player::witch_princess_pendant_max_apply()
{
    short value = 0;

    value += toolbar_item_count(ITEM_WITCH_PRINCESS_PENDANT_S) * WITCH_PRINCESS_PENDANT_MAX_BONUS_S;
    value += toolbar_item_count(ITEM_WITCH_PRINCESS_PENDANT_M) * WITCH_PRINCESS_PENDANT_MAX_BONUS_M;
    value += toolbar_item_count(ITEM_WITCH_PRINCESS_PENDANT_L) * WITCH_PRINCESS_PENDANT_MAX_BONUS_L;
    GameState::s_instance->stamina_max_bonus_set(
        (short)(GameState::s_instance->stamina_bonus + value));
    GameState::s_instance->fullness_max_bonus_set(
        (short)(GameState::s_instance->fullness_bonus + value));
    {
        unsigned short max =
            GameState::s_instance->stamina_base + GameState::s_instance->stamina_bonus;
        if (GameState::s_instance->stamina > max)
            GameState::s_instance->stamina_set(max);
    }
    {
        unsigned short max =
            GameState::s_instance->fullness_base + GameState::s_instance->fullness_bonus;
        if (GameState::s_instance->fullness > max)
            GameState::s_instance->fullness_set(max);
    }
}

/* The earrings' refills. An empty gauge gets none. */
void Player::accessory_regen_tick()
{
    int i;

    if (game_clock_paused != 0 || collapsed != 0)
        return;

    for (i = 0; i < ACCESSORY_SIZE_COUNT; i++) {
        stamina_regen_timer[i] += 1;
        fullness_regen_timer[i] += 1;
    }

    if (stamina_regen_timer[ACCESSORY_S] >= STAMINA_REGEN_FRAMES_S) {
        short gauge;

        stamina_regen_timer[ACCESSORY_S] = 0;
        gauge = GameState::s_instance->stamina;
        if (gauge > 0) {
            unsigned short refilled = stamina_regen[ACCESSORY_S] + gauge;

            GameState::s_instance->stamina_set(refilled);
        }
    }
    if (stamina_regen_timer[ACCESSORY_M] >= STAMINA_REGEN_FRAMES_M) {
        short gauge;

        /* Reset to 1, not 0: after their first tick the medium earrings (M) tick every 179 frames,
         * not 180. */
        stamina_regen_timer[ACCESSORY_M] = 1;
        gauge = GameState::s_instance->stamina;
        if (gauge > 0) {
            unsigned short refilled = stamina_regen[ACCESSORY_M] + gauge;

            GameState::s_instance->stamina_set(refilled);
        }
    }
    if (stamina_regen_timer[ACCESSORY_L] >= STAMINA_REGEN_FRAMES_L) {
        short gauge;

        stamina_regen_timer[ACCESSORY_L] = 0;
        gauge = GameState::s_instance->stamina;
        if (gauge > 0) {
            unsigned short refilled = stamina_regen[ACCESSORY_L] + gauge;

            GameState::s_instance->stamina_set(refilled);
        }
    }
    if (fullness_regen_timer[ACCESSORY_S] >= FULLNESS_REGEN_FRAMES_S) {
        short gauge;

        fullness_regen_timer[ACCESSORY_S] = 0;
        gauge = GameState::s_instance->fullness;
        if (gauge > 0) {
            unsigned short refilled = fullness_regen[ACCESSORY_S] + gauge;

            GameState::s_instance->fullness_set(refilled);
        }
        gauge = GameState::s_instance->stamina;
        if (gauge > 0) {
            unsigned short refilled = fullness_stamina_regen[ACCESSORY_S] + gauge;

            GameState::s_instance->stamina_set(refilled);
        }
    }
    if (fullness_regen_timer[ACCESSORY_M] >= FULLNESS_REGEN_FRAMES_M) {
        short gauge;

        fullness_regen_timer[ACCESSORY_M] = 0;
        gauge = GameState::s_instance->fullness;
        if (gauge > 0) {
            unsigned short refilled = fullness_regen[ACCESSORY_M] + gauge;

            GameState::s_instance->fullness_set(refilled);
        }
        gauge = GameState::s_instance->stamina;
        if (gauge > 0) {
            unsigned short refilled = fullness_stamina_regen[ACCESSORY_M] + gauge;

            GameState::s_instance->stamina_set(refilled);
        }
    }
    if (fullness_regen_timer[ACCESSORY_L] >= FULLNESS_REGEN_FRAMES_L) {
        short gauge;

        fullness_regen_timer[ACCESSORY_L] = 0;
        gauge = GameState::s_instance->fullness;
        if (gauge > 0) {
            unsigned short refilled = fullness_regen[ACCESSORY_L] + gauge;

            GameState::s_instance->fullness_set(refilled);
        }
        gauge = GameState::s_instance->stamina;
        if (gauge > 0) {
            unsigned short refilled = fullness_stamina_regen[ACCESSORY_L] + gauge;

            GameState::s_instance->stamina_set(refilled);
        }
    }
}

/* How many of the four toolbar slots hold item `id`. */
int Player::toolbar_item_count(ItemId id)
{
    int count = 0;
    int i;

    for (i = 0; i < TOOLBAR_SLOT_COUNT; i++) {
        if (!GameState::s_instance->toolbar_slot(i)->is_empty() &&
            id == GameState::s_instance->toolbar_slot(i)->item_id)
            count++;
    }
    return count;
}

/* A step for the Pedometer, when it is carried. */
void Player::pedometer_step_increment()
{
    GameState *game_state = GameState::s_instance;

    if (game_state->toolbar_flags & TOOLBAR_PEDOMETER_CARRIED) {
        game_state->pedometer_steps_set(game_state->pedometer_steps + 1);
    }
}

/* Whether a stack is one of the four coins, which go straight to the money. */
bool Player::stack_is_coin(ItemStack *stack)
{
    switch (stack->item_id) {
    case ITEM_COIN:
    case ITEM_BRONZE_COIN:
    case ITEM_SILVER_COIN:
    case ITEM_GOLD_COIN:
        return true;
    }
    return false;
}

/* Whether a point is in the rice field. */
bool Player::position_in_rice_field(VecFx32 *point)
{
    Map3d *map3d;
    bool result;
    bool over;

    map3d = field_scene_ptr->map3d;
    if (map3d == 0)
        return false;
    result = false;
    if (map3d->type == MAP_RICE_FIELD_AREA) {
        over = false;
        if (field_scene_ptr->ground != 0) {
            if (field_scene_ptr->ground->point_in_area(point))
                over = true;
        }
        if (over)
            result = true;
    }
    return result;
}

/* Where a running step raises dust: one unit behind the player. */
VecFx32 *Player::footstep_dust_point()
{
    static const fx32 behind = -FX32_ONE;
    static VecFx32 rear;

    VEC_MultAdd(behind, &facing, pos(), &rear);
    return &rear;
}

/* Whether a step raises dust: running on foot, on dry ground without snow (always in the mine
 * and the ranch's buildings, and on the beach in Winter too). */
bool Player::footstep_raises_dust()
{
    if (gait_requested != ACTION_RUN)
        return false;
    if (on_horseback())
        return false;

    if (map_is_ranch_building_or_mine())
        return true;
    if (weather_get(0) == WEATHER_RAIN || weather_get(0) == WEATHER_DRIZZLE)
        return false;
    if (field_scene_ptr->map3d->type == MAP_BEACH_AREA)
        return true;

    {
        GameDate winter;
        GameDate spring;

        if (game_date_season_get() == SEASON_WINTER &&
                (date_now(&winter)->day != 0 || game_clock_get()->hour < 0 ||
                 game_clock_get()->hour >= DAY_START_HOUR) ||
            game_date_season_get() == SEASON_SPRING && date_now(&spring)->day == 0 &&
                game_clock_get()->hour >= 0 && game_clock_get()->hour < DAY_START_HOUR)
            return false;
    }
    return true;
}

/* Whether the player stands on the beach's pier, one of its two parts. */
bool Player::is_on_beach_pier()
{
    static const fx32 band_x_min = FX32_CONST(8.6);
    static const fx32 band_x_max = FX32_CONST(15.7);
    static const fx32 band_z_min = FX32_CONST(18.0);
    static const fx32 far_z_min = FX32_CONST(32.8);
    Map3d *map3d = field_scene_ptr->map3d;

    if (map3d == 0)
        return false;
    if (map3d->type != MAP_BEACH_AREA)
        return false;
    if (pos()->x >= band_x_min && pos()->x <= band_x_max && pos()->z >= band_z_min)
        return true;
    if (pos()->x >= band_x_min && pos()->z >= far_z_min)
        return true;
    return false;
}

/* What a step leaves: a splash in the rice field, else dust or a print in the snow, the left
 * foot's and the right foot's in turn. Nothing in the houses or on the pier. The footprints are
 * the effects EFFECT_MENTALICON_0C to _1B, two for each facing. */
void Player::footstep_effects_spawn()
{
    static const EffectId footprint_by_facing[FACING_COUNT] = {
        /* FACING_DOWN */ EFFECT_MENTALICON_10,
        /* FACING_DOWN_RIGHT */ EFFECT_MENTALICON_16,
        /* FACING_RIGHT */ EFFECT_MENTALICON_12,
        /* FACING_UP_RIGHT */ EFFECT_MENTALICON_14,
        /* FACING_UP */ EFFECT_MENTALICON_0C,
        /* FACING_UP_LEFT */ EFFECT_MENTALICON_18,
        /* FACING_LEFT */ EFFECT_MENTALICON_0E,
        /* FACING_DOWN_LEFT */ EFFECT_MENTALICON_1A,
    };
    EffectManager *manager;
    VecFx32 *player_pos;
    Effect *effect;

    if (field_scene_ptr->map3d == 0)
        return;
    if (map_is_indoor_room())
        return;
    if (is_on_beach_pier())
        return;
    if (position_in_rice_field(pos())) {
        manager = EffectManager::instance();
        player_pos = pos();
        effect = manager->spawn(EFFECT_SPRAY, player_pos->x, 0, pos()->z, 2, 0, 0, 0);
        effect->position_set(pos());
        return;
    }
    if (footstep_raises_dust()) {
        manager = EffectManager::instance();
        player_pos = pos();
        effect = manager->spawn(EFFECT_SUNAKEMURI, player_pos->x, 0, pos()->z, 2, 0, 0, 0);
        effect->position_set(footstep_dust_point());
    }
    if (footstep_leaves_print()) {
        manager = EffectManager::instance();
        player_pos = pos();
        effect = manager->spawn((s8)footprint_foot + footprint_by_facing[facing_direction],
                                player_pos->x, 0, pos()->z, 2, 0, 0, 0);
        effect->position_set(pos());
        footprint_foot = (s8)footprint_foot ^ 1;
    }
}

/* Whether a step leaves a print: on foot in the snow, not on the beach or in the ranch's
 * buildings. */
bool Player::footstep_leaves_print()
{
    GameDate winter;
    GameDate spring;

    if ((game_date_season_get() == SEASON_WINTER &&
             (date_now(&winter)->day != 0 || game_clock_get()->hour < 0 ||
              game_clock_get()->hour >= DAY_START_HOUR) ||
         game_date_season_get() == SEASON_SPRING && date_now(&spring)->day == 0 &&
             game_clock_get()->hour >= 0 && game_clock_get()->hour < DAY_START_HOUR) &&
        field_scene_ptr->map3d->type != MAP_BEACH_AREA && !map_is_ranch_building_or_mine() &&
        !on_horseback())
        return true;
    return false;
}

/* The ring of water around the feet of a player in the rice field, by gait and facing. */
void Player::water_edge_spawn()
{
    VecFx32 *pos_for_x;
    VecFx32 *pos_for_z;
    float offset;
    float z_offset;
    unsigned short sequence;
    EffectManager *manager;

    if (!position_in_rice_field(pos()))
        return;
    if (on_horseback())
        return;
    if (water_edge_effect != 0) {
        water_edge_effect->release = 1;
        water_edge_effect = 0;
    }
    if (gait_current == ACTION_IDLE)
        sequence = 0;
    else if (gait_current == ACTION_WALK)
        sequence = WATER_EDGE_BANK_WALK;
    else
        sequence = WATER_EDGE_BANK_RUN;
    sequence += (unsigned short)facing_direction;
    z_offset = 0.0f; /* always 0 */
    offset = z_offset > 0.0f ? 0.5f + 4096.0f * z_offset : 4096.0f * z_offset - 0.5f;
    manager = EffectManager::instance();
    pos_for_x = pos();
    pos_for_z = pos();
    water_edge_effect = manager->spawn(EFFECT_WATER_EDGE, pos_for_x->x, 0,
                                       (int)offset + pos_for_z->z, 2, 1, 0, sequence);
    water_edge_effect->set_cell_sequence(sequence);
}

/* The water's edge follows the player and ends when they leave the rice field; after a turn it
 * is spawned again. */
void Player::water_edge_update()
{
    float z_offset;

    if (water_edge_effect != 0) {
        if (position_in_rice_field(pos())) {
            VecFx32 edge_pos = *pos();
            z_offset = 0.0f; /* always 0 */
            edge_pos.z += FX_F32_TO_FX32(z_offset);
            water_edge_effect->set_cell_position(&edge_pos);
            water_edge_effect->get_cell()->set_z(edge_pos.z + FX32_CONST(2));
        } else {
            water_edge_effect->release = 1;
            water_edge_effect = 0;
        }
        if (water_edge_stale != 0) {
            water_edge_spawn();
            water_edge_stale = 0;
        }
    } else {
        water_edge_spawn();
        water_edge_stale = 0;
    }
}

/* The Purple Wonderfuls on the tool pay for each use. */
void Player::purple_wonderful_payout()
{
    u8 slot;
    u32 money;
    int pay;

    slot = GameState::s_instance->toolbar_slot_selected();
    if (slot == TOOLBAR_SLOT_NONE)
        return;
    ItemStack tool = *GameState::s_instance->toolbar_slot(slot);
    pay = tool.purple * PURPLE_WONDERFUL_PAY;
    money = GameState::s_instance->money + pay;
    if (money > GAME_COUNTER_MAX)
        money = GAME_COUNTER_MAX;
    GameState::s_instance->money = money;
    GameState::s_instance->ledger_day_add(pay, 0);
}

/* What a use of a tool costs in Stamina by day: less by one for each Green Wonderful. */
int Player::tool_stamina_cost(ItemStack *stack)
{
    int cost = 0;
    int reduced;

    switch (stack->item_id) {
    case ITEM_BELL:
        cost = STAMINA_COST_LIGHT;
        break;
    case ITEM_SICKLE:
    case ITEM_HOE:
    case ITEM_AXE:
    case ITEM_HAMMER:
    case ITEM_WATERING_CAN:
    case ITEM_BRUSH:
    case ITEM_MILKER:
    case ITEM_CLIPPER:
        cost = STAMINA_COST_TOOL;
        break;
    }
    reduced = cost - stack->green;
    if (reduced <= 0)
        reduced = 0;
    return reduced;
}

/* Put a picked-up stack into the rucksack, then into the toolbar, whose newly filled slots get
 * their icons. Returns whether units are left over. */
bool Player::picked_stack_store(ItemStack *stack)
{
    if (stack->room_in(CONTAINER_RUCKSACK, 1) > 0)
        stack->store_units(CONTAINER_RUCKSACK);
    if (!stack->is_empty() && stack->room_in(CONTAINER_TOOLBAR, 1) > 0) {
        ItemStack picked = *stack;
        u8 occupied[TOOLBAR_SLOT_COUNT] = {1, 1, 1, 1};
        int i;
        int j;

        for (i = 0; i < TOOLBAR_SLOT_COUNT; i++) {
            if (toolbar_ctx.slot_is_empty(i))
                occupied[i] = 0;
        }
        stack->store_units(CONTAINER_TOOLBAR);
        for (j = 0; j < TOOLBAR_SLOT_COUNT; j++) {
            if (occupied[j] == 0 && !toolbar_ctx.slot_is_empty(j))
                toolbar_ctx.slot_install(&picked, j);
        }
        toolbar_ctx.circle_sequences_set();
    }
    return !stack->is_empty();
}

/* Put the held item away; a carried animal is set down here. */
void Player::held_item_stow()
{
    signed char slot;

    if (GameState::s_instance->held_item.holds_item()) {
        ItemStack *stack = held_stack();

        if (is_carrying_animal(stack)) {
            VecFx32 *at = pos();

            animal->set_pos(at);
            animal->let_go(0);
            animal_set(0);
            GameState::s_instance->held_item.reset();
            slot = (signed char)GameState::s_instance->toolbar_slot_selected();
            GameState::s_instance->toolbar_slot_clear(slot & 0xff);
            toolbar_ctx.slot_teardown(slot);
            GameState::s_instance->motion_set = MOTION_SET_ON_FOOT;
        } else {
            hand_clear();
        }
        GameState::s_instance->toolbar_slot_selected_set(TOOLBAR_SLOT_NONE);
        toolbar_ctx.circle_sequences_set();
    }
}

/* Whether something stops the way from `from` to `point`: a wall, something standing there, or
 * an open animal door under `point`. */
bool Player::is_point_blocked(VecFx32 *from, VecFx32 *point)
{
    int value;

    if (field_scene_ptr->map3d != 0) {
        if (field_scene_ptr->map3d->segment_hit(from, point))
            return true;
    }
    if (!point_clear(from, point))
        return true;
    value = field_scene_ptr->map3d->script_event_under(point);
    if (value != -1 && is_animal_door_open(value))
        return true;
    return false;
}

/* Whether the selected tool is a Watering Can without water. */
bool Player::tool_is_empty_watering_can()
{
    unsigned char slot;

    slot = GameState::s_instance->toolbar_slot_selected();
    if (slot == TOOLBAR_SLOT_NONE)
        return false;
    ItemStack stack = *GameState::s_instance->toolbar_slot(slot);
    return stack.item_id == ITEM_WATERING_CAN && stack.water == 0;
}

/* Never used. */
static u32 s_unk_0216b828;
