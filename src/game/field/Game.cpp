/* The island scene: builds the object pools, runs and draws everything on the field each frame,
 * sets the light for the time of day, plays the music, shows what is in the feeders and
 * incubators, and hands the pending events to the scripts. */
#include "game/field/Game.hpp"

#include <nitro/fx/fx.h>
#include <nitro/gx/g3x.h>
#include <nitro/gx/g3imm.h>
#include <nitro/gx/gx_vramcnt.h>
#include <nitro/os/common/system.h>
#include <nitro/os/common/tick.h>
#include <stdlib.h>
#include <nnsys/g3d/glbstate.h>
#include <nnsys/g3d/util.h>

#include "common/event_ids.hpp"
#include "common/fx.hpp"
#include "common/game_stat_ids.hpp"
#include "common/heap.h"
#include "common/item_ids.hpp"
#include "common/map_ids.hpp"
#include "common/object_manager.hpp"
#include "common/sound_labels.hpp"
#include "common/types.h"

#include "game/animals/animal_actor.hpp"
#include "game/animals/animal_manager.hpp"
#include "game/animals/animal_record.hpp"
#include "game/animals/Egg.hpp"
#include "game/calendar/Calendar.hpp"
#include "game/calendar/EffectWeather.hpp"
#include "game/calendar/festival_calendar.hpp"
#include "game/calendar/game_clock.hpp"
#include "game/calendar/weather.hpp"
#include "game/cooking/BoxCook.hpp"
#include "game/cooking/Cook.hpp"
#include "game/cooking/SubRecipe.hpp"
#include "game/development/Structure.hpp"
#include "game/development/SubExtension.hpp"
#include "game/field/crop_data.hpp"
#include "game/field/ground.hpp"
#include "game/field/ground_object.hpp"
#include "game/field/map3d.hpp"
#include "game/field/scene_camera.hpp"
#include "game/field/scene_request.hpp"
#include "game/field/summit_sky.hpp"
#include "game/field/tool_range_grid.hpp"
#include "game/game_state/game_state.hpp"
#include "game/items/Item.hpp"
#include "game/items/item_containers.hpp"
#include "game/milestones/completion_checks.hpp"
#include "game/milestones/offering_milestone_check.hpp"
#include "game/milestones/pedometer_milestone_check.hpp"
#include "game/milestones/thrown_item_milestone_check.hpp"
#include "game/milestones/witch_princess_gift_milestone_check.hpp"
#include "game/npcs/Inhabitant.hpp"
#include "game/npcs/InhabitantManager.hpp"
#include "game/player/player.hpp"
#include "game/player/PlayerUser.hpp"
#include "game/script/Properties.hpp"
#include "game/script/script_item_list.hpp"
#include "game/shops/ShopMain.hpp"

#include "system/debug/debug_print.hpp"
#include "system/input/input.hpp"
#include "system/objects/object_node.hpp"
#include "system/render/Effect.hpp"
#include "system/render/effect_manager.hpp"
#include "system/render/gx_display_init.hpp"
#include "system/render/model.hpp"
#include "system/render/widget_list.hpp"
#include "system/scene/scene_manager.hpp"
#include "system/sound/sound.hpp"
#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/brightness_fade.hpp"
#include "system/sprite/fade_overlay.hpp"
#include "system/sprite/screen_fade.hpp"
#include "system/sprite/sprite.hpp"
#include "system/sprite/sprite_types.hpp"
#include "system/text/Font.hpp"
#include "system/text/Msg.hpp"
#include "system/text/MsgTalk.hpp"

#include "ui/assets_book/ShisanMain.hpp"
#include "ui/assets_book/SubAnimal.hpp"
#include "ui/assets_book/SubBalance.hpp"
#include "ui/assets_book/SubFishing.hpp"
#include "ui/assets_book/SubInhabitant.hpp"
#include "ui/assets_book/SubMine.hpp"
#include "ui/assets_book/SubShisanMain.hpp"
#include "ui/diary/Diary.hpp"
#include "ui/diary/SubDiary.hpp"
#include "ui/field/MiniMap.hpp"
#include "ui/field/SubEvent.hpp"
#include "ui/name_entry/InputBirthday.hpp"
#include "ui/name_entry/InputScreen.hpp"
#include "ui/name_entry/SubNameBirth.hpp"
#include "ui/rucksack/BoxSuteki.hpp"
#include "ui/rucksack/BoxTool.hpp"
#include "ui/rucksack/ruck.hpp"
#include "ui/SubItemDetail.hpp"
#include "ui/title/OpeningScreen.hpp"
#include "ui/title/Staffroll.hpp"

// --------------------
// CONSTANTS
// --------------------

#define LIGHT_BLEND_SECONDS 3600 /* day_light_update: the hour before the next day phase */

// --------------------
// DATA
// --------------------

/* The light, and the light when it is cloudy, rains, drizzles or snows, 0..31 a channel
 * (light_channel_get). A typhoon and a blizzard use the first. */
static const unsigned char day_light[DAY_PHASE_COUNT][GX_LIGHT_CHANNEL_COUNT] = {
    /* DAY_PHASE_MORNING */ {26, 31, 31},
    /* DAY_PHASE_DAYTIME */ {31, 31, 31},
    /* DAY_PHASE_EVENING */ {27, 21, 15},
    /* DAY_PHASE_NIGHT */ {11, 11, 25},
};
IOH_CHECK_COUNT(day_light, DAY_PHASE_COUNT);
static const unsigned char bad_weather_light[DAY_PHASE_COUNT][GX_LIGHT_CHANNEL_COUNT] = {
    /* DAY_PHASE_MORNING */ {25, 25, 25},
    /* DAY_PHASE_DAYTIME */ {25, 25, 25},
    /* DAY_PHASE_EVENING */ {25, 21, 15},
    /* DAY_PHASE_NIGHT */ {11, 11, 25},
};
IOH_CHECK_COUNT(bad_weather_light, DAY_PHASE_COUNT);

// --------------------
// FUNCTIONS
// --------------------

static inline u32 animal_actor_block_size()
{
    return AnimalManager::instance()->actor_block_size;
}

static inline u32 animal_actor_count()
{
    u32 total = 0;
    u32 i = 0;
    do {
        total += animal_kind_actor_counts[i];
    } while (++i < ANIMAL_KINDS);
    return total;
}

