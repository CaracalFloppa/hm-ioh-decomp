/* The player in the field: the walk, the held item, the tools, the gauges. PlayerUser
 * (PlayerUser.hpp) adds the user's input. */
#ifndef IOH_PLAYER_H
#define IOH_PLAYER_H

#include "common/event_ids.hpp"
#include "common/item_ids.hpp"
#include "common/types.h"

#include "game/animals/actor_shadow.hpp"
#include "game/calendar/game_clock.hpp"
#include "game/field/field_object.hpp"
#include "game/items/item_stack.hpp"
#include "game/mines/mine_tables.hpp"
#include "game/player/player_tool_swing.hpp"
#include "game/player/PlayerMotion.hpp"

#include "system/filesystem/File.hpp"

#include "ui/field/PlayerEquipmentIcon.hpp"

/* The commands of the player's action ring. A tool's button press queues its RAISE command,
 * holding the button runs CHARGE, and the release runs USE, whose work
 * Player::pending_use_update does some frames later. */
enum PlayerAction {
    ACTION_EQUIP = 0x00, /* the selected toolbar slot's item in hand */
    ACTION_EAT = 0x01,
    /* A gauge is empty. */
    ACTION_COLLAPSE = 0x02,
    /* A gauge's bar stepped down past 10, 20 or 50 percent. */
    ACTION_TIRED_10 = 0x03,
    ACTION_TIRED_20 = 0x04,
    ACTION_TIRED_50 = 0x05,
    ACTION_IDLE_LONG = 0x06, /* after standing still for a while; keeps action_in_progress clear */
    ACTION_WALK_BLOCKED = 0x07, /* pushing against an animal with empty hands */
    ACTION_SICK = 0x08,
    ACTION_GO_TO_BED = 0x09, /* the held item put away, then the walk to the bed and the sleep */
    ACTION_ITEM_RAISE = 0x0A,
    ACTION_PUT_BACK = 0x0B, /* the held item away, then another slot's into the hand */
    ACTION_THROW = 0x0C,
    ACTION_HORSE_MOUNT = 0x0D,
    ACTION_HORSE_DISMOUNT = 0x0E,
    ACTION_AXE_RAISE = 0x0F,
    ACTION_AXE_CHARGE = 0x10,
    ACTION_AXE_USE = 0x11,
    /* The fishing script's steps: the cast, the strike when a fish bites, and the reel-in, with a
     * catch or without one. */
    ACTION_FISHING_ROD_USE = 0x12,
    ACTION_FISHING_STRIKE = 0x13,
    ACTION_FISHING_REEL_IN_CATCH = 0x14,
    ACTION_FISHING_REEL_IN = 0x15,
    ACTION_HAMMER_RAISE = 0x16,
    ACTION_HAMMER_CHARGE = 0x17,
    ACTION_HAMMER_USE = 0x18,
    ACTION_HOE_RAISE = 0x19,
    ACTION_HOE_CHARGE = 0x1A,
    ACTION_HOE_USE = 0x1B,
    ACTION_SICKLE_RAISE = 0x1C,
    ACTION_SICKLE_CHARGE = 0x1D,
    ACTION_SICKLE_USE = 0x1E,
    ACTION_BRUSH_RAISE = 0x1F,
    ACTION_BRUSH_CHARGE = 0x20,
    ACTION_BRUSH_USE = 0x21,
    ACTION_CLIPPER_RAISE = 0x22,
    ACTION_CLIPPER_CHARGE = 0x23,
    ACTION_CLIPPER_USE = 0x24,
    ACTION_MILKER_RAISE = 0x25,
    ACTION_MILKER_CHARGE = 0x26,
    ACTION_MILKER_USE = 0x27,
    ACTION_WATERING_CAN_RAISE = 0x28,
    ACTION_WATERING_CAN_CHARGE = 0x29,
    ACTION_WATERING_CAN_USE = 0x2A,
    ACTION_WATERING_CAN_REFILL = 0x2B,
    ACTION_ANIMAL_DRUG_USE = 0x2C, /* Medicine */
    ACTION_BELL_USE = 0x2D,
    ACTION_SEEDS_USE = 0x2E,
    /* The Miracle Potions, for cows and for sheep. */
    ACTION_CATTLE_SEED_USE = 0x2F,
    ACTION_SHEEP_SEED_USE = 0x30,
    ACTION_IDLE = 0x31, /* also ends every other action */
    ACTION_WALK = 0x32,
    ACTION_RUN = 0x33,
    ACTION_JUMP = 0x34, /* a hop over the ground cell in front */
    ACTION_GIVE = 0x35, /* hand the held item over: the toolbar stack loses one */
    /* These two act at once and are never queued. */
    ACTION_CHARGE_RELEASE = 0x36,
    ACTION_CANCEL = 0x37,
    /* These three only make the ring wait. */
    ACTION_WAIT = 0x38,
    ACTION_MESSAGE = 0x39, /* a message, then the wait */
    ACTION_EVENT = 0x3C,   /* a script event, then the wait */
    /* The held item into the rucksack, else the toolbar (coins into the money); then the next of
     * picked_stacks. */
    ACTION_PUT_IN = 0x3D,
    ACTION_TAKE_OUT = 0x3E, /* the toolbar's item into the hand */
    ACTION_NONE = 0x3F,
};

