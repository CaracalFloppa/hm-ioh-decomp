/* field_scene_commands.cpp: FieldScene's script dispatch and its script commands:
 * FieldScene::dispatch, the screen fades, the NPC actor commands and the other command groups. */
#include "game/script/field_scene_commands.hpp"

#include <nitro/gx/gx.h>
#include <stdlib.h>
#include <nitro/fx/fx_vec.h>

#include "common/animal_types.hpp"
#include "common/event_ids.hpp"
#include "common/facing.hpp"
#include "common/fixed_list.hpp"
#include "common/fx.hpp"
#include "common/game_stat_ids.hpp"
#include "common/item_ids.hpp"
#include "common/map_ids.hpp"
#include "common/message_ids.hpp"
#include "common/npc_ids.hpp"
#include "common/object_manager.hpp"
#include "common/sound_labels.hpp"
#include "common/types.h"

#include "game/animals/animal_actor.hpp"
#include "game/animals/animal_behavior.hpp"
#include "game/animals/animal_manager.hpp"
#include "game/animals/animal_record.hpp"
#include "game/animals/field_actor.hpp"
#include "game/animals/field_actor_step.hpp"
#include "game/calendar/birthday.hpp"
#include "game/calendar/EffectWeather.hpp"
#include "game/calendar/festival_calendar.hpp"
#include "game/calendar/game_clock.hpp"
#include "game/calendar/weather.hpp"
#include "game/development/BuildSchedule.hpp"
#include "game/field/crop_data.hpp"
#include "game/field/door_open.hpp"
#include "game/field/field_object.hpp"
#include "game/field/forage_manager.hpp"
#include "game/field/Game.hpp"
#include "game/field/ground.hpp"
#include "game/field/map3d.hpp"
#include "game/field/map_forage_tables.hpp"
#include "game/field/scene_camera.hpp"
#include "game/field/scene_request.hpp"
#include "game/fishing/fish_catch.hpp"
#include "game/fishing/FishDataBase.hpp"
#include "game/game_state/game_stat_limits.hpp"
#include "game/game_state/game_state.hpp"
#include "game/game_state/game_state_record_banks.hpp"
#include "game/game_state/game_stats_daily_refresh.hpp"
#include "game/game_state/records_object.hpp"
#include "game/items/Item.hpp"
#include "game/items/item_containers.hpp"
#include "game/items/item_stack.hpp"
#include "game/items/ItemDataBase.hpp"
#include "game/milestones/fish_book_milestone_check.hpp"
#include "game/milestones/shipping_milestone_check.hpp"
#include "game/milestones/thrown_item_milestone_check.hpp"
#include "game/minigames/minigame_scene.hpp"
#include "game/npcs/gift_reaction.hpp"
#include "game/npcs/Inhabitant.hpp"
#include "game/npcs/inhabitant_of_model.hpp"
#include "game/npcs/InhabitantManager.hpp"
#include "game/npcs/npc_model.hpp"
#include "game/player/player.hpp"
#include "game/player/player_base.hpp"
#include "game/player/PlayerUser.hpp"
#include "game/script/min_u32.hpp"
#include "game/script/Properties.hpp"
#include "game/script/script_commands.hpp"
#include "game/script/script_item_list.hpp"
#include "game/shops/ShopMain.hpp"

#include "system/input/input.hpp"
#include "system/math/random.hpp"
#include "system/objects/object_node.hpp"
#include "system/render/Effect.hpp"
#include "system/render/effect_manager.hpp"
#include "system/render/model.hpp"
#include "system/render/widget_list.hpp"
#include "system/sound/sound.hpp"
#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/brightness_fade.hpp"
#include "system/sprite/fade_overlay.hpp"
#include "system/text/MsgTalk.hpp"

#include "ui/assets_book/ShisanMain.hpp"
#include "ui/field/MiniMap.hpp"
#include "ui/field/PlayerEquipmentIcon.hpp"
#include "ui/name_entry/InputBirthday.hpp"
#include "ui/name_entry/InputScreen.hpp"
#include "ui/rucksack/BoxSuteki.hpp"
#include "ui/title/Staffroll.hpp"

// --------------------
// CONSTANTS
// --------------------

#define FIELD_SCRIPT_GROUPS 23 /* the scene's command groups (script_command_table) */
/* where SCRIPT_CMD_HAMMER_HAS_YELLOW looks: the toolbar and the rucksack */
#define HAMMER_CONTAINERS 2

/* The rancher points of the family's events: the wedding, a birth, and each of the others (the
 * pregnancy, the anniversary, the birthdays, the child's first steps). */
#define RANCHER_POINTS_WEDDING 500
#define RANCHER_POINTS_BIRTH 1000
#define RANCHER_POINTS_FAMILY_EVENT 100

/* SCRIPT_CMD_WONDERFUL_BY_RANCHER_POINTS: the rancher points' last two digits pick the Wonderful,
 * up to each bound. */
#define WONDERFUL_ROLL_BLUE 19
#define WONDERFUL_ROLL_GREEN 39
#define WONDERFUL_ROLL_RED 54
#define WONDERFUL_ROLL_YELLOW 70
#define WONDERFUL_ROLL_ORANGE 82
#define WONDERFUL_ROLL_PURPLE 90
#define WONDERFUL_ROLL_INDIGO 99

/* percent: the chance that pulling the rod after a bite lands a fish (SCRIPT_CMD_FISH_ROLL_CATCH),
 * plus the weather's bias (fish_catch_weather_bias) */
#define FISH_CATCH_CHANCE_BASE 60
/* how far ahead of the player the float lands */
#define FISH_FLOAT_DISTANCE FX32_CONST(13)
/* The wait before a fish gives up, in frames; divided by a game minute's 12 * time_scale frames
 * it is the number of polls the script makes after the bite delay. */
#define FISH_GIVE_UP_MIN 120
#define FISH_GIVE_UP_MAX 600
#define FISH_BITE_CHANCE 30  /* percent: the chance a fish bites once the bite delay is due */
#define EGG_HATCH_NIGHTS 3   /* an incubator's egg hatches after this many nights */
#define WEDDING_YEAR_MAX 254 /* STAT_WEDDING_YEAR's cap */
#define CHILD_GIRL_CHANCE 50 /* percent: the wedding sets STAT_CHILD_IS_GIRL */

/* the depth step of a field effect's sprite (EffectManager::spawn's cell_z), as every caller
 * passes it */
#define EFFECT_CELL_Z 2

/* The object group of each script group; every command that takes a group fills its own table
 * with it. */
#define SCRIPT_ANIMAL_GROUPS                                                                       \
    {                                                                                              \
        /* SCRIPT_ANIMAL_GROUP_ILLNESS_DEATH */ ANIMAL_GROUP_ILLNESS_DEATH,                        \
        /* SCRIPT_ANIMAL_GROUP_OLD_AGE */ ANIMAL_GROUP_OLD_AGE,                                    \
        /* SCRIPT_ANIMAL_GROUP_BIRTH */ ANIMAL_GROUP_BIRTH,                                        \
    }

// --------------------
// TYPES
// --------------------

typedef ScriptResult (FieldScene::*FieldScriptCommand)(ScriptCommand command);

struct FieldScriptCommandTable {
    FieldScriptCommand commands[FIELD_SCRIPT_GROUPS];
};

// --------------------
// DATA
// --------------------

/* The scene's command handlers, in the order dispatch tries them. */
static const FieldScriptCommandTable script_command_table = {{
    &FieldScene::cmd_ui_fade,
    &FieldScene::cmd_npc_actor,
    &FieldScene::cmd_text,
    &FieldScene::cmd_text_window,
    &FieldScene::cmd_sound,
    &FieldScene::cmd_item_query,
    &FieldScene::cmd_item_stack,
    &FieldScene::cmd_calendar,
    &FieldScene::cmd_map,
    &FieldScene::cmd_player_action,
    &FieldScene::cmd_fishing,
    &FieldScene::cmd_camera,
    &FieldScene::cmd_night,
    &FieldScene::cmd_inhabitant_record,
    &FieldScene::cmd_money_shipping,
    &FieldScene::cmd_animals,
    &FieldScene::cmd_game_stat,
    &FieldScene::cmd_scene_request,
    &FieldScene::cmd_screens,
    &FieldScene::cmd_properties,
    &FieldScene::cmd_animation,
    &FieldScene::cmd_ranking,
    &FieldScene::cmd_exit,
}};

// --------------------
// FUNCTIONS
// --------------------

/* Run one script command: offer it to the scene's command groups in turn until one of them takes
 * it (returns anything but SCRIPT_RESULT_UNHANDLED); what none takes goes to the script player's
 * own commands. */
ScriptResult FieldScene::dispatch(ScriptCommand command)
{
    FieldScriptCommandTable groups = script_command_table;

    ScriptResult result = SCRIPT_RESULT_UNHANDLED;
    for (u32 i = 0; i < FIELD_SCRIPT_GROUPS && result == SCRIPT_RESULT_UNHANDLED; i++)
        result = (this->*groups.commands[i])(command);
    if (result == SCRIPT_RESULT_UNHANDLED)
        result = DSFarmScriptPlayer::dispatch(command);
    return result;
}

/* FieldScene::cmd_ui_fade, script commands
 * SCRIPT_CMD_FADE_BRIGHTNESS..SCRIPT_CMD_FADE_COLOR_RUNNING (the screen brightness fades and the
 * color fades). */
ScriptResult FieldScene::cmd_ui_fade(ScriptCommand command)
{
    int screen;
    int step;
    int mode;

    switch (command) {
    case SCRIPT_CMD_FADE_BRIGHTNESS:
        screen = pop() != 0;
        step = (short)pop();
        mode = pop();
        if (screen) {
            if (mode == BRIGHTNESS_FADE_TO_BLACK) {
                if (GX_GetMasterBrightness() == MASTER_BRIGHTNESS_BLACK)
                    return SCRIPT_RESULT_CONTINUE;
            } else if (mode == BRIGHTNESS_FADE_TO_WHITE) {
                if (GX_GetMasterBrightness() == MASTER_BRIGHTNESS_WHITE)
                    return SCRIPT_RESULT_CONTINUE;
            }
        } else {
            if (mode == BRIGHTNESS_FADE_TO_BLACK) {
                if (GXS_GetMasterBrightness() == MASTER_BRIGHTNESS_BLACK)
                    return SCRIPT_RESULT_CONTINUE;
            } else if (mode == BRIGHTNESS_FADE_TO_WHITE) {
                if (GXS_GetMasterBrightness() == MASTER_BRIGHTNESS_WHITE)
                    return SCRIPT_RESULT_CONTINUE;
            }
        }
        if (screen) {
            if ((mode == BRIGHTNESS_FADE_FROM_BLACK || mode == BRIGHTNESS_FADE_FROM_WHITE) &&
                GX_GetMasterBrightness() == 0)
                return SCRIPT_RESULT_CONTINUE;
        } else {
            if ((mode == BRIGHTNESS_FADE_FROM_BLACK || mode == BRIGHTNESS_FADE_FROM_WHITE) &&
                GXS_GetMasterBrightness() == 0)
                return SCRIPT_RESULT_CONTINUE;
        }
        if (!(screen == 0 && active_minigame == ANIMAL_MINIGAME_PETTING))
            brightness_fade_start((BrightnessFadeMode)mode, step, screen);
        return SCRIPT_RESULT_CONTINUE;

    case SCRIPT_CMD_FADE_BRIGHTNESS_RUNNING:
        push(brightness_fade_active(pop() != 0));
        return SCRIPT_RESULT_WAIT;

    case SCRIPT_CMD_FADE_COLOR: {
        s8 speed = pop();
        ScriptFadeColor color = (ScriptFadeColor)pop();
        /* start_fade takes its two levels in either order: a SCREEN_FADE_RISE goes from the lower
         * to the higher, a SCREEN_FADE_FALL from the higher to the lower. */
        switch (color) {
        case SCRIPT_FADE_BLACK_IN:
            FadeOverlay::instance()->start_fade(0, 0, 0, speed, 0, SCREEN_FADE_ALPHA_OPAQUE,
                                                SCREEN_FADE_FALL);
            break;
        case SCRIPT_FADE_WHITE_IN:
            FadeOverlay::instance()->start_fade(SCREEN_FADE_COLOR_FULL, SCREEN_FADE_COLOR_FULL,
                                                SCREEN_FADE_COLOR_FULL, speed, 0,
                                                SCREEN_FADE_ALPHA_OPAQUE, SCREEN_FADE_FALL);
            break;
        case SCRIPT_FADE_RED_IN:
            FadeOverlay::instance()->start_fade(SCREEN_FADE_COLOR_FULL, 0, 0, speed, 0,
                                                SCREEN_FADE_ALPHA_OPAQUE, SCREEN_FADE_FALL);
            break;
        case SCRIPT_FADE_GREEN_IN:
            FadeOverlay::instance()->start_fade(0, SCREEN_FADE_COLOR_FULL, 0, speed, 0,
                                                SCREEN_FADE_ALPHA_OPAQUE, SCREEN_FADE_FALL);
            break;
        case SCRIPT_FADE_BLUE_IN:
            FadeOverlay::instance()->start_fade(0, 0, SCREEN_FADE_COLOR_FULL, speed, 0,
                                                SCREEN_FADE_ALPHA_OPAQUE, SCREEN_FADE_FALL);
            break;
        case SCRIPT_FADE_BLACK_OUT:
            FadeOverlay::instance()->start_fade(0, 0, 0, speed, SCREEN_FADE_ALPHA_OPAQUE, 0,
                                                SCREEN_FADE_RISE);
            break;
        case SCRIPT_FADE_WHITE_OUT:
            FadeOverlay::instance()->start_fade(SCREEN_FADE_COLOR_FULL, SCREEN_FADE_COLOR_FULL,
                                                SCREEN_FADE_COLOR_FULL, speed,
                                                SCREEN_FADE_ALPHA_OPAQUE, 0, SCREEN_FADE_RISE);
            break;
        case SCRIPT_FADE_RED_OUT:
            FadeOverlay::instance()->start_fade(SCREEN_FADE_COLOR_FULL, 0, 0, speed,
                                                SCREEN_FADE_ALPHA_OPAQUE, 0, SCREEN_FADE_RISE);
            break;
        case SCRIPT_FADE_GREEN_OUT:
            FadeOverlay::instance()->start_fade(0, SCREEN_FADE_COLOR_FULL, 0, speed,
                                                SCREEN_FADE_ALPHA_OPAQUE, 0, SCREEN_FADE_RISE);
            break;
        case SCRIPT_FADE_BLUE_OUT:
            FadeOverlay::instance()->start_fade(0, 0, SCREEN_FADE_COLOR_FULL, speed,
                                                SCREEN_FADE_ALPHA_OPAQUE, 0, SCREEN_FADE_RISE);
            break;
        }
        return SCRIPT_RESULT_CONTINUE;
    }

    case SCRIPT_CMD_FADE_COLOR_RANGE: {
        u8 to = pop();
        u8 from = pop();
        s8 speed = pop();
        ScriptFadeColor color = (ScriptFadeColor)pop();
        /* start_fade takes its two levels in either order: a SCREEN_FADE_RISE goes from the lower
         * to the higher, a SCREEN_FADE_FALL from the higher to the lower. */
        switch (color) {
        case SCRIPT_FADE_BLACK_IN:
            FadeOverlay::instance()->start_fade(0, 0, 0, speed, from, to, SCREEN_FADE_FALL);
            break;
        case SCRIPT_FADE_WHITE_IN:
            FadeOverlay::instance()->start_fade(SCREEN_FADE_COLOR_FULL, SCREEN_FADE_COLOR_FULL,
                                                SCREEN_FADE_COLOR_FULL, speed, from, to,
                                                SCREEN_FADE_FALL);
            break;
        case SCRIPT_FADE_RED_IN:
            FadeOverlay::instance()->start_fade(SCREEN_FADE_COLOR_FULL, 0, 0, speed, from, to,
                                                SCREEN_FADE_FALL);
            break;
        case SCRIPT_FADE_GREEN_IN:
            FadeOverlay::instance()->start_fade(0, SCREEN_FADE_COLOR_FULL, 0, speed, from, to,
                                                SCREEN_FADE_FALL);
            break;
        case SCRIPT_FADE_BLUE_IN:
            FadeOverlay::instance()->start_fade(0, 0, SCREEN_FADE_COLOR_FULL, speed, from, to,
                                                SCREEN_FADE_FALL);
            break;
        case SCRIPT_FADE_BLACK_OUT:
            FadeOverlay::instance()->start_fade(0, 0, 0, speed, from, to, SCREEN_FADE_RISE);
            break;
        case SCRIPT_FADE_WHITE_OUT:
            FadeOverlay::instance()->start_fade(SCREEN_FADE_COLOR_FULL, SCREEN_FADE_COLOR_FULL,
                                                SCREEN_FADE_COLOR_FULL, speed, from, to,
                                                SCREEN_FADE_RISE);
            break;
        case SCRIPT_FADE_RED_OUT:
            FadeOverlay::instance()->start_fade(SCREEN_FADE_COLOR_FULL, 0, 0, speed, from, to,
                                                SCREEN_FADE_RISE);
            break;
        case SCRIPT_FADE_GREEN_OUT:
            FadeOverlay::instance()->start_fade(0, SCREEN_FADE_COLOR_FULL, 0, speed, from, to,
                                                SCREEN_FADE_RISE);
            break;
        case SCRIPT_FADE_BLUE_OUT:
            FadeOverlay::instance()->start_fade(0, 0, SCREEN_FADE_COLOR_FULL, speed, from, to,
                                                SCREEN_FADE_RISE);
            break;
        }
        return SCRIPT_RESULT_CONTINUE;
    }

    case SCRIPT_CMD_FADE_COLOR_RUNNING: {
        ScreenFade *fade = FadeOverlay::instance()->fade;
        bool running;

        if (fade != 0)
            running = fade->sprite->rect.alpha != fade->target;
        else
            running = false;
        push(running);
        return SCRIPT_RESULT_WAIT;
    }
    }
    return SCRIPT_RESULT_UNHANDLED;
}

/* The live inhabitant of an NpcId; one of its models counts as the character
 * (inhabitant_of_model). */
static inline Inhabitant *live_inhabitant(int npc)
{
    return static_cast<Inhabitant *>(
        InhabitantManager::s_instance->live_find(inhabitant_of_model(npc)));
}

/* FieldScene::cmd_npc_actor, script commands SCRIPT_CMD_NPC_SPAWN..SCRIPT_CMD_NPC_GET_HANDLE
 * (the inhabitants' actors in a scene, scripted walks, and field effects). The handles a script
 * holds (effects, actors) are the objects' addresses as script ints. */