inline void FieldScene::start_first_event(MapId map)
{
    start_event(EVENT_MAP_ENTRY, map, 0, 0, 0, 0, 0, 0);
}

/* Build the pools; then, once the game state has been set up, everything the island needs. The
 * first event is the arrival on the saved map, in the player's house when no save slot is chosen
 * yet. */
#pragma push
#pragma opt_propagation off
FieldScene::FieldScene()
{
    int i;

    unk_780 = 1;
    game_ready = 0;
    text_box = 0;
    player = 0;
    camera = 0;
    ground = 0;
    unk_7B0 = 0;
    unk_7B4 = 0;
    map3d = 0;
    rebuild_overlays = 0;
    debug_print_enable(0);
    debug_print_enable(1);
    game_ready = GameState::instance()->init_once_done == 1;
    GameState::instance()->init_once();
    brightness_fade_state_reset();
    sound_heap_set_state(1);
    sound_load_group(GROUP_SE_MEMORY);
    sound_heap_save_state();

    i = 0;
    do {
        g_object_manager.pool[i] = 0;
    } while (++i < OBJECT_POOL_COUNT);
    g_object_manager.pool[POOL_MAP3D] = new ObjectPool(sizeof(Map3d), MAP3D_POOL_BLOCKS);
    g_object_manager.pool[POOL_SUMMIT_SKY_MAP] =
        new ObjectPool(sizeof(SummitSky), SUMMIT_SKY_MAP_POOL_BLOCKS);
    g_object_manager.pool[POOL_GROUND] = new ObjectPool(sizeof(Ground), 1);
    g_object_manager.pool[POOL_SCENE_REQUEST] = new ObjectPool(sizeof(SceneRequest), 1);
    g_object_manager.pool[POOL_SHISAN_MAIN] = new ObjectPool(sizeof(ShisanMain), 1);
    g_object_manager.pool[POOL_INPUT_SCREEN] = new ObjectPool(sizeof(InputScreen), 1);
    g_object_manager.pool[POOL_INPUT_BIRTHDAY] = new ObjectPool(sizeof(InputBirthday), 1);
    g_object_manager.pool[POOL_CALENDAR] = new ObjectPool(sizeof(Calendar), 1);
    g_object_manager.pool[POOL_RUCK] = new ObjectPool(sizeof(Ruck), 1);
    g_object_manager.pool[POOL_COOK] = new ObjectPool(sizeof(Cook), 1);
    g_object_manager.pool[POOL_DIARY_SCREEN] = new ObjectPool(sizeof(DiaryScreen), 1);
    g_object_manager.pool[POOL_BOX_TOOL] = new ObjectPool(sizeof(BoxTool), 1);
    g_object_manager.pool[POOL_BOX_SUTEKI] = new ObjectPool(sizeof(BoxSuteki), 1);
    g_object_manager.pool[POOL_BOX_COOK] = new ObjectPool(sizeof(BoxCook), 1);
    g_object_manager.pool[POOL_SUB_ITEM_DETAIL] = new ObjectPool(sizeof(SubItemDetail), 1);
    g_object_manager.pool[POOL_SUB_SHISAN_MAIN] = new ObjectPool(sizeof(SubShisanMain), 1);
    g_object_manager.pool[POOL_SUB_CALENDAR] = new ObjectPool(sizeof(SubCalendar), 1);
    g_object_manager.pool[POOL_SUB_BALANCE] = new ObjectPool(sizeof(SubBalance), 1);
    g_object_manager.pool[POOL_SUB_ANIMAL] = new ObjectPool(sizeof(SubAnimal), 1);
    g_object_manager.pool[POOL_SUB_FISHING] = new ObjectPool(sizeof(SubFishing), 1);
    g_object_manager.pool[POOL_SUB_RECIPE] = new ObjectPool(sizeof(SubRecipe), 1);
    g_object_manager.pool[POOL_UNK_16] = new ObjectPool(64, 1);
    g_object_manager.pool[POOL_SUB_INHABITANT] = new ObjectPool(sizeof(SubInhabitant), 1);
    g_object_manager.pool[POOL_SUB_MINE] = new ObjectPool(sizeof(SubMine), 1);
    g_object_manager.pool[POOL_SUB_EXTENSION] = new ObjectPool(sizeof(SubExtension), 1);
    g_object_manager.pool[POOL_UNK_1A] = new ObjectPool(64, 1);
    g_object_manager.pool[POOL_UNK_1B] = new ObjectPool(260, 1);
    g_object_manager.pool[POOL_SUB_EVENT] = new ObjectPool(sizeof(SubEvent), 1);
    g_object_manager.pool[POOL_SUB_NAME_BIRTH] = new ObjectPool(sizeof(SubNameBirth), 1);
    g_object_manager.pool[POOL_SUB_DIARY] = new ObjectPool(sizeof(SubDiary), 1);
    g_object_manager.pool[POOL_UNK_1F] = new ObjectPool(20, 1);
    g_object_manager.pool[POOL_OPENING_SCREEN] = new ObjectPool(sizeof(OpeningScreen), 1);
    g_object_manager.pool[POOL_SHOP_MAIN] = new ObjectPool(sizeof(ShopMain), 1);
    g_object_manager.pool[POOL_STAFFROLL] = new ObjectPool(sizeof(Staffroll), 1);
    g_object_manager.pool[POOL_PLAYER_USER] = new ObjectPool(sizeof(PlayerUser), 1);
    g_object_manager.pool[POOL_SCENE_CAMERA] = new ObjectPool(sizeof(SceneCamera), 1);
    g_object_manager.pool[POOL_ITEM] = new ObjectPool(sizeof(Item), ITEM_POOL_BLOCKS);
    g_object_manager.pool[POOL_EFFECT_WEATHER] = new ObjectPool(sizeof(EffectWeather), 1);
    g_object_manager.pool[POOL_GROUND_OBJECT] =
        new ObjectPool(sizeof(GroundObject), GROUND_OBJECT_POOL_BLOCKS);
    g_object_manager.pool[POOL_STRUCTURE] =
        new ObjectPool(sizeof(Structure), STRUCTURE_POOL_BLOCKS);
    g_object_manager.pool[POOL_EGG] = new ObjectPool(sizeof(Egg), EGG_POOL_BLOCKS);
    g_object_manager.pool[POOL_INHABITANT] =
        new ObjectPool(sizeof(Inhabitant), INHABITANT_POOL_BLOCKS);
    g_object_manager.pool[POOL_ANIMAL_ACTOR] =
        new ObjectPool(animal_actor_block_size(), animal_actor_count());
    g_object_manager.pool[POOL_PROPERTIES] = new ObjectPool(sizeof(Properties), 1);
    g_object_manager.pool[POOL_EFFECT] = new ObjectPool(sizeof(Effect), EFFECT_POOL_BLOCKS);
    g_object_manager.pool[POOL_MSG] = new ObjectPool(sizeof(Msg), MSG_POOL_BLOCKS);
    g_object_manager.pool[POOL_SCREEN_FADE] =
        new ObjectPool(sizeof(ScreenFade), SCREEN_FADE_POOL_BLOCKS);
    g_object_manager.pool[POOL_BILLBOARD_EFFECT] = new ObjectPool(sizeof(ToolRangeGrid), 1);
    FadeOverlay::instance()->stop_fade();
    if (game_ready == 0)
        return;

    display_init();
    FadeOverlay::instance()->create_sprite();
    EffectManager::instance()->create_mentalicon();
    text_box = new ("Game.cpp(264)") MsgTalk;
    InhabitantManager::instance()->reload_all_saved();
    AnimalManager::instance()->scene_set(this);
    if (active_minigame != 0) {
        int music = minigame_saved_music;
        if (music != 0) {
            sound_heap_restore_state();
            sound_load_sequence(music);
            sound_play(music, SOUND_VOICE_BGM);
        }
    }
    properties = new Properties;
    new (g_object_manager.pool[POOL_SCENE_REQUEST]) SceneRequest(this);
    exiting = 0;
    exit_requested = 0;
    exit_target = WORLD_SCENE_NONE;
    if (GameState::instance()->save_slot_get() != -1) {
        if (!GameState::instance()->is_new_game()) {
            start_first_event(GameState::instance()->current_map);
            return;
        }
    } else {
        start_first_event(MAP_MY01_ROOM);
        return;
    }
    start_first_event(GameState::instance()->current_map);
}
#pragma pop