/* What the input asks the player to do this frame (PlayerUser::input_handler, exec_mode_run). */
enum PlayerExecMode {
    PLAYER_EXEC_EQUIP, /* the toolbar's tool in hand; the Pedometer and the Teleport Stone speak */
    PLAYER_EXEC_FRONT_ACTION, /* the selected item, used in front of the player */
    PLAYER_EXEC_CHARGE_RELEASE,
    PLAYER_EXEC_CANCEL, /* L or R */
    PLAYER_EXEC_GO_TO_BED,
    PLAYER_EXEC_SLOT_SWAP,       /* swap two toolbar slots */
    PLAYER_EXEC_PICK_UP,         /* show the picked-up item and put it in */
    PLAYER_EXEC_TAKE_OUT,        /* a toolbar item into the hand, in place of a held one */
    PLAYER_EXEC_PUT_IN,          /* the held item into the rucksack */
    PLAYER_EXEC_EAT,             /* eat the item, then take the stack's next one out */
    PLAYER_EXEC_THROW,           /* throw the item; a stone or lumber blocks the cell it lands on */
    PLAYER_EXEC_EVENT,           /* the pending interact event */
    PLAYER_EXEC_UNK_12,          /* no case */
    PLAYER_EXEC_THROW_AT_TARGET, /* throw at the scene's target (an animal cannot) */
    PLAYER_EXEC_HORSE_MOUNT,
    PLAYER_EXEC_HORSE_DISMOUNT,
    PLAYER_EXEC_ITEM_RAISE,
    PLAYER_EXEC_NONE,
};

/* What a touch (or a button) has started; letting go decides what comes of it
 * (PlayerUser::touch_press_handler, touch_release_handler). */
enum PlayerTapState {
    PLAYER_TAP_SLOT_KEY,       /* a toolbar slot picked with a button */
    PLAYER_TAP_SLOT_TOUCH,     /* a toolbar slot picked with a tap */
    PLAYER_TAP_UNK_2,          /* tested but never set */
    PLAYER_TAP_PICKUP,         /* the ground item under the stylus */
    PLAYER_TAP_FORAGE,         /* the forage under the stylus */
    PLAYER_TAP_HELD_ITEM,      /* the held item, to use or drag it */
    PLAYER_TAP_INTERACT,       /* something with a script event */
    PLAYER_TAP_HORSE_MOUNT,    /* the horse, to mount it */
    PLAYER_TAP_RIDING,         /* the player on a resting horse, to dismount */
    PLAYER_TAP_ANIMAL_PICK,    /* a chick, a chicken or the dog, to pick it up */
    PLAYER_TAP_CARRIED_ANIMAL, /* the carried animal, to put it down */
    PLAYER_TAP_NONE,
};

/* A tool waits to be equipped until the carried animal has been put down. */
enum PendingEquip {
    PENDING_EQUIP_NONE,
    PENDING_EQUIP_AFTER_THROW, /* the animal is still in the hands */
    PENDING_EQUIP_READY,       /* it has left them: equip once it is down and the player is free */
};

/* The two waits of a command that pauses its animation (Player::cell_pause_phase). */
enum CellPausePhase {
    CELL_PAUSE_IDLE,
    CELL_PAUSE_BEFORE,  /* ring_wait frames until the pause */
    CELL_PAUSE_RUNNING, /* the animation stands still for cell_pause_frames */
};

/* The player's animations: the cells of the motion files, numbered through the files in
 * player_motion_boy_paths' order. The idle, the walk, the run and the hop differ by motion set;
 * the others are named after the action that plays them. */
