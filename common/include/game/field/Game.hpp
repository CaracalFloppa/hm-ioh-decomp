/* The island scene. */
#ifndef IOH_GAME_HPP
#define IOH_GAME_HPP

#include <nitro/os/common/tick.h>

#include "common/game_stat_ids.hpp"
#include "common/item_ids.hpp"
#include "common/map_ids.hpp"
#include "common/types.h"

#include "game/script/DSFarmScriptPlayer.hpp"

#include "system/objects/object_node.hpp"
#include "system/render/gx_display_init.hpp"
#include "system/scene/scene_manager.hpp"

struct SceneCamera;

struct Player;
class PlayerUser;
struct Ground;
struct Map3d;
struct MsgTalk;
struct Properties;
struct GameState;

/* The island scene. It owns the map, the ground, the player, the camera and the text box, runs
 * all field objects each frame, and is the script player for the field's events
 * (field_scene_commands.cpp). */
class FieldScene : public ObjectNode, public DSFarmScriptPlayer
{
  public:
    FieldScene();
    virtual ~FieldScene();
    virtual bool update();
    virtual void render();
    virtual void vblank();
    /* The script player's side. */
    virtual void event_start_hook();
    virtual void closed();
    virtual ScriptResult dispatch(ScriptCommand command);

    /* The scene's script commands by kind; each answers -1 for a command that is not its own. */
    ScriptResult cmd_ui_fade(ScriptCommand command);
    ScriptResult cmd_npc_actor(ScriptCommand command);
    ScriptResult cmd_text(ScriptCommand command);
    ScriptResult cmd_text_window(ScriptCommand command);
    ScriptResult cmd_sound(ScriptCommand command);
    ScriptResult cmd_item_query(ScriptCommand command);
    ScriptResult cmd_item_stack(ScriptCommand command);
    ScriptResult cmd_calendar(ScriptCommand command);
    ScriptResult cmd_map(ScriptCommand command);
    ScriptResult cmd_player_action(ScriptCommand command);
    ScriptResult cmd_fishing(ScriptCommand command);
    ScriptResult cmd_camera(ScriptCommand command);
    ScriptResult cmd_night(ScriptCommand command);
    ScriptResult cmd_inhabitant_record(ScriptCommand command);
    ScriptResult cmd_money_shipping(ScriptCommand command);
    ScriptResult cmd_animals(ScriptCommand command);
    ScriptResult cmd_game_stat(ScriptCommand command);
    ScriptResult cmd_scene_request(ScriptCommand command);
    ScriptResult cmd_screens(ScriptCommand command);
    ScriptResult cmd_properties(ScriptCommand command);
    ScriptResult cmd_animation(ScriptCommand command);
    ScriptResult cmd_ranking(ScriptCommand command);
    ScriptResult cmd_exit(ScriptCommand command);

    /* The mine's floor exits. */
    void mine_descend_event(bool pitfall);
    void mine_ladder_event();
    void player_toolbar_rebuild();
    void exit_to(WorldSceneId target);
    void facility_items_place(MapId map);
    int music_id_get();
    void music_apply();
    void display_init();
    void frame_reset();
    void update_hook();
    void event_pump();
    void light_setup();
    void day_light_update();
    int light_channel_get(int day_phase, GxLightChannel channel);
    bool is_clock_paused();
    bool exit_is_petting();
    void facility_item_place(ItemId item, int x, int z);
    void facility_item_place_if_filled(GameState *game_state, GameStatId first_slot,
                                       GameStatId count_stat, int min_slots, ItemId item, int x,
                                       int z);
    void start_first_event(MapId map);

    u8 unk_780;          /* the constructor sets 1 */
    u8 game_ready;       /* the scene was built whole: the game state has been set up */
    bool exiting;        /* everything is released; the scene goes when its script has ended */
    bool exit_requested; /* exit_to */
    WorldSceneId exit_target;
    /* how long render's last passes took */
    OSTick billboard_ticks;
    OSTick widget_ticks;
    OSTick model_ticks;
    MsgTalk *text_box;
    PlayerUser *player;
    SceneCamera *camera;
    struct Ground *ground;
    s32 unk_7B0; /* the constructor clears these two; nothing reads them */
    s32 unk_7B4;
    Properties *properties; /* the objects a script placed */
    struct Map3d *map3d;
    /* The next map change also releases and rebuilds the fade overlay, the mental icons and the
     * text box (SCRIPT_CMD_MAP_FULL_RELOAD). */
    bool rebuild_overlays;
    u8 unk_7C1[0x840 - 0x7C1]; /* no code touches these bytes */
    s32 unk_840;               /* display_init clears it */
};

IOH_CHECK_OFFSET(FieldScene, field_mode, 0x380); /* the script player */
IOH_CHECK_OFFSET(FieldScene, event_id, 0x540);
IOH_CHECK_OFFSET(FieldScene, text_box, 0x7A0);
IOH_CHECK_OFFSET(FieldScene, player, 0x7A4);
IOH_CHECK_OFFSET(FieldScene, ground, 0x7AC);
IOH_CHECK_OFFSET(FieldScene, properties, 0x7B8);
IOH_CHECK_OFFSET(FieldScene, map3d, 0x7BC);
IOH_CHECK_OFFSET(FieldScene, game_ready, 0x781);
IOH_CHECK_OFFSET(FieldScene, exit_target, 0x784);
IOH_CHECK_OFFSET(FieldScene, billboard_ticks, 0x788);
IOH_CHECK_OFFSET(FieldScene, camera, 0x7A8);
IOH_CHECK_SIZE(FieldScene, 0x844);

#endif