/* A scene that was ready has deleted its pools already (update, on leaving) and releases the
 * rest; one that was not deletes the pools. */
FieldScene::~FieldScene()
{
    int i;

    if (game_ready == 0) {
        for (i = 0; i < OBJECT_POOL_COUNT; i++)
            delete g_object_manager.pool[i];
    } else {
        BillboardDrawList::s_instance->in_world_scene = 0;
        WidgetList::instance()->in_world_scene = 0;
        delete text_box;
        FadeOverlay::instance()->release();
        EffectManager::instance()->release_all_effects();
        font_unload_streamed();
        crop_data_release();
    }
}

/* One frame. On the way out everything is released at once, and the scene goes when its script
 * has ended. */
bool FieldScene::update()
{
    int i;

    if (game_ready == 0) {
        SceneManager::instance()->request(WORLD_SCENE_TITLE);
        return false;
    }
    frame_reset();
    update_hook();
    g_object_manager.pool[POOL_SCENE_REQUEST]->update();
    event_pump();
    if (g_keys_pressed & PAD_BUTTON_START)
        is_running(); /* does nothing: the answer is not used */
    if (!text_box->is_active())
        tick();
    if (!is_clock_paused())
        music_apply();
    if (SceneRequest::keeps_world(SceneRequest::built_scene())) {
        InhabitantManager::instance()->touch_update();
        AnimalManager::instance()->tick();
        g_object_manager.pool[POOL_SCENE_CAMERA]->update();
        g_object_manager.pool[POOL_MAP3D]->update();
        g_object_manager.pool[POOL_SUMMIT_SKY_MAP]->update();
        g_object_manager.pool[POOL_GROUND]->update();
        g_object_manager.pool[POOL_PLAYER_USER]->update();
        g_object_manager.pool[POOL_EFFECT_WEATHER]->update();
        g_object_manager.pool[POOL_GROUND_OBJECT]->update();
        g_object_manager.pool[POOL_STRUCTURE]->update();
        g_object_manager.pool[POOL_EGG]->update();
        g_object_manager.pool[POOL_INHABITANT]->update();
        g_object_manager.pool[POOL_ANIMAL_ACTOR]->update();
        g_object_manager.pool[POOL_PROPERTIES]->update();
        g_object_manager.pool[POOL_ITEM]->update();
        hud_pool_update();
        g_object_manager.pool[POOL_EFFECT]->update();
    }
    /* Until a save slot is chosen the ground is updated once more, also in the scenes that do not
     * keep the world. */
    if (GameState::instance()->save_slot_get() == -1)
        g_object_manager.pool[POOL_GROUND]->update();
    g_object_manager.pool[POOL_COOK]->update();
    g_object_manager.pool[POOL_SHISAN_MAIN]->update();
    g_object_manager.pool[POOL_INPUT_BIRTHDAY]->update();
    g_object_manager.pool[POOL_INPUT_SCREEN]->update();
    g_object_manager.pool[POOL_CALENDAR]->update();
    g_object_manager.pool[POOL_RUCK]->update();
    g_object_manager.pool[POOL_DIARY_SCREEN]->update();
    g_object_manager.pool[POOL_BOX_TOOL]->update();
    g_object_manager.pool[POOL_BOX_SUTEKI]->update();
    g_object_manager.pool[POOL_BOX_COOK]->update();
    g_object_manager.pool[POOL_SUB_ITEM_DETAIL]->update();
    g_object_manager.pool[POOL_SUB_SHISAN_MAIN]->update();
    g_object_manager.pool[POOL_SUB_CALENDAR]->update();
    g_object_manager.pool[POOL_SUB_BALANCE]->update();
    g_object_manager.pool[POOL_SUB_ANIMAL]->update();
    g_object_manager.pool[POOL_SUB_FISHING]->update();
    g_object_manager.pool[POOL_SUB_RECIPE]->update();
    g_object_manager.pool[POOL_UNK_16]->update();
    g_object_manager.pool[POOL_SUB_INHABITANT]->update();
    g_object_manager.pool[POOL_SUB_MINE]->update();
    g_object_manager.pool[POOL_SUB_EXTENSION]->update();
    g_object_manager.pool[POOL_UNK_1A]->update();
    g_object_manager.pool[POOL_UNK_1B]->update();
    g_object_manager.pool[POOL_SUB_EVENT]->update();
    g_object_manager.pool[POOL_SUB_NAME_BIRTH]->update();
    g_object_manager.pool[POOL_SHOP_MAIN]->update();
    g_object_manager.pool[POOL_STAFFROLL]->update();
    g_object_manager.pool[POOL_SUB_DIARY]->update();
    g_object_manager.pool[POOL_UNK_1F]->update();
    g_object_manager.pool[POOL_OPENING_SCREEN]->update();
    g_object_manager.pool[POOL_MSG]->update();
    g_object_manager.pool[POOL_SCREEN_FADE]->update();
    g_object_manager.pool[POOL_BILLBOARD_EFFECT]->update();
    if (map3d != 0) {
        if (SceneRequest::keeps_world(SceneRequest::built_scene()))
            GameState::instance()->current_map = map3d->type;
    }
    text_box->update();
    if (text_box->is_finished())
        text_box->finish();
    if (is_clock_paused()) {
        game_clock_paused = 1;
    } else {
        game_clock_tick();
        game_clock_paused = 0;
    }
    if (exiting) {
        if (!is_running()) {
            SceneManager::instance()->request(exit_target);
            for (i = 0; i < OBJECT_POOL_COUNT; i++)
                delete g_object_manager.pool[i];
            return false;
        }
        return true;
    }
    if (!exiting && exit_requested) {
        exiting = 1;
        if (!exit_is_petting()) {
            InhabitantManager::instance()->slots_release_all();
            hud_pool_release();
        }
        AnimalManager::instance()->close();
        for (i = 0; i < OBJECT_POOL_COUNT; i++) {
            if (g_object_manager.pool[i] != 0) {
                g_object_manager.pool[i]->release_all();
                g_object_manager.pool[i]->update();
            }
        }
        BillboardDrawList::instance()->clear();
        WidgetList::instance()->clear();
        ModelList::instance()->clear();
        sound_stop_sequence(1, SOUND_VOICE_BGM);
    }
    WidgetList::instance()->update();
    brightness_fade_update();
    return true;
}