enum PlayerAnim {
    PLAYER_ANIM_EQUIP = 0,
    PLAYER_ANIM_EAT = 1,
    PLAYER_ANIM_HORSE_DISMOUNT = 2,
    PLAYER_ANIM_COLLAPSE = 3,
    PLAYER_ANIM_TIRED_10 = 4,
    PLAYER_ANIM_TIRED_20 = 5,
    PLAYER_ANIM_TIRED_50 = 6,
    PLAYER_ANIM_JUMP = 7,
    PLAYER_ANIM_IDLE_LONG = 8,
    PLAYER_ANIM_WALK_BLOCKED = 9,
    PLAYER_ANIM_PUT_IN = 10,
    PLAYER_ANIM_ITEM_RAISE = 11,
    PLAYER_ANIM_HORSE_MOUNT = 12,
    PLAYER_ANIM_RUN = 13,
    PLAYER_ANIM_SLEEP = 14,
    PLAYER_ANIM_IDLE = 15,
    PLAYER_ANIM_THROW = 16,
    PLAYER_ANIM_WALK = 17,
    PLAYER_ANIM_AXE_RAISE = 18,
    PLAYER_ANIM_AXE_CHARGE = 19,
    PLAYER_ANIM_AXE_USE = 20,
    PLAYER_ANIM_FISHING_STRIKE = 21,
    PLAYER_ANIM_FISHING_REEL_IN_CATCH = 22,
    PLAYER_ANIM_FISHING_REEL_IN = 23,
    PLAYER_ANIM_FISHING_IDLE = 24,
    PLAYER_ANIM_FISHING_ROD_USE = 25,
    PLAYER_ANIM_HAMMER_RAISE = 26,
    PLAYER_ANIM_HAMMER_CHARGE = 27,
    PLAYER_ANIM_HAMMER_USE = 28,
    PLAYER_ANIM_HOE_RAISE = 29,
    PLAYER_ANIM_HOE_CHARGE = 30,
    PLAYER_ANIM_HOE_USE = 31,
    PLAYER_ANIM_HORSE_RUN = 32,
    PLAYER_ANIM_HORSE_IDLE = 33,
    PLAYER_ANIM_HORSE_WALK = 34,
    PLAYER_ANIM_HOLDING_JUMP = 35,
    PLAYER_ANIM_HOLDING_RUN = 36,
    PLAYER_ANIM_HOLDING_IDLE = 37,
    PLAYER_ANIM_HOLDING_WALK = 38,
    PLAYER_ANIM_SICK = 39,
    PLAYER_ANIM_SICKLE_RAISE = 40,
    PLAYER_ANIM_SICKLE_CHARGE = 41,
    PLAYER_ANIM_SICKLE_USE = 42,
    PLAYER_ANIM_ANIMAL_DRUG_USE = 43,
    PLAYER_ANIM_BELL_USE = 44,
    PLAYER_ANIM_BRUSH_RAISE = 45,
    PLAYER_ANIM_BRUSH_CHARGE = 46,
    PLAYER_ANIM_BRUSH_USE = 47,
    PLAYER_ANIM_CATTLE_SEED_USE = 48,
    PLAYER_ANIM_CLIPPER_RAISE = 49,
    PLAYER_ANIM_CLIPPER_CHARGE = 50,
    PLAYER_ANIM_CLIPPER_USE = 51,
    PLAYER_ANIM_MILKER_RAISE = 52,
    PLAYER_ANIM_MILKER_CHARGE = 53,
    PLAYER_ANIM_MILKER_USE = 54,
    PLAYER_ANIM_SEEDS_USE = 55,
    PLAYER_ANIM_SHEEP_SEED_USE = 56,
    PLAYER_ANIM_WATERING_CAN_RAISE = 57,
    PLAYER_ANIM_WATERING_CAN_CHARGE = 58,
    PLAYER_ANIM_WATERING_CAN_REFILL = 59,
    PLAYER_ANIM_WATERING_CAN_USE = 60,
    PLAYER_ANIM_COUNT = 61,
};

/* The riding animations (Player::on_horseback), one bit each counted from
 * PLAYER_ANIM_HORSE_DISMOUNT. */
#define RIDING_ANIM_BIT(anim) (1ULL << ((anim) - PLAYER_ANIM_HORSE_DISMOUNT))
#define RIDING_ANIMS                                                                               \
    (RIDING_ANIM_BIT(PLAYER_ANIM_HORSE_DISMOUNT) | RIDING_ANIM_BIT(PLAYER_ANIM_HORSE_MOUNT) |      \
     RIDING_ANIM_BIT(PLAYER_ANIM_HORSE_RUN) | RIDING_ANIM_BIT(PLAYER_ANIM_HORSE_IDLE) |            \
     RIDING_ANIM_BIT(PLAYER_ANIM_HORSE_WALK))

struct FieldScene;
struct Ground;
struct Item;
struct XbbTable;

/* The animal the player carries or rides (Player::animal). let_go(1) drops a pick-up that has
 * not happened yet, let_go(0) puts the animal down or ends the ride. */
class AnimalActorBase;
class RegionBox;

struct Effect;
struct ToolRangeGrid; /* game/field/tool_range_grid.hpp */

/* The fishing line: the fish on the hook and the wait for it, set by the fishing script
 * (FieldScene::cmd_fishing). */