ScriptResult FieldScene::cmd_npc_actor(ScriptCommand command)
{
    switch (command) {
    case SCRIPT_CMD_NPC_SPAWN: {
        s8 facing = pop();
        /* BUG: `pop() / 10` divides as an int, so the tenths digit is lost: an inhabitant placed at
         * x 266 stands at 26.0, not 26.6. SCRIPT_CMD_NPC_SET_Z_OFFSET, SCRIPT_CMD_NPC_PLACE and
         * the SCRIPT_CMD_NPC_WALK_* commands do the same, while SCRIPT_CMD_NPC_GET_X and
         * SCRIPT_CMD_NPC_GET_Z report true tenths. */
        float z = static_cast<float>(pop() / 10);
        float x = static_cast<float>(pop() / 10);
        int id = pop();

        if (!npc_is_event_model(id)) {
            /* In these events an inhabitant's ID is swapped for the event's own model (a _STAND,
             * FALSE_ or player-pose model); an ID that is already a special model is kept. */
            switch (event_id) {
            case EVENT_RICE_CAKE_FESTIVAL_SETUP:
            case EVENT_THE_HARVEST_GODDESS_FESTIVAL_SETUP:
            case EVENT_SHEEP_FESTIVAL_SETUP:
            case EVENT_COOKING_FESTIVAL_SIGN_UP_SETUP:
            case EVENT_COOKING_FESTIVAL_AFTERNOON_SETUP:
            case EVENT_SPRING_CROP_FESTIVAL_SETUP:
            case EVENT_CHICKEN_FESTIVAL_SETUP:
            case EVENT_MINING_FESTIVAL_SETUP:
            case EVENT_HORSE_FESTIVAL_SETUP:
            case EVENT_FIREWORKS_FESTIVAL_SETUP:
            case EVENT_SUMMER_CROP_FESTIVAL_SETUP:
            case EVENT_HARVEST_FESTIVAL_SETUP:
            case EVENT_COW_FESTIVAL_SETUP:
            case EVENT_RICE_FESTIVAL_SETUP:
            case EVENT_FALL_CROP_FESTIVAL_SETUP:
            case EVENT_SNOW_FESTIVAL_SETUP:
            case EVENT_DOG_FESTIVAL_SETUP:
            case EVENT_FISHING_CONTEST_SETUP:
            case EVENT_NEW_YEARS_EVE_FESTIVAL_SETUP:
                if (id == NPC_MARK)
                    id = NPC_MARK_STAND;
                else if (id == NPC_CHELSEA)
                    id = NPC_CHELSEA_STAND;
                else if (id == NPC_VAUGHN)
                    id = NPC_VAUGHN_STAND;
                else if (id == NPC_ELLIOT)
                    id = NPC_ELLIOT_STAND;
                else if (id == NPC_DENNY)
                    id = NPC_DENNY_STAND;
                else if (id == NPC_SHEA)
                    id = NPC_SHEA_STAND;
                else if (id == NPC_PIERRE)
                    id = NPC_PIERRE_STAND;
                else if (id == NPC_JULIA)
                    id = NPC_JULIA_STAND;
                else if (id == NPC_NATALIE)
                    id = NPC_NATALIE_STAND;
                else if (id == NPC_LANNA)
                    id = NPC_LANNA_STAND;
                else if (id == NPC_SABRINA)
                    id = NPC_SABRINA_STAND;
                else if (id == NPC_WITCH_PRINCESS)
                    id = NPC_WITCH_PRINCESS_STAND;
                else if (id == NPC_CHILD_A)
                    id = NPC_CHILD_A_LV3_STAND;
                else if (id == NPC_CHILD_B)
                    id = NPC_CHILD_B_LV3_STAND;
                else if (id == NPC_KAREN)
                    id = NPC_KAREN_STAND;
                else if (id == NPC_POPURI)
                    id = NPC_POPURI_STAND;
                else if (id == NPC_DR_TRENT)
                    id = NPC_DR_TRENT_STAND;
                else if (id == NPC_CLIFF)
                    id = NPC_CLIFF_STAND;
                else if (id == NPC_CHEN)
                    id = NPC_CHEN_STAND;
                else if (id == NPC_CHARLIE)
                    id = NPC_CHARLIE_STAND;
                else if (id == NPC_FELICIA)
                    id = NPC_FELICIA_STAND;
                else if (id == NPC_TARO)
                    id = NPC_TARO_STAND;
                else if (id == NPC_GANNON)
                    id = NPC_GANNON_STAND;
                else if (id == NPC_ELIZA)
                    id = NPC_ELIZA_STAND;
                else if (id == NPC_NATHAN)
                    id = NPC_NATHAN_STAND;
                else if (id == NPC_ALISA)
                    id = NPC_ALISA_STAND;
                else if (id == NPC_MIRABELLE)
                    id = NPC_MIRABELLE_STAND;
                else if (id == NPC_REGIS)
                    id = NPC_REGIS_STAND;
                else if (id == NPC_WADA)
                    id = NPC_WADA_STAND;
                else if (id == NPC_HARVEST_GODDESS)
                    id = NPC_HARVEST_GODDESS_STAND;
                break;
            case EVENT_RICE_CAKE_FESTIVAL_CEREMONY:
                if (id == NPC_MARK)
                    id = NPC_PLAYER_M_TOOL;
                else if (id == NPC_CHELSEA)
                    id = NPC_PLAYER_W_TOOL;
                break;
            case EVENT_SPRING_THANKSGIVING_FESTIVAL_DOORSTEP_GIFT:
            case EVENT_SPRING_THANKSGIVING_FESTIVAL_SPOUSE_GIFT:
                if (id == NPC_VAUGHN)
                    id = NPC_FALSE_VAUGHN;
                else if (id == NPC_ELLIOT)
                    id = NPC_FALSE_ELLIOT;
                else if (id == NPC_DENNY)
                    id = NPC_FALSE_DENNY;
                else if (id == NPC_SHEA)
                    id = NPC_FALSE_SHEA;
                else if (id == NPC_PIERRE)
                    id = NPC_FALSE_PIERRE;
                else if (id == NPC_MARK)
                    id = NPC_PLAYER_M_RUN;
                else if (id == NPC_CHELSEA)
                    id = NPC_PLAYER_W_RUN;
                break;
            case EVENT_WINTER_THANKSGIVING_FESTIVAL_DOORSTEP_GIFT:
            case EVENT_WINTER_THANKSGIVING_FESTIVAL_SPOUSE_GIFT:
                if (id == NPC_JULIA)
                    id = NPC_FALSE_JULIA;
                else if (id == NPC_NATALIE)
                    id = NPC_FALSE_NATALIE;
                else if (id == NPC_LANNA)
                    id = NPC_FALSE_LANNA;
                else if (id == NPC_SABRINA)
                    id = NPC_FALSE_SABRINA;
                else if (id == NPC_WITCH_PRINCESS)
                    id = NPC_FALSE_WITCH_PRINCESS;
                else if (id == NPC_MARK)
                    id = NPC_PLAYER_M_RUN;
                else if (id == NPC_CHELSEA)
                    id = NPC_PLAYER_W_RUN;
                break;
            case EVENT_THE_HARVEST_GODDESS_FESTIVAL_CEREMONY:
                if (id == NPC_JULIA)
                    id = NPC_FALSE_JULIA2;
                else if (id == NPC_NATALIE)
                    id = NPC_FALSE_NATALIE2;
                else if (id == NPC_LANNA)
                    id = NPC_FALSE_LANNA2;
                else if (id == NPC_SABRINA)
                    id = NPC_FALSE_SABRINA2;
                else if (id == NPC_CHELSEA)
                    id = NPC_PLAYER_W_DANCE;
                break;
            case EVENT_COOKING_FESTIVAL_JUDGING:
                if (id == NPC_PIERRE)
                    id = NPC_FALSE_PIERRE2;
                break;
            case EVENT_HARVEST_FESTIVAL_CEREMONY:
            case EVENT_RICE_FESTIVAL_CEREMONY:
            case EVENT_PUMPKIN_FESTIVAL_FAMILY_FEAST:
            case EVENT_NEW_YEARS_EVE_FESTIVAL_CEREMONY:
                if (id == NPC_MARK)
                    id = NPC_PLAYER_M_RAISE;
                else if (id == NPC_CHELSEA)
                    id = NPC_PLAYER_W_RAISE;
                break;
            case EVENT_POPPING_THE_QUESTION_SABRINA:
                if (id == NPC_SABRINA)
                    id = NPC_FALSE_SABRINA;
                else if (id == NPC_MARK)
                    id = NPC_PLAYER_M_RAISE;
                else if (id == NPC_CHELSEA)
                    id = NPC_PLAYER_W_RAISE;
                break;
            case EVENT_ANNIVERSARY_SABRINA:
                if (id == NPC_SABRINA)
                    id = NPC_FALSE_SABRINA;
                else if (id == NPC_MARK)
                    id = NPC_PLAYER_M_RAISE;
                break;
            case EVENT_DENNYS_APPETITE:
            case EVENT_POPPING_THE_QUESTION_DENNY:
                if (id == NPC_DENNY)
                    id = NPC_FALSE_DENNY;
                else if (id == NPC_MARK)
                    id = NPC_PLAYER_M_RAISE;
                else if (id == NPC_CHELSEA)
                    id = NPC_PLAYER_W_RAISE;
                break;
            case EVENT_ANNIVERSARY_DENNY:
                if (id == NPC_DENNY)
                    id = NPC_FALSE_DENNY;
                else if (id == NPC_CHELSEA)
                    id = NPC_PLAYER_W_RAISE;
                break;
            case EVENT_WHATS_ON_ELLIOTS_MIND:
                if (id == NPC_MARK)
                    id = NPC_PLAYER_M_RAISE;
                else if (id == NPC_CHELSEA)
                    id = NPC_PLAYER_W_RAISE;
                break;
            case EVENT_POPPING_THE_QUESTION_ELLIOT:
                if (id == NPC_ELLIOT)
                    id = NPC_FALSE_ELLIOT;
                else if (id == NPC_MARK)
                    id = NPC_PLAYER_M_RAISE;
                else if (id == NPC_CHELSEA)
                    id = NPC_PLAYER_W_RAISE;
                break;
            case EVENT_ANNIVERSARY_ELLIOT:
                if (id == NPC_ELLIOT)
                    id = NPC_FALSE_ELLIOT;
                else if (id == NPC_CHELSEA)
                    id = NPC_PLAYER_W_RAISE;
                break;
            case EVENT_POPPING_THE_QUESTION_JULIA:
                if (id == NPC_JULIA)
                    id = NPC_FALSE_JULIA;
                else if (id == NPC_MARK)
                    id = NPC_PLAYER_M_RAISE;
                else if (id == NPC_CHELSEA)
                    id = NPC_PLAYER_W_RAISE;
                break;
            case EVENT_ANNIVERSARY_JULIA:
                if (id == NPC_JULIA)
                    id = NPC_FALSE_JULIA;
                else if (id == NPC_MARK)
                    id = NPC_PLAYER_M_RAISE;
                break;
            case EVENT_FISHING_WITH_LANNA:
                if (id == NPC_LANNA)
                    id = NPC_FALSE_LANNA;
                else if (id == NPC_MARK)
                    id = NPC_PLAYER_M_TOOL;
                break;
            case EVENT_POPPING_THE_QUESTION_LANNA:
            case EVENT_PRECIOUS_FISHING_ROD:
                if (id == NPC_LANNA)
                    id = NPC_FALSE_LANNA;
                else if (id == NPC_MARK)
                    id = NPC_PLAYER_M_RAISE;
                else if (id == NPC_CHELSEA)
                    id = NPC_PLAYER_W_RAISE;
                break;
            case EVENT_ANNIVERSARY_LANNA:
                if (id == NPC_LANNA)
                    id = NPC_FALSE_LANNA;
                else if (id == NPC_MARK)
                    id = NPC_PLAYER_M_RAISE;
                break;
            case EVENT_NATALIES_SANDWICH_RECIPE:
                if (id == NPC_PIERRE)
                    id = NPC_FALSE_PIERRE2;
                else if (id == NPC_MARK)
                    id = NPC_PLAYER_M_RAISE;
                break;
            case EVENT_POPPING_THE_QUESTION_NATALIE:
                if (id == NPC_NATALIE)
                    id = NPC_FALSE_NATALIE;
                else if (id == NPC_MARK)
                    id = NPC_PLAYER_M_RAISE;
                else if (id == NPC_CHELSEA)
                    id = NPC_PLAYER_W_RAISE;
                break;
            case EVENT_ANNIVERSARY_NATALIE:
                if (id == NPC_NATALIE)
                    id = NPC_FALSE_NATALIE;
                else if (id == NPC_MARK)
                    id = NPC_PLAYER_M_RAISE;
                break;
            case EVENT_COLESLAW_CHALLENGE:
            case EVENT_POPPING_THE_QUESTION_PIERRE:
            case EVENT_PIERRE_THE_CHEF:
                if (id == NPC_PIERRE)
                    id = NPC_FALSE_PIERRE;
                else if (id == NPC_MARK)
                    id = NPC_PLAYER_M_RAISE;
                else if (id == NPC_CHELSEA)
                    id = NPC_PLAYER_W_RAISE;
                break;
            case EVENT_ANNIVERSARY_PIERRE:
                if (id == NPC_PIERRE)
                    id = NPC_FALSE_PIERRE;
                else if (id == NPC_CHELSEA)
                    id = NPC_PLAYER_W_RAISE;
                break;
            case EVENT_WORK_TOOLS:
                if (id == NPC_MARK)
                    id = NPC_PLAYER_M_TOOL;
                else if (id == NPC_CHELSEA)
                    id = NPC_PLAYER_W_TOOL;
                break;
            case EVENT_MEASURING_STRENGTH:
                if (id == NPC_MARK)
                    id = NPC_PLAYER_M_RUN;
                else if (id == NPC_CHELSEA)
                    id = NPC_PLAYER_W_RUN;
                break;
            case EVENT_MARKS_INVITATION:
                if (id == NPC_MARK)
                    id = NPC_PLAYER_M_RUN;
                break;
            case EVENT_POPPING_THE_QUESTION_MARK:
            case EVENT_ANNIVERSARY_MARK:
                if (id == NPC_MARK)
                    id = NPC_PLAYER_M_RAISE;
                else if (id == NPC_CHELSEA)
                    id = NPC_PLAYER_W_RAISE;
                break;
            case EVENT_POPPING_THE_QUESTION_CHELSEA:
            case EVENT_ANNIVERSARY_CHELSEA:
                if (id == NPC_CHELSEA)
                    id = NPC_PLAYER_W_RAISE;
                else if (id == NPC_MARK)
                    id = NPC_PLAYER_M_RAISE;
                break;
            case EVENT_POPPING_THE_QUESTION_SHEA:
            case EVENT_WEDDING_SHEA:
            case EVENT_AFTER_THE_WEDDING_SHEA:
            case EVENT_ANNIVERSARY_SHEA:
                if (id == NPC_SHEA)
                    id = NPC_FALSE_SHEA;
                else if (id == NPC_MARK)
                    id = NPC_PLAYER_M_RAISE;
                else if (id == NPC_CHELSEA)
                    id = NPC_PLAYER_W_RAISE;
                break;
            case EVENT_MAVERICK:
                if (id == NPC_VAUGHN)
                    id = NPC_FALSE_VAUGHN;
                else if (id == NPC_CHELSEA)
                    id = NPC_PLAYER_W_RAISE;
                break;
            case EVENT_POPPING_THE_QUESTION_VAUGHN:
                if (id == NPC_VAUGHN)
                    id = NPC_FALSE_VAUGHN;
                else if (id == NPC_MARK)
                    id = NPC_PLAYER_M_RAISE;
                else if (id == NPC_CHELSEA)
                    id = NPC_PLAYER_W_RAISE;
                break;
            case EVENT_VAUGHN_TO_THE_RESCUE:
                if (id == NPC_VAUGHN)
                    id = NPC_FALSE_VAUGHN;
                else if (id == NPC_CHELSEA)
                    id = NPC_PLAYER_W_RUN;
                break;
            case EVENT_ANNIVERSARY_VAUGHN:
                if (id == NPC_VAUGHN)
                    id = NPC_FALSE_VAUGHN;
                else if (id == NPC_CHELSEA)
                    id = NPC_PLAYER_W_RAISE;
                break;
            case EVENT_ORGANIZING_A_MEDICINE_CABINET:
            case EVENT_THE_WITCH_PRINCESS_REQUEST:
                if (id == NPC_MARK)
                    id = NPC_PLAYER_M_RAISE;
                break;
            case EVENT_POPPING_THE_QUESTION_WITCH_PRINCESS:
                if (id == NPC_WITCH_PRINCESS)
                    id = NPC_FALSE_WITCH_PRINCESS;
                else if (id == NPC_MARK)
                    id = NPC_PLAYER_M_RAISE;
                else if (id == NPC_CHELSEA)
                    id = NPC_PLAYER_W_RAISE;
                break;
            case EVENT_ANNIVERSARY_WITCH_PRINCESS:
                if (id == NPC_WITCH_PRINCESS)
                    id = NPC_FALSE_WITCH_PRINCESS;
                else if (id == NPC_MARK)
                    id = NPC_PLAYER_M_RAISE;
                break;
            case EVENT_A_STUBBORN_ROCK:
                if (id == NPC_MARK)
                    id = NPC_PLAYER_M_TOOL;
                else if (id == NPC_CHELSEA)
                    id = NPC_PLAYER_W_TOOL;
                break;
            }
        }
        InhabitantManager::s_instance->spawn_model(id, FX_F32_TO_FX32(x), FX_F32_TO_FX32(z),
                                                   facing);
        return SCRIPT_RESULT_CONTINUE;
    }

    case SCRIPT_CMD_NPC_SET_Z_OFFSET: {
        float depth = static_cast<float>(pop() / 10);
        Inhabitant *npc = live_inhabitant(pop());
        npc->set_z_offset(FX_F32_TO_FX32(depth));
        return SCRIPT_RESULT_CONTINUE;
    }

    case SCRIPT_CMD_NPC_SET_SHADOW_VISIBLE: {
        bool visible = pop() != 0;
        Inhabitant *npc = live_inhabitant(pop());
        npc->set_shadow_visible(visible);
        return SCRIPT_RESULT_CONTINUE;
    }

    case SCRIPT_CMD_NPC_GET_X: {
        Inhabitant *npc = live_inhabitant(pop());
        int x = npc->pos()->x;
        push((int)(10.0f * FX_FX32_TO_F32(x)));
        return SCRIPT_RESULT_CONTINUE;
    }

    case SCRIPT_CMD_NPC_GET_Z: {
        Inhabitant *npc = live_inhabitant(pop());
        int z = npc->pos()->z;
        push((int)(10.0f * FX_FX32_TO_F32(z)));
        return SCRIPT_RESULT_CONTINUE;
    }

    case SCRIPT_CMD_NPC_SET_FACING: {
        int facing = (s8)pop();
        Inhabitant *npc = live_inhabitant(pop());
        npc->change_facing(facing);
        return SCRIPT_RESULT_CONTINUE;
    }

    case SCRIPT_CMD_NPC_FACE_PLAYER: {
        Inhabitant *npc = live_inhabitant(pop());
        npc->face_actor(NPC_PLAYER);
        return SCRIPT_RESULT_CONTINUE;
    }

    case SCRIPT_CMD_NPC_FACE_NPC: {
        NpcId target = inhabitant_of_model(pop());
        Inhabitant *npc = live_inhabitant(pop());
        npc->face_actor(target);
        return SCRIPT_RESULT_CONTINUE;
    }

    case SCRIPT_CMD_NPC_KEEP_FACING_PLAYER: {
        Inhabitant *npc = live_inhabitant(pop());
        npc->keep_facing(NPC_PLAYER);
        return SCRIPT_RESULT_CONTINUE;
    }

    case SCRIPT_CMD_NPC_KEEP_FACING: {
        NpcId actor = inhabitant_of_model(pop());
        Inhabitant *npc = live_inhabitant(pop());
        npc->keep_facing(actor);
        return SCRIPT_RESULT_CONTINUE;
    }

    case SCRIPT_CMD_NPC_STOP_FACING: {
        Inhabitant *npc = live_inhabitant(pop());
        npc->keep_facing(NPC_NONE);
        return SCRIPT_RESULT_CONTINUE;
    }

    case SCRIPT_CMD_NPC_PLACE: {
        float z = static_cast<float>(pop() / 10);
        float x = static_cast<float>(pop() / 10);
        Inhabitant *npc = live_inhabitant(pop());
        npc->walk_stop();
        npc->set_xyz(FX_F32_TO_FX32(x), 0, FX_F32_TO_FX32(z));
        return SCRIPT_RESULT_CONTINUE;
    }

    case SCRIPT_CMD_NPC_GET_FACING: {
        Inhabitant *npc = live_inhabitant(pop());
        push((s8)npc->facing);
        return SCRIPT_RESULT_CONTINUE;
    }

    case SCRIPT_CMD_NPC_SET_ANIMATION: {
        int animation = pop();
        Inhabitant *npc = live_inhabitant(pop());
        npc->set_action_anim(animation);
        npc->anim_speed_set(NPC_ANIM_NORMAL);
        return SCRIPT_RESULT_CONTINUE;
    }

    case SCRIPT_CMD_NPC_ANIMATION_DONE: {
        Inhabitant *npc = live_inhabitant(pop());
        push(!npc->motion.cell->animation_active());
        return SCRIPT_RESULT_WAIT;
    }

    case SCRIPT_CMD_NPC_WALK_X: {
        int pace = (s8)pop();
        float x = static_cast<float>(pop() / 10);
        NpcId id = inhabitant_of_model(pop());
        if (id == NPC_PLAYER) {
            player->bound_walk_to_x(FX_F32_TO_FX32(x), pace, 0);
        } else {
            Inhabitant *npc =
                static_cast<Inhabitant *>(InhabitantManager::s_instance->live_find(id));
            npc->walk_x(FX_F32_TO_FX32(x), pace, 0);
        }
        return SCRIPT_RESULT_CONTINUE;
    }

    case SCRIPT_CMD_NPC_WALK_Z: {
        int pace = (s8)pop();
        float z = static_cast<float>(pop() / 10);
        NpcId id = inhabitant_of_model(pop());
        if (id == NPC_PLAYER) {
            player->bound_walk_to_z(FX_F32_TO_FX32(z), pace, 0);
        } else {
            Inhabitant *npc =
                static_cast<Inhabitant *>(InhabitantManager::s_instance->live_find(id));
            npc->walk_z(FX_F32_TO_FX32(z), pace, 0);
        }
        return SCRIPT_RESULT_CONTINUE;
    }

    case SCRIPT_CMD_NPC_WALK_X_KEEP_FACING: {
        int pace = (s8)pop();
        float x = static_cast<float>(pop() / 10);
        NpcId id = inhabitant_of_model(pop());
        if (id == NPC_PLAYER) {
            player->bound_walk_to_x(FX_F32_TO_FX32(x), pace, 1);
        } else {
            Inhabitant *npc =
                static_cast<Inhabitant *>(InhabitantManager::s_instance->live_find(id));
            npc->walk_x(FX_F32_TO_FX32(x), pace, 1);
        }
        return SCRIPT_RESULT_CONTINUE;
    }

    case SCRIPT_CMD_NPC_WALK_Z_KEEP_FACING: {
        int pace = (s8)pop();
        float z = static_cast<float>(pop() / 10);
        NpcId id = inhabitant_of_model(pop());
        if (id == NPC_PLAYER) {
            player->bound_walk_to_z(FX_F32_TO_FX32(z), pace, 1);
        } else {
            Inhabitant *npc =
                static_cast<Inhabitant *>(InhabitantManager::s_instance->live_find(id));
            npc->walk_z(FX_F32_TO_FX32(z), pace, 1);
        }
        return SCRIPT_RESULT_CONTINUE;
    }

    case SCRIPT_CMD_NPC_WALK_RUNNING: {
        NpcId id = inhabitant_of_model(pop());
        if (id == NPC_PLAYER) {
            push(!player->script_walk_step());
        } else {
            Inhabitant *npc =
                static_cast<Inhabitant *>(InhabitantManager::s_instance->live_find(id));
            push(!npc->walk->at_target());
        }
        return SCRIPT_RESULT_WAIT;
    }

    case SCRIPT_CMD_NPC_WALK_FINISH: {
        Inhabitant *npc = live_inhabitant(pop());
        npc->walk_finish();
        return SCRIPT_RESULT_CONTINUE;
    }

    case SCRIPT_CMD_NPC_WALK_STOP: {
        Inhabitant *npc = live_inhabitant(pop());
        npc->walk_stop();
        return SCRIPT_RESULT_CONTINUE;
    }

    case SCRIPT_CMD_NPC_DESPAWN:
        InhabitantManager::s_instance->despawn_if_live(inhabitant_of_model(pop()));
        return SCRIPT_RESULT_WAIT;

    case SCRIPT_CMD_NPC_DESPAWN_ALL: {
        int i;
        for (i = 0; i < NPC_RECORD_COUNT; i++) {
            if (InhabitantManager::s_instance->is_used_id(i))
                InhabitantManager::s_instance->despawn_if_live(i);
        }
        return SCRIPT_RESULT_WAIT;
    }

    case SCRIPT_CMD_NPC_SET_VISIBLE: {
        bool visible = pop() != 0;
        Inhabitant *npc = live_inhabitant(pop());
        npc->set_visible(visible);
        return SCRIPT_RESULT_CONTINUE;
    }

    case SCRIPT_CMD_NPC_EFFECT_SPAWN: {
        int endless = pop();
        int effect = pop();
        Inhabitant *npc = live_inhabitant(pop());
        npc->effect_spawn(effect, endless != 0);
        push((int)npc->effect);
        return SCRIPT_RESULT_CONTINUE;
    }

    case SCRIPT_CMD_EFFECT_RELEASE: {
        ObjectNode *node = reinterpret_cast<ObjectNode *>(pop());
        node->release = 1;
        return SCRIPT_RESULT_WAIT;
    }

    case SCRIPT_CMD_EFFECT_ALIVE:
        push(EffectManager::s_instance->is_alive(reinterpret_cast<Effect *>(pop())));
        return SCRIPT_RESULT_WAIT;

    case SCRIPT_CMD_EFFECT_SPAWN_XZ: {
        bool endless = pop() != 0;
        float z = static_cast<float>(pop()) / 10.0f;
        float x = static_cast<float>(pop()) / 10.0f;
        int effect_id = pop();
        Effect *effect;
        VecFx32 position;

        effect = EffectManager::s_instance->spawn(effect_id, FX_F32_TO_FX32(x), 0,
                                                  FX_F32_TO_FX32(z), EFFECT_CELL_Z, endless, 0, 0);
        position.x = FX_F32_TO_FX32(x);
        position.y = 0;
        position.z = FX_F32_TO_FX32(z);
        effect->position_set(&position);
        push((int)effect);
        return SCRIPT_RESULT_CONTINUE;
    }

    case SCRIPT_CMD_EFFECT_SPAWN_XYZ: {
        bool endless = pop() != 0;
        float z = static_cast<float>(pop()) / 10.0f;
        float y = static_cast<float>(pop()) / 10.0f;
        float x = static_cast<float>(pop()) / 10.0f;
        int effect_id = pop();
        Effect *effect;
        VecFx32 position;

        effect = EffectManager::s_instance->spawn(effect_id, FX_F32_TO_FX32(x), FX_F32_TO_FX32(y),
                                                  FX_F32_TO_FX32(z), EFFECT_CELL_Z, endless, 0, 0);
        position.x = FX_F32_TO_FX32(x);
        position.y = FX_F32_TO_FX32(y);
        position.z = FX_F32_TO_FX32(z);
        effect->position_set(&position);
        push((int)effect);
        return SCRIPT_RESULT_CONTINUE;
    }

    case SCRIPT_CMD_EFFECT_RELEASE_2: {
        ObjectNode *node = reinterpret_cast<ObjectNode *>(pop());
        node->release = 1;
        return SCRIPT_RESULT_WAIT;
    }

    case SCRIPT_CMD_EFFECT_ALIVE_2:
        push(EffectManager::s_instance->is_alive(reinterpret_cast<Effect *>(pop())));
        return SCRIPT_RESULT_WAIT;

    case SCRIPT_CMD_EFFECT_SET_ALPHA: {
        int alpha = pop();
        Effect *effect = reinterpret_cast<Effect *>(pop());
        effect->get_cell()->alpha = alpha;
        return SCRIPT_RESULT_CONTINUE;
    }

    case SCRIPT_CMD_NPC_GET_HANDLE: {
        NpcId id = inhabitant_of_model(pop());
        int handle;

        if (id == NPC_PLAYER) {
            handle = (int)g_object_manager.pool[POOL_PLAYER_USER]->live_head->next;
        } else {
            handle = (int)static_cast<Inhabitant *>(InhabitantManager::s_instance->live_find(id));
        }
        push(handle);
        return SCRIPT_RESULT_CONTINUE;
    }
    }
    return SCRIPT_RESULT_UNHANDLED;
}

/* FieldScene::cmd_text: the talk text box's commands
 * SCRIPT_CMD_TEXT_STOP..SCRIPT_CMD_FISH_PICK_BY_SIZE. Waits (SCRIPT_RESULT_WAIT) after each command
 * up to SCRIPT_CMD_TEXT_SHOW_CHOICES_4_INSTANT that shows a text, stops it or sets its choices. */