/* Draw the pools, then the lists they filled, centered on the player or else on the camera. */
void FieldScene::render()
{
    light_setup();
    if (SceneRequest::keeps_world(SceneRequest::built_scene())) {
        g_object_manager.pool[POOL_MAP3D]->render();
        g_object_manager.pool[POOL_SUMMIT_SKY_MAP]->render();
        g_object_manager.pool[POOL_GROUND]->render();
        g_object_manager.pool[POOL_PLAYER_USER]->render();
        g_object_manager.pool[POOL_GROUND_OBJECT]->render();
        if (event_id != EVENT_FESTIVAL_IN_YOUR_HONOR)
            g_object_manager.pool[POOL_STRUCTURE]->render();
        g_object_manager.pool[POOL_EGG]->render();
        g_object_manager.pool[POOL_INHABITANT]->render();
        g_object_manager.pool[POOL_ANIMAL_ACTOR]->render();
        g_object_manager.pool[POOL_PROPERTIES]->render();
        g_object_manager.pool[POOL_ITEM]->render();
        hud_pool_render();
        g_object_manager.pool[POOL_OPENING_SCREEN]->render();
    }
    g_object_manager.pool[POOL_COOK]->render();
    g_object_manager.pool[POOL_SHISAN_MAIN]->render();
    g_object_manager.pool[POOL_INPUT_BIRTHDAY]->render();
    g_object_manager.pool[POOL_INPUT_SCREEN]->render();
    g_object_manager.pool[POOL_CALENDAR]->render();
    g_object_manager.pool[POOL_RUCK]->render();
    g_object_manager.pool[POOL_DIARY_SCREEN]->render();
    g_object_manager.pool[POOL_BOX_TOOL]->render();
    g_object_manager.pool[POOL_BOX_SUTEKI]->render();
    g_object_manager.pool[POOL_BOX_COOK]->render();
    g_object_manager.pool[POOL_SUB_ITEM_DETAIL]->render();
    g_object_manager.pool[POOL_SUB_SHISAN_MAIN]->render();
    g_object_manager.pool[POOL_SUB_CALENDAR]->render();
    g_object_manager.pool[POOL_SUB_BALANCE]->render();
    g_object_manager.pool[POOL_SUB_ANIMAL]->render();
    g_object_manager.pool[POOL_SUB_FISHING]->render();
    g_object_manager.pool[POOL_SUB_RECIPE]->render();
    g_object_manager.pool[POOL_UNK_16]->render();
    g_object_manager.pool[POOL_SUB_INHABITANT]->render();
    g_object_manager.pool[POOL_SUB_MINE]->render();
    g_object_manager.pool[POOL_SUB_EXTENSION]->render();
    g_object_manager.pool[POOL_UNK_1A]->render();
    g_object_manager.pool[POOL_UNK_1B]->render();
    g_object_manager.pool[POOL_SUB_EVENT]->render();
    g_object_manager.pool[POOL_SUB_NAME_BIRTH]->render();
    g_object_manager.pool[POOL_SHOP_MAIN]->render();
    g_object_manager.pool[POOL_STAFFROLL]->render();
    g_object_manager.pool[POOL_SUB_DIARY]->render();
    g_object_manager.pool[POOL_UNK_1F]->render();
    g_object_manager.pool[POOL_MSG]->render();
    g_object_manager.pool[POOL_SCREEN_FADE]->render();
    g_object_manager.pool[POOL_BILLBOARD_EFFECT]->render();
    g_object_manager.pool[POOL_SCENE_CAMERA]->render();

    if (player != 0) {
        BillboardDrawList::s_instance->screen_base_z = player->pos()->z;
        WidgetList::s_instance->screen_base_z = player->pos()->z;
        {
            BillboardDrawList *manager = BillboardDrawList::s_instance;
            manager->focus_set(player->pos(), true);
        }
        {
            WidgetList *manager = WidgetList::instance();
            manager->focus_set(player->pos(), true);
        }
    } else {
        BillboardDrawList::s_instance->screen_base_z = camera->position.z;
        WidgetList::instance()->screen_base_z = camera->position.z;
        BillboardDrawList::s_instance->focus_set(&camera->look_at, true);
        WidgetList::instance()->focus_set(&camera->look_at, true);
    }

    billboard_ticks = OS_GetTick();
    BillboardDrawList::s_instance->draw();
    billboard_ticks = OS_GetTick() - billboard_ticks;
    widget_ticks = OS_GetTick();
    WidgetList::instance()->render();
    widget_ticks = OS_GetTick() - widget_ticks;
    NNS_G3dGlbOrthoW(FX32_CONST(18), FX32_CONST(-18), FX32_CONST(-24), FX32_CONST(24),
                     FX32_CONST(-1024), FX32_CONST(1024), FX32_CONST(1024));
    model_ticks = OS_GetTick();
    ModelList::instance()->draw();
    model_ticks = OS_GetTick() - model_ticks;
}