struct FishingLine {
    s32 fish;       /* a FishSpecies */
    u8 length;      /* in cm */
    u8 quality;     /* the sooner the reel-in after the bite, the better */
    u8 size;        /* 100..200 by the length among the small, medium or large fish */
    u8 freshness;   /* always the best */
    s16 bite_timer; /* frames waited so far */
    s16 bite_delay; /* when the fish bites */
    s16 give_up;    /* when it is gone again */
};

/* A command's two waits: frames[0] before the next command runs, frames[1] while its animation
 * stands still. */
struct PlayerActionWait {
    u8 frames[2];
};

/* One queued action (Player::action_ring). */
struct PlayerActionRingEntry {
    s32 command; /* a PlayerAction */
    PlayerActionWait wait;
    /* What ACTION_MESSAGE says and ACTION_EVENT starts; -1, 0, -1 for the others. */
    s32 message_bank;
    s32 message_id;
    s32 event;
};
IOH_CHECK_OFFSET(PlayerActionRingEntry, command, 0x00);
IOH_CHECK_OFFSET(PlayerActionRingEntry, wait, 0x04);
IOH_CHECK_OFFSET(PlayerActionRingEntry, message_bank, 0x08);
IOH_CHECK_OFFSET(PlayerActionRingEntry, event, 0x10);
IOH_CHECK_SIZE(PlayerActionRingEntry, 0x14);

/* The neighbors of a ground cell that block a step (Player::ground_push_out). */
enum BlockedSide {
    BLOCKED_SIDE_LEFT = 0x01,  /* -x */
    BLOCKED_SIDE_TOP = 0x02,   /* -z */
    BLOCKED_SIDE_RIGHT = 0x04, /* +x */
    BLOCKED_SIDE_BOTTOM = 0x08 /* +z */
};

/* The accessories' sizes (the S, M and L earrings and pendants): the regen amounts and timers are
 * kept per size. */
enum AccessorySize {
    ACCESSORY_S,
    ACCESSORY_M,
    ACCESSORY_L,
    ACCESSORY_SIZE_COUNT,
};

/* Where a motion file's sequences for an action start (Player::motion_sequence): one for each
 * facing. */
enum PlayerSequenceBank {
    PLAYER_SEQUENCE_BANK_FACING = 0,
    PLAYER_SEQUENCE_BANK_GIVE = 8,      /* ACTION_GIVE, ACTION_TAKE_OUT */
    PLAYER_SEQUENCE_BANK_PUT_BACK = 16, /* ACTION_PUT_BACK */
};

/* What an action costs in Stamina: a tool's use, and the lighter work of the Bell, the seeds,
 * the refill and a catch. */
#define STAMINA_COST_TOOL 3
#define STAMINA_COST_LIGHT 2
#define STAMINA_COST_EVENING 1    /* from 22:00 */
#define STAMINA_COST_LATE_NIGHT 2 /* from midnight to 06:00 */

#define PLAYER_ACTION_RING_SIZE 10 /* Player::action_ring; one entry stays empty */

#define PICKUP_SHOW_FRAMES 10       /* how long a picked-up item is shown before it goes in */
#define PLAYER_JUMP_FRAMES 12       /* the hop, a row of the height tables each */
#define PLAYER_SHORT_MOVE_FRAMES 10 /* the walk to the bed, the move onto the horse */
#define PLAYER_DISMOUNT_FRAMES 16   /* the move off the horse */
/* the mounting player is drawn in front of the horse once fewer frames are left */
#define PLAYER_MOUNT_OVER_HORSE_START 8

/* The player in the field: a FieldObject with the cells of PlayerMotion. PlayerUser is its one
 * derived class. */
struct Player : FieldObject, PlayerMotion {
    Player(struct FieldScene *scene); /* called by PlayerUser's constructor */
    virtual ~Player();
    virtual bool update();
    virtual void set_pos(VecFx32 *pos);
    virtual void set_xyz(int x, int y, int z);
    virtual VecFx32 *pos();
    virtual VecFx32 *target_pos();
    virtual void set_facing_direction(int dir);