ScriptResult FieldScene::cmd_text(ScriptCommand command)
{
    switch (command) {
    case SCRIPT_CMD_TEXT_STOP:
        text_box->stop();
        return SCRIPT_RESULT_WAIT;
    case SCRIPT_CMD_TEXT_SHOW_TYPED: {
        int message = pop();
        int bank = pop();
        text_box->show_message_typed(bank, message);
        return SCRIPT_RESULT_WAIT;
    }
    case SCRIPT_CMD_TEXT_SHOW_TYPED_SLOW: {
        int message = pop();
        int bank = pop();
        text_box->show_message_typed_slow(bank, message);
        return SCRIPT_RESULT_WAIT;
    }
    case SCRIPT_CMD_TEXT_SHOW_TYPED_FAST: {
        int message = pop();
        int bank = pop();
        text_box->show_message_typed_fast(bank, message);
        return SCRIPT_RESULT_WAIT;
    }
    case SCRIPT_CMD_TEXT_SHOW_INSTANT: {
        int message = pop();
        int bank = pop();
        text_box->show_message_instant(bank, message);
        return SCRIPT_RESULT_WAIT;
    }
    case SCRIPT_CMD_TEXT_CHOICES_2: {
        int choice_2 = pop();
        int choice_1 = pop();
        int bank = pop();
        text_box->set_choices(bank, choice_1, choice_2, -1, -1, -1, -1);
        return SCRIPT_RESULT_WAIT;
    }
    case SCRIPT_CMD_TEXT_CHOICES_3: {
        int choice_3 = pop();
        int choice_2 = pop();
        int choice_1 = pop();
        int bank = pop();
        text_box->set_choices(bank, choice_1, choice_2, choice_3, -1, -1, -1);
        return SCRIPT_RESULT_WAIT;
    }
    case SCRIPT_CMD_TEXT_CHOICES_4: {
        int choice_4 = pop();
        int choice_3 = pop();
        int choice_2 = pop();
        int choice_1 = pop();
        int bank = pop();
        text_box->set_choices(bank, choice_1, choice_2, choice_3, choice_4, -1, -1);
        return SCRIPT_RESULT_WAIT;
    }
    case SCRIPT_CMD_TEXT_CHOICES_5: {
        int choice_5 = pop();
        int choice_4 = pop();
        int choice_3 = pop();
        int choice_2 = pop();
        int choice_1 = pop();
        int bank = pop();
        text_box->set_choices(bank, choice_1, choice_2, choice_3, choice_4, choice_5, -1);
        return SCRIPT_RESULT_WAIT;
    }
    case SCRIPT_CMD_TEXT_CHOICES_6: {
        int choice_6 = pop();
        int choice_5 = pop();
        int choice_4 = pop();
        int choice_3 = pop();
        int choice_2 = pop();
        int choice_1 = pop();
        int bank = pop();
        text_box->set_choices(bank, choice_1, choice_2, choice_3, choice_4, choice_5, choice_6);
        return SCRIPT_RESULT_WAIT;
    }
    case SCRIPT_CMD_TEXT_SHOW_CHOICES_2: {
        int choice_2 = pop();
        int choice_1 = pop();
        int choice_bank = pop();
        int message = pop();
        int bank = pop();
        text_box->show_message_choices(bank, message, MSG_MODE_TYPED, choice_bank, choice_1,
                                       choice_2, -1, -1);
        return SCRIPT_RESULT_WAIT;
    }
    case SCRIPT_CMD_TEXT_SHOW_CHOICES_3: {
        int choice_3 = pop();
        int choice_2 = pop();
        int choice_1 = pop();
        int choice_bank = pop();
        int message = pop();
        int bank = pop();
        text_box->show_message_choices(bank, message, MSG_MODE_TYPED, choice_bank, choice_1,
                                       choice_2, choice_3, -1);
        return SCRIPT_RESULT_WAIT;
    }
    case SCRIPT_CMD_TEXT_SHOW_CHOICES_4: {
        int choice_4 = pop();
        int choice_3 = pop();
        int choice_2 = pop();
        int choice_1 = pop();
        int choice_bank = pop();
        int message = pop();
        int bank = pop();
        text_box->show_message_choices(bank, message, MSG_MODE_TYPED, choice_bank, choice_1,
                                       choice_2, choice_3, choice_4);
        return SCRIPT_RESULT_WAIT;
    }
    case SCRIPT_CMD_TEXT_SHOW_CHOICES_2_INSTANT: {
        int choice_2 = pop();
        int choice_1 = pop();
        int choice_bank = pop();
        int message = pop();
        int bank = pop();
        text_box->show_message_choices(bank, message, MSG_MODE_INSTANT, choice_bank, choice_1,
                                       choice_2, -1, -1);
        return SCRIPT_RESULT_WAIT;
    }
    case SCRIPT_CMD_TEXT_SHOW_CHOICES_3_INSTANT: {
        int choice_3 = pop();
        int choice_2 = pop();
        int choice_1 = pop();
        int choice_bank = pop();
        int message = pop();
        int bank = pop();
        text_box->show_message_choices(bank, message, MSG_MODE_INSTANT, choice_bank, choice_1,
                                       choice_2, choice_3, -1);
        return SCRIPT_RESULT_WAIT;
    }
    case SCRIPT_CMD_TEXT_SHOW_CHOICES_4_INSTANT: {
        int choice_4 = pop();
        int choice_3 = pop();
        int choice_2 = pop();
        int choice_1 = pop();
        int choice_bank = pop();
        int message = pop();
        int bank = pop();
        text_box->show_message_choices(bank, message, MSG_MODE_INSTANT, choice_bank, choice_1,
                                       choice_2, choice_3, choice_4);
        return SCRIPT_RESULT_WAIT;
    }
    case SCRIPT_CMD_TEXT_GET_CHOICE:
        push(text_box->choice_cursor_get());
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_TEXT_SHOW_WINDOW:
        text_box->show_window();
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_TEXT_SLOT_SET_STRING: {
        int string = pop();
        int slot = pop();
        text_box->slot_set_from_string(slot, (const char *)string);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_TEXT_SLOT_SET_MESSAGE: {
        int message = pop();
        int bank = pop();
        int slot = pop();
        text_box->slot_set_from_id(slot, bank, message);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_TEXT_SLOT_SET_NUMBER_FONT: {
        int number = pop();
        int slot = pop();
        text_box->slot_set_int_font(slot, number);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_TEXT_SLOT_SET_NUMBER: {
        int number = pop();
        int slot = pop();
        text_box->slot_set_int(slot, number);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_ITEM_GET_NAME: {
        int item = pop();
        push((int)(ItemDataBase::s_instance)->record(item)); /* the name is its first member */
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_ITEM_GET_SHIP_VALUE: {
        int freshness = pop() & 0xff;
        int size = pop() & 0xff;
        int quality = pop() & 0xff;
        int item = pop();
        push((ItemDataBase::s_instance)->ship_value_scaled(item, quality, size, freshness));
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_ITEM_IS_SHIPPABLE: {
        int item = pop();
        push((ItemDataBase::s_instance)->is_shippable(item));
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_ITEM_IS_DISCARDABLE: {
        int item = pop();
        push((ItemDataBase::s_instance)->is_discardable(item));
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_FISH_GET_NAME: {
        int fish = pop();
        push((int)FishDataBase::s_instance->species_name(fish));
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_FISH_PICK_BY_SIZE: {
        int size_class = pop();
        int map = pop();
        FixedList<int, FISH_SPECIES_COUNT> candidates;
        u32 count = 0;
        candidates.fill(-1);
        FishDataBase *fish_data;
        int fish;

        for (fish = 0; fish <= FISH_SPECIES_KING_LAST; fish++) {
            fish_data = FishDataBase::s_instance;
            /* first the sum of its largest and smallest size, then its item at the middle size */
            int item = fish_data->species_size_max(fish) + fish_data->species_size_min(fish);

            item = fish_data->species_item_id(fish, item / 2);

            if (map == -1 || FishDataBase::s_instance->lives_in_map(fish, map)) {
                switch (size_class) {
                case SCRIPT_FISH_SIZE_S:
                    if (item == ITEM_FISH_S)
                        candidates[count++] = fish;
                    break;
                case SCRIPT_FISH_SIZE_M:
                    if (item == ITEM_FISH_M)
                        candidates[count++] = fish;
                    break;
                case SCRIPT_FISH_SIZE_L:
                    if (item == ITEM_FISH_L)
                        candidates[count++] = fish;
                    break;
                case SCRIPT_FISH_SIZE_KING:
                    if (item >= ITEM_CARP && item <= ITEM_COELACANTH)
                        candidates[count++] = fish;
                    break;
                }
            }
        }
        if (count == 0) {
            push((int)no_fish_text);
        } else {
            GameDate date;

            game_date_get(&date);
            /* Not random: date.day picks the candidate, so the answer holds all day and moves on
             * the next. */
            push((int)FishDataBase::s_instance->species_name(candidates[date.day % count]));
        }
        return SCRIPT_RESULT_CONTINUE;
    }
    default:
        return SCRIPT_RESULT_UNHANDLED;
    }
}

/* FieldScene::cmd_text_window, script commands
 * SCRIPT_CMD_TEXT_CHARACTER_PLACE_LEFT..SCRIPT_CMD_TEXT_CHARACTER_FACE_RIGHT: the field scene's
 * text box rows and windows. */
ScriptResult FieldScene::cmd_text_window(ScriptCommand command)
{
    switch (command) {
    case SCRIPT_CMD_TEXT_CHARACTER_PLACE_LEFT: {
        int expression = pop();
        NpcId name = inhabitant_of_model(pop());
        NpcId face = inhabitant_of_model(pop());
        text_box->character_place(0, face, name, expression);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_TEXT_CHARACTER_PLACE_RIGHT: {
        int expression = pop();
        NpcId name = inhabitant_of_model(pop());
        NpcId face = inhabitant_of_model(pop());
        text_box->character_place(1, face, name, expression);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_TEXT_CHARACTER_NAME_LEFT: {
        NpcId name = inhabitant_of_model(pop());
        text_box->character_name_set(0, name);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_TEXT_CHARACTER_NAME_RIGHT: {
        NpcId name = inhabitant_of_model(pop());
        text_box->character_name_set(1, name);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_TEXT_SELECT_WINDOW_LEFT:
        text_box->tail_side_set(0, pop() != 0);
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_TEXT_SELECT_WINDOW_RIGHT:
        text_box->tail_side_set(1, pop() != 0);
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_TEXT_CHARACTER_EXPRESSION_LEFT: {
        int expression = pop();
        text_box->character_expression_set(0, expression);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_TEXT_CHARACTER_EXPRESSION_RIGHT: {
        int expression = pop();
        text_box->character_expression_set(1, expression);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_TEXT_CHARACTER_FACE_LEFT: {
        int expression = pop();
        NpcId face = inhabitant_of_model(pop());
        text_box->character_face_show(0, face, expression);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_TEXT_CHARACTER_FACE_RIGHT: {
        int expression = pop();
        NpcId face = inhabitant_of_model(pop());
        text_box->character_face_show(1, face, expression);
        return SCRIPT_RESULT_CONTINUE;
    }
    default:
        return SCRIPT_RESULT_UNHANDLED;
    }
}

/* FieldScene::cmd_sound, script commands SCRIPT_CMD_MUSIC_PLAY..SCRIPT_CMD_MUSIC_GET_CURRENT
 * (sound). */
ScriptResult FieldScene::cmd_sound(ScriptCommand command)
{
    switch (command) {
    case SCRIPT_CMD_MUSIC_PLAY: {
        int sequence = pop();
        sound_heap_restore_state();
        sound_load_sequence(sequence);
        sound_play(sequence, SOUND_VOICE_BGM);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_MUSIC_STOP: {
        int fade_frames = pop();
        int stopped = (int)sound_current_sequence_get();
        push(stopped);
        sound_stop_sequence(fade_frames, SOUND_VOICE_BGM);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_SOUND_PLAY: {
        int sound = pop();
        if (sound_id_is_stream(sound))
            sound_stream_start(sound, PLAYER_STRM02);
        else
            sound_play(sound, SOUND_VOICE_SE);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_SOUND_NOP:
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_MUSIC_GET_ID:
        push(music_id_get());
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_MUSIC_GET_CURRENT:
        push((int)sound_current_sequence_get());
        return SCRIPT_RESULT_CONTINUE;
    default:
        return SCRIPT_RESULT_UNHANDLED;
    }
}

/* FieldScene::cmd_item_query, script commands
 * SCRIPT_CMD_ITEM_IS_DISCARDABLE_2..SCRIPT_CMD_ITEM_GET_SELL_PRICE (the item catalog, the recipe
 * journal and the script's placed items). */
ScriptResult FieldScene::cmd_item_query(ScriptCommand command)
{
    switch (command) {
    case SCRIPT_CMD_ITEM_IS_DISCARDABLE_2:
        push((ItemDataBase::s_instance)->is_discardable(pop()));
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_ITEM_IS_EDIBLE:
        pop(); /* the operand is not used */
        push((ItemDataBase::s_instance)->is_edible(pop()));
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_ITEM_IS_DISH:
        pop(); /* the operand is not used */
        push((ItemDataBase::s_instance)->is_dish(pop()));
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_ITEM_IS_ORE: {
        int item = pop();
        bool ore = item >= ITEM_JUNK_ORE && item < ITEM_THE_SPRING_SUN;
        push(ore);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_ITEM_GET_STAMINA: {
        int freshness = pop() & 0xff;
        int quality = pop() & 0xff;
        int item = pop();
        push((ItemDataBase::s_instance)->stamina_scaled(item, quality, freshness));
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_ITEM_GET_FULLNESS: {
        int size = pop() & 0xff;
        int item = pop();
        push((ItemDataBase::s_instance)->fullness_scaled(item, size));
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_RECIPE_LEARN:
        GameState::s_instance->recipe_known_set(pop(), 1);
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_RECIPE_KNOWN:
        push(GameState::s_instance->recipe_known_get(pop()));
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_RECIPE_KNOWN_COUNT:
        push(GameState::s_instance->recipes_known_count());
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_NPC_ITEM_REACTION: {
        int item = pop();
        int inhabitant = pop();
        push(item_reaction_get(inhabitant_of_model(inhabitant), item));
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_ITEM_PLACE: {
        VecFx32 pos;
        ItemStack stack;
        f32 z = pop() / 10.0f;
        f32 x = pop() / 10.0f;
        int item = pop();
        pos.x = FX_F32_TO_FX32(x);
        pos.y = 0;
        pos.z = FX_F32_TO_FX32(z);
        stack.item_id = item;
        Item *object = new (g_object_manager.pool[POOL_ITEM]) Item(stack, &pos, 0, 1, 0, 0);
        placed_items->add(object);
        push((int)object);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_ITEM_PLACE_XYZ: {
        VecFx32 pos;
        ItemStack stack;
        f32 z = pop() / 10.0f;
        f32 y = pop() / 10.0f;
        f32 x = pop() / 10.0f;
        int item = pop();
        pos.x = FX_F32_TO_FX32(x);
        pos.y = FX_F32_TO_FX32(y);
        pos.z = FX_F32_TO_FX32(z);
        stack.item_id = item;
        Item *object = new (g_object_manager.pool[POOL_ITEM]) Item(stack, &pos, 0, 1, 0, 0);
        object->raise();
        placed_items->add(object);
        push((int)object);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_ITEM_REMOVE:
        placed_items->remove((FieldObject *)pop());
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_ITEM_REMOVE_ALL:
        placed_items->clear();
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_ITEM_IS_SWEET: {
        int item = pop();
        if ((item >= ITEM_YAM_PUDDING && item <= ITEM_CHOCOLATE_FONDUE) || item == ITEM_POPCORN ||
            item == ITEM_CHOCOLATE)
            push(1);
        else
            push(0);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_ITEM_GET_DISH_CATEGORY: {
        int item = pop();
        if (item >= ITEM_SALAD && item <= ITEM_SPAGHETTI_SALAD)
            push(SCRIPT_DISH_SALAD);
        else if (item >= ITEM_GAZPACHO && item <= ITEM_HOT_CHOCOLATE)
            push(SCRIPT_DISH_SOUP);
        else if (item >= ITEM_STEAMED_TURNIP && item <= ITEM_RED_FLOWER_MIX_NATTO)
            push(SCRIPT_DISH_APPETIZER);
        else if (item >= ITEM_OMELET && item <= ITEM_FRIED_RICE_NOODLE)
            push(SCRIPT_DISH_MAIN);
        else if (item >= ITEM_YAM_PUDDING && item <= ITEM_CHOCOLATE_FONDUE)
            push(SCRIPT_DISH_DESSERT);
        else if ((item >= ITEM_COOKED_RICE && item <= ITEM_HUNGERIZER_XL) || item == ITEM_BREAD ||
                 item == ITEM_MAYONNAISE || item == ITEM_YOGURT || item == ITEM_BUTTER)
            push(SCRIPT_DISH_STAPLE);
        else
            push(SCRIPT_DISH_NONE);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_ITEM_GET_EFFECT_SUM: {
        int freshness = pop() & 0xff;
        int size = pop() & 0xff;
        int quality = pop() & 0xff;
        int item = pop();
        ItemDataBase *item_data = ItemDataBase::s_instance;
        push(item_data->stamina_scaled(item, quality, freshness) +
             item_data->fullness_scaled(item, size));
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_WONDERFUL_BY_RANCHER_POINTS: {
        GameState *game_state = GameState::s_instance;
        if ((u32)game_state->stat_get(STAT_RANCHER_POINTS) % 100 <= WONDERFUL_ROLL_BLUE)
            push(ITEM_BLUE_WONDERFUL);
        else if ((u32)game_state->stat_get(STAT_RANCHER_POINTS) % 100 <= WONDERFUL_ROLL_GREEN)
            push(ITEM_GREEN_WONDERFUL);
        else if ((u32)game_state->stat_get(STAT_RANCHER_POINTS) % 100 <= WONDERFUL_ROLL_RED)
            push(ITEM_RED_WONDERFUL);
        else if ((u32)game_state->stat_get(STAT_RANCHER_POINTS) % 100 <= WONDERFUL_ROLL_YELLOW)
            push(ITEM_YELLOW_WONDERFUL);
        else if ((u32)game_state->stat_get(STAT_RANCHER_POINTS) % 100 <= WONDERFUL_ROLL_ORANGE)
            push(ITEM_ORANGE_WONDERFUL);
        else if ((u32)game_state->stat_get(STAT_RANCHER_POINTS) % 100 <= WONDERFUL_ROLL_PURPLE)
            push(ITEM_PURPLE_WONDERFUL);
        else if ((u32)game_state->stat_get(STAT_RANCHER_POINTS) % 100 <= WONDERFUL_ROLL_INDIGO)
            push(ITEM_INDIGO_WONDERFUL);
        /* Never reached: the points % 100 is at most WONDERFUL_ROLL_INDIGO (99). */
        else
            push(-1);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_ITEM_GET_SELL_PRICE:
        push((ItemDataBase::s_instance)->sell_price(pop()));
        return SCRIPT_RESULT_CONTINUE;
    }
    return SCRIPT_RESULT_UNHANDLED;
}

/* Copies the stack stored at `container` / page / slot (cmd_item_stack's container numbering). */
static inline void stored_stack(ItemStack &stack, int container, u8 page, u8 slot)
{
    switch (container) {
    case CONTAINER_TOOLBAR:
        stack = *GameState::s_instance->toolbar_slot(slot);
        break;
    case CONTAINER_RUCKSACK:
        stack = *GameState::s_instance->rucksack_stack(page, slot);
        break;
    case CONTAINER_TOOL_BOX:
        stack = *GameState::s_instance->tool_box_stack(page, slot);
        break;
    case CONTAINER_REFRIGERATOR:
        stack = *GameState::s_instance->refrigerator_stack(page, slot);
        break;
    case CONTAINER_CABINET:
        stack = *GameState::s_instance->cabinet_stack(page, slot);
        break;
    case CONTAINER_BEAUTY_BOX:
        stack = *GameState::s_instance->beauty_box_stack(page, slot);
        break;
    }
}

/* FieldScene::cmd_item_stack, script commands
 * SCRIPT_CMD_STACK_STORE..SCRIPT_CMD_STACK_GET_WONDERFUL (the item stacks the game stores: the
 * toolbar, the rucksack and the four pieces of storage furniture). A command's `container`
 * operand is a ContainerKind; an `index` operand is page * ITEM_SLOTS_PER_PAGE + slot (the slot
 * alone in the toolbar). */
ScriptResult FieldScene::cmd_item_stack(ScriptCommand command)
{
    switch (command) {
    case SCRIPT_CMD_STACK_STORE: {
        ItemStack stack;
        int count = pop();
        int freshness = pop();
        int size = pop();
        int quality = pop();
        int item = pop();
        int index = pop();
        int container = pop();
        u8 page = index / ITEM_SLOTS_PER_PAGE;
        u8 slot = index % ITEM_SLOTS_PER_PAGE;

        stack.reset();
        stack.item_id = item;
        stack.count = count;
        stack.quality = quality;
        stack.size = size;
        stack.freshness = freshness;
        switch (container) {
        case CONTAINER_TOOLBAR:
            GameState::s_instance->toolbar_slot_store(&stack, slot);
            break;
        case CONTAINER_RUCKSACK:
            GameState::s_instance->rucksack_stack_store(&stack, page, slot);
            break;
        case CONTAINER_TOOL_BOX:
            GameState::s_instance->tool_box_stack_store(&stack, page, slot);
            break;
        case CONTAINER_REFRIGERATOR:
            GameState::s_instance->refrigerator_stack_store(&stack, page, slot);
            break;
        case CONTAINER_CABINET:
            GameState::s_instance->cabinet_stack_store(&stack, page, slot);
            break;
        case CONTAINER_BEAUTY_BOX:
            GameState::s_instance->beauty_box_stack_store(&stack, page, slot);
            break;
        }
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_STACK_FIND: {
        int freshness = pop();
        int size = pop();
        int quality = pop();
        int item = pop();
        int container = pop();
        int index = -1;
        ItemStack stack;
        u8 page = 0;
        u8 slot = 0;
        bool more = false;
        bool found = false;

        do {
            switch (container) {
            case CONTAINER_TOOLBAR:
                more = item_find_in_toolbar(item, &slot, !more);
                if (more)
                    stack = *GameState::s_instance->toolbar_slot(slot);
                break;
            case CONTAINER_RUCKSACK:
                more = item_find_in_rucksack(item, &page, &slot, !more);
                if (more)
                    stack = *GameState::s_instance->rucksack_stack(page, slot);
                break;
            case CONTAINER_TOOL_BOX:
                more = item_find_in_tool_box(item, &page, &slot, !more);
                if (more)
                    stack = *GameState::s_instance->tool_box_stack(page, slot);
                break;
            case CONTAINER_REFRIGERATOR:
                more = item_find_in_refrigerator(item, &page, &slot, !more);
                if (more)
                    stack = *GameState::s_instance->refrigerator_stack(page, slot);
                break;
            case CONTAINER_CABINET:
                more = item_find_in_cabinet(item, &page, &slot, !more);
                if (more)
                    stack = *GameState::s_instance->cabinet_stack(page, slot);
                break;
            case CONTAINER_BEAUTY_BOX:
                more = item_find_in_beauty_box(item, &page, &slot, !more);
                if (more)
                    stack = *GameState::s_instance->beauty_box_stack(page, slot);
                break;
            }
            if (more && (quality == -1 || quality == stack.quality) &&
                (size == -1 || size == stack.size) &&
                (freshness == -1 || freshness == stack.freshness)) {
                index = page * ITEM_SLOTS_PER_PAGE + slot;
                found = true;
            }
        } while (more && !found);
        push(index);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_STACK_CLEAR: {
        int index = pop();
        int container = pop();
        u8 page = index / ITEM_SLOTS_PER_PAGE;
        u8 slot = index % ITEM_SLOTS_PER_PAGE;

        switch (container) {
        case CONTAINER_TOOLBAR:
            GameState::s_instance->toolbar_slot_clear(slot);
            break;
        case CONTAINER_RUCKSACK:
            GameState::s_instance->rucksack_stack_reset(page, slot);
            break;
        case CONTAINER_TOOL_BOX:
            GameState::s_instance->tool_box_stack_reset(page, slot);
            break;
        case CONTAINER_REFRIGERATOR:
            GameState::s_instance->refrigerator_stack_reset(page, slot);
            break;
        case CONTAINER_CABINET:
            GameState::s_instance->cabinet_stack_reset(page, slot);
            break;
        case CONTAINER_BEAUTY_BOX:
            GameState::s_instance->beauty_box_stack_reset(page, slot);
            break;
        }
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_STACK_ADD: {
        ItemStack stack;
        int count = pop();
        u8 wonderful_slots = pop();
        int freshness = pop();
        int size = pop();
        int quality = pop();
        int item = pop();
        int container = pop();

        stack.reset();
        stack.wonderful_slots = wonderful_slots;
        stack.quality = quality;
        stack.size = size;
        stack.freshness = freshness;
        stack.item_id = item;
        stack.count = count;
        push(stack.store_units(container));
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_STACK_HAS_ROOM: {
        ItemStack stack;
        int container;
        u16 limit;
        int item;
        bool has_room;
        int quality;
        int size;
        int freshness;
        bool match_grades;

        limit = pop();
        freshness = pop();
        size = pop();
        quality = pop();
        item = pop();
        container = pop();
        /* -1 means any grade only when quality, size and freshness are all -1; a lone -1 among
         * set grades turns into 0 and must match 0 (SCRIPT_CMD_STACK_FIND takes each -1 alone).
         * SCRIPT_CMD_STACK_ROOM, SCRIPT_CMD_STACK_COUNT_ITEM and SCRIPT_CMD_STACK_TAKE do the
         * same. */
        match_grades = true;
        has_room = false;
        if (quality == -1 && size == -1 && freshness == -1)
            match_grades = false;
        if (quality == -1)
            quality = 0;
        if (size == -1)
            size = 0;
        if (freshness == -1)
            freshness = 0;
        stack.quality = quality;
        stack.size = size;
        stack.freshness = freshness;
        stack.item_id = item;
        stack.count = 1;
        if (stack.room_in(container, match_grades) >= limit)
            has_room = true;
        push(has_room);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_STACK_ROOM: {
        ItemStack stack;
        int container;
        int item;
        int quality;
        int size;
        int freshness;
        bool match_grades;

        freshness = pop();
        size = pop();
        quality = pop();
        item = pop();
        container = pop();
        match_grades = true;
        if (quality == -1 && size == -1 && freshness == -1)
            match_grades = false;
        if (quality == -1)
            quality = 0;
        if (size == -1)
            size = 0;
        if (freshness == -1)
            freshness = 0;
        stack.quality = quality;
        stack.size = size;
        stack.freshness = freshness;
        stack.item_id = item;
        stack.count = 1;
        push(stack.room_in(container, match_grades));
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_STACK_FREE_SLOTS:
        push(container_free_slots(pop()));
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_STACK_COUNT_ITEM: {
        ItemStack stack;
        int container;
        int item;
        int quality;
        int size;
        int freshness;
        bool match_grades;
        int units;

        freshness = pop();
        size = pop();
        quality = pop();
        item = pop();
        container = pop();
        match_grades = true;
        if (quality == -1 && size == -1 && freshness == -1)
            match_grades = false;
        if (match_grades) {
            if (quality == -1)
                quality = 0;
            if (size == -1)
                size = 0;
            if (freshness == -1)
                freshness = 0;
            stack.quality = quality;
            stack.size = size;
            stack.freshness = freshness;
            stack.item_id = item;
            stack.count = 1;
            units = stack.count_units(container);
        } else {
            units = container_count_units(item, container);
        }
        push(units);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_STACK_TAKE: {
        ItemStack stack;
        int container;
        int count;
        int item;
        int quality;
        int size;
        int freshness;
        bool match_grades;

        count = pop();
        freshness = pop();
        size = pop();
        quality = pop();
        item = pop();
        container = pop();
        match_grades = true;
        if (quality == -1 && size == -1 && freshness == -1)
            match_grades = false;
        if (quality == -1)
            quality = 0;
        if (size == -1)
            size = 0;
        if (freshness == -1)
            freshness = 0;
        stack.quality = quality;
        stack.size = size;
        stack.freshness = freshness;
        stack.count = count;
        stack.item_id = item;
        stack.take_units(container, match_grades);
        push(stack.count);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_STACK_GET_ITEM: {
        int index = pop();
        int container = pop();
        u8 page = index / ITEM_SLOTS_PER_PAGE;
        u8 slot = index % ITEM_SLOTS_PER_PAGE;
        ItemStack stack;

        stored_stack(stack, container, page, slot);
        push(stack.item_id);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_STACK_GET_QUALITY: {
        int index = pop();
        int container = pop();
        u8 page = index / ITEM_SLOTS_PER_PAGE;
        u8 slot = index % ITEM_SLOTS_PER_PAGE;
        ItemStack stack;

        stored_stack(stack, container, page, slot);
        push(stack.quality);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_STACK_GET_SIZE: {
        int index = pop();
        int container = pop();
        u8 page = index / ITEM_SLOTS_PER_PAGE;
        u8 slot = index % ITEM_SLOTS_PER_PAGE;
        ItemStack stack;

        stored_stack(stack, container, page, slot);
        push(stack.size);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_STACK_GET_FRESHNESS: {
        int index = pop();
        int container = pop();
        u8 page = index / ITEM_SLOTS_PER_PAGE;
        u8 slot = index % ITEM_SLOTS_PER_PAGE;
        ItemStack stack;

        stored_stack(stack, container, page, slot);
        push(stack.freshness);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_STACK_GET_COUNT: {
        int index = pop();
        int container = pop();
        u8 page = index / ITEM_SLOTS_PER_PAGE;
        u8 slot = index % ITEM_SLOTS_PER_PAGE;
        ItemStack stack;

        stored_stack(stack, container, page, slot);
        push(stack.count);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_STACK_HAS_WONDERFUL: {
        int index = pop();
        int container = pop();
        u8 page = index / ITEM_SLOTS_PER_PAGE;
        u8 slot = index % ITEM_SLOTS_PER_PAGE;
        ItemStack stack;
        int set = 0;

        stored_stack(stack, container, page, slot);
        if (stack.wonderful_slots) {
            if (stack.red || stack.blue || stack.yellow || stack.orange || stack.indigo ||
                stack.green || stack.purple)
                set = 1;
        }
        push(set);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_STACK_GET_WONDERFUL: {
        int which = pop();
        int index = pop();
        int container = pop();
        u8 page = index / ITEM_SLOTS_PER_PAGE;
        u8 slot = index % ITEM_SLOTS_PER_PAGE;
        ItemStack stack;
        int counter = 0;

        stored_stack(stack, container, page, slot);
        switch (which) {
        case SCRIPT_WONDERFUL_RED:
            counter = stack.red;
            break;
        case SCRIPT_WONDERFUL_BLUE:
            counter = stack.blue;
            break;
        case SCRIPT_WONDERFUL_YELLOW:
            counter = stack.yellow;
            break;
        case SCRIPT_WONDERFUL_ORANGE:
            counter = stack.orange;
            break;
        case SCRIPT_WONDERFUL_INDIGO:
            counter = stack.indigo;
            break;
        case SCRIPT_WONDERFUL_GREEN:
            counter = stack.green;
            break;
        case SCRIPT_WONDERFUL_PURPLE:
            counter = stack.purple;
            break;
        }
        push(counter);
        return SCRIPT_RESULT_CONTINUE;
    }
    }
    return SCRIPT_RESULT_UNHANDLED;
}

/* cmd_calendar's clocks: the time now and the time CLOCK_ADVANCE_TO goes to, and the time DATE_SET
 * sets. */
enum CalendarClock {
    CALENDAR_CLOCK_NOW,
    CALENDAR_CLOCK_TARGET,
    CALENDAR_CLOCK_SET,
    CALENDAR_CLOCK_COUNT,
};

/* FieldScene::cmd_calendar, script commands
 * SCRIPT_CMD_WEATHER_TODAY..SCRIPT_CMD_WEATHER_EFFECT_START (the calendar and the clock). */
ScriptResult FieldScene::cmd_calendar(ScriptCommand command)
{
    GameDate date;
    GameDate date_year;
    GameDate date_season;
    GameDate date_day;
    GameDate date_weekday;
    Clock clock[CALENDAR_CLOCK_COUNT];

    switch (command) {
    case SCRIPT_CMD_WEATHER_TODAY:
        push(GameState::s_instance->weather_day_get(0));
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_WEATHER_TOMORROW:
        push(GameState::s_instance->weather_day_get(1));
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_WEATHER_YESTERDAY:
        push(GameState::s_instance->weather_day_get(-1));
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_DATE_GET_YEAR:
        game_date_get(&date_year);
        push(date_year.year);
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_DATE_GET_SEASON:
        game_date_get(&date_season);
        push(date_season.season);
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_DATE_GET_DAY:
        game_date_get(&date_day);
        push(date_day.day);
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_CLOCK_GET_HOUR:
        push(game_clock_get()->hour);
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_CLOCK_GET_MINUTE:
        push(game_clock_get()->minute);
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_DATE_GET_WEEKDAY:
        game_date_get(&date_weekday);
        push(date_weekday.weekday);
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_DATE_SET: {
        s8 *days;
        int i;

        clock[CALENDAR_CLOCK_SET].minute = pop();
        clock[CALENDAR_CLOCK_SET].hour = pop();
        date.day = pop();
        date.season = pop();
        date.year = pop();
        /* date.day counts from 0: a day the month table lacks (SEASON_DAY_COUNT and up) leaves
         * date.weekday unset. */
        days = game_date_fill_month_table(&date);
        for (i = 0; i < GAME_DATE_MONTH_CELLS; i++) {
            if (date.day == days[i]) {
                date.weekday = i % DAYS_PER_WEEK;
                break;
            }
        }
        game_clock_set(&clock[CALENDAR_CLOCK_SET]);
        game_date_set(&date);
        fullness_drain_reset();
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_CLOCK_ADVANCE_TO: {
        int delta;

        clock[CALENDAR_CLOCK_NOW] = *game_clock_get();
        clock[CALENDAR_CLOCK_TARGET].minute = pop();
        clock[CALENDAR_CLOCK_TARGET].hour = pop();
        delta = game_clock_hhmm_to_seconds(clock[CALENDAR_CLOCK_TARGET].v) -
                game_clock_hhmm_to_seconds(clock[CALENDAR_CLOCK_NOW].v) + SECONDS_PER_DAY;
        game_clock_advance_minutes(delta % SECONDS_PER_DAY / SECONDS_PER_MINUTE);
        fullness_drain_reset();
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_CLOCK_ADVANCE_BY: {
        s8 minutes = pop();
        s8 hours = pop();
        game_clock_advance_minutes(hours * MINUTES_PER_HOUR + minutes);
        fullness_drain_reset();
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_CLOCK_PAUSE:
        game_clock_paused = pop() != 0;
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_FESTIVAL_GATHERING_ACTIVE:
        push(festival_gathering_active());
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_FESTIVAL_ANY_ACTIVE:
        push(festival_any_active());
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_IS_FESTIVAL_DATE:
        push(is_festival_date());
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_WEATHER_EFFECT_START:
        if (GameState::s_instance->current_map <= MAP_AREA_LAST) {
            int weather = weather_get(0);
            if (weather == WEATHER_RAIN || weather == WEATHER_DRIZZLE || weather == WEATHER_SNOW)
                new (g_object_manager.pool[POOL_EFFECT_WEATHER]) EffectWeather(camera, weather);
        }
        return SCRIPT_RESULT_WAIT;
    default:
        return SCRIPT_RESULT_UNHANDLED;
    }
}

/* Today's date fields, each read from its own copy of the date. */
static inline u32 game_year()
{
    GameDate date;
    game_date_get(&date);
    return date.year;
}

static inline s8 game_season()
{
    GameDate date;
    game_date_get(&date);
    return date.season;
}

static inline s8 game_day()
{
    GameDate date;
    game_date_get(&date);
    return date.day;
}

static inline GameDate game_date()
{
    GameDate date;
    game_date_get(&date);
    return date;
}

/* The map: the first live node of POOL_MAP3D (after the sentinel). */
static inline Map3d *live_map()
{
    ObjectNode *head = (ObjectNode *)g_object_manager.pool[POOL_MAP3D]->live_head;
    return (Map3d *)head->next;
}

/* FieldScene::cmd_map, script commands SCRIPT_CMD_MAP_BUILD..SCRIPT_CMD_NEW_GAME_GROUND_INIT (the
 * map and the objects that come with it). */
ScriptResult FieldScene::cmd_map(ScriptCommand command)
{
    switch (command) {
    case SCRIPT_CMD_MAP_BUILD: {
        MapId map = (MapId)pop();
        map3d = new (g_object_manager.pool[POOL_MAP3D]) Map3d(map, this, -1);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_MAP_CHANGE:
        map3d->change_to((MapId)pop());
        if (field_mode != FIELD_MODE_NONE)
            field_mode = FIELD_MODE_NONE;
        return SCRIPT_RESULT_WAIT;
    case SCRIPT_CMD_MAP_IS_NOT: {
        int map = pop();
        bool elsewhere = true;
        if (map3d->type == map)
            elsewhere = false;
        push(elsewhere);
        return SCRIPT_RESULT_WAIT;
    }
    case SCRIPT_CMD_MAP_LEAVE:
        pop(); /* the operand is not used */
        if (!skip_animal_release)
            AnimalManager::instance()->close();
        g_object_manager.pool[POOL_EFFECT_WEATHER]->release_all();
        EffectManager::instance()->retire_effects();
        if (!skip_inhabitant_release)
            InhabitantManager::instance()->live_list_release();
        g_object_manager.pool[POOL_GROUND]->release_all();
        ground = 0;
        ForageManager::instance()->release_objects();
        placed_items->clear();
        BillboardDrawList::instance()->clear();
        WidgetList::instance()->clear();
        ModelList::s_instance->clear();
        if (rebuild_overlays) {
            FadeOverlay::instance()->release();
            EffectManager::instance()->release_all_effects();
            text_box->destroy();
        }
        return SCRIPT_RESULT_WAIT;
    case SCRIPT_CMD_MAP_ENTER: {
        int built;
        MapId map;
        int value;

        map = (MapId)pop();
        built = SceneRequest::built_scene();
        if (rebuild_overlays) {
            FadeOverlay::instance()->create_sprite();
            EffectManager::instance()->create_mentalicon();
            text_box->create();
            rebuild_overlays = 0;
        }
        /* no rain or snow effect on the wedding day (the STAT_WEDDING_* date) */
        if (((value = GameState::s_instance->stat_get(STAT_WEDDING_YEAR), value != game_year()) ||
             (value = GameState::s_instance->stat_get(STAT_WEDDING_SEASON),
              value != game_season()) ||
             (value = GameState::s_instance->stat_get(STAT_WEDDING_DAY), value != game_day())) &&
            map <= MAP_AREA_LAST) {
            int weather = weather_get(0);
            if (weather == WEATHER_RAIN || weather == WEATHER_DRIZZLE || weather == WEATHER_SNOW)
                new (g_object_manager.pool[POOL_EFFECT_WEATHER]) EffectWeather(camera, weather);
        }
        if (!skip_inhabitant_load)
            InhabitantManager::instance()->spawn_scheduled(map);
        if (map == MAP_RANCH_AREA || map == MAP_RICE_FIELD_AREA ||
            map == MAP_GREENHOUSE_SMALL_ROOM || map == MAP_GREENHOUSE_XL_ROOM ||
            map == MAP_MINEA_ROOM || map == MAP_MINEB_ROOM || map == MAP_MINEC_ROOM ||
            map == MAP_MINED_ROOM || map == MAP_MINEE_ROOM) {
            ground = new (g_object_manager.pool[POOL_GROUND]) Ground(this, map, 0);
        } else if (map == MAP_GREENHOUSE_SMALL_ROOM || map == MAP_GREENHOUSE_XL_ROOM) {
            /* Never reached: the greenhouses are among the maps above, and Ground sets their
             * crop season from STAT_GREENHOUSE_SEASON itself. */
            crop_season_set(GameState::s_instance->stat_get(STAT_GREENHOUSE_SEASON));
        } else {
            Clock *now = game_clock_get();
            static const Clock day_start_clock = {6, 0};
            /* Before the day's start the crop season is yesterday's: the night still belongs to
             * the day before. */
            int before =
                game_clock_hhmm_to_seconds(day_start_clock.v) > game_clock_hhmm_to_seconds(now->v);
            GameDate copy = game_date();
            copy.day = before == 1 ? copy.day - 1 : copy.day;
            if (before != 0 && copy.day == -1) {
                copy.day = SEASON_DAY_COUNT - 1;
                if (copy.season != 0)
                    copy.season--;
                else
                    copy.season = SEASON_WINTER;
            }
            crop_season_set(copy.season);
        }
        ForageManager::instance()->build_objects(map);
        if (!skip_animal_load)
            AnimalManager::instance()->setup(map);
        facility_items_place(map);
        GameState::s_instance->current_map = map;
        if (built == 0)
            static_cast<MiniMap *>(SceneRequest::screen())->build_parts();
        return SCRIPT_RESULT_WAIT;
    }
    case SCRIPT_CMD_MAP_FULL_RELOAD:
        rebuild_overlays = 1;
        map3d->reset_3d_set(1);
        return SCRIPT_RESULT_WAIT;
    case SCRIPT_CMD_MAP_GET:
        push(live_map()->type);
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_MAP_GET_PREVIOUS:
        push(live_map()->prev_type);
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_DOOR_PLAY:
        map3d->door_play(pop());
        return SCRIPT_RESULT_WAIT;
    case SCRIPT_CMD_DOOR_PLAY_BACK:
        map3d->door_play_back(pop());
        return SCRIPT_RESULT_WAIT;
    case SCRIPT_CMD_DOOR_PLAYING:
        pop(); /* the operand is not used */
        push(map3d->door_playing());
        return SCRIPT_RESULT_WAIT;
    case SCRIPT_CMD_DOOR_IS_OPEN:
        push(is_door_open(pop()));
        return SCRIPT_RESULT_WAIT;
    case SCRIPT_CMD_HOUSE_ROOM_MAP:
        switch (GameState::s_instance->stat_get(STAT_HOUSE_SIZE)) {
        case HOUSE_SIZE_SMALL:
            push(MAP_MY01_ROOM);
            break;
        case HOUSE_SIZE_MEDIUM:
            push(MAP_MY02_ROOM);
            break;
        case HOUSE_SIZE_LARGE:
            push(MAP_MY03_ROOM);
            break;
        case HOUSE_SIZE_XL:
            push(MAP_MY04_ROOM);
            break;
        }
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_MAP_SET_FESTIVAL_DECORATION:
        map3d->decoration_set(pop());
        return SCRIPT_RESULT_WAIT;
    case SCRIPT_CMD_NEW_GAME_GROUND_INIT:
        if (GameState::s_instance->save_slot_get() == -1) {
            Ground *object;

            GameState::s_instance->ranch_cells_reset();
            object = new (g_object_manager.pool[POOL_GROUND]) Ground(this, MAP_NONE, 0);
            ground = object;
            object->debris_place_new_game();
            g_object_manager.pool[POOL_GROUND]->release_all();
            ground = 0;
        }
        return SCRIPT_RESULT_WAIT;
    default:
        return SCRIPT_RESULT_UNHANDLED;
    }
}

/* FieldScene::cmd_player_action, script commands
 * SCRIPT_CMD_PLAYER_SPAWN..SCRIPT_CMD_HELD_DOG_CLEAR (the player, what they hold and the
 * toolbar). Coordinates are in tenths of a unit. */
ScriptResult FieldScene::cmd_player_action(ScriptCommand command)
{
    switch (command) {
    case SCRIPT_CMD_PLAYER_SPAWN: {
        player = new (g_object_manager.pool[POOL_PLAYER_USER]) PlayerUser(this);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_PLAYER_RELEASE:
        player->release = 1;
        player = 0;
        return SCRIPT_RESULT_WAIT;
    case SCRIPT_CMD_PLAYER_GET_HANDLE:
        push((int)player);
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_PLAYER_EXISTS: {
        bool exists = player != 0;
        push(exists);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_PLAYER_PLACE: {
        float z = pop() / 10.0f;
        float x = pop() / 10.0f;

        player->set_xyz(FX_F32_TO_FX32(x), 0, FX_F32_TO_FX32(z));
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_PLAYER_GET_X: {
        int x = player->pos()->x;

        push((int)(10.0f * FX_FX32_TO_F32(x)));
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_PLAYER_GET_Z: {
        int z = player->pos()->z;

        push((int)(10.0f * FX_FX32_TO_F32(z)));
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_PLAYER_SET_FACING: {
        int facing = (signed char)pop();

        player->set_facing_direction(player_facing_by_script_facing[facing]);
        player->action_ring_queue_command(ACTION_IDLE, 0, 0, -1, 0, EVENT_NONE);
        return SCRIPT_RESULT_WAIT;
    }
    case SCRIPT_CMD_PLAYER_FACE_NPC: {
        int npc = pop();

        static_cast<FieldObject *>(
            InhabitantManager::s_instance->live_find(inhabitant_of_model(npc)))
            ->player_face_toward();
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_PLAYER_ACTION:
        player->action_ring_queue_command(pop(), 0, 0, -1, 0, EVENT_NONE);
        return SCRIPT_RESULT_WAIT;
    case SCRIPT_CMD_PLAYER_ACTION_RUNNING:
        push(player->action_in_progress == 1);
        return SCRIPT_RESULT_WAIT;
    case SCRIPT_CMD_STAMINA_GET:
        push(GameState::s_instance->stamina);
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_STAMINA_ADD: {
        int amount = pop();

        GameState::s_instance->stamina_set(GameState::s_instance->stamina + amount);
        player->stamina_gauge_reset();
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_FULLNESS_GET:
        push(GameState::s_instance->fullness);
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_FULLNESS_ADD: {
        int amount = pop();

        GameState::s_instance->fullness_set(GameState::s_instance->fullness + amount);
        player->fullness_gauge_reset();
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_PLAYER_INPUT_ENABLE:
        player->input_enable();
        return SCRIPT_RESULT_WAIT;
    case SCRIPT_CMD_PLAYER_INPUT_DISABLE:
        player->input_enabled = 0;
        return SCRIPT_RESULT_WAIT;
    case SCRIPT_CMD_PLAYER_COLLAPSE_CLEAR: {
        Player *player = this->player;

        Player::collapsed = 0;
        player->collapsing = 0;
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_PLAYER_SLEEP_CLEAR:
        player->sleep_started = 0;
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_PLAYER_HOLDING:
        pop(); /* the operand is not used */
        push(!GameState::s_instance->held_item.is_empty());
        return SCRIPT_RESULT_WAIT;
    case SCRIPT_CMD_TOOL_GET_SELECTED: {
        int slot = GameState::s_instance->toolbar_slot_selected();

        if (slot == TOOLBAR_SLOT_NONE) {
            slot = -1;
        }
        push(slot);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_TOOL_SET_SELECTED: {
        int slot = pop();

        if (slot == -1) {
            slot = TOOLBAR_SLOT_NONE;
        }
        GameState::s_instance->toolbar_slot_selected_set(slot & 0xff);
        player->toolbar_ctx.circle_sequences_set();
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_HELD_GET_ITEM:
        pop(); /* the operand is not used */
        push(player->held_stack()->item_id);
        return SCRIPT_RESULT_WAIT;
    case SCRIPT_CMD_HELD_GET_QUALITY:
        pop(); /* the operand is not used */
        push(player->held_stack()->quality);
        return SCRIPT_RESULT_WAIT;
    case SCRIPT_CMD_HELD_GET_SIZE:
        pop(); /* the operand is not used */
        push(player->held_stack()->size);
        return SCRIPT_RESULT_WAIT;
    case SCRIPT_CMD_HELD_GET_FRESHNESS:
        pop(); /* the operand is not used */
        push(player->held_stack()->freshness);
        return SCRIPT_RESULT_WAIT;
    case SCRIPT_CMD_HELD_GET_COUNT:
        pop(); /* the operand is not used */
        push(player->held_stack()->count);
        return SCRIPT_RESULT_WAIT;
    case SCRIPT_CMD_HELD_PUT_AWAY: {
        bool holding = !GameState::s_instance->held_item.is_empty();

        if (holding) {
            player->hand_clear();
            GameState::s_instance->motion_set = MOTION_SET_ON_FOOT;
            player->action_ring_queue_command(ACTION_IDLE, 0, 0, -1, 0, EVENT_NONE);
            GameState::s_instance->toolbar_slot_selected_set(TOOLBAR_SLOT_NONE);
            player->toolbar_ctx.circle_sequences_set();
        }
        return SCRIPT_RESULT_WAIT;
    }
    case SCRIPT_CMD_PLAYER_ON_HORSEBACK:
        push(player->on_horseback());
        return SCRIPT_RESULT_WAIT;
    case SCRIPT_CMD_PLAYER_GET_GENDER:
        push(GameState::s_instance->stat_get(STAT_PLAYER_IS_GIRL) == 0 ? SCRIPT_GENDER_BOY
                                                                       : SCRIPT_GENDER_GIRL);
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_PLAYER_SET_NAME:
        GameState::s_instance->player_name_set((const char *)pop());
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_PLAYER_GET_NAME:
        push((int)GameState::s_instance->player_name);
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_PLAYER_SET_NICKNAME:
        GameState::s_instance->nickname_set((const char *)pop());
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_RANCH_SET_NAME:
        GameState::s_instance->ranch_name_set((char *)pop());
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_ISLAND_SET_NAME:
        GameState::s_instance->island_name_set((char *)pop());
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_CHILD_GET_MODEL:
        push(GameState::s_instance->stat_get(STAT_CHILD_IS_GIRL) == 0 ? NPC_CHILD_A : NPC_CHILD_B);
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_CHILD_SET_NAME:
        GameState::s_instance->child_name_set((const char *)pop());
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_MODEL_NAME:
        push((int)npc_name_format(pop()));
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_TOOLBAR_HIDE:
        player->toolbar_shown = 0;
        player->input_enabled = 0;
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_TOOLBAR_SHOW:
        player->toolbar_shown = 1;
        player->input_enable();
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_HELD_SHOW_ITEM: {
        int item = pop();
        ItemStack shown;

        /* The shown stack is never reset: its quality, size and freshness are uninitialized. */
        shown.item_id = item;
        shown.count = 1;
        bool holding = !GameState::s_instance->held_item.is_empty();
        if (holding) {
            player->held_item_stash(player->held_stack());
            player->hand_clear();
        }
        player->held_stack_store(shown, 0);
        player->held_item_object_create(0);
        GameState::s_instance->motion_set = MOTION_SET_HOLDING;
        player->held_eat_kind_update(1);
        player->set_facing_direction(0);
        player->set_motion(player->action_command_motion(ACTION_ITEM_RAISE));
        player->action_ring_queue_command(ACTION_IDLE, 0, 0, -1, 0, EVENT_NONE);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_HELD_RESTORE:
        if (player->held_item_stashed == 1) {
            player->held_stack_store(*player->stashed_held_item_take(), 0);
            player->held_item_object_create(0);
            GameState::s_instance->motion_set = MOTION_SET_HOLDING;
            player->action_ring_queue_command(ACTION_IDLE, 0, 0, -1, 0, EVENT_NONE);
        }
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_PLAYER_MOTION_LOADING:
        push(player->load_state != MOTION_LOAD_DONE);
        return SCRIPT_RESULT_WAIT;
    case SCRIPT_CMD_TOOL_USE_UP: {
        int count = pop();
        u8 slot = GameState::s_instance->toolbar_slot_selected();

        if (slot != TOOLBAR_SLOT_NONE) {
            ItemStack tool = *GameState::s_instance->toolbar_slot(slot);

            if (!tool.is_empty()) {
                tool.count -= count;
                if (tool.count == 0) {
                    tool.reset();
                }
                GameState::s_instance->toolbar_slot_store(&tool, slot);
                if (player->toolbar_ctx.slot_is_empty(slot)) {
                    GameState::s_instance->toolbar_slot_selected_set(TOOLBAR_SLOT_NONE);
                    GameState::s_instance->toolbar_slot_clear(slot);
                    player->toolbar_ctx.slot_teardown((signed char)slot);
                    bool holding = !GameState::s_instance->held_item.is_empty();
                    if (holding) {
                        player->hand_clear();
                        GameState::s_instance->motion_set = MOTION_SET_ON_FOOT;
                        player->action_ring_queue_command(ACTION_IDLE, 0, 0, -1, 0, EVENT_NONE);
                    }
                }
                player->toolbar_ctx.circle_sequences_set();
            }
        }
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_TOOLBAR_REFRESH: {
        int i;
        ItemStack stack;

        stack.reset();
        for (i = 0; i < TOOLBAR_SLOT_COUNT; i++) {
            stack = *GameState::s_instance->toolbar_slot((u8)i);
            if (stack.item_id == -1) {
                GameState::s_instance->toolbar_slot_clear(i & 0xff);
                player->toolbar_ctx.slot_teardown((signed char)i);
            } else {
                player->toolbar_ctx.slot_teardown((signed char)i);
                player->toolbar_ctx.slot_install(&stack, (signed char)i);
            }
        }
        player->toolbar_ctx.circle_sequences_set();
        player->pedometer_carried_update();
        player->godhand_reach_check_apply();
        player->h_goddess_earrings_regen_apply();
        player->kappa_earrings_regen_apply();
        player->witch_p_earrings_regen_apply();
        player->h_goddess_pendant_stamina_max_apply();
        player->kappa_pendant_fullness_max_apply();
        player->witch_princess_pendant_max_apply();
        player->turbo_shoes_speed_apply();
        player->friendship_pendant_points_scale_apply();
        player->time_ring_time_scale_apply();
        return SCRIPT_RESULT_WAIT;
    }
    case SCRIPT_CMD_PLAYER_EFFECT_SPAWN: {
        bool endless = pop() != 0;
        int height = pop();
        int effect = pop();
        EffectManager *mgr = EffectManager::instance();
        VecFx32 *player_pos;

        player_pos = player->pos();
        /* y is in whole units, not tenths like the other coordinates. */
        push((int)mgr->spawn(effect, player_pos->x, height << FX32_SHIFT, player->pos()->z,
                             EFFECT_CELL_Z, endless, 0, 0));
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_PLAYER_EFFECT_RELEASE: {
        ObjectNode *object = (ObjectNode *)pop();

        object->release = 1;
        return SCRIPT_RESULT_WAIT;
    }
    case SCRIPT_CMD_PLAYER_EFFECT_ALIVE: {
        Effect *effect = (Effect *)pop();

        push(EffectManager::instance()->is_alive(effect));
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_HELD_SET: {
        int count = pop();
        int freshness = pop();
        int size = pop();
        int quality = pop();
        int item = pop();
        ItemStack held;

        held.reset();
        held.item_id = item;
        held.count = count;
        held.quality = quality;
        held.size = size;
        held.freshness = freshness;
        player->held_stack_store(held, 0);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_HELD_EFFECT_SET_STACK: {
        int count = pop();
        int freshness = pop();
        int size = pop();
        int quality = pop();
        int item = pop();
        ItemStack stack;

        stack.reset();
        stack.item_id = item;
        stack.count = count;
        stack.quality = quality;
        stack.size = size;
        stack.freshness = freshness;
        player->held_item_object->stack = stack;
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_PLAYER_THROW_TO: {
        float z = pop() / 10.0f;
        float x = pop() / 10.0f;
        int slot = GameState::s_instance->toolbar_slot_selected();

        player->throw_point_set(FX_F32_TO_FX32(x), FX_F32_TO_FX32(z));
        player->action_ring_queue_command(ACTION_THROW, 0, 0, -1, 0, EVENT_NONE);
        player->action_ring_queue_command(ACTION_IDLE, 0, 0, -1, 0, EVENT_NONE);
        push(slot);
        return SCRIPT_RESULT_WAIT;
    }
    case SCRIPT_CMD_TOOLBAR_STORE_HELD: {
        int slot = pop();

        player->action_ring_queue_command(ACTION_TAKE_OUT, 0, 0, -1, 0, EVENT_NONE);
        GameState::s_instance->motion_set = MOTION_SET_HOLDING;
        player->action_ring_queue_command(ACTION_IDLE, 0, 0, -1, 0, EVENT_NONE);
        GameState::s_instance->toolbar_slot_selected_set(slot & 0xff);
        {
            GameState *game_state = GameState::s_instance;
            ItemStack *held = player->held_stack();

            game_state->toolbar_slot_store(held, (u8)slot);
        }
        ItemStack held = *player->held_stack();

        player->toolbar_ctx.slot_install(&held, (signed char)slot);
        player->toolbar_ctx.circle_sequences_set();
        return SCRIPT_RESULT_WAIT;
    }
    case SCRIPT_CMD_TOOLBAR_STORE_HELD_RAISE: {
        int slot = pop();

        player->action_ring_queue_command(ACTION_ITEM_RAISE, 0, 0, -1, 0, EVENT_NONE);
        player->action_ring_queue_command(ACTION_IDLE, 0, 0, -1, 0, EVENT_NONE);
        GameState::s_instance->toolbar_slot_selected_set(slot & 0xff);
        {
            GameState *game_state = GameState::s_instance;
            ItemStack *held = player->held_stack();

            game_state->toolbar_slot_store(held, (u8)slot);
        }
        ItemStack held = *player->held_stack();

        player->toolbar_ctx.slot_install(&held, (signed char)slot);
        player->toolbar_ctx.circle_sequences_set();
        player->toolbar_ctx.equipped_slot = (u8)slot;
        return SCRIPT_RESULT_WAIT;
    }
    case SCRIPT_CMD_PLAYER_ANIMAL_SERIAL:
        push(player->animal->record->serial);
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_PLAYER_HORSE_DISMOUNT_NOW:
        player->horse_dismount_now();
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_HELD_DOG_CLEAR:
        player->held_dog_clear();
        return SCRIPT_RESULT_WAIT;
    }
    return SCRIPT_RESULT_UNHANDLED;
}

/* FieldScene::cmd_fishing: the fishing commands
 * SCRIPT_CMD_FISH_ARM_BITE..SCRIPT_CMD_PLAYER_TOSS_IN_FRONT. The player's fishing_line holds the
 * fish on the line (its record index, length, quality, size and freshness, and the bite timer, bite
 * delay and give-up time). */
ScriptResult FieldScene::cmd_fishing(ScriptCommand command)
{
    VecFx32 ahead_probe;
    VecFx32 ahead_for_x;
    VecFx32 ahead_for_z;
    FishingLine caught;
    ItemStack rolled_fish;
    ItemStack rucksack_fish;
    ItemStack toolbar_fish;
    u8 found_page;
    u8 found_slot;
    bool found;

    switch (command) {
    case SCRIPT_CMD_FISH_ARM_BITE: {
        FishingLine *line;
        short give_up_wait;
        float time_scale;
        int delay;

        player->fishing_line.bite_timer = 0;
        line = &player->fishing_line;
        line->bite_delay = fish_bite_delay_base();
        give_up_wait = (short)rand_range(FISH_GIVE_UP_MIN, FISH_GIVE_UP_MAX);
        time_scale = 12.0f * GameState::s_instance->time_scale;
        delay = (int)(give_up_wait / time_scale);
        player->fishing_line.give_up = player->fishing_line.bite_delay + (short)delay;
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_FISH_SET_MOTION:
        player->set_motion(player->action_command_motion(ACTION_EQUIP));
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_FISH_WATER_AHEAD:
        VEC_Normalize(&player->facing, &ahead_probe);
        VEC_MultAdd(FISH_FLOAT_DISTANCE, &ahead_probe, player->pos(), &ahead_probe);
        if (map3d == 0)
            push(0);
        else
            push(map3d->is_fishing_water_at(&ahead_probe));
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_FISH_FLOAT_X:
        VEC_Normalize(&player->facing, &ahead_for_x);
        VEC_MultAdd(FISH_FLOAT_DISTANCE, &ahead_for_x, player->pos(), &ahead_for_x);
        push((int)(10.0f * (ahead_for_x.x / 4096.0f)));
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_FISH_FLOAT_Z:
        VEC_Normalize(&player->facing, &ahead_for_z);
        VEC_MultAdd(FISH_FLOAT_DISTANCE, &ahead_for_z, player->pos(), &ahead_for_z);
        push((int)(10.0f * (ahead_for_z.z / 4096.0f)));
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_FISH_ROD_BUTTON: {
        int hit = 0;
        int i;

        if (g_keys_pressed != 0) {
            /* The buttons of toolbar slots 0..3: X / Up, A / Right, B / Down, Y / Left. */
            static const u16 script_rod_button_table[TOOLBAR_SLOT_COUNT] = {
                PAD_BUTTON_X | PAD_KEY_UP,
                PAD_BUTTON_A | PAD_KEY_RIGHT,
                PAD_BUTTON_B | PAD_KEY_DOWN,
                PAD_BUTTON_Y | PAD_KEY_LEFT,
            };

            for (i = 0; i < TOOLBAR_SLOT_COUNT; i++) {
                if (g_keys_pressed & script_rod_button_table[i]) {
                    if (GameState::s_instance->toolbar_slot((u8)i)->item_id == ITEM_FISHING_ROD) {
                        sound_play(SEQ_TOUCH, SOUND_VOICE_SE);
                        hit = 1;
                    }
                }
            }
        } else if (g_touch_flags & TOUCH_PRESSED) {
            int slot = player->toolbar_ctx.slot_hit_test();
            if (slot >= 0) {
                if (GameState::s_instance->toolbar_slot(slot & 0xff)->item_id == ITEM_FISHING_ROD) {
                    sound_play(SEQ_TOUCH, SOUND_VOICE_SE);
                    hit = 1;
                }
            }
        }
        push(hit);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_FISH_ROLL_CATCH: {
        int reel_polls = pop();
        bool hooked = false;

        if (map3d == 0) {
            push(0);
            return SCRIPT_RESULT_WAIT;
        }
        if (rand_percent(fish_catch_weather_bias[weather_get(0)] + FISH_CATCH_CHANCE_BASE)) {
            MapId water = map3d->type;
            int season = game_date_season_get();
            int rarity = rand_range(1, 6);

            if (fish_catch_roll(water, season, reel_polls, rarity, &caught)) {
                hooked = true;
                player->fishing_line_set(&caught);
                rolled_fish.reset();
                rolled_fish.item_id =
                    (s16)FishDataBase::s_instance->species_item_id(caught.fish, caught.length);
                rolled_fish.count = 1;
                rolled_fish.quality = caught.quality;
                rolled_fish.size = caught.size;
                rolled_fish.freshness = caught.freshness;
                player->held_stack_store(rolled_fish, 0);
                if ((player->fishing_line.fish >= FISH_SPECIES_KING_FIRST &&
                     player->fishing_line.fish <= FISH_SPECIES_KING_LAST) ||
                    (rolled_fish.room_in(CONTAINER_RUCKSACK, 1) == 0 &&
                     rolled_fish.room_in(CONTAINER_TOOLBAR, 1) == 0))
                    player->toss_keeps_toolbar = 1;
            }
        }
        push(hooked);
        return SCRIPT_RESULT_WAIT;
    }
    case SCRIPT_CMD_FISH_BITE_DUE: {
        bool bites = false; /* true: a fish bites (the script opens the reel window) */
        Player *player_actor = player;
        FishingLine *line = &player_actor->fishing_line;
        s16 counter = line->bite_timer;

        line->bite_timer = counter + 1;
        if (player_actor->fishing_line.bite_delay <= counter) {
            if (rand_percent(FISH_BITE_CHANCE)) {
                bites = true;
            } else {
                FishingLine *missed_line;
                short give_up_wait;
                float time_scale;
                int delay;

                /* No bite: the whole delay starts over, so a fish bites only as each full
                 * bite_delay runs out, 30 % of the time. */
                player->fishing_line.bite_timer = 0;
                missed_line = &player->fishing_line;
                missed_line->bite_delay = fish_bite_delay_base();
                give_up_wait = (short)rand_range(FISH_GIVE_UP_MIN, FISH_GIVE_UP_MAX);
                time_scale = 12.0f * GameState::s_instance->time_scale;
                delay = (int)(give_up_wait / time_scale);
                player->fishing_line.give_up = player->fishing_line.bite_delay + (short)delay;
            }
        }
        push(bites);
        return SCRIPT_RESULT_WAIT;
    }
    case SCRIPT_CMD_FISH_GIVE_UP_DUE: {
        Player *player_actor = player;
        FishingLine *line = &player_actor->fishing_line;
        s16 counter = line->bite_timer;

        line->bite_timer = counter + 1;
        push(player_actor->fishing_line.give_up <= counter);
        return SCRIPT_RESULT_WAIT;
    }
    case SCRIPT_CMD_PLAYER_UP_ALL_NIGHT:
        push(player->is_up_all_night());
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_FISH_IS_KING: {
        int fish = player->fishing_line.fish;
        bool king = fish >= FISH_SPECIES_KING_FIRST && fish <= FISH_SPECIES_KING_LAST;

        push(king);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_FISH_IS_FISH:
        push(player->fishing_line.fish <= FISH_SPECIES_KING_FIRST - 1);
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_FISH_NEVER_CAUGHT: {
        int index = pop();

        push(GameState::s_instance->fish_catches_get(index) == 0);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_FISH_IS_NEW_RECORD: {
        unsigned int size = pop() & 0xff;
        int index = pop();

        push((unsigned int)GameState::s_instance->fish_best_size_get(index) < size);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_FISH_SET_BEST_SIZE: {
        unsigned int value = pop() & 0xff;
        int index = pop();

        GameState::s_instance->fish_best_size_set(index, value);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_RUCKSACK_HAS_FREE_SLOT:
        push(rucksack_has_free_slot());
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_FISH_CATCH_TO_RUCKSACK: {
        int stored;

        rucksack_fish.reset();
        rucksack_fish.item_id = (s16)FishDataBase::s_instance->species_item_id(
            player->fishing_line.fish, player->fishing_line.length);
        rucksack_fish.count = 1;
        rucksack_fish.quality = player->fishing_line.quality;
        rucksack_fish.size = player->fishing_line.size;
        rucksack_fish.freshness = player->fishing_line.freshness;
        stored = rucksack_fish.room_in(CONTAINER_RUCKSACK, 1) > 0;
        if (stored)
            player->held_stack_store(rucksack_fish, 0);
        push(stored);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_FISH_CATCH_TO_TOOLBAR: {
        int stored;

        toolbar_fish.reset();
        toolbar_fish.item_id = (s16)FishDataBase::s_instance->species_item_id(
            player->fishing_line.fish, player->fishing_line.length);
        toolbar_fish.count = 1;
        toolbar_fish.quality = player->fishing_line.quality;
        toolbar_fish.size = player->fishing_line.size;
        toolbar_fish.freshness = player->fishing_line.freshness;
        stored = toolbar_fish.room_in(CONTAINER_TOOLBAR, 1) > 0;
        if (stored) {
            int i;

            found = false;
            found_page = 0xff;
            found_slot = 0xff;
            for (i = 0; i < TOOLBAR_SLOT_COUNT; i++) {
                if (item_find_next(toolbar_fish.item_id, CONTAINER_TOOLBAR, &found_page,
                                   &found_slot, false)) {
                    /* BUG: compares slot i, not the slot the finder returned (found_slot), so a
                     * matching stack is missed unless it sits in slot i: the catch still joins
                     * that stack, but the toolbar selection moves to the first empty slot as if
                     * the catch were a new stack. */
                    ItemStack slot_copy = *GameState::s_instance->toolbar_slot((u8)i);
                    if (slot_copy.quality == toolbar_fish.quality &&
                        slot_copy.size == toolbar_fish.size &&
                        slot_copy.freshness == toolbar_fish.freshness) {
                        found = true;
                        break;
                    }
                }
            }
            if (!found) {
                s8 slot = player->toolbar_ctx.first_empty_slot();

                if (slot >= 0) {
                    GameState::s_instance->toolbar_slot_selected_set(slot & 0xff);
                    {
                        Player *player_actor = player;

                        player_actor->toolbar_ctx.slot_install(player_actor->held_stack(), slot);
                    }
                    player->toolbar_ctx.equipped_slot = slot;
                }
            }
            toolbar_fish.store_units(CONTAINER_TOOLBAR);
            player->toolbar_ctx.circle_sequences_set();
        }
        push(stored);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_FISH_GET_INDEX:
        push(player->fishing_line.fish);
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_FISH_GET_LENGTH:
        push(player->fishing_line.length);
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_FISH_BOOK_ADD:
        GameState::s_instance->fish_catches_add(player->fishing_line.fish, 1);
        fish_book_milestone_check(player->fishing_line.fish);
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_FISH_STAMINA_COST:
        player->action_stamina_cost(ACTION_FISHING_REEL_IN_CATCH);
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_PLAYER_NIGHT_STAMINA_DRAIN:
        player->night_stamina_drain_update();
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_PLAYER_FULLNESS_DRAIN:
        player->fullness_drain_update();
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_PLAYER_TOSS_IN_FRONT:
        player->toss_drop_in_front = 1;
        return SCRIPT_RESULT_CONTINUE;
    }
    return SCRIPT_RESULT_UNHANDLED;
}

/* FieldScene::cmd_camera, script commands SCRIPT_CMD_CAMERA_CREATE..SCRIPT_CMD_CAMERA_STOP_SHAKE.
 *
 * The scene's script camera (FieldScene::camera, a SceneCamera made by SCRIPT_CMD_CAMERA_CREATE):
 * its target, place, move and shake. Positions and the shake's amplitude are in tenths of a
 * unit. */
ScriptResult FieldScene::cmd_camera(ScriptCommand command)
{
    switch (command) {
    case SCRIPT_CMD_CAMERA_CREATE:
        camera = new (g_object_manager.pool[POOL_SCENE_CAMERA]) SceneCamera(NULL);
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_CAMERA_SET_TARGET:
        camera->set_target((FieldObject *)pop());
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_CAMERA_CLEAR_TARGET:
        camera->set_target(NULL);
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_CAMERA_PLACE: {
        /* BUG: an integer division, so the tenths digit is dropped (toward 0) before the float:
         * x -5 places the camera at 0, not -0.5. SCRIPT_CMD_CAMERA_MOVE_TO and
         * SCRIPT_CMD_CAMERA_SHAKE's amplitude lose it too. */
        float z = pop() / 10;
        float x = pop() / 10;
        camera->place(FX_F32_TO_FX32(x), FX_F32_TO_FX32(z));
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_CAMERA_MOVE_TO: {
        int percent = pop();
        float z = pop() / 10;
        float x = pop() / 10;
        camera->move_to(FX_F32_TO_FX32(x), FX_F32_TO_FX32(z), percent);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_CAMERA_MOVING:
        push(camera->moving == 1);
        return SCRIPT_RESULT_WAIT;
    case SCRIPT_CMD_CAMERA_SHAKE: {
        int frames = pop();
        int percent = pop();
        float amplitude = pop() / 10;
        camera->shake(FX_F32_TO_FX32(amplitude), percent, frames);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_CAMERA_SHAKING:
        push(camera->shaking == 1);
        return SCRIPT_RESULT_WAIT;
    case SCRIPT_CMD_CAMERA_STOP_SHAKE:
        camera->stop_shake();
        return SCRIPT_RESULT_CONTINUE;
    default:
        return SCRIPT_RESULT_UNHANDLED;
    }
}

/* FieldScene::cmd_night, script commands
 * SCRIPT_CMD_NIGHT_GROUND_WEATHER..SCRIPT_CMD_NPC_RELOAD. The night's script runs
 * SCRIPT_CMD_NIGHT_GROUND_WEATHER first: the day's weather works on the field, then the player
 * sleeps and the date moves on. SCRIPT_CMD_NIGHT_NEW_DAY follows: the daily refresh, the forage
 * and the crops' growth. */
ScriptResult FieldScene::cmd_night(ScriptCommand command)
{
    switch (command) {
    case SCRIPT_CMD_NIGHT_GROUND_WEATHER: {
        Map3d *map;

        GameState::s_instance->forage_tables_age_day();
        map = map3d;
        if (map != 0 && map->type != MAP_RANCH_AREA && map->type != MAP_RICE_FIELD_AREA &&
            map->type != MAP_GREENHOUSE_SMALL_ROOM && map->type != MAP_GREENHOUSE_XL_ROOM &&
            map->type != MAP_MINEA_ROOM && map->type != MAP_MINEB_ROOM &&
            map->type != MAP_MINEC_ROOM && map->type != MAP_MINED_ROOM &&
            map->type != MAP_MINEE_ROOM) {
            ground = new (g_object_manager.pool[POOL_GROUND]) Ground(this, MAP_NONE, 0);
        } else {
            ground->release_tables();
        }
        ground->daily_weather_pass();
        player->night_sleep_apply();
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_NIGHT_NEW_DAY: {
        if (game_day() == 0) {
            GameState::s_instance->ledger_days_clear();
            GameState::s_instance->ledger_history_shift();
            GameState::s_instance->ledger_season_clear();
        }
        game_stats_daily_refresh();
        InhabitantManager::s_instance->relationship_daily_update();
        GameState::s_instance->forage_tables_new_day();
        ground->debris_place_daily();
        ground->daily_growth_pass();
        g_object_manager.pool[POOL_GROUND]->release_all();
        ground = 0;
        BuildSchedule schedule;
        schedule.load();
        schedule.update_stats();
        schedule.free();
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_NPC_RELOAD_ALL:
        InhabitantManager::s_instance->reload_all_today();
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_NPC_RELOAD:
        InhabitantManager::s_instance->reload_one_today(inhabitant_of_model(pop()));
        return SCRIPT_RESULT_CONTINUE;
    }
    return SCRIPT_RESULT_UNHANDLED;
}

/* FieldScene::cmd_inhabitant_record, script commands
 * SCRIPT_CMD_INHABITANT_GET_FRIENDSHIP..SCRIPT_CMD_NPC_MESSAGE_BANK (the inhabitants' records and
 * their talk state). Most commands take an NpcId, a character or one of its models
 * (inhabitant_of_model). The setters, but SCRIPT_CMD_INHABITANT_SET_STATE, skip an inhabitant
 * who is not INHABITANT_PRESENT (force_record_write would lift that, but nothing sets it). */
ScriptResult FieldScene::cmd_inhabitant_record(ScriptCommand command)
{
    GameDate date;
    GameDate today;

    switch (command) {
    case SCRIPT_CMD_INHABITANT_GET_FRIENDSHIP:
        push(GameState::s_instance->inhabitant_friendship_get(inhabitant_of_model(pop())));
        return SCRIPT_RESULT_CONTINUE;

    case SCRIPT_CMD_INHABITANT_ADD_FRIENDSHIP: {
        int value = pop();
        NpcId id = inhabitant_of_model(pop());
        if (GameState::s_instance->inhabitant_state_get(id) != INHABITANT_PRESENT &&
            force_record_write == 0)
            return SCRIPT_RESULT_CONTINUE;
        GameState::s_instance->inhabitant_friendship_add(id, value);
        return SCRIPT_RESULT_CONTINUE;
    }

    case SCRIPT_CMD_INHABITANT_SET_FRIENDSHIP: {
        int friendship = pop();
        NpcId id = inhabitant_of_model(pop());
        if (GameState::s_instance->inhabitant_state_get(id) != INHABITANT_PRESENT &&
            force_record_write == 0)
            return SCRIPT_RESULT_CONTINUE;
        GameState::s_instance->inhabitant_friendship_set(id, friendship);
        return SCRIPT_RESULT_CONTINUE;
    }

    case SCRIPT_CMD_INHABITANT_COUNT_ARRIVED: {
        int count = 0;
        int i;
        for (i = 0; i < NPC_RECORD_COUNT; i++) {
            if (InhabitantManager::s_instance->is_used_id(i)) {
                if (GameState::s_instance->inhabitant_state_get(i) != INHABITANT_NOT_COME)
                    count++;
            }
        }
        push(count);
        return SCRIPT_RESULT_CONTINUE;
    }

    case SCRIPT_CMD_RESIDENTS_AND_FAMILY_COME:
        push(GameState::s_instance->residents_and_family_come());
        return SCRIPT_RESULT_CONTINUE;

    case SCRIPT_CMD_RESIDENTS_ALL_COME:
        push(GameState::s_instance->residents_all_come());
        return SCRIPT_RESULT_CONTINUE;

    case SCRIPT_CMD_VISITORS_ALL_COME:
        push(GameState::s_instance->visitors_all_come());
        return SCRIPT_RESULT_CONTINUE;

    case SCRIPT_CMD_INHABITANT_GET_NEGLECT:
        push(GameState::s_instance->inhabitant_neglect_get(inhabitant_of_model(pop())));
        return SCRIPT_RESULT_CONTINUE;

    case SCRIPT_CMD_INHABITANT_GET_DAYS_SINCE_CONTACT:
        push(GameState::s_instance->inhabitant_days_since_contact_get(inhabitant_of_model(pop())));
        return SCRIPT_RESULT_CONTINUE;

    case SCRIPT_CMD_INHABITANT_MET:
        push(GameState::s_instance->inhabitant_met(inhabitant_of_model(pop())));
        return SCRIPT_RESULT_CONTINUE;

    case SCRIPT_CMD_INHABITANT_SET_MET: {
        NpcId id = inhabitant_of_model(pop());
        if (GameState::s_instance->inhabitant_state_get(id) != INHABITANT_PRESENT &&
            force_record_write == 0)
            return SCRIPT_RESULT_CONTINUE;
        GameState::s_instance->inhabitant_met_set(id, 1);
        return SCRIPT_RESULT_CONTINUE;
    }

    case SCRIPT_CMD_INHABITANT_GET_DAYS_ON_ISLAND:
        push(GameState::s_instance->inhabitant_days_on_island_get(inhabitant_of_model(pop())));
        return SCRIPT_RESULT_CONTINUE;

    case SCRIPT_CMD_INHABITANT_SET_TALKED: {
        /* Record a talk with the inhabitant, as Inhabitant::record_talk does after a talk: it
         * counts as today's talk and as talked to here (event scripts; a remodel's first-visit
         * scene counts as that day's talk). */
        int id = inhabitant_of_model(pop());
        GameState *game_state = GameState::s_instance;
        if (game_state->inhabitant_state_get(id) != INHABITANT_PRESENT && force_record_write == 0)
            return SCRIPT_RESULT_CONTINUE;
        game_state->inhabitant_talked_today_set(id, 1);
        game_state->inhabitant_talked_here_set(id, 1);
        game_state->inhabitant_days_since_contact_set(id, 0);
        game_state->inhabitant_met_set(id, 1);
        return SCRIPT_RESULT_CONTINUE;
    }

    case SCRIPT_CMD_INHABITANT_TALKED_TODAY:
        push(GameState::s_instance->inhabitant_talked_today(inhabitant_of_model(pop())));
        return SCRIPT_RESULT_CONTINUE;

    case SCRIPT_CMD_INHABITANT_TALKED_HERE:
        push(GameState::s_instance->inhabitant_talked_here(inhabitant_of_model(pop())));
        return SCRIPT_RESULT_CONTINUE;

    case SCRIPT_CMD_INHABITANT_GIFT_TODAY:
        push(GameState::s_instance->inhabitant_gift_today(inhabitant_of_model(pop())));
        return SCRIPT_RESULT_CONTINUE;

    case SCRIPT_CMD_INHABITANT_SET_GIFT_TODAY: {
        NpcId id = inhabitant_of_model(pop());
        if (GameState::s_instance->inhabitant_state_get(id) != INHABITANT_PRESENT &&
            force_record_write == 0)
            return SCRIPT_RESULT_CONTINUE;
        GameState::s_instance->inhabitant_gift_today_set(id, 1);
        return SCRIPT_RESULT_CONTINUE;
    }

    case SCRIPT_CMD_INHABITANT_CLEAR_GIFT_TODAY: {
        NpcId id = inhabitant_of_model(pop());
        if (GameState::s_instance->inhabitant_state_get(id) != INHABITANT_PRESENT &&
            force_record_write == 0)
            return SCRIPT_RESULT_CONTINUE;
        GameState::s_instance->inhabitant_gift_today_set(id, 0);
        return SCRIPT_RESULT_CONTINUE;
    }

    case SCRIPT_CMD_INHABITANT_GET_STATE:
        push(GameState::s_instance->inhabitant_state_get(inhabitant_of_model(pop())));
        return SCRIPT_RESULT_CONTINUE;

    case SCRIPT_CMD_INHABITANT_SET_STATE: {
        int state = pop();
        GameState::s_instance->inhabitant_state_set(inhabitant_of_model(pop()), state);
        return SCRIPT_RESULT_CONTINUE;
    }

    case SCRIPT_CMD_INHABITANT_ENGAGEMENT_STATE:
        push(GameState::s_instance->engagement_state(inhabitant_of_model(pop())));
        return SCRIPT_RESULT_CONTINUE;

    case SCRIPT_CMD_INHABITANT_MARRIAGE_STATE:
        push(GameState::s_instance->marriage_state(inhabitant_of_model(pop())));
        return SCRIPT_RESULT_CONTINUE;

    case SCRIPT_CMD_NPC_IS_LIVE:
        push(live_inhabitant(pop()) != 0);
        return SCRIPT_RESULT_CONTINUE;

    case SCRIPT_CMD_NPC_SCHEDULED_MAP:
        push(InhabitantManager::s_instance->scheduled_map_get(inhabitant_of_model(pop())));
        return SCRIPT_RESULT_CONTINUE;

    case SCRIPT_CMD_NPC_BEGIN_TALKING:
        live_inhabitant(pop())->begin_talking();
        return SCRIPT_RESULT_CONTINUE;

    case SCRIPT_CMD_NPC_RECORD_TALK:
        live_inhabitant(pop())->record_talk();
        return SCRIPT_RESULT_CONTINUE;

    case SCRIPT_CMD_NPC_BEGIN_GIFT_TALK:
        live_inhabitant(pop())->begin_gift_talk();
        return SCRIPT_RESULT_CONTINUE;

    case SCRIPT_CMD_NPC_MARK_GIFT: {
        int gift = pop() != 0;
        live_inhabitant(pop())->mark_gift(gift);
        return SCRIPT_RESULT_CONTINUE;
    }

    case SCRIPT_CMD_PREGNANCY_DAYS:
        push(GameState::s_instance->stat_get(STAT_DAYS_EXPECTING));
        return SCRIPT_RESULT_CONTINUE;

    case SCRIPT_CMD_CHILD_GROWTH_DAYS:
        push(GameState::s_instance->child_nights_get());
        return SCRIPT_RESULT_CONTINUE;

    case SCRIPT_CMD_INHABITANT_BIRTHDAY_TODAY: {
        NpcId id = inhabitant_of_model(pop());
        game_date_get(&today);
        date = today;
        if (id == NPC_NONE)
            push(0);
        else if (id == NPC_PLAYER)
            push(is_player_birthday(&date));
        else {
            int season = birthday_season_get(id);
            int day = birthday_day_get(id);
            push(date.season == season && date.day == day);
        }
        return SCRIPT_RESULT_CONTINUE;
    }

    case SCRIPT_CMD_PLAYER_HOLDS_BLUE_FEATHER:
        inhabitant_of_model(pop()); /* the operand is not used */
        push(player->held_stack()->item_id == ITEM_BLUE_FEATHER);
        return SCRIPT_RESULT_CONTINUE;

    case SCRIPT_CMD_NPC_MESSAGE_BANK: {
        int npc = pop();
        int bank = -1;
        switch (npc) {
        case NPC_MARK:
        case NPC_PLAYER_M:
        case NPC_PLAYER_M_RUN:
        case NPC_PLAYER_M_TOOL:
        case NPC_PLAYER_M_RAISE:
            bank = MSG_BANK_MARK;
            break;
        case NPC_CHELSEA:
        case NPC_PLAYER_W:
        case NPC_PLAYER_W_RUN:
        case NPC_PLAYER_W_TOOL:
        case NPC_PLAYER_W_RAISE:
        case NPC_PLAYER_W_DANCE:
            bank = MSG_BANK_CHELSEA;
            break;
        case NPC_VAUGHN:
        case NPC_FALSE_VAUGHN:
            bank = MSG_BANK_VAUGHN;
            break;
        case NPC_ELLIOT:
        case NPC_FALSE_ELLIOT:
            bank = MSG_BANK_ELLIOT;
            break;
        case NPC_DENNY:
        case NPC_FALSE_DENNY:
            bank = MSG_BANK_DENNY;
            break;
        case NPC_SHEA:
        case NPC_FALSE_SHEA:
            bank = MSG_BANK_SHEA;
            break;
        case NPC_PIERRE:
        case NPC_FALSE_PIERRE:
        case NPC_FALSE_PIERRE2:
            bank = MSG_BANK_PIERRE;
            break;
        case NPC_JULIA:
        case NPC_FALSE_JULIA:
        case NPC_FALSE_JULIA2:
            bank = MSG_BANK_JULIA;
            break;
        case NPC_NATALIE:
        case NPC_FALSE_NATALIE:
        case NPC_FALSE_NATALIE2:
            bank = MSG_BANK_NATALIE;
            break;
        case NPC_LANNA:
        case NPC_FALSE_LANNA:
        case NPC_FALSE_LANNA2:
            bank = MSG_BANK_LANNA;
            break;
        case NPC_SABRINA:
        case NPC_FALSE_SABRINA:
        case NPC_FALSE_SABRINA2:
            bank = MSG_BANK_SABRINA;
            break;
        case NPC_WITCH_PRINCESS:
        case NPC_FALSE_WITCH_PRINCESS:
            bank = MSG_BANK_WITCH_PRINCESS;
            break;
        case NPC_CHILD_A:
            bank = MSG_BANK_CHILD_A;
            break;
        case NPC_CHILD_B:
            bank = MSG_BANK_CHILD_B;
            break;
        case NPC_KAREN:
            bank = MSG_BANK_KAREN;
            break;
        case NPC_POPURI:
            bank = MSG_BANK_POPURI;
            break;
        case NPC_DR_TRENT:
            bank = MSG_BANK_DR_TRENT;
            break;
        case NPC_CLIFF:
            bank = MSG_BANK_CLIFF;
            break;
        case NPC_CHEN:
            bank = MSG_BANK_CHEN;
            break;
        case NPC_CHARLIE:
            bank = MSG_BANK_CHARLIE;
            break;
        case NPC_FELICIA:
            bank = MSG_BANK_FELICIA;
            break;
        case NPC_TARO:
            bank = MSG_BANK_TARO;
            break;
        case NPC_GANNON:
            bank = MSG_BANK_GANNON;
            break;
        case NPC_ELIZA:
            bank = MSG_BANK_ELIZA;
            break;
        case NPC_NATHAN:
            bank = MSG_BANK_NATHAN;
            break;
        case NPC_ALISA:
            bank = MSG_BANK_ALISA;
            break;
        case NPC_MIRABELLE:
            bank = MSG_BANK_MIRABELLE;
            break;
        case NPC_REGIS:
            bank = MSG_BANK_REGIS;
            break;
        case NPC_WADA:
            bank = MSG_BANK_WADA;
            break;
        case NPC_HARVEST_GODDESS:
            bank = MSG_BANK_HARVEST_GODDESS;
            break;
        case NPC_NOE:
            bank = MSG_BANK_NOE;
            break;
        case NPC_NEIL:
            bank = MSG_BANK_NEIL;
            break;
        case NPC_EARL:
            bank = MSG_BANK_EARL;
            break;
        case NPC_ROCK:
            bank = MSG_BANK_ROCK;
            break;
        case NPC_BEN:
            bank = MSG_BANK_BEN;
            break;
        case NPC_KALEN:
            bank = MSG_BANK_KALEN;
            break;
        case NPC_MANFRED:
            bank = MSG_BANK_MANFRED;
            break;
        case NPC_KIPP:
            bank = MSG_BANK_KIPP;
            break;
        case NPC_BUCK:
            bank = MSG_BANK_BUCK;
            break;
        case NPC_WAYNE:
            bank = MSG_BANK_WAYNE;
            break;
        case NPC_ELISON:
            bank = MSG_BANK_ELISON;
            break;
        case NPC_FRED:
            bank = MSG_BANK_FRED;
            break;
        case NPC_KEVIN:
            bank = MSG_BANK_KEVIN;
            break;
        case NPC_GRAHAM:
            bank = MSG_BANK_GRAHAM;
            break;
        case NPC_MEGAN:
            bank = MSG_BANK_MEGAN;
            break;
        case NPC_TINA:
            bank = MSG_BANK_TINA;
            break;
        case NPC_RAQUEL:
            bank = MSG_BANK_RAQUEL;
            break;
        case NPC_SACHI:
            bank = MSG_BANK_SACHI;
            break;
        case NPC_AMY:
            bank = MSG_BANK_AMY;
            break;
        case NPC_TESS:
            bank = MSG_BANK_TESS;
            break;
        case NPC_REBECCA:
            bank = MSG_BANK_REBECCA;
            break;
        case NPC_KALEB:
            bank = MSG_BANK_KALEB;
            break;
        case NPC_SHANE:
            bank = MSG_BANK_SHANE;
            break;
        case NPC_TYLER:
            bank = MSG_BANK_TYLER;
            break;
        case NPC_YOSHI:
            bank = MSG_BANK_YOSHI;
            break;
        case NPC_IKU:
            bank = MSG_BANK_IKU;
            break;
        case NPC_KENT:
            bank = MSG_BANK_KENT;
            break;
        case NPC_HARVEY:
            bank = MSG_BANK_HARVEY;
            break;
        case NPC_BRENT:
            bank = MSG_BANK_BRENT;
            break;
        case NPC_GAIL:
            bank = MSG_BANK_GAIL;
            break;
        case NPC_NIMA:
            bank = MSG_BANK_NIMA;
            break;
        case NPC_JOSHUA:
            bank = MSG_BANK_JOSHUA;
            break;
        case NPC_DOMINIC:
            bank = MSG_BANK_DOMINIC;
            break;
        case NPC_ROB:
            bank = MSG_BANK_ROB;
            break;
        case NPC_JAMES:
            bank = MSG_BANK_JAMES;
            break;
        case NPC_MARISA:
            bank = MSG_BANK_MARISA;
            break;
        case NPC_VANESSA:
            bank = MSG_BANK_VANESSA;
            break;
        case NPC_ROBIN:
            bank = MSG_BANK_ROBIN;
            break;
        case NPC_HAZEL:
            bank = MSG_BANK_HAZEL;
            break;
        case NPC_TONYA:
            bank = MSG_BANK_TONYA;
            break;
        case NPC_TERESA:
            bank = MSG_BANK_TERESA;
            break;
        case NPC_AIYLEE:
            bank = MSG_BANK_AIYLEE;
            break;
        case NPC_LUKE:
            bank = MSG_BANK_LUKE;
            break;
        case NPC_TAKA:
            bank = MSG_BANK_TAKA;
            break;
        case NPC_LLOYD:
            bank = MSG_BANK_LLOYD;
            break;
        case NPC_DANIEL:
            bank = MSG_BANK_DANIEL;
            break;
        case NPC_LOGAN:
            bank = MSG_BANK_LOGAN;
            break;
        case NPC_JAKE:
            bank = MSG_BANK_JAKE;
            break;
        case NPC_HIRO:
            bank = MSG_BANK_HIRO;
            break;
        case NPC_SEAN:
            bank = MSG_BANK_SEAN;
            break;
        case NPC_LANCE:
            bank = MSG_BANK_LANCE;
            break;
        case NPC_GERALD:
            bank = MSG_BANK_GERALD;
            break;
        case NPC_JON:
            bank = MSG_BANK_JON;
            break;
        case NPC_KNOX:
            bank = MSG_BANK_KNOX;
            break;
        case NPC_PHILIP:
            bank = MSG_BANK_PHILIP;
            break;
        case NPC_BLAIR:
            bank = MSG_BANK_BLAIR;
            break;
        case NPC_MADELYNN:
            bank = MSG_BANK_MADELYNN;
            break;
        case NPC_NICOLE:
            bank = MSG_BANK_NICOLE;
            break;
        case NPC_MOIRA:
            bank = MSG_BANK_MOIRA;
            break;
        case NPC_ANABELLE:
            bank = MSG_BANK_ANABELLE;
            break;
        case NPC_WINONA:
            bank = MSG_BANK_WINONA;
            break;
        case NPC_THELMA:
            bank = MSG_BANK_THELMA;
            break;
        case NPC_BEA:
            bank = MSG_BANK_BEA;
            break;
        case NPC_EMMA:
            bank = MSG_BANK_EMMA;
            break;
        case NPC_KELLY:
            bank = MSG_BANK_KELLY;
            break;
        case NPC_ROSS:
            bank = MSG_BANK_ROSS;
            break;
        case NPC_JEAN:
            bank = MSG_BANK_JEAN;
            break;
        case NPC_RITA:
            bank = MSG_BANK_RITA;
            break;
        case NPC_DARIA:
            bank = MSG_BANK_DARIA;
            break;
        case NPC_BROOK:
            bank = MSG_BANK_BROOK;
            break;
        default:
            break;
        }
        push(bank);
        return SCRIPT_RESULT_CONTINUE;
    }

    default:
        return SCRIPT_RESULT_UNHANDLED;
    }
}

/* FieldScene::cmd_money_shipping, script commands
 * SCRIPT_CMD_MONEY_GET..SCRIPT_CMD_SHIPPING_BEST_SET (money and the shipping records).
 * SCRIPT_CMD_MONEY_ADD, SCRIPT_CMD_MONEY_ADD_LEDGER and SCRIPT_CMD_MONEY_SET stop at
 * GAME_COUNTER_MAX. */
#pragma push
/* The game state pointer is read again after the call to labs. */
#pragma opt_obeyfunceffects off
ScriptResult FieldScene::cmd_money_shipping(ScriptCommand command)
{
    int result;
    u8 grades[ITEM_GRADE_COUNT];

    switch (command) {
    case SCRIPT_CMD_MONEY_GET:
        push(GameState::s_instance->money);
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_MONEY_ADD_LEDGER: {
        int delta = pop();
        int money = GameState::s_instance->money;
        if (delta > 0)
            GameState::s_instance->ledger_day_add(delta, 0);
        else
            GameState::s_instance->ledger_day_add(0, labs(delta));
        /* BUG: the clamp compares unsigned, so a delta below -money makes the money
         * GAME_COUNTER_MAX (1,000,000,000) instead of 0. */
        GameState::s_instance->money =
            (u32)(money + delta) > GAME_COUNTER_MAX ? GAME_COUNTER_MAX : (u32)(money + delta);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_MONEY_ADD: {
        int delta = pop();
        u32 total = GameState::s_instance->money + delta;
        /* BUG: as in SCRIPT_CMD_MONEY_ADD_LEDGER, a negative total compares unsigned and becomes
         * GAME_COUNTER_MAX. */
        if (total > GAME_COUNTER_MAX)
            total = GAME_COUNTER_MAX;
        GameState::s_instance->money = total;
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_MONEY_SET: {
        u32 amount = pop();
        s32 *money = &GameState::s_instance->money;
        if (amount > GAME_COUNTER_MAX)
            amount = GAME_COUNTER_MAX;
        *money = amount;
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_SHIPPING_ADD_INCOME: {
        u32 income = pop();
        GameState::s_instance->pending_income = income + GameState::s_instance->pending_income;
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_SHIPPING_ADD_ITEM: {
        int count = pop();
        int item = pop();
        GameState::s_instance->shipping_add(item, count);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_SHIPPING_BEST_BELOW: {
        /* whether the three stored grades add up to less than the requested ones */
        int freshness = pop() & 0xff;
        int size = pop() & 0xff;
        int quality = pop() & 0xff;
        int item = pop();
        result = 0;
        {
            u8 *best = GameState::s_instance->shipping_best_get(item);
            if (best[ITEM_GRADE_QUALITY] + best[ITEM_GRADE_SIZE] + best[ITEM_GRADE_FRESHNESS] <
                quality + size + freshness)
                result = 1;
        }
        push(result);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_SHIPPING_BEST_SET: {
        int freshness = pop();
        int size = pop();
        int quality = pop();
        int item = pop();
        grades[ITEM_GRADE_QUALITY] = quality;
        grades[ITEM_GRADE_SIZE] = size;
        grades[ITEM_GRADE_FRESHNESS] = freshness;
        GameState::s_instance->shipping_best_set(item, grades);
        return SCRIPT_RESULT_CONTINUE;
    }
    default:
        return SCRIPT_RESULT_UNHANDLED;
    }
}
#pragma pop

/* The scripts' animal actors, by slot. */
static inline ScriptActorPool &script_actors()
{
    return AnimalManager::s_instance->script_actors;
}

/* How many animal actors a script is moving. */
inline int occupied_slots(const FixedList<ActorSlot, SCRIPT_ACTORS> &slots)
{
    return count_if(slots.begin(), slots.end(), SlotPresent());
}

/* FieldScene::cmd_animals: commands
 * SCRIPT_CMD_ACTOR_CREATE..SCRIPT_CMD_ANIMAL_MINIGAME_CLEAR, the script's animal actors (by
 * actor slot) and the game state's animal records (by index).
 * Positions are in tenths of a unit. */
ScriptResult FieldScene::cmd_animals(ScriptCommand command)
{
    switch (command) {
    case SCRIPT_CMD_ACTOR_CREATE: {
        int facing = pop();
        /* BUG: `pop() / 10` divides as an int, so the tenths digit is dropped (toward 0): x 225
         * puts the actor at 22.0, not 22.5. SCRIPT_CMD_ACTOR_CREATE_STILL,
         * SCRIPT_CMD_ACTOR_SET_POSITION and SCRIPT_CMD_ACTOR_WALK_* do the same;
         * SCRIPT_CMD_ACTOR_GET_X and SCRIPT_CMD_ACTOR_GET_Z push true tenths. */
        f32 z = pop() / 10;
        f32 x = pop() / 10;
        int type = pop();
        int slot = script_actors().create_idle_actor(type, FX_F32_TO_FX32(x), FX_F32_TO_FX32(z));
        script_actors().set_facing(slot, facing);
        push(slot);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_ACTOR_RELEASE: {
        int slot = pop();
        script_actors().release(slot);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_ACTOR_CREATE_STILL: {
        int facing = pop();
        f32 z = pop() / 10;
        f32 x = pop() / 10;
        int type = pop();
        int slot = script_actors().create_actor(type, FX_F32_TO_FX32(x), FX_F32_TO_FX32(z));
        script_actors().set_facing(slot, facing);
        push(slot);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_ACTOR_GET_X: {
        int slot = pop();
        push((int)(10.0f * (script_actors().position_x(slot) / 4096.0f)));
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_ACTOR_GET_Z: {
        int slot = pop();
        push((int)(10.0f * (script_actors().position_z(slot) / 4096.0f)));
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_ACTOR_SET_FACING: {
        int facing = pop();
        int slot = pop();
        script_actors().set_facing(slot, facing);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_ACTOR_FACE: {
        int slot = pop();
        NpcId npc = inhabitant_of_model(pop());
        FieldObject *target;
        if (npc == NPC_PLAYER)
            target = player;
        else
            target = static_cast<FieldObject *>(InhabitantManager::s_instance->live_find(npc));
        script_actors().face_point(slot, target);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_ACTOR_SET_TYPE: {
        int type = pop();
        int slot = pop();
        script_actors().set_type(slot, type);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_ACTOR_SET_POSITION: {
        f32 z = pop() / 10;
        f32 x = pop() / 10;
        int slot = pop();
        script_actors().set_position(slot, FX_F32_TO_FX32(x), FX_F32_TO_FX32(z));
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_ACTOR_NOP_PUSH_0:
        pop(); /* the operand is not used */
        push(0);
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_ACTOR_SET_POSE: {
        int pose = pop();
        int slot = pop();
        AnimalPoseId poses[] = {
            ANIMAL_POSE_STAND,  ANIMAL_POSE_LIE_DOWN, ANIMAL_POSE_LYING,
            ANIMAL_POSE_GET_UP, ANIMAL_POSE_WALK,     ANIMAL_POSE_RUN,
            ANIMAL_POSE_EAT,    ANIMAL_POSE_SLEEP,    ANIMAL_POSE_ATTACK,
        };
        script_actors().set_pose(slot, poses[pose]);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_ACTOR_WALK_X: {
        int speed = pop();
        f32 x = pop() / 10;
        int slot = pop();
        f32 step;
        if (speed == SCRIPT_ACTOR_SPEED_NORMAL)
            step = 0.15f;
        else if (speed == SCRIPT_ACTOR_SPEED_FAST)
            step = 0.5f;
        else
            step = 0.1f;
        script_actors().set_target_x(slot, FX_F32_TO_FX32(x), FX_F32_TO_FX32(step));
        return SCRIPT_RESULT_WAIT;
    }
    case SCRIPT_CMD_ACTOR_WALK_Z: {
        int speed = pop();
        f32 z = pop() / 10;
        int slot = pop();
        f32 step;
        if (speed == SCRIPT_ACTOR_SPEED_NORMAL)
            step = 0.15f;
        else if (speed == SCRIPT_ACTOR_SPEED_FAST)
            step = 0.5f;
        else
            step = 0.1f;
        script_actors().set_target_z(slot, FX_F32_TO_FX32(z), FX_F32_TO_FX32(step));
        return SCRIPT_RESULT_WAIT;
    }
    case SCRIPT_CMD_ACTOR_STEP_PENDING: {
        int slot = pop();
        push(script_actors().step_pending(slot));
        return SCRIPT_RESULT_WAIT;
    }
    case SCRIPT_CMD_ACTOR_DESPAWN: {
        int slot = pop();
        script_actors().despawn(slot);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_ACTOR_ICON_SHOW: {
        int endless = pop();
        int icon = pop();
        int slot = pop();
        script_actors().icon_show(slot, icon, endless != 0);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_ACTOR_ICON_CLEAR: {
        int slot = pop();
        script_actors().icon_clear(slot);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_ACTOR_ICON_SHOWING: {
        int slot = pop();
        push(script_actors().effect_alive(slot));
        return SCRIPT_RESULT_WAIT;
    }
    case SCRIPT_CMD_ACTOR_PUSH_0:
        push(0);
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_ACTOR_GET_SERIAL: {
        int slot = pop();
        push(script_actors().record_serial_get(slot));
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_NPC_ANIMAL_GIFT_REACTION: {
        int item = pop();
        NpcId inhabitant = inhabitant_of_model(pop());
        AnimalType animal;
        switch (item) {
        case ITEM_DOG:
            animal = ANIMAL_DOG;
            break;
        case ITEM_CHICK:
            animal = ANIMAL_CHICK;
            break;
        case ITEM_CHICKEN:
            /* animal stays unset for any other item; the scripts call this only while the player
             * holds ITEM_DOG. */
            animal = ANIMAL_CHICKEN;
            break;
        }
        push(animal_reaction_get(inhabitant, animal));
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_ANIMAL_SEND_TO_FESTIVAL: {
        AnimalRecord *record = &GameState::s_instance->animals[pop()];
        record->set_mark(ANIMAL_MARK_AT_FESTIVAL);
        switch (record->type) {
        case ANIMAL_CHICK:
        case ANIMAL_CHICKEN:
            record->set_map_id(MAP_COOP_SMALL_ROOM);
            break;
        case ANIMAL_CALF:
        case ANIMAL_COW:
        case ANIMAL_COW_PREGNANT:
        case ANIMAL_LAMB:
        case ANIMAL_SHEEP:
        case ANIMAL_SHEEP_NAKED:
        case ANIMAL_SHEEP_PREGNANT:
            record->set_map_id(MAP_BARN_SMALL_ROOM);
            break;
        case ANIMAL_DOG:
        case ANIMAL_HORSE:
            record->set_map_id(MAP_STABLE_ROOM);
            break;
        }
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_ANIMAL_FIND_AT_FESTIVAL: {
        int found = -1;
        unsigned int i;
        for (i = 0; i < ANIMAL_RECORD_COUNT; i++) {
            if (!GameState::s_instance->animals[i].is_free() &&
                GameState::s_instance->animals[i].marks[ANIMAL_MARK_AT_FESTIVAL] != 0) {
                found = i;
                break;
            }
        }
        push(found);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_ANIMAL_CLEAR_FESTIVAL: {
        unsigned int i;
        for (i = 0; i < ANIMAL_RECORD_COUNT; i++) {
            if (!GameState::s_instance->animals[i].is_free()) {
                AnimalRecord *record = &GameState::s_instance->animals[i];
                if (record->marks[ANIMAL_MARK_AT_FESTIVAL] != 0)
                    record->clear_mark(ANIMAL_MARK_AT_FESTIVAL);
            }
        }
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_ANIMAL_ADD: {
        int friendship = pop();
        int type = pop();
        int name = pop();
        push(GameState::s_instance->animal_add(name, type, friendship));
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_ANIMAL_FREE:
        GameState::s_instance->animals[pop()].release();
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_ANIMAL_GET_NAME: {
        AnimalRecord *record = &GameState::s_instance->animals[pop()];
        push((int)record->name);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_ANIMAL_RAISE_AWARD:
        GameState::s_instance->animals[pop()].raise_award_level();
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_ANIMAL_AWARDS_RECORD:
        (RecordsObject::s_instance)->animal_awards_add(1);
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_ANIMAL_GET_AWARD:
        push(GameState::s_instance->animals[pop()].award_level);
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_ANIMAL_GET_CLASS_TITLE:
        push(GameState::s_instance->animals[pop()].class_title_get());
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_ANIMAL_GET_TYPE: {
        int type = GameState::s_instance->animals[pop()].type;
        push(type);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_ANIMAL_FIND_DOG: {
        int index = GameState::s_instance->animal_serial_by_type(ANIMAL_DOG);
        push(index != -1 ? index : -1); /* the index itself, -1 without one */
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_ANIMAL_FIND_HORSE: {
        int index = GameState::s_instance->animal_serial_by_type(ANIMAL_HORSE);
        push(index != -1 ? index : -1); /* the index itself, -1 without one */
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_ANIMAL_PRODUCT_QUALITY:
        push(GameState::s_instance->animals[pop()].product_quality());
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_ANIMAL_PRODUCT_SIZE:
        push(GameState::s_instance->animals[pop()].product_size());
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_ANIMAL_PRODUCT_FRESHNESS:
        push(GameState::s_instance->animals[pop()].product_freshness());
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_ANIMAL_ADD_FRIENDSHIP: {
        /* friendship points (add_friendship's delta); a gain under 10 counts as a petting in the
         * records */
        int friendship_delta = pop();
        GameState::s_instance->animals[pop()].add_friendship(friendship_delta);
        if (friendship_delta > 0 && friendship_delta < 10)
            (RecordsObject::s_instance)->animal_petting_add(1);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_ANIMAL_GET_FRIENDSHIP:
        push(GameState::s_instance->animals[pop()].friendship_x10 / 10);
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_ANIMAL_ADD_STRESS: {
        int stress = pop();
        GameState::s_instance->animals[pop()].add_stress(stress);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_ANIMAL_GET_STRESS: {
        AnimalRecord *record = &GameState::s_instance->animals[pop()];
        push(record->type == ANIMAL_DOG ? 0 : record->stress);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_ANIMAL_SET_CONDITION: {
        int condition = pop();
        GameState::s_instance->animals[pop()].set_condition(condition);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_ANIMAL_RESET_STATUS:
        GameState::s_instance->animals[pop()].reset_status();
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_ANIMAL_GET_CONDITION: {
        int condition = GameState::s_instance->animals[pop()].condition;
        push(condition);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_ANIMAL_IS_SICK:
        push(GameState::s_instance->animals[pop()].is_sick());
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_ANIMAL_SET_MARK: {
        int mark = pop();
        GameState::s_instance->animals[pop()].set_mark(mark);
        if (mark == ANIMAL_MARK_BRUSHED)
            (RecordsObject::s_instance)->worker_of_the_week_add(1);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_ANIMAL_CLEAR_MARK: {
        int mark = pop();
        GameState::s_instance->animals[pop()].clear_mark(mark);
        if (mark == ANIMAL_MARK_PRODUCT_READY)
            (RecordsObject::s_instance)->worker_of_the_week_add(1);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_ANIMAL_GET_MARK: {
        int mark = pop();
        push(GameState::s_instance->animals[pop()].marks[mark]);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_ANIMAL_COUNTER_INCREMENT: {
        int counter = pop();
        GameState::s_instance->animals[pop()].increment_counter(counter);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_ANIMAL_GET_COUNTER: {
        int counter = pop();
        push(GameState::s_instance->animals[pop()].counters[counter]);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_ANIMAL_SET_COUNTER: {
        int value = pop();
        int counter = pop();
        GameState::s_instance->animals[pop()].set_counter(counter, value);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_ANIMAL_SET_MAP: {
        int map = pop();
        int index = pop();
        GameState::s_instance->animals[index].set_map_id(map);
        GameState::s_instance->animals[index].clear_mark(ANIMAL_MARK_HELD);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_ANIMAL_GET_MAP: {
        int index = pop();
        if (index != -1) {
            index = GameState::s_instance->animals[index].map_id;
            push(index);
        } else
            push(0);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_ANIMAL_SET_POSITION: {
        f32 z = pop() / 10.0f;
        f32 x = pop() / 10.0f;
        int index = pop();
        GameState::s_instance->animals[index].set_pos_x(FX_F32_TO_FX32(x));
        GameState::s_instance->animals[index].set_pos_z(FX_F32_TO_FX32(z));
        GameState::s_instance->animals[index].clear_mark(ANIMAL_MARK_NEEDS_POSITION);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_ANIMAL_TYPE_PRESENT:
        push(GameState::s_instance->has_animal((AnimalType)pop()));
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_ANIMAL_COUNT_TYPE:
        push(GameState::s_instance->animal_count((AnimalType)pop()));
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_ANIMAL_COUNT_PREGNANT: {
        int count = 0;
        unsigned int i;
        AnimalRecord *record = GameState::s_instance->animals;
        for (i = 0; i < ANIMAL_RECORD_COUNT; i++, record++) {
            if (!record->is_free() && record->is_pregnant(0))
                count++;
        }
        push(count);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_IS_BIRTHING_PEN_TAKEN:
        push(is_birthing_pen_stat_taken(pop()));
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_ANIMAL_RESPAWN_MAP: {
        int map = pop();
        unsigned int i;
        for (i = 0; i < ANIMAL_RECORD_COUNT; i++) {
            AnimalRecord *record = &GameState::s_instance->animals[i];
            if (!record->is_free() && map == record->map_id)
                GameState::s_instance->animals[i].set_mark(ANIMAL_MARK_NEEDS_POSITION);
        }
        /* falls through to the next command, which takes one more operand: the game stat of a
         * building. The one script that calls SCRIPT_CMD_ANIMAL_RESPAWN_MAP pushes none, so this
         * reads the empty stack (its comment says what happens then). */
    }
    case SCRIPT_CMD_ANIMAL_LEAVE_BUILDING_SITE:
        animals_leave_building_site(pop());
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_ACTOR_COUNT:
        push(occupied_slots(AnimalManager::s_instance->script_actors.slots));
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_ANIMAL_DAY_CHANGE: {
        GameState *state = GameState::s_instance;
        int i;
        state->animals_night_update();
        state->wild_dog_prowling_set(0);
        for (i = 0; i < STAT_INCUBATORS; i++) {
            if (state->stat_get(STAT_INCUBATOR_0 + i) != 0)
                state->stat_add_clamped(STAT_INCUBATOR_NIGHTS_0 + i, 1);
        }
        animal_asleep_clear();
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_ANIMAL_GROUP_ANY: {
        int group = pop();
        AnimalEventGroup groups[SCRIPT_ANIMAL_GROUP_COUNT] = SCRIPT_ANIMAL_GROUPS;
        push(GameState::s_instance->animal_event_groups[groups[group]].any_used());
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_ANIMAL_GROUP_SET_TYPE: {
        int type = pop();
        int slot = pop();
        int group = pop();
        AnimalEventGroup groups[SCRIPT_ANIMAL_GROUP_COUNT] = SCRIPT_ANIMAL_GROUPS;
        GameState::s_instance->animal_event_groups[groups[group]].slot_animal(slot)->set_type(type);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_ANIMAL_GROUP_GET_TYPE: {
        int slot = pop();
        int group = pop();
        AnimalEventGroup groups[SCRIPT_ANIMAL_GROUP_COUNT] = SCRIPT_ANIMAL_GROUPS;
        push(GameState::s_instance->animal_event_groups[groups[group]].slot_animal(slot)->type);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_ANIMAL_GROUP_SLOT_USED: {
        int slot = pop();
        int group = pop();
        AnimalEventGroup groups[SCRIPT_ANIMAL_GROUP_COUNT] = SCRIPT_ANIMAL_GROUPS;
        push(GameState::s_instance->animal_event_groups[groups[group]].slot_animal(slot) != 0);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_ANIMAL_GROUP_GET_NAME: {
        int slot = pop();
        int group = pop();
        AnimalEventGroup groups[SCRIPT_ANIMAL_GROUP_COUNT] = SCRIPT_ANIMAL_GROUPS;
        push(
            (int)GameState::s_instance->animal_event_groups[groups[group]].slot_animal(slot)->name);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_ANIMAL_GROUP_GET_FRIENDSHIP: {
        int slot = pop();
        int group = pop();
        AnimalEventGroup groups[SCRIPT_ANIMAL_GROUP_COUNT] = SCRIPT_ANIMAL_GROUPS;
        push(GameState::s_instance->animal_event_groups[groups[group]]
                 .slot_animal(slot)
                 ->friendship_x10 /
             10);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_ANIMAL_GROUP_FREE: {
        int group = pop();
        AnimalEventGroup groups[SCRIPT_ANIMAL_GROUP_COUNT] = SCRIPT_ANIMAL_GROUPS;
        int i;
        for (i = 0; i < ANIMAL_EVENT_GROUP_SLOTS; i++) {
            AnimalRecord *record =
                GameState::s_instance->animal_event_groups[groups[group]].slot_animal(i);
            if (record != 0)
                record->release();
        }
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_ANIMAL_BIRTHS_DONE: {
        int i;
        for (i = 0; i < ANIMAL_EVENT_GROUP_SLOTS; i++) {
            AnimalRecord *record =
                GameState::s_instance->animal_event_groups[ANIMAL_GROUP_BIRTH].slot_animal(i);
            if (record != 0) {
                record->clear_mark(ANIMAL_MARK_PREGNANT);
                record->set_counter(ANIMAL_COUNTER_WAIT_DAYS, 0);
                if (record->type == ANIMAL_COW_PREGNANT)
                    record->set_type(ANIMAL_COW);
                else
                    record->set_type(ANIMAL_SHEEP);
            }
        }
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_INCUBATOR_EGG_DUE: {
        GameStatId eggs[STAT_INCUBATORS] = {STAT_INCUBATOR_0, STAT_INCUBATOR_1, STAT_INCUBATOR_2,
                                            STAT_INCUBATOR_3};
        int days[STAT_INCUBATORS] = {STAT_INCUBATOR_NIGHTS_0, STAT_INCUBATOR_NIGHTS_0 + 1,
                                     STAT_INCUBATOR_NIGHTS_0 + 2, STAT_INCUBATOR_NIGHTS_0 + 3};
        int ready = 0;
        int i;
        for (i = 0; i < STAT_INCUBATORS; i++) {
            if (GameState::s_instance->stat_get(eggs[i]) != 0 &&
                GameState::s_instance->stat_get(days[i]) >= EGG_HATCH_NIGHTS) {
                ready = 1;
                break;
            }
        }
        push(ready);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_ANIMAL_GROUPS_CLEAR: {
        AnimalEventGroup groups[SCRIPT_ANIMAL_GROUP_COUNT] = SCRIPT_ANIMAL_GROUPS;
        unsigned int i;
        for (i = 0; i < SCRIPT_ANIMAL_GROUP_COUNT; i++)
            GameState::s_instance->animal_event_groups[groups[i]].clear();
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_MINIGAME_EXIT_PROGRESS:
        push(minigame_exit_progress);
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_ANIMAL_TOOL_SWEEP:
        push(animal_tool_sweep);
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_ANIMAL_MINIGAME_CLEAR:
        active_minigame_clear();
        return SCRIPT_RESULT_CONTINUE;
    }
    return SCRIPT_RESULT_UNHANDLED;
}

/* FieldScene::cmd_game_stat, script commands SCRIPT_CMD_STAT_SET..SCRIPT_CMD_FESTIVAL_POINTS_ADD
 * (the game stats, the event queues and the marriage and child events). */
ScriptResult FieldScene::cmd_game_stat(ScriptCommand command)
{
    GameDate wedding;
    GameDate birth;
    GameDate today;

    switch (command) {
    case SCRIPT_CMD_STAT_SET: {
        int value = pop();
        GameState::s_instance->stat_set(pop(), value);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_STAT_GET:
        push(GameState::s_instance->stat_get(pop()));
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_STAT_ADD: {
        int amount = pop();
        int id = pop();
        if (amount >= 0)
            GameState::s_instance->stat_add_clamped(id, amount);
        else
            GameState::s_instance->stat_sub_clamped(id, labs(amount));
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_MORNING_EVENT_ADD:
        GameState::s_instance->morning_event_add(pop());
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_MORNING_EVENT_POP:
        push(GameState::s_instance->morning_event_pop());
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_MORNING_EVENT_PEEK:
        push(GameState::s_instance->morning_event_peek());
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_MORNING_EVENTS_EMPTY:
        push(GameState::s_instance->morning_events_empty());
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_PENDING_EVENT_ADD: {
        int event_arg_2 = pop();
        int event_arg_1 = pop();
        GameState::s_instance->pending_event_add(pop(), event_arg_1, event_arg_2);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_WEDDING: {
        NpcId partner = inhabitant_of_model(pop());
        GameState *game_state = GameState::s_instance;
        wedding = game_date();
        game_state->stat_set(STAT_MARRIED, 1);
        game_state->stat_set(STAT_SPOUSE, partner);
        game_state->stat_set(STAT_WEDDING_YEAR, min_u32(wedding.year, WEDDING_YEAR_MAX));
        game_state->stat_set(STAT_WEDDING_SEASON, wedding.season);
        game_state->stat_set(STAT_WEDDING_DAY, wedding.day);
        game_state->stat_set(STAT_DAYS_MARRIED, 0);
        /* By the spouse (NPC_MARK .. NPC_WITCH_PRINCESS): the heart-event flag of the wedding. */
        static const int marriage_flag_stat_table[NPC_WITCH_PRINCESS - NPC_MARK + 1] = {
            /* NPC_MARK */ STAT_HEART_EVENTS_MARK + HEART_MARRIED,
            /* NPC_CHELSEA */ STAT_HEART_EVENTS_CHELSEA + HEART_MARRIED,
            /* NPC_VAUGHN */ STAT_HEART_EVENTS_VAUGHN + HEART_MARRIED,
            /* NPC_ELLIOT */ STAT_HEART_EVENTS_ELLIOT + HEART_MARRIED,
            /* NPC_DENNY */ STAT_HEART_EVENTS_DENNY + HEART_MARRIED,
            /* NPC_SHEA */ STAT_HEART_EVENTS_SHEA + HEART_MARRIED,
            /* NPC_PIERRE */ STAT_HEART_EVENTS_PIERRE + HEART_MARRIED,
            /* NPC_JULIA */ STAT_HEART_EVENTS_JULIA + HEART_MARRIED,
            /* NPC_NATALIE */ STAT_HEART_EVENTS_NATALIE + HEART_MARRIED,
            /* NPC_LANNA */ STAT_HEART_EVENTS_LANNA + HEART_MARRIED,
            /* NPC_SABRINA */ STAT_HEART_EVENTS_SABRINA + HEART_MARRIED,
            /* NPC_WITCH_PRINCESS */ STAT_HEART_EVENTS_WITCH_PRINCESS + HEART_MARRIED,
        };
        game_state->stat_set(marriage_flag_stat_table[partner - NPC_MARK], 1);
        game_state->stat_add_clamped(STAT_RANCHER_POINTS, RANCHER_POINTS_WEDDING);
        game_state->stat_set(STAT_FIANCE, NPC_NONE);
        game_state->stat_set(STAT_CHILD_IS_GIRL, rand_percent(CHILD_GIRL_CHANCE));
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_PREGNANCY: {
        inhabitant_of_model(pop()); /* the operand is not used */
        GameState *game_state = GameState::s_instance;
        game_state->stat_set(STAT_EXPECTING, 1);
        game_state->stat_set(STAT_DAYS_EXPECTING, 0);
        game_state->stat_add_clamped(STAT_RANCHER_POINTS, RANCHER_POINTS_FAMILY_EVENT);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_CHILD_BIRTH: {
        inhabitant_of_model(pop()); /* the operand is not used */
        GameState *game_state = GameState::s_instance;
        birth = game_date();
        game_state->stat_set(STAT_DAYS_EXPECTING, 0);
        game_state->stat_set(STAT_BIRTH_DONE, 1);
        game_state->stat_set(STAT_CHILD_BORN, 1);
        game_state->stat_add_clamped(STAT_RANCHER_POINTS, RANCHER_POINTS_BIRTH);
        birthday_child_date_store(birth.year, birth.season, birth.day);
        if (game_state->stat_get(STAT_CHILD_IS_GIRL) == 0)
            game_state->inhabitant_state_set(NPC_CHILD_A, INHABITANT_PRESENT);
        else
            game_state->inhabitant_state_set(NPC_CHILD_B, INHABITANT_PRESENT);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_ANNIVERSARY_SEEN: {
        inhabitant_of_model(pop()); /* the operand is not used */
        GameState *game_state = GameState::s_instance;
        game_state->stat_set(STAT_ANNIVERSARY_EVENT_SEEN, 1);
        game_state->stat_add_clamped(STAT_RANCHER_POINTS, RANCHER_POINTS_FAMILY_EVENT);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_PLAYER_BIRTHDAY_SEEN: {
        GameState *game_state = GameState::s_instance;
        game_state->stat_set(STAT_PLAYER_BIRTHDAY_EVENT_SEEN, 1);
        game_state->stat_add_clamped(STAT_RANCHER_POINTS, RANCHER_POINTS_FAMILY_EVENT);
        int partner = game_state->stat_get(STAT_SPOUSE);
        if (birthday_season_get(0) == birthday_season_get(partner) &&
            birthday_day_get(0) == birthday_day_get(partner)) {
            game_state->stat_set(STAT_SPOUSE_BIRTHDAY_EVENT_SEEN, 1);
            game_state->stat_add_clamped(STAT_RANCHER_POINTS, RANCHER_POINTS_FAMILY_EVENT);
        }
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_SPOUSE_BIRTHDAY_SEEN: {
        GameState *game_state = GameState::s_instance;
        game_state->stat_set(STAT_SPOUSE_BIRTHDAY_EVENT_SEEN, 1);
        game_state->stat_add_clamped(STAT_RANCHER_POINTS, RANCHER_POINTS_FAMILY_EVENT);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_CHILD_BIRTHDAY_SEEN: {
        GameState *game_state = GameState::s_instance;
        game_state->stat_set(STAT_CHILD_BIRTHDAY_EVENT_SEEN, 1);
        game_state->stat_add_clamped(STAT_RANCHER_POINTS, RANCHER_POINTS_FAMILY_EVENT);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_CHILD_CRAWLING_SEEN: {
        GameState *game_state = GameState::s_instance;
        game_state->stat_set(STAT_CHILD_CRAWLING_EVENT_SEEN, 1);
        game_state->stat_add_clamped(STAT_RANCHER_POINTS, RANCHER_POINTS_FAMILY_EVENT);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_CHILD_WALK_SEEN: {
        GameState *game_state = GameState::s_instance;
        game_state->stat_set(STAT_CHILD_WALK_EVENT_SEEN, 1);
        game_state->stat_add_clamped(STAT_RANCHER_POINTS, RANCHER_POINTS_FAMILY_EVENT);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_INHABITANT_ARRIVE:
        InhabitantManager::s_instance->presence_arrive(inhabitant_of_model(pop()));
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_INHABITANT_LEAVE:
        InhabitantManager::s_instance->presence_leave(inhabitant_of_model(pop()));
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_INHABITANT_RETURN:
        InhabitantManager::s_instance->presence_return(inhabitant_of_model(pop()));
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_ENGAGEMENT_DUE: {
        int days = GameState::s_instance->stat_get(STAT_DAYS_ENGAGED);
        bool due = days == game_stat_max_get(STAT_DAYS_ENGAGED);
        push(due);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_ANNIVERSARY_TODAY: {
        GameState *game_state = GameState::s_instance;
        today = game_date();
        int season = game_state->stat_get(STAT_WEDDING_SEASON);
        int day = game_state->stat_get(STAT_WEDDING_DAY);
        push(today.season == season && today.day == day);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_INHABITANT_PRESENCE_UPDATE:
        InhabitantManager::s_instance->presence_update_all();
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_INHABITANT_RELOAD_ALL: {
        InhabitantManager::s_instance->reload_all_today();
        BuildSchedule schedule;
        schedule.load();
        schedule.update_stats();
        schedule.free();
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_SHIPPING_MILESTONE:
        shipping_milestone_check(pop());
        return SCRIPT_RESULT_WAIT;
    case SCRIPT_CMD_THROWN_ITEM_MILESTONE:
        thrown_item_milestone_check();
        return SCRIPT_RESULT_WAIT;
    case SCRIPT_CMD_FESTIVAL_POINTS_ADD:
        RecordsObject::s_instance->festival_points_add(pop());
        return SCRIPT_RESULT_CONTINUE;
    }
    return SCRIPT_RESULT_UNHANDLED;
}

/* FieldScene::cmd_scene_request, script commands
 * SCRIPT_CMD_SCENE_REQUEST_BEGIN..SCRIPT_CMD_SCENE_REQUEST_COMMIT: what the script asks the
 * field to open next (SceneRequest). */
ScriptResult FieldScene::cmd_scene_request(ScriptCommand command)
{
    switch (command) {
    case SCRIPT_CMD_SCENE_REQUEST_BEGIN:
        SceneRequest::begin(pop() & 0xff, 0);
        return SCRIPT_RESULT_WAIT;
    case SCRIPT_CMD_SCENE_REQUEST_SUBMIT: {
        int title = pop();
        int page = pop();
        SceneRequest::submit(SCENE_SUB_EVENT, page & 0xff, (u16)title, 0);
        return SCRIPT_RESULT_WAIT;
    }
    case SCRIPT_CMD_SCENE_REQUEST_PENDING:
        push(!SceneRequest::ready());
        return SCRIPT_RESULT_WAIT;
    case SCRIPT_CMD_SCENE_REQUEST_COMMIT:
        SceneRequest::commit();
        return SCRIPT_RESULT_CONTINUE;
    }
    return SCRIPT_RESULT_UNHANDLED;
}

/* The screen the scene request built, asked for again before every read of the widget. */
static inline ObjectNode *built_screen()
{
    SceneRequest::built_scene();
    return SceneRequest::screen();
}

/* FieldScene::cmd_screens, the commands SCRIPT_CMD_ASSETS_BOOK_ROW..SCRIPT_CMD_SHOP_GET_MODE of the
 * screen the scene request built (SceneRequest::screen): the assets book (ShisanMain), the name and
 * birthday inputs, the suteki box, the staff roll and the shop (ShopMain). Waits after the commands
 * that wait on the screen. */
ScriptResult FieldScene::cmd_screens(ScriptCommand command)
{
    switch (command) {
    case SCRIPT_CMD_ASSETS_BOOK_ROW:
        push(static_cast<ShisanMain *>(built_screen())->row_index_get());
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_ASSETS_BOOK_REQUEST:
        push(static_cast<ShisanMain *>(built_screen())->request_get());
        return SCRIPT_RESULT_WAIT;
    case SCRIPT_CMD_ASSETS_BOOK_RELEASE_PAGE:
        static_cast<ShisanMain *>(built_screen())->release_page();
        return SCRIPT_RESULT_WAIT;
    case SCRIPT_CMD_NAME_ENTRY_DONE:
        push(static_cast<InputScreen *>(built_screen())->is_done());
        return SCRIPT_RESULT_WAIT;
    case SCRIPT_CMD_NAME_ENTRY_TEXT:
        push((int)static_cast<InputScreen *>(built_screen())->name_get());
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_NAME_ENTRY_RESTART:
        static_cast<InputScreen *>(built_screen())->restart();
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_BIRTHDAY_ENTRY_DONE:
        push(static_cast<InputBirthday *>(built_screen())->is_done());
        return SCRIPT_RESULT_WAIT;
    case SCRIPT_CMD_BIRTHDAY_ENTRY_SEASON:
        push(static_cast<InputBirthday *>(built_screen())->season_get());
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_BIRTHDAY_ENTRY_DAY:
        push(static_cast<InputBirthday *>(built_screen())->day_get());
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_BIRTHDAY_ENTRY_RESTART:
        static_cast<InputBirthday *>(built_screen())->restart();
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_SUTEKI_BOX_STATE:
        push(static_cast<BoxSuteki *>(built_screen())->state_get());
        return SCRIPT_RESULT_WAIT;
    case SCRIPT_CMD_HAMMER_HAS_YELLOW: {
        int container_index = -1;
        u8 page = 0xff;
        u8 slot = 0xff;
        int found = 0;

        static const int hammer_containers[HAMMER_CONTAINERS] = {CONTAINER_TOOLBAR,
                                                                 CONTAINER_RUCKSACK};

        while (item_find_next_in_list(ITEM_HAMMER, hammer_containers, HAMMER_CONTAINERS,
                                      &container_index, &page, &slot, 0)) {
            if (container_stack_read(hammer_containers[container_index], page, slot)->yellow != 0)
                found = 1;
        }
        push(found);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_STAFFROLL_DONE:
        push(static_cast<Staffroll *>(built_screen())->is_done());
        return SCRIPT_RESULT_WAIT;
    case SCRIPT_CMD_SHOP_SET_QUANTITY_VISIBLE: {
        int visible = pop() != 0;
        static_cast<ShopMain *>(built_screen())->quantity_visible_set(visible);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_SHOP_SET_ENLARGE_VISIBLE: {
        int visible = pop() != 0;
        static_cast<ShopMain *>(built_screen())->enlarge_visible_set(visible);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_SHOP_SET_BACKGROUND_DIM: {
        int visible = pop() != 0;
        static_cast<ShopMain *>(built_screen())->background_dim_set(visible);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_SHOP_SET_FIRST_ROW: {
        int first = pop();
        static_cast<ShopMain *>(built_screen())->first_row_set(first);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_SHOP_SET_ROWS_VISIBLE: {
        int set = pop() != 0;
        static_cast<ShopMain *>(built_screen())->rows_visible_set(set);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_SHOP_GET_FIRST_ROW:
        push(static_cast<ShopMain *>(built_screen())->first_row_get());
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_SHOP_READY:
        push(static_cast<ShopMain *>(built_screen())->is_ready());
        return SCRIPT_RESULT_WAIT;
    case SCRIPT_CMD_SHOP_QUANTITY_DIALOG: {
        int limit = pop();
        int item = pop();
        int index = pop();
        static_cast<ShopMain *>(built_screen())->quantity_dialog_open(index, item, limit);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_SHOP_MONEY_DISPLAY:
        static_cast<ShopMain *>(built_screen())->money_display_update();
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_SHOP_SELECTION_CANCEL:
        static_cast<ShopMain *>(built_screen())->selection_cancel();
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_SHOP_QUANTITY_BUTTONS_RELEASE:
        static_cast<ShopMain *>(built_screen())->quantity_buttons_release();
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_SHOP_ENLARGE_SELECTION_CANCEL:
        static_cast<ShopMain *>(built_screen())->enlarge_selection_cancel();
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_SHOP_SET_MODE: {
        int mode = pop();
        static_cast<ShopMain *>(built_screen())->mode_set(mode);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_SHOP_SET_LIST_RESULT: {
        int choice = pop();
        static_cast<ShopMain *>(built_screen())->list_result_set(choice);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_SHOP_SET_QUANTITY_RESULT: {
        int choice = pop();
        static_cast<ShopMain *>(built_screen())->quantity_result_set(choice);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_SHOP_SET_ENLARGE_RESULT: {
        int choice = pop();
        static_cast<ShopMain *>(built_screen())->enlarge_result_set(choice);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_SHOP_GET_LIST_RESULT:
        push(static_cast<ShopMain *>(built_screen())->list_result_get());
        return SCRIPT_RESULT_WAIT;
    case SCRIPT_CMD_SHOP_GET_QUANTITY_RESULT:
        push(static_cast<ShopMain *>(built_screen())->quantity_result_get());
        return SCRIPT_RESULT_WAIT;
    case SCRIPT_CMD_SHOP_GET_ENLARGE_RESULT:
        push(static_cast<ShopMain *>(built_screen())->enlarge_result_get());
        return SCRIPT_RESULT_WAIT;
    case SCRIPT_CMD_SHOP_BUILD_ROWS:
        static_cast<ShopMain *>(built_screen())->rows_build();
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_SHOP_BUILD_ENLARGE_PAGE: {
        int code = pop();
        static_cast<ShopMain *>(built_screen())->enlarge_page_build(code);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_SHOP_SELECTED_STOCK_INDEX:
        push(static_cast<ShopMain *>(built_screen())->selected_row_stock_index());
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_SHOP_SELECTED_NAME:
        push((int)static_cast<ShopMain *>(built_screen())->selected_row_name());
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_SHOP_ENLARGE_INDEX:
        push(static_cast<ShopMain *>(built_screen())->enlarge_row_index());
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_SHOP_SELECTED_ITEM:
        push(static_cast<ShopMain *>(built_screen())->selected_row_item_id());
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_SHOP_SELECTED_QUALITY:
        push(static_cast<ShopMain *>(built_screen())->selected_row_quality());
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_SHOP_SELECTED_SIZE:
        push(static_cast<ShopMain *>(built_screen())->selected_row_size());
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_SHOP_SELECTED_FRESHNESS:
        push(static_cast<ShopMain *>(built_screen())->selected_row_freshness());
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_SHOP_SELECTED_WONDERFUL:
        push(static_cast<ShopMain *>(built_screen())->selected_row_wonderful_slots());
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_SHOP_SELECTED_VALUE: {
        int column = pop();
        ShopMain *shop = static_cast<ShopMain *>(built_screen());
        ShopRowColumn columns[SHOP_ROW_COLUMNS] = {
            /* SHOP_COLUMN_PRICE */ SHOP_COLUMN_PRICE,
            /* SHOP_COLUMN_MATERIALS */ SHOP_COLUMN_MATERIALS,
            /* SHOP_COLUMN_MATERIALS_PRICE */ SHOP_COLUMN_MATERIALS_PRICE,
        };
        push(shop->selected_row_value(columns[column]));
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_SHOP_STOCK_PRICE: {
        int row = pop();
        push(static_cast<ShopMain *>(built_screen())->stock_price_get(row));
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_SHOP_STOCK_CATEGORY: {
        int row = pop();
        push(static_cast<ShopMain *>(built_screen())->stock_category_get(row));
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_SHOP_GET_QUANTITY:
        push(static_cast<ShopMain *>(built_screen())->quantity_get());
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_SHOP_GET_TOTAL:
        push(static_cast<ShopMain *>(built_screen())->total_price_get());
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_SHOP_ENLARGE_MATERIAL_COUNT:
        push(static_cast<ShopMain *>(built_screen())->enlarge_row_material_count());
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_SHOP_ENLARGE_VALUE: {
        int column = pop();
        ShopMain *shop = static_cast<ShopMain *>(built_screen());
        ShopEnlargeColumn columns[SHOP_ENLARGE_COLUMNS] = {
            /* SHOP_ENLARGE_PRICE_LUMBER */ SHOP_ENLARGE_PRICE_LUMBER,
            /* SHOP_ENLARGE_PRICE_MATERIAL_STONE */ SHOP_ENLARGE_PRICE_MATERIAL_STONE,
            /* SHOP_ENLARGE_PRICE_GOLD_LUMBER */ SHOP_ENLARGE_PRICE_GOLD_LUMBER,
            /* SHOP_ENLARGE_PRICE_MYTHIC_STONE */ SHOP_ENLARGE_PRICE_MYTHIC_STONE,
            /* SHOP_ENLARGE_PRICE_OWN_MATERIAL */ SHOP_ENLARGE_PRICE_OWN_MATERIAL,
        };
        push(shop->enlarge_row_value(columns[column]));
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_SHOP_SHOW_MATERIAL_ORDER: {
        int level = pop();
        int material = pop();
        static_cast<ShopMain *>(built_screen())->material_order_show(material, level);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_SHOP_GET_MODE:
        push(static_cast<ShopMain *>(built_screen())->mode_get());
        return SCRIPT_RESULT_WAIT;
    }
    return SCRIPT_RESULT_UNHANDLED;
}

/* FieldScene::cmd_properties, script commands SCRIPT_CMD_PROP_ADD..SCRIPT_CMD_PROP_MOVING (the
 * script's props: Properties), SCRIPT_CMD_MINE_ENTRY_X and SCRIPT_CMD_MINE_ENTRY_Z (the mine
 * floor's entry cell). Coordinates are in tenths of a unit. */
ScriptResult FieldScene::cmd_properties(ScriptCommand command)
{
    switch (command) {
    case SCRIPT_CMD_PROP_ADD: {
        f32 z = pop() / 10.0;
        f32 y = pop() / 10.0;
        f32 x = pop() / 10.0;
        int kind = pop();
        push(properties->add(kind, FX_F32_TO_FX32(x), FX_F32_TO_FX32(y), FX_F32_TO_FX32(z)));
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_PROP_REMOVE:
        properties->remove(pop());
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_PROP_SET_POSITION: {
        f32 z = pop() / 10.0;
        f32 y = pop() / 10.0;
        f32 x = pop() / 10.0;
        int row = pop();
        properties->set_position(row, FX_F32_TO_FX32(x), FX_F32_TO_FX32(y), FX_F32_TO_FX32(z));
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_PROP_SET_VISIBLE: {
        int visible = pop() != 0;
        properties->set_visible(pop(), visible);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_PROP_MOVE_X: {
        int mode = pop();
        f32 x = pop() / 10.0;
        int row = pop();
        properties->set_target(row, FX_F32_TO_FX32(x), properties->position(row).z, mode);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_PROP_MOVE_Z: {
        int mode = pop();
        f32 z = pop() / 10.0;
        int row = pop();
        properties->set_target(row, properties->position(row).x, FX_F32_TO_FX32(z), mode);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_PROP_MOVE_XZ: {
        int mode = pop();
        f32 z = pop() / 10.0;
        f32 x = pop() / 10.0;
        int row = pop();
        properties->set_target(row, FX_F32_TO_FX32(x), FX_F32_TO_FX32(z), mode);
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_PROP_MOVING:
        push(!properties->is_idle(pop()));
        return SCRIPT_RESULT_WAIT;
    case SCRIPT_CMD_MINE_ENTRY_X:
        push(FX_FX32_TO_F32(ground->arrival_x) * 10.0f);
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_MINE_ENTRY_Z:
        push(FX_FX32_TO_F32(ground->arrival_z) * 10.0f);
        return SCRIPT_RESULT_CONTINUE;
    }
    return SCRIPT_RESULT_UNHANDLED;
}

/* FieldScene::cmd_animation, script commands
 * SCRIPT_CMD_BED_ZONE_AT_PLAYER..SCRIPT_CMD_MAP_OBJECT_ANIM_STOP. The map objects' node names are
 * local tables. */
ScriptResult FieldScene::cmd_animation(ScriptCommand command)
{
    switch (command) {
    case SCRIPT_CMD_BED_ZONE_AT_PLAYER: {
        Map3d *ctx = map3d;

        if (ctx == 0)
            push(0);
        else
            push(ctx->bed_zone_at(player->pos()));
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_MAP_OBJECT_ANIM_PLAY: {
        int play = pop() != 0;
        int object = pop();
        char *names[MAP_OBJECT_ANIM_COUNT] = {
            /* MAP_OBJECT_ANIM_MAKECHEE */ "makechee_01",
            /* MAP_OBJECT_ANIM_MAKEWOOL */ "makewool_01",
            /* MAP_OBJECT_ANIM_MAKEMAYO */ "makemayo_01",
            /* MAP_OBJECT_ANIM_MAKEYOGU */ "makeyogu_01",
            /* MAP_OBJECT_ANIM_MAKEBUTT */ "makebutt_01",
            /* MAP_OBJECT_ANIM_NORIROCK */ "norirock_01",
            /* MAP_OBJECT_ANIM_MAKESEED */ "makeseed_01",
            /* MAP_OBJECT_ANIM_THRESHING */ "threshing_01",
            /* MAP_OBJECT_ANIM_FLOURMILL */ "flourmill_01",
            /* MAP_OBJECT_ANIM_QUALITY */ "quality_01",
            /* MAP_OBJECT_ANIM_BDOOR */ "bdoor_01",
            /* MAP_OBJECT_ANIM_DUSTBOX */ "dustbox_01",
            /* MAP_OBJECT_ANIM_DUSTBIN */ "dustbin_01",
            /* MAP_OBJECT_ANIM_SHIPMENT */ "shipment",
            /* MAP_OBJECT_ANIM_TBOX */ "tbox_01",
            /* MAP_OBJECT_ANIM_OBOX */ "obox_01",
            /* MAP_OBJECT_ANIM_ICEBOX */ "icebox_01",
        };

        if (object != MAP_OBJECT_ANIM_NORIROCK) {
            if (object == MAP_OBJECT_ANIM_TBOX) {
                map3d->anim_play("tbox_01", MAP3D_SLOT_CHA, play);
                map3d->anim_play("tbox_02", MAP3D_SLOT_CHA, play);
                map3d->anim_play("tbox_03", MAP3D_SLOT_CHA, play);
                map3d->anim_play("tbox_04", MAP3D_SLOT_CHA, play);
            } else if (object == MAP_OBJECT_ANIM_OBOX) {
                map3d->anim_play("obox_01", MAP3D_SLOT_CHA, play);
                map3d->anim_play("obox_02", MAP3D_SLOT_CHA, play);
                map3d->anim_play("obox_03", MAP3D_SLOT_CHA, play);
                map3d->anim_play("obox_04", MAP3D_SLOT_CHA, play);
            } else if (object == MAP_OBJECT_ANIM_ICEBOX) {
                map3d->anim_play("icebox_01", MAP3D_SLOT_CHA, play);
                map3d->anim_play("icebox_02", MAP3D_SLOT_CHA, play);
                map3d->anim_play("icebox_03", MAP3D_SLOT_CHA, play);
                map3d->anim_play("icebox_04", MAP3D_SLOT_CHA, play);
            } else {
                map3d->anim_play(names[object], MAP3D_SLOT_CHA, play);
            }
        } else {
            map3d->anim_play(names[object], MAP3D_SLOT_WNA, play);
        }
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_MAP_OBJECT_ANIM_STOP: {
        int object = pop();
        char *names[MAP_OBJECT_ANIM_DUSTBOX] = {
            /* the stop command's buildings end before the boxes */
            /* MAP_OBJECT_ANIM_MAKECHEE */ "makechee_01",
            /* MAP_OBJECT_ANIM_MAKEWOOL */ "makewool_01",
            /* MAP_OBJECT_ANIM_MAKEMAYO */ "makemayo_01",
            /* MAP_OBJECT_ANIM_MAKEYOGU */ "makeyogu_01",
            /* MAP_OBJECT_ANIM_MAKEBUTT */ "makebutt_01",
            /* MAP_OBJECT_ANIM_NORIROCK */ "norirock_01",
            /* MAP_OBJECT_ANIM_MAKESEED */ "makeseed_01",
            /* MAP_OBJECT_ANIM_THRESHING */ "threshing_01",
            /* MAP_OBJECT_ANIM_FLOURMILL */ "flourmill_01",
            /* MAP_OBJECT_ANIM_QUALITY */ "quality_01",
            /* MAP_OBJECT_ANIM_BDOOR */ "bdoor_01",
        };

        /* BUG: names stops at MAP_OBJECT_ANIM_BDOOR though SCRIPT_CMD_MAP_OBJECT_ANIM_PLAY takes
         * every object: a stop for MAP_OBJECT_ANIM_DUSTBOX .. MAP_OBJECT_ANIM_ICEBOX reads past it
         * and hands anim_stop a stray word as the node name. */
        if (object != MAP_OBJECT_ANIM_NORIROCK)
            map3d->anim_stop(names[object], MAP3D_SLOT_CHA);
        else
            map3d->anim_stop(names[object], MAP3D_SLOT_WNA);
        return SCRIPT_RESULT_CONTINUE;
    }
    }
    return SCRIPT_RESULT_UNHANDLED;
}

/* FieldScene::cmd_ranking: the script player's record list and its priority ranking
 * (DSFarmScriptPlayer::list / ranking). The scripts' one ranking (Script.bin chunk 759)
 * ranks characters by their friendship. */
ScriptResult FieldScene::cmd_ranking(ScriptCommand command)
{
    switch (command) {
    case SCRIPT_CMD_LIST_ADD: {
        int tag = pop();
        int value = pop();
        int word = pop();
        ScriptListEntry *record = &list[list_count++];

        record->word = word;
        record->value = value;
        record->tag = tag;
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_RANKING_INSERT: {
        ScriptRankEntry entry;

        entry.priority = pop();
        entry.npc = (NpcId)pop();
        int count = ranking_count;
        s32 i;
        bool found = false;

        for (i = 0; i < count; i++) {
            if (ranking[i].priority < entry.priority) {
                int j;

                for (j = count; j > i; j--) {
                    ScriptRankEntry swapped = ranking[j];

                    ranking[j] = ranking[j - 1];
                    ranking[j - 1] = swapped;
                }
                ranking[i] = entry;
                found = true;
                break;
            }
        }
        if (!found) {
            ScriptRankEntry *last = &ranking[ranking_count];

            last->npc = entry.npc;
            last->priority = entry.priority;
        }
        ranking_count++;
        return SCRIPT_RESULT_CONTINUE;
    }
    case SCRIPT_CMD_RANKING_COUNT:
        push(ranking_count);
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_RANKING_GET_NPC:
        push(ranking[pop()].npc);
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_LIST_GET_WORD:
        push(list[pop()].word);
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_LIST_GET_VALUE:
        push(list[pop()].value);
        return SCRIPT_RESULT_CONTINUE;
    case SCRIPT_CMD_LIST_GET_TAG:
        push(list[pop()].tag);
        return SCRIPT_RESULT_CONTINUE;
    default:
        return SCRIPT_RESULT_UNHANDLED;
    }
}

/* FieldScene::cmd_exit.
 *
 * The three terminal commands SCRIPT_CMD_EXIT_TO_WIFI_GAME..SCRIPT_CMD_EXIT_TO_TITLE leave the
 * field for the Wi-Fi game, the minigames or the title: exit_to sets exit_requested and
 * exit_target, and the script finishes (SCRIPT_RESULT_FINISH). */
ScriptResult FieldScene::cmd_exit(ScriptCommand command)
{
    switch (command) {
    case SCRIPT_CMD_EXIT_TO_WIFI_GAME:
        exit_to(WORLD_SCENE_WIFI_GAME);
        return SCRIPT_RESULT_FINISH;
    case SCRIPT_CMD_EXIT_TO_MINIGAME:
        exit_to(WORLD_SCENE_MINIGAME);
        return SCRIPT_RESULT_FINISH;
    case SCRIPT_CMD_EXIT_TO_TITLE:
        exit_to(WORLD_SCENE_TITLE);
        return SCRIPT_RESULT_FINISH;
    default:
        return SCRIPT_RESULT_UNHANDLED;
    }
}

/* The file's constant tables (game/script/field_scene_commands.hpp declares them). */

/* How far ahead of the player the float lands, as a vector; nothing reads it. */
const VecFx32 fish_float_reach = {FISH_FLOAT_DISTANCE, FISH_FLOAT_DISTANCE, FISH_FLOAT_DISTANCE};
/* SCRIPT_CMD_FISH_PICK_BY_SIZE pushes it when no fish of the size lives in the water. */
const char no_fish_text[4] = "";
/* SCRIPT_CMD_PLAYER_SET_FACING: the player's facing for a script facing 0..7. Both start at down;
 * the player's facings count the other way round. */
const s8 player_facing_by_script_facing[FACING_COUNT] = {0, 7, 6, 5, 4, 3, 2, 1};
/* SCRIPT_CMD_FISH_ROLL_CATCH: added to FISH_CATCH_CHANCE_BASE, by weather_get(0). */
const s8 fish_catch_weather_bias[WEATHER_COUNT] = {
    /* WEATHER_SUNNY */ 10,
    /* WEATHER_CLEAR */ 10,
    /* WEATHER_CLOUDY */ 0,
    /* WEATHER_RAIN */ -10,
    /* WEATHER_DRIZZLE */ -10,
    /* WEATHER_SNOW */ -10,
    /* WEATHER_TYPHOON */ 0,
    /* WEATHER_BLIZZARD */ 0,
};
IOH_CHECK_COUNT(fish_catch_weather_bias, WEATHER_COUNT);