void FieldScene::vblank()
{
    g_object_manager.pool[POOL_MAP3D]->vblank();
    g_object_manager.pool[POOL_SUMMIT_SKY_MAP]->vblank();
    g_object_manager.pool[POOL_GROUND]->vblank();
    g_object_manager.pool[POOL_SUB_ITEM_DETAIL]->vblank();
    g_object_manager.pool[POOL_SUB_SHISAN_MAIN]->vblank();
    g_object_manager.pool[POOL_SUB_CALENDAR]->vblank();
    g_object_manager.pool[POOL_SUB_BALANCE]->vblank();
    g_object_manager.pool[POOL_SUB_ANIMAL]->vblank();
    g_object_manager.pool[POOL_SUB_FISHING]->vblank();
    g_object_manager.pool[POOL_SUB_RECIPE]->vblank();
    g_object_manager.pool[POOL_UNK_16]->vblank();
    g_object_manager.pool[POOL_SUB_INHABITANT]->vblank();
    g_object_manager.pool[POOL_SUB_MINE]->vblank();
    g_object_manager.pool[POOL_SUB_EXTENSION]->vblank();
    g_object_manager.pool[POOL_UNK_1A]->vblank();
    g_object_manager.pool[POOL_UNK_1B]->vblank();
    g_object_manager.pool[POOL_SUB_EVENT]->vblank();
    g_object_manager.pool[POOL_SUB_NAME_BIRTH]->vblank();
    g_object_manager.pool[POOL_SUB_DIARY]->vblank();
    g_object_manager.pool[POOL_UNK_1F]->vblank();
    g_object_manager.pool[POOL_OPENING_SCREEN]->vblank();
}

/* An event begins: close the text box and take the input from the player, but for the doors'
 * events. Fishing keeps the toolbar on the screen. */
void FieldScene::event_start_hook()
{
    text_box->stop();
    if (player == 0)
        return;
    if (event_id >= 0 && event_id <= EVENT_DOOR_LAST)
        return;
    if (event_id != EVENT_FISHING)
        player->toolbar_shown = 0;
    player->input_enabled = 0;
}

/* The event is over: the player has the input again. */
void FieldScene::closed()
{
    text_box->stop();
    if (player == 0)
        return;
    player->toolbar_shown = 1;
    player->input_enable();
}

void FieldScene::exit_to(WorldSceneId target)
{
    exit_requested = true;
    exit_target = target;
}

/* Show `item` at (x, z) when the building has at least `min_slots` slots (`count_stat`) and the
 * last of these is filled. */
inline void FieldScene::facility_item_place_if_filled(GameState *game_state, GameStatId first_slot,
                                                      GameStatId count_stat, int min_slots,
                                                      ItemId item, int x, int z)
{
    if (game_state->stat_get(first_slot + min_slots - 1) != 0 &&
        game_state->stat_get(count_stat) >= (unsigned int)min_slots)
        facility_item_place(item, x, z);
}

/* Show what the ranch's buildings hold: the feed in the feeders, the Fodder in the birthing
 * pens, the eggs in the incubators, the greenhouse's sun. */