    bool action_ring_queue_command(int command, int ring_wait_frames, int pause_frames,
                                   int message_bank, int message_id, EventId event);
    void action_ring_clear();
    void action_ring_push(struct PlayerActionRingEntry *entry);
    bool action_ring_pop(struct PlayerActionRingEntry *entry);
    int action_ring_entry_init(PlayerActionRingEntry *entry, PlayerAction command);
    bool action_ring_command_execute(struct PlayerActionRingEntry *ring_entry);
    void throw_point_set(int x, int z);
    void held_item_toss_update();
    bool throw_target_point_get(VecFx32 *hit_pos);
    bool action_cancel(int command);
    bool charge_release(int command);
    void tool_use_start(PlayerAction action);
    void pending_use_start(int action);
    void action_ring_drain_execute();
    bool early_release_use();
    int action_animation_select(int action);
    int action_command_motion(int action);
    PlayerMotionFile item_motion(unsigned int item);
    bool is_tool_charging();
    bool is_tool_raising();
    bool anim_state_allows_update();
    void pending_use_update();
    void pending_use_set(int action, char delay);
    int motion_sequence(int animation, int sequence, int action);
    void face_angle(int angle);
    void animal_pick_reset();
    RegionBox pick_box_build(bool raw_angle);
    void move_update();
    void ground_walk_resolve(VecFx32 *from, VecFx32 *to);
    bool ground_step_resolve(VecFx32 *from, VecFx32 *to, VecFx32 *out, s8 *crop_type);
    RegionBox ground_cell_region_at(VecFx32 *point);
    RegionBox ground_cell_region(int index);
    bool ground_push_out(VecFx32 *from, VecFx32 *to, VecFx32 *out,
                         u32 blocked_sides); /* of BlockedSide */
    void bed_walk_start();
    void bed_walk_step();
    void sleep_anim_end_check();
    bool is_up_all_night();
    void up_all_night_check();
    void shipping_income_payout();
    bool obstacle_jump_try(s8 crop_type);
    void jump_start(VecFx32 *destination);
    void jump_step();
    void horse_mount_start();
    void horse_mount_step();
    void horse_dismount_start();
    void horse_dismount_step();
    bool point_clear(VecFx32 *from, VecFx32 *point);
    void brush_use();
    void milker_use();
    void clipper_use();
    void miracle_potion_use();
    void medicine_use();
    void bell_scan();
    void front_action_rect_scan();
    void animal_toss_update();
    void animal_set(AnimalActorBase *held_animal);
    /* Whether the player is on the horse: `animal` alone may also be one they carry. */
    bool on_horseback() const
    {
        bool riding_anim;
        bool riding = false;

        if (animal != 0) {
            riding_anim = false;
            u32 ride_index = anim - PLAYER_ANIM_HORSE_DISMOUNT;

            if (ride_index <= PLAYER_ANIM_HORSE_WALK - PLAYER_ANIM_HORSE_DISMOUNT &&
                (RIDING_ANIMS & (1ULL << ride_index)) != 0)
                riding_anim = true;
            if (riding_anim)
                riding = true;
        }
        return riding;
    }
    bool animal_pick_poll();
    bool walk_obstructed();
    void move_gait_set(int stylus_distance);
    bool is_carrying_animal(ItemStack *stack);
    bool stack_is_animal(ItemStack *stack);
    void animal_follow_step_touch_noop();
    void equipped_item_show();
    void watering_can_refill();
    void crop_plant_from_toolbar(VecFx32 *point);
    void target_marks_update(bool preview);
    void target_marks_hide();
    bool mine_find_dug_up_at(VecFx32 *point, MineFind find);
    bool pitfall_at(VecFx32 *point);
    void mine_floor_events_update();
    void script_event_under_update();
    bool inhabitant_in_front();
    int facing_quarter_set(int angle);
    bool action_busy();
    void night_sleep_apply();
    void gauge_bars_reset();
    void stamina_gauge_reset();
    void fullness_gauge_reset();
    void action_stamina_cost(int action);
    PlayerAction stamina_gauge_step_down();
    PlayerAction fullness_gauge_step_down();
    void gauges_update();
    void night_stamina_drain_update();
    void fullness_drain_update();
    void held_item_sync_from_toolbar();
    void eat_item_apply(ItemStack *stack);
    void held_eat_kind_update(int from_script);
    void horse_dismount_now();
    bool is_drawn_over_horse();
    void held_dog_clear();
    void held_item_object_forget();
    void held_stack_store(const ItemStack &stack, int index);
    inline void picked_stack_show(PlayerActionRingEntry &entry,
                                  const ItemStack &stack); /* player_base.cpp */
    ItemStack *held_stack();
    void held_item_object_create(s8 delay);
    void hand_clear();
    void held_item_toss_commit(bool onto_touched_cell, VecFx32 *destination, int landed_life,
                               bool no_landing, bool no_litter);
    void held_item_stash(ItemStack *stack);
    ItemStack *stashed_held_item_take();
    void action_sound_dispatch(int id);
    void tool_use_stream_play(int action);
    void action_sound_play(int anim);
    bool map_is_indoor_room();
    bool map_is_ranch_building_or_mine();
    Effect *action_effect_spawn(int id);
    void pedometer_carried_update();
    void godhand_reach_check_apply();
    void h_goddess_earrings_regen_apply();
    void kappa_earrings_regen_apply();
    void witch_p_earrings_regen_apply();
    void friendship_pendant_points_scale_apply();
    void turbo_shoes_speed_apply();
    void time_ring_time_scale_apply();
    void h_goddess_pendant_stamina_max_apply();
    void kappa_pendant_fullness_max_apply();
    void witch_princess_pendant_max_apply();
    void accessory_regen_tick();
    int toolbar_item_count(ItemId id);
    void pedometer_step_increment();
    bool stack_is_coin(ItemStack *stack);
    bool position_in_rice_field(VecFx32 *point);
    VecFx32 *footstep_dust_point();
    bool footstep_raises_dust();
    bool is_on_beach_pier();
    void footstep_effects_spawn();
    bool footstep_leaves_print();
    void water_edge_spawn();
    void water_edge_update();
    void purple_wonderful_payout();
    int tool_stamina_cost(ItemStack *stack);
    bool picked_stack_store(ItemStack *stack);
    void held_item_stow();
    bool is_point_blocked(VecFx32 *from, VecFx32 *point);
    bool tool_is_empty_watering_can();
    PlayerAction &requested_gait();
    void footstep_timer_update();
    void toolbar_slot_put_back(ItemStack *stack, u8 slot);
    bool ground_blocks_landing(VecFx32 *point);

