#ifndef IOH_PLAYERUSER_HPP
#define IOH_PLAYERUSER_HPP

#include "common/event_ids.hpp"
#include "common/message_ids.hpp"
#include "common/types.h"

#include "game/player/player.hpp"

class PlayerMenuIcon;

/* The box around the player on the screen that a touch must hit, in pixels; higher up on
 * horseback. */
#define PLAYER_HIT_LEFT 10
#define PLAYER_HIT_RIGHT 15
#define PLAYER_HIT_ABOVE 34
#define PLAYER_HIT_BELOW 2
#define PLAYER_HIT_HORSEBACK_RAISE 32

/* A touch turns the player at once; they walk once it has lasted this many ticks, so a short tap
 * only turns them. */
#define TAP_MOVE_TICKS 5

/* The player with the user's input: the buttons and the stylus, the menu bar and the throw hint.
 * The scripts create it. */
class PlayerUser : public Player
{
  public:
    PlayerUser(struct FieldScene *scene);
    virtual ~PlayerUser();
    virtual bool update();
    virtual void render();
    virtual bool touched();

    bool not_at_station_event();
    void input_handler();
    PlayerExecMode slot_key_press(ToolbarSlot slot);
    PlayerExecMode slot_key_release(ToolbarSlot slot);
    PlayerExecMode touch_press_handler();
    PlayerExecMode touch_release_handler();
    PlayerExecMode horse_mount_resolve();
    PlayerExecMode held_item_drag_resolve();
    PlayerExecMode ground_item_pick_up();
    bool is_grass_or_grain(int type);
    PlayerExecMode pick_up_animal();
    PlayerExecMode map_forage_pick_up();
    PlayerExecMode interact_event_release_resolve();
    PlayerExecMode slot_press_handler(int slot, bool immediate);
    PlayerExecMode slot_release_resolve(int slot);
    void exec_mode_run(PlayerExecMode mode);
    void front_action_start(const ItemStack &stack);
    bool slot_press_uses_item(int slot);
    bool stack_is_food(ItemStack *stack);
    bool is_charge_tool(ItemStack *stack);
    bool animal_touch_poll();
    bool can_mount_horse();
    bool can_pick_up_animal();
    bool carried_animal_touched();
    bool carried_animal_touch_release_test();
    bool held_item_touched();
    bool touched_ground_item_find();
    bool touched_forage_find();
    bool touched_forage_in_reach();
    bool interact_event_find();
    bool is_throw_target_touched();
    bool is_water_ahead();
    void input_enable();
    void touch_facing_update();
    void face_touch_point();
    void menu_row_dispatch();
    void menu_close_and_unlock();
    void accessory_effects_recompute();
    void idle_timer_update();
    bool stack_uses_tool_equip(ItemStack *stack);
    ItemStack toolbar_stack_selected();
    ItemStack toolbar_stack_held();
    void message_queue(FieldMessageId message);
    void fishing_line_set(const FishingLine *record);
    void bound_walk_to_x(int x, int pace, bool unused);
    void bound_walk_to_z(int z, int pace, bool unused);
    bool script_walk_start(int x, int z, int pace, int unused);
    bool script_walk_step();
    void throw_hint_create();
    void throw_hint_retire();
    void throw_hint_update();
    bool throw_hint_point_get(VecFx32 *hit_pos);

    s8 touch_ticks;  /* how long a touch on open ground has lasted, up to TAP_MOVE_TICKS */
    s16 idle_frames; /* frames without input */
    PlayerMenuIcon *menu_icon; /* the menu bar */
    s8 input_enabled;
    s8 toolbar_shown;           /* the scripts hide the toolbar */
    u8 unk_642;                 /* cleared, never read */
    bool shoulder_button_latch; /* this press of L or R dropped a tap: it is not for running */
    s8 touch_tap_dispatched;    /* touch_press_handler has run for this touch */
    s32 pending_cell_index;     /* the ground cell under the stylus, negative for none */
    EventId pending_interact_event_id;
    s8 touch_blocked_latch;   /* the touch belongs to a text box until the stylus is lifted */
    ItemStack pickup_request; /* the item to pick up, item_id -1 for none */
    s32 bound_x;              /* where a scripted walk ends */
    s32 bound_y;
    s32 bound_z;
    s8 bound_direction; /* a Direction */
    Effect *throw_hint;
};
IOH_CHECK_OFFSET(PlayerUser, touch_ticks, 0x638);
IOH_CHECK_OFFSET(PlayerUser, idle_frames, 0x63A);
IOH_CHECK_OFFSET(PlayerUser, menu_icon, 0x63C);
IOH_CHECK_OFFSET(PlayerUser, input_enabled, 0x640);
IOH_CHECK_OFFSET(PlayerUser, toolbar_shown, 0x641);
IOH_CHECK_OFFSET(PlayerUser, shoulder_button_latch, 0x643);
IOH_CHECK_OFFSET(PlayerUser, touch_tap_dispatched, 0x644);
IOH_CHECK_OFFSET(PlayerUser, pending_cell_index, 0x648);
IOH_CHECK_OFFSET(PlayerUser, pending_interact_event_id, 0x64C);
IOH_CHECK_OFFSET(PlayerUser, touch_blocked_latch, 0x650);
IOH_CHECK_OFFSET(PlayerUser, pickup_request, 0x652);
IOH_CHECK_OFFSET(PlayerUser, bound_x, 0x660);
IOH_CHECK_OFFSET(PlayerUser, bound_z, 0x668);
IOH_CHECK_OFFSET(PlayerUser, bound_direction, 0x66C);
IOH_CHECK_OFFSET(PlayerUser, throw_hint, 0x670);
IOH_CHECK_SIZE(PlayerUser, 0x674);

#endif