void FieldScene::facility_items_place(MapId map)
{
    GameState *game_state = GameState::instance();

    switch (map) {
    case MAP_STABLE_ROOM:
        if (game_state->stat_get(STAT_PET_FEEDER_0) != 0)
            facility_item_place(ITEM_PET_FOOD_2, -63, -120);
        if (game_state->stat_get(STAT_PET_FEEDER_1) != 0)
            facility_item_place(ITEM_PET_FOOD_2, 95, -120);
        return;
    case MAP_BARN_SMALL_ROOM:
    case MAP_BARN_MEDIUM_ROOM:
    case MAP_BARN_XL_ROOM:
        /* Each size has the smaller ones' feeders too, so the sizes fall through. */
        switch (game_state->stat_get(STAT_BARN_SIZE)) {
        case BARN_SIZE_XL:
            facility_item_place_if_filled(game_state, STAT_BARN_FEEDER_0, STAT_BARN_FEEDER_COUNT, 9,
                                          ITEM_FODDER, -124, -310);
            facility_item_place_if_filled(game_state, STAT_BARN_FEEDER_0, STAT_BARN_FEEDER_COUNT,
                                          10, ITEM_FODDER, 125, -310);
            facility_item_place_if_filled(game_state, STAT_BARN_FEEDER_0, STAT_BARN_FEEDER_COUNT,
                                          11, ITEM_FODDER, 375, -310);
            facility_item_place_if_filled(game_state, STAT_BARN_FEEDER_0, STAT_BARN_FEEDER_COUNT,
                                          12, ITEM_FODDER, 625, -310);
        case BARN_SIZE_MEDIUM:
            facility_item_place_if_filled(game_state, STAT_BARN_FEEDER_0, STAT_BARN_FEEDER_COUNT, 5,
                                          ITEM_FODDER, 375, 70);
            facility_item_place_if_filled(game_state, STAT_BARN_FEEDER_0, STAT_BARN_FEEDER_COUNT, 6,
                                          ITEM_FODDER, 375, -120);
            facility_item_place_if_filled(game_state, STAT_BARN_FEEDER_0, STAT_BARN_FEEDER_COUNT, 7,
                                          ITEM_FODDER, 625, 70);
            facility_item_place_if_filled(game_state, STAT_BARN_FEEDER_0, STAT_BARN_FEEDER_COUNT, 8,
                                          ITEM_FODDER, 625, -120);
        case BARN_SIZE_SMALL:
            facility_item_place_if_filled(game_state, STAT_BARN_FEEDER_0, STAT_BARN_FEEDER_COUNT, 1,
                                          ITEM_FODDER, -124, 70);
            facility_item_place_if_filled(game_state, STAT_BARN_FEEDER_0, STAT_BARN_FEEDER_COUNT, 2,
                                          ITEM_FODDER, 125, 70);
            facility_item_place_if_filled(game_state, STAT_BARN_FEEDER_0, STAT_BARN_FEEDER_COUNT, 3,
                                          ITEM_FODDER, -124, -120);
            facility_item_place_if_filled(game_state, STAT_BARN_FEEDER_0, STAT_BARN_FEEDER_COUNT, 4,
                                          ITEM_FODDER, 125, -120);
        }
        switch (game_state->stat_get(STAT_BARN_SIZE)) {
        case BARN_SIZE_SMALL:
            facility_item_place_if_filled(game_state, STAT_BIRTHING_PEN_0, STAT_BARN_PEN_COUNT, 1,
                                          ITEM_FODDER, -124, -310);
            facility_item_place_if_filled(game_state, STAT_BIRTHING_PEN_0, STAT_BARN_PEN_COUNT, 2,
                                          ITEM_FODDER, 125, -310);
            return;
        case BARN_SIZE_MEDIUM:
            facility_item_place_if_filled(game_state, STAT_BIRTHING_PEN_0, STAT_BARN_PEN_COUNT, 1,
                                          ITEM_FODDER, -124, -310);
            facility_item_place_if_filled(game_state, STAT_BIRTHING_PEN_0, STAT_BARN_PEN_COUNT, 2,
                                          ITEM_FODDER, 125, -310);
            facility_item_place_if_filled(game_state, STAT_BIRTHING_PEN_0, STAT_BARN_PEN_COUNT, 3,
                                          ITEM_FODDER, 375, -310);
            facility_item_place_if_filled(game_state, STAT_BIRTHING_PEN_0, STAT_BARN_PEN_COUNT, 4,
                                          ITEM_FODDER, 625, -310);
            return;
        case BARN_SIZE_XL:
            facility_item_place_if_filled(game_state, STAT_BIRTHING_PEN_0, STAT_BARN_PEN_COUNT, 1,
                                          ITEM_FODDER, -124, -500);
            facility_item_place_if_filled(game_state, STAT_BIRTHING_PEN_0, STAT_BARN_PEN_COUNT, 2,
                                          ITEM_FODDER, 125, -500);
            facility_item_place_if_filled(game_state, STAT_BIRTHING_PEN_0, STAT_BARN_PEN_COUNT, 3,
                                          ITEM_FODDER, 375, -500);
            facility_item_place_if_filled(game_state, STAT_BIRTHING_PEN_0, STAT_BARN_PEN_COUNT, 4,
                                          ITEM_FODDER, 625, -500);
            return;
        }
        return;
    case MAP_COOP_SMALL_ROOM:
    case MAP_COOP_MEDIUM_ROOM:
    case MAP_COOP_XL_ROOM:
        /* Each size has the smaller ones' feeders too, so the sizes fall through. */
        switch (game_state->stat_get(STAT_COOP_SIZE)) {
        case COOP_SIZE_XL:
            facility_item_place_if_filled(game_state, STAT_COOP_FEEDER_0, STAT_COOP_FEEDER_COUNT, 9,
                                          ITEM_BIRD_FEED_2, -156, -305);
            facility_item_place_if_filled(game_state, STAT_COOP_FEEDER_0, STAT_COOP_FEEDER_COUNT,
                                          10, ITEM_BIRD_FEED_2, -31, -305);
            facility_item_place_if_filled(game_state, STAT_COOP_FEEDER_0, STAT_COOP_FEEDER_COUNT,
                                          11, ITEM_BIRD_FEED_2, 94, -305);
            facility_item_place_if_filled(game_state, STAT_COOP_FEEDER_0, STAT_COOP_FEEDER_COUNT,
                                          12, ITEM_BIRD_FEED_2, 219, -305);
        case COOP_SIZE_MEDIUM:
            facility_item_place_if_filled(game_state, STAT_COOP_FEEDER_0, STAT_COOP_FEEDER_COUNT, 5,
                                          ITEM_BIRD_FEED_2, -156, -180);
            facility_item_place_if_filled(game_state, STAT_COOP_FEEDER_0, STAT_COOP_FEEDER_COUNT, 6,
                                          ITEM_BIRD_FEED_2, -31, -180);
            facility_item_place_if_filled(game_state, STAT_COOP_FEEDER_0, STAT_COOP_FEEDER_COUNT, 7,
                                          ITEM_BIRD_FEED_2, 94, -180);
            facility_item_place_if_filled(game_state, STAT_COOP_FEEDER_0, STAT_COOP_FEEDER_COUNT, 8,
                                          ITEM_BIRD_FEED_2, 219, -180);
        case COOP_SIZE_SMALL:
            facility_item_place_if_filled(game_state, STAT_COOP_FEEDER_0, STAT_COOP_FEEDER_COUNT, 1,
                                          ITEM_BIRD_FEED_2, -31, -55);
            facility_item_place_if_filled(game_state, STAT_COOP_FEEDER_0, STAT_COOP_FEEDER_COUNT, 2,
                                          ITEM_BIRD_FEED_2, 94, -55);
            facility_item_place_if_filled(game_state, STAT_COOP_FEEDER_0, STAT_COOP_FEEDER_COUNT, 3,
                                          ITEM_BIRD_FEED_2, -156, -55);
            facility_item_place_if_filled(game_state, STAT_COOP_FEEDER_0, STAT_COOP_FEEDER_COUNT, 4,
                                          ITEM_BIRD_FEED_2, 219, -55);
        }
        switch (game_state->stat_get(STAT_COOP_SIZE)) {
        case COOP_SIZE_SMALL:
            facility_item_place_if_filled(game_state, STAT_INCUBATOR_0, STAT_COOP_INCUBATOR_COUNT,
                                          1, ITEM_EGG, -155, -180);
            facility_item_place_if_filled(game_state, STAT_INCUBATOR_0, STAT_COOP_INCUBATOR_COUNT,
                                          2, ITEM_EGG, -30, -180);
            facility_item_place_if_filled(game_state, STAT_INCUBATOR_0, STAT_COOP_INCUBATOR_COUNT,
                                          3, ITEM_EGG, 95, -180);
            facility_item_place_if_filled(game_state, STAT_INCUBATOR_0, STAT_COOP_INCUBATOR_COUNT,
                                          4, ITEM_EGG, 220, -180);
            return;
        case COOP_SIZE_MEDIUM:
            facility_item_place_if_filled(game_state, STAT_INCUBATOR_0, STAT_COOP_INCUBATOR_COUNT,
                                          1, ITEM_EGG, -155, -305);
            facility_item_place_if_filled(game_state, STAT_INCUBATOR_0, STAT_COOP_INCUBATOR_COUNT,
                                          2, ITEM_EGG, -30, -305);
            facility_item_place_if_filled(game_state, STAT_INCUBATOR_0, STAT_COOP_INCUBATOR_COUNT,
                                          3, ITEM_EGG, 95, -305);
            facility_item_place_if_filled(game_state, STAT_INCUBATOR_0, STAT_COOP_INCUBATOR_COUNT,
                                          4, ITEM_EGG, 220, -305);
            return;
        case COOP_SIZE_XL:
            facility_item_place_if_filled(game_state, STAT_INCUBATOR_0, STAT_COOP_INCUBATOR_COUNT,
                                          1, ITEM_EGG, -155, -430);
            facility_item_place_if_filled(game_state, STAT_INCUBATOR_0, STAT_COOP_INCUBATOR_COUNT,
                                          2, ITEM_EGG, -30, -430);
            facility_item_place_if_filled(game_state, STAT_INCUBATOR_0, STAT_COOP_INCUBATOR_COUNT,
                                          3, ITEM_EGG, 95, -430);
            facility_item_place_if_filled(game_state, STAT_INCUBATOR_0, STAT_COOP_INCUBATOR_COUNT,
                                          4, ITEM_EGG, 220, -430);
            return;
        }
        return;
    case MAP_MAKER_SHED_SMALL_ROOM:
    case MAP_MAKER_SHED_XL_ROOM:
        break;
    case MAP_GREENHOUSE_SMALL_ROOM:
    case MAP_GREENHOUSE_XL_ROOM:
        switch (game_state->stat_get(STAT_GREENHOUSE_SEASON)) {
        case SEASON_SPRING:
            facility_item_place(ITEM_THE_SPRING_SUN, 470, -55);
            return;
        case SEASON_SUMMER:
            facility_item_place(ITEM_THE_SUMMER_SUN, 470, -55);
            return;
        case SEASON_FALL:
            facility_item_place(ITEM_THE_FALL_SUN, 470, -55);
            return;
        case SEASON_WINTER:
            facility_item_place(ITEM_THE_WINTER_SUN, 470, -55);
            return;
        }
        return;
    }
}