    u8 unk_23C[4];           /* no code touches these bytes */
    VecFx32 facing;          /* where the player looks: length 1, y 0 */
    AnimalActorBase *animal; /* carried or ridden */
    s8 toss_empties_stack;   /* the next throw takes the whole toolbar stack */
    s8 animal_in_flight;     /* the carried animal is on its way down */
    bool force_touch_move;   /* L or R is held: the stylus always makes the player run */
    u32 action_state;        /* a PlayerTapState */
    struct FieldScene *field_scene_ptr;
    PlayerToolSwing tool_swing;
    s8 prev_facing_direction;

    PlayerAction gait_current;   /* ACTION_IDLE, ACTION_WALK, ACTION_RUN or ACTION_WALK_BLOCKED */
    PlayerAction gait_requested; /* this frame's */
    s32 move_step;               /* world units a frame */
    s8 moving;                   /* walking this frame */
    s8 facing_quarter;           /* a FacingQuarter */
    s8 action_in_progress;       /* from a command's start until the ring is empty: no walking */
    s8 sleep_started;
    bool collapsing; /* a gauge is empty; the player falls as soon as the ring gets there */
    s8 early_release_pending; /* the button was let go while the tool was being raised */

    s32 bed_walk_speed;         /* world units a frame */
    VecFx32 bed_walk_direction; /* length 1 */
    s16 bed_walk_timer;         /* frames left */
    s32 jump_speed;             /* the same three for the hop */
    VecFx32 jump_direction;
    s16 jump_timer;       /* also the row of the height tables */
    s32 horse_move_speed; /* and for the way onto the horse and off it */
    VecFx32 horse_move_direction;
    s16 horse_mount_timer;
    s16 horse_dismount_timer;

    u8 unk_3A4[0xC];                 /* no code touches these bytes */
    PlayerEquipmentIcon toolbar_ctx; /* the toolbar's slots on the screen */
    u8 unk_45C[0x10];                /* no code touches these bytes */
    Item *held_item_object;          /* the held item, shown above the player */
    s8 held_item_is_staged;          /* GameState::held_item_staged waits to move into the hand */
    u8 unk_471[3];                   /* no code touches these bytes */
    ItemStack stashed_held_item;     /* put aside while a script shows another item in the hands */
    s8 held_item_stashed;

    PlayerActionRingEntry action_ring[PLAYER_ACTION_RING_SIZE];
    s8 action_ring_read;
    s8 action_ring_write;
    u8 unk_54E[2];            /* no code touches these bytes */
    u8 ring_wait;             /* frames until the next command */
    u8 cell_pause_frames;     /* frames the animation stands still */
    s32 pending_message_bank; /* ACTION_MESSAGE's message, -1 for none */
    s32 pending_message_id;
    s32 pending_event; /* ACTION_EVENT's event, -1 for none */
    CellPausePhase cell_pause_phase;

    u8 footstep_timer;     /* frames since the last step's sound */
    u8 unk_565;            /* cleared, never read */
    s8 held_from_script;   /* put in the hand by a script: eating it leaves the toolbar alone */
    s8 toss_keeps_toolbar; /* the next throw leaves the toolbar alone: a fish that fits nowhere */

    /* The player stands on the stairs, the ladder or the pitfall whose event has already run. */
    bool stairs_latch;
    bool ladder_latch;
    bool pitfall_latch;
    s8 pending_equip;    /* a PendingEquip */
    s8 pending_take_out; /* the next of a stack comes into the hand once the player is free */
    bool equip_display_pending; /* the equipped item is still to be shown */
    bool bound_walking;         /* a script walks the player: nothing stops the step */