static inline GameDate game_date_now()
{
    GameDate date;
    game_date_get(&date);
    return date;
}

/* The music: the bad weather's comes first, then the beach's, the night's, the other places', the
 * season's. */
int FieldScene::music_id_get()
{
    MapId id;
    int weather;
    DayPhase phase;

    id = map3d->type;
    GameDate date = game_date_now();
    phase = game_clock_day_phase();
    weather = weather_get(0);
    if (weather == WEATHER_RAIN)
        return SEQ_RAIN;
    if (weather == WEATHER_SNOW)
        return 0; /* no music in the snow */
    if (weather == WEATHER_TYPHOON || weather == WEATHER_BLIZZARD)
        return SEQ_TYPHOON;
    if (id == MAP_BEACH_AREA)
        return SEQ_BEACH;
    if (phase == DAY_PHASE_NIGHT)
        return SEQ_NIGHT;
    if (id >= MAP_MINEA_ROOM && id <= MAP_MINEE_ROOM)
        return SEQ_CAVE;
    if (id == MAP_TENT_ROOM)
        return SEQ_INDOOR3;
    if (id == MAP_CHURCH_ROOM)
        return SEQ_INDOOR2;
    if (id >= MAP_CHURCH_ROOM && id < MAP_COUNT)
        return SEQ_INDOOR1;
    if (id == MAP_WEST_TOWN_AREA || id == MAP_EAST_TOWN_AREA)
        return SEQ_TOWN;
    if (date.season == SEASON_SPRING)
        return SEQ_SPRING;
    if (date.season == SEASON_SUMMER)
        return SEQ_SUMMER;
    if (date.season == SEASON_FALL)
        return SEQ_AUTUMN;
    return SEQ_WINTER;
}

void FieldScene::music_apply()
{
    int id = music_id_get();

    if (id == sound_current_sequence_get())
        return;
    sound_stop_sequence(30, SOUND_VOICE_BGM);
    sound_heap_restore_state();
    sound_load_sequence(id);
    sound_play(id, SOUND_VOICE_BGM);
}

void FieldScene::display_init()
{
    GX_DisableBankForBG();
    GX_DisableBankForOBJ();
    GX_DisableBankForBGExtPltt();
    GX_DisableBankForOBJExtPltt();
    GX_DisableBankForTex();
    GX_DisableBankForTexPltt();
    GX_DisableBankForClearImage();
    FX_Init();
    NNS_G3dInit();
    gx_display_init_hook_pre_main();
    gx_display_init_main();
    gx_display_init_hook_pre_sub();
    gx_display_init_sub();
    GX_SetDispSelect(GX_DISP_SELECT_SUB_MAIN);
    if (active_minigame == ANIMAL_MINIGAME_PETTING)
        MiniMap::open();
    gx_light_color_reset();
    unk_840 = 0;
    font_load_index_streamed();
    crop_data_load();
    OS_WaitVBlankIntr();
}

/* Empty the draw lists and reset the 3D engine for the frame; the sound library's frame step
 * runs here too. */
void FieldScene::frame_reset()
{
    BillboardDrawList::s_instance->clear();
    WidgetList::instance()->clear();
    ModelList::instance()->clear();
    G3X_Reset();
    G3X_ResetMtxStack();
    sound_update();
}

/* Does nothing. */
void FieldScene::update_hook()
{
}

/* Check the milestones that queue an event, then hand the next pending event to the script
 * player when it is idle. */
void FieldScene::event_pump()
{
    GameState *state = GameState::instance();
    int param_a;
    int param_b;
    EventId event;

    pedometer_milestone_check();
    offering_milestone_check();
    fish_book_complete_check();
    mine_finds_complete_check();
    thrown_item_milestone_check();
    witch_princess_gift_milestone_check();
    if (is_running())
        return;
    if (state->pending_events_empty())
        return;
    event = state->pending_event_pop(&param_a, &param_b);
    start_event(event, param_a, param_b, 0, 0, 0, 0, 0);
}