    s32 walk_scale; /* 1.0, 1.5 with the Turbo Shoes */
    /* The earrings' refills by size: frames since the last one, and units each time. The fullness
     * timers also give the Witch Princess's Stamina. */
    s32 stamina_regen_timer[ACCESSORY_SIZE_COUNT];
    s32 fullness_regen_timer[ACCESSORY_SIZE_COUNT];
    u16 stamina_regen[ACCESSORY_SIZE_COUNT];
    u16 fullness_stamina_regen[ACCESSORY_SIZE_COUNT];
    u16 fullness_regen[ACCESSORY_SIZE_COUNT];
    s8 reach_check_off; /* the Godhand: things far away can be touched too */

    /* A Sickle swing's crops, shown and put in one after another. */
    ItemStack picked_stacks[TOOL_SWING_YIELD_STACKS];
    s8 picked_next;
    s8 picked_count;

    Effect *charge_effect;     /* the glow of a charged tool */
    Effect *water_edge_effect; /* the ring round the feet in the rice field */
    Effect *unk_5DC;           /* never set; released with the others */
    Effect *unk_5E0;           /* the same */
    s32 unk_5E4;               /* set to -1, never read */
    s32 held_eat_kind;         /* the held item's EatKind, for the sound */
    s32 script_event_under;    /* the event target the player stands on, -1 for none */
    VecFx32 throw_point;       /* where a script's throw goes */
    s8 throw_point_is_set;
    /* The tool was charged, from its CHARGE command until the use has taken effect. Its Blue, Red,
     * Yellow and Orange Wonderfuls count only then; the Watering Can's Orange ones always do. */
    s8 swing_charged;
    u8 footprint_foot;     /* 0 or 1: which foot leaves the next print */
    s8 water_edge_stale;   /* the player has turned: spawn the water's edge again */
    s8 toss_drop_in_front; /* the next throw only drops the item in front of the player */
    /* The player stayed up or collapsed: the coming night gives nothing for the hours slept. After
     * a collapse before midnight the empty gauge still refills by 50 and the other by 2. */
    bool no_night_rest;
    bool fullness_gauge_stepped;    /* the tired animation is the Fullness's: show its icon */
    ToolRangeGrid *tool_range_grid; /* a charged animal tool's squares */
    s32 pending_use; /* the action that has yet to take effect, ACTION_NONE for none */
    s8 pending_use_frames;
    /* The carried animal's way down: world units a frame, toss_speed_y downwards and growing. */
    float toss_speed_x;
    float toss_speed_y;
    float toss_speed_z;
    VecFx32 toss_landing;
    FishingLine fishing_line;

    /* The heights over the hop, by the frames left in jump_timer. */
    static float jump_height_table[PLAYER_JUMP_FRAMES];
    static float held_object_height_table[PLAYER_JUMP_FRAMES];
    /* The player lies on the ground until a script picks them up
     * (SCRIPT_CMD_PLAYER_COLLAPSE_CLEAR). */
    static s8 collapsed;
    static const fx32 push_out_margin;
    static const VecFx32 up_vector;
    static const fx32 push_out_side_grow;
};

IOH_CHECK_OFFSET(Player, facing_direction, 0x11);
IOH_CHECK_OFFSET(Player, anim, 0x224);
IOH_CHECK_OFFSET(Player, load_state, 0x228);
IOH_CHECK_OFFSET(Player, unk_23C, 0x23C);
IOH_CHECK_OFFSET(Player, facing, 0x240);
IOH_CHECK_OFFSET(Player, animal, 0x24C);
IOH_CHECK_OFFSET(Player, toss_empties_stack, 0x250);
IOH_CHECK_OFFSET(Player, animal_in_flight, 0x251);
IOH_CHECK_OFFSET(Player, force_touch_move, 0x252);
IOH_CHECK_OFFSET(Player, action_state, 0x254);
IOH_CHECK_OFFSET(Player, field_scene_ptr, 0x258);
IOH_CHECK_OFFSET(Player, tool_swing, 0x25C);
IOH_CHECK_OFFSET(Player, prev_facing_direction, 0x350);
IOH_CHECK_OFFSET(Player, gait_current, 0x354);
IOH_CHECK_OFFSET(Player, gait_requested, 0x358);
IOH_CHECK_OFFSET(Player, action_in_progress, 0x362);
IOH_CHECK_OFFSET(Player, early_release_pending, 0x365);
IOH_CHECK_OFFSET(Player, bed_walk_speed, 0x368);
IOH_CHECK_OFFSET(Player, bed_walk_direction, 0x36C);
IOH_CHECK_OFFSET(Player, bed_walk_timer, 0x378);
IOH_CHECK_OFFSET(Player, jump_speed, 0x37C);
IOH_CHECK_OFFSET(Player, jump_direction, 0x380);
IOH_CHECK_OFFSET(Player, jump_timer, 0x38C);
IOH_CHECK_OFFSET(Player, horse_move_speed, 0x390);
IOH_CHECK_OFFSET(Player, horse_move_direction, 0x394);
IOH_CHECK_OFFSET(Player, horse_mount_timer, 0x3A0);
IOH_CHECK_OFFSET(Player, horse_dismount_timer, 0x3A2);
IOH_CHECK_OFFSET(Player, toolbar_ctx, 0x3B0);
IOH_CHECK_OFFSET(Player, held_item_object, 0x46C);
IOH_CHECK_OFFSET(Player, held_item_is_staged, 0x470);
IOH_CHECK_OFFSET(Player, stashed_held_item, 0x474);
IOH_CHECK_OFFSET(Player, held_item_stashed, 0x480);
IOH_CHECK_OFFSET(Player, action_ring, 0x484);
IOH_CHECK_OFFSET(Player, action_ring_read, 0x54C);
IOH_CHECK_OFFSET(Player, action_ring_write, 0x54D);
IOH_CHECK_OFFSET(Player, ring_wait, 0x550);
IOH_CHECK_OFFSET(Player, cell_pause_frames, 0x551);
IOH_CHECK_OFFSET(Player, pending_message_bank, 0x554);
IOH_CHECK_OFFSET(Player, pending_message_id, 0x558);
IOH_CHECK_OFFSET(Player, pending_event, 0x55C);
IOH_CHECK_OFFSET(Player, cell_pause_phase, 0x560);
IOH_CHECK_OFFSET(Player, footstep_timer, 0x564);
IOH_CHECK_OFFSET(Player, pending_equip, 0x56B);
IOH_CHECK_OFFSET(Player, pending_take_out, 0x56C);
IOH_CHECK_OFFSET(Player, equip_display_pending, 0x56D);
IOH_CHECK_OFFSET(Player, bound_walking, 0x56E);
IOH_CHECK_OFFSET(Player, walk_scale, 0x570);
IOH_CHECK_OFFSET(Player, stamina_regen_timer, 0x574);
IOH_CHECK_OFFSET(Player, fullness_regen_timer, 0x580);
IOH_CHECK_OFFSET(Player, stamina_regen, 0x58C);
IOH_CHECK_OFFSET(Player, fullness_stamina_regen, 0x592);
IOH_CHECK_OFFSET(Player, fullness_regen, 0x598);
IOH_CHECK_OFFSET(Player, reach_check_off, 0x59E);
IOH_CHECK_OFFSET(Player, picked_stacks, 0x5A0);
IOH_CHECK_OFFSET(Player, picked_next, 0x5D0);
IOH_CHECK_OFFSET(Player, picked_count, 0x5D1);
IOH_CHECK_OFFSET(Player, charge_effect, 0x5D4);
IOH_CHECK_OFFSET(Player, water_edge_effect, 0x5D8);
IOH_CHECK_OFFSET(Player, unk_5DC, 0x5DC);
IOH_CHECK_OFFSET(Player, unk_5E0, 0x5E0);
IOH_CHECK_OFFSET(Player, throw_point, 0x5F0);
IOH_CHECK_OFFSET(Player, throw_point_is_set, 0x5FC);
IOH_CHECK_OFFSET(Player, held_eat_kind, 0x5E8);
IOH_CHECK_OFFSET(Player, facing_quarter, 0x361);
IOH_CHECK_OFFSET(Player, swing_charged, 0x5FD);
IOH_CHECK_OFFSET(Player, footprint_foot, 0x5FE);
IOH_CHECK_OFFSET(Player, water_edge_stale, 0x5FF);
IOH_CHECK_OFFSET(Player, toss_drop_in_front, 0x600);
IOH_CHECK_OFFSET(Player, tool_range_grid, 0x604);
IOH_CHECK_OFFSET(Player, pending_use, 0x608);
IOH_CHECK_OFFSET(Player, pending_use_frames, 0x60C);
IOH_CHECK_OFFSET(Player, toss_speed_x, 0x610);
IOH_CHECK_OFFSET(Player, toss_speed_y, 0x614);
IOH_CHECK_OFFSET(Player, toss_speed_z, 0x618);
IOH_CHECK_OFFSET(Player, toss_landing, 0x61C);
IOH_CHECK_OFFSET(Player, fishing_line, 0x628);
IOH_CHECK_OFFSET(FishingLine, bite_timer, 0x08);
IOH_CHECK_OFFSET(FishingLine, give_up, 0x0C);
IOH_CHECK_SIZE(FishingLine, 0x10);
IOH_CHECK_SIZE(Player, 0x638);

#endif