/* Set the scene's lights: the first in the color of the time of day, the second white. */
void FieldScene::light_setup()
{
    unsigned char *color = gx_light_color_get();

    day_light_update();
    G3_MaterialColorDiffAmb(GX_RGB(31, 31, 31), GX_RGB(31, 31, 31), TRUE);
    G3_MaterialColorSpecEmi(GX_RGB(16, 16, 16), GX_RGB(0, 0, 0), FALSE);
    G3_PolygonAttr(GX_LIGHTMASK_NONE, GX_POLYGONMODE_MODULATE, GX_CULL_NONE, 0, 31,
                   GX_POLYGON_ATTR_MISC_FAR_CLIPPING | GX_POLYGON_ATTR_MISC_DISP_1DOT);
    G3_Begin(GX_BEGIN_TRIANGLES);
    G3_End();
    NNS_G3dGlbLightVector(GX_LIGHTID_0, 0, -FX16_ONE, -FX16_ONE);
    NNS_G3dGlbLightColor(GX_LIGHTID_0,
                         GX_RGB(color[GX_LIGHT_RED], color[GX_LIGHT_GREEN], color[GX_LIGHT_BLUE]));
    NNS_G3dGlbLightVector(GX_LIGHTID_1, 0, -FX16_ONE, -FX16_ONE);
    NNS_G3dGlbLightColor(GX_LIGHTID_1, GX_RGB(31, 31, 31));
    G3_LightVector(GX_LIGHTID_0, 0, -FX16_ONE, -FX16_ONE);
    G3_LightColor(GX_LIGHTID_0,
                  GX_RGB(color[GX_LIGHT_RED], color[GX_LIGHT_GREEN], color[GX_LIGHT_BLUE]));
}

/* The light's color outdoors: the day phase's, blended toward the next one's over the hour
 * before it. On the mountaintop the sky blends along. */
void FieldScene::day_light_update()
{
    Clock next_start;
    int current;
    unsigned int red;
    unsigned int green;
    unsigned int blue;
    int next;
    int seconds_left;
    int red_step;
    int green_step;
    int blue_step;
    float blend;

    if (map3d == 0)
        return;
    if (map3d->type >= MAP_ROOM_FIRST) {
        gx_light_color_reset();
        return;
    }
    current = game_clock_day_phase();
    red = light_channel_get(current, GX_LIGHT_RED);
    green = light_channel_get(current, GX_LIGHT_GREEN);
    blue = light_channel_get(current, GX_LIGHT_BLUE);
    next = (current + 1) % DAY_PHASE_COUNT;
    next_start = *game_clock_season_time(next);
    seconds_left = labs(game_clock_hhmm_to_seconds(&game_clock_get()->hour) -
                        game_clock_hhmm_to_seconds(&next_start.hour));
    if (seconds_left <= LIGHT_BLEND_SECONDS || map3d->type == MAP_MOUNTAINTOP_AREA) {
        if (seconds_left > LIGHT_BLEND_SECONDS)
            seconds_left = LIGHT_BLEND_SECONDS;
        red_step = light_channel_get(next, GX_LIGHT_RED) - light_channel_get(current, GX_LIGHT_RED);
        green_step =
            light_channel_get(next, GX_LIGHT_GREEN) - light_channel_get(current, GX_LIGHT_GREEN);
        blue_step =
            light_channel_get(next, GX_LIGHT_BLUE) - light_channel_get(current, GX_LIGHT_BLUE);
        blend = 1.0f - seconds_left / (float)LIGHT_BLEND_SECONDS;
        red = (unsigned int)(red + red_step * blend) & 0xff;
        green = (unsigned int)(green + green_step * blend) & 0xff;
        blue = (unsigned int)(blue + blue_step * blend) & 0xff;
        if (map3d->type == MAP_MOUNTAINTOP_AREA)
            map3d->summit_sky->set_blend(current, blend);
    }
    gx_light_color_set(red, green, blue);
}

int FieldScene::light_channel_get(int day_phase, GxLightChannel channel)
{
    const unsigned char (*table)[GX_LIGHT_CHANNEL_COUNT];
    int level;

    if (weather_get(0) == WEATHER_CLOUDY || weather_get(0) == WEATHER_RAIN ||
        weather_get(0) == WEATHER_DRIZZLE || weather_get(0) == WEATHER_SNOW) {
        table = bad_weather_light;
    } else {
        table = day_light;
    }
    switch (channel) {
    case GX_LIGHT_RED:
        level = table[day_phase][GX_LIGHT_RED];
        break;
    case GX_LIGHT_GREEN:
        level = table[day_phase][GX_LIGHT_GREEN];
        break;
    case GX_LIGHT_BLUE:
        level = table[day_phase][GX_LIGHT_BLUE];
        break;
    }
    return level;
}

/* The clock stands still indoors, while a menu or the diary is open, while a field mode is set (a
 * festival, an event), and while a script runs, except at the fishing line. */
bool FieldScene::is_clock_paused()
{
    if (map3d == 0)
        return true;
    if (map3d->type >= MAP_ROOM_FIRST)
        return true;
    if (GameState::instance()->menu_lock == 1)
        return true;
    if (SceneRequest::built_scene() >= SCENE_DIARY &&
        SceneRequest::built_scene() <= SCENE_DIARY_LOAD)
        return true;
    if (field_mode != FIELD_MODE_NONE)
        return true;
    if (is_running()) {
        if (player != 0 && (unsigned int)(player->anim - PLAYER_ANIM_FISHING_STRIKE) <=
                               PLAYER_ANIM_FISHING_ROD_USE - PLAYER_ANIM_FISHING_STRIKE)
            return false;
        return true;
    }

    return false;
}

/* The scene leaves for the petting minigame. */
bool FieldScene::exit_is_petting()
{
    return exit_target == WORLD_SCENE_MINIGAME && active_minigame == ANIMAL_MINIGAME_PETTING;
}

/* Show `item` lying at (x, z), in tenths of a unit. */
void FieldScene::facility_item_place(ItemId item, int x, int z)
{
    ItemStack stack;
    VecFx32 pos = {0, 0, 0};
    float field_x;
    float field_z;
    Item *placed;

    stack.reset();
    stack.item_id = item;
    field_x = x / 10.0;
    field_z = z / 10.0;
    pos.x = FX_F32_TO_FX32(field_x);
    pos.y = 0;
    pos.z = FX_F32_TO_FX32(field_z);
    placed = new (g_object_manager.pool[POOL_ITEM]) Item(stack, &pos, 0, 1, 0, 0);
    placed_items->add(placed);
    placed->world_depth_set();
}
