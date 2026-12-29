/* InhabitantManager.cpp: the inhabitants' schedules, the live inhabitants on the field and the
 * relationship rules. */
#include "game/npcs/InhabitantManager.hpp"

#include <nitro/mi/memory.h>

#include "common/game_stat_ids.hpp"
#include "common/heap.h"
#include "common/item_ids.hpp"
#include "common/npc_ids.hpp"
#include "common/object_manager.hpp"
#include "common/types.h"

#include "game/calendar/game_clock.hpp"
#include "game/field/Game.hpp"
#include "game/game_state/game_state.hpp"
#include "game/items/item_containers.hpp"
#include "game/npcs/AppearData.hpp"
#include "game/npcs/gift_reaction.hpp"
#include "game/npcs/Inhabitant.hpp"
#include "game/npcs/inhabitant_of_model.hpp"
#include "game/npcs/npc_model.hpp"
#include "game/npcs/npc_places.hpp"
#include "game/npcs/schedule.hpp"
#include "game/player/player.hpp"

#include "system/input/input.hpp"
#include "system/math/random.hpp"
#include "system/objects/object_node.hpp"
#include "system/render/world_to_screen.hpp"
#include "system/scene/scene_manager.hpp"
#include "system/text/MsgTalk.hpp"

// --------------------
// CONSTANTS
// --------------------

#define MARRIAGE_CANDIDATE_COUNT 5
#define VISITOR_PALETTES 7 /* the palettes each group of visitors has, one for each member */

/* litter_penalty_apply: an item thrown away costs friendship points wherever the inhabitants stand:
 * out of doors every present resident loses THROW_PENALTY_RESIDENT and every present visitor
 * THROW_PENALTY_VISITOR; indoors the house's own people lose THROW_PENALTY_HOME, at home or not. */
#define THROW_PENALTY_RESIDENT 200
#define THROW_PENALTY_VISITOR 3
#define THROW_PENALTY_HOME 500

/* relationship_daily_update: a talk's friendship points, and those an inhabitant without contact
 * may lose (a chance of NEGLECT_LOSS_CHANCE percent a night; the spouse after SPOUSE_NEGLECT_DAYS
 * nights). */
#define RESIDENT_TALK_FRIENDSHIP 100
#define RESIDENT_NEGLECT_LOSS 100
#define SPOUSE_NEGLECT_DAYS 5
#define SPOUSE_NEGLECT_LOSS 1000
#define VISITOR_TALK_FRIENDSHIP 1
#define VISITOR_NEGLECT_LOSS 1
#define NEGLECT_LOSS_CHANCE 30

/* A schedule's last step runs until the next morning's DAY_START_HOUR, in minutes from midnight. */
#define SCHEDULE_DAY_END_MINUTES ((HOURS_PER_DAY + DAY_START_HOUR) * MINUTES_PER_HOUR)

#define NPC_EVENT(id) field_scene()->start_event((EventId)(id), 0, 0, 0, 0, 0, 0, 0)

// --------------------
// DATA
// --------------------

/* The marriage candidates, by STAT_PLAYER_IS_GIRL: clear, set. */
static const NpcId candidate_ids_boy[MARRIAGE_CANDIDATE_COUNT] = {
    NPC_CHELSEA, NPC_JULIA, NPC_NATALIE, NPC_LANNA, NPC_SABRINA};
static const NpcId candidate_ids_girl[MARRIAGE_CANDIDATE_COUNT] = {NPC_MARK, NPC_VAUGHN, NPC_ELLIOT,
                                                                   NPC_DENNY, NPC_PIERRE};
/* The morning scenes appear_process queues per resident (row id - 1) instead of the arrival, the
 * departure and the return, -1 for none. */
static const EventId npc_arrival_event_ids[RESIDENT_COUNT] = {
    /* NPC_MARK */ EVENT_A_KINDRED_SPIRIT_MARK,
    /* NPC_CHELSEA */ EVENT_A_KINDRED_SPIRIT_CHELSEA,
    /* NPC_VAUGHN */ EVENT_THE_ANIMAL_TRADER_OF_FEW_WORDS,
    /* NPC_ELLIOT */ EVENT_NONE,
    /* NPC_DENNY */ EVENT_THE_WANDERING_FISHERMAN,
    /* NPC_SHEA */ EVENT_NONE,
    /* NPC_PIERRE */ EVENT_THE_LEGENDARY_GOURMET_FAMILY,
    /* NPC_JULIA */ EVENT_NEW_NEIGHBORS,
    /* NPC_NATALIE */ EVENT_NONE,
    /* NPC_LANNA */ EVENT_A_POP_STAR_MAKES_HER_ENTRANCE,
    /* NPC_SABRINA */ EVENT_THE_MINING_MAGNATE_APPEARS,
    /* NPC_WITCH_PRINCESS */ EVENT_SOMEONE_WITCHY_THIS_WAY_COMES,
    /* NPC_CHILD_A */ EVENT_NONE,
    /* NPC_CHILD_B */ EVENT_NONE,
    /* NPC_KAREN */ EVENT_FRIENDS_OF_MINERAL_TOWN,
    /* NPC_POPURI */ EVENT_NONE,
    /* NPC_DR_TRENT */ EVENT_THE_VACATIONING_DOCTOR,
    /* NPC_CLIFF */ EVENT_THE_ISLAND_TOURIST,
    /* NPC_CHEN */ EVENT_NONE,
    /* NPC_CHARLIE */ EVENT_THE_MERCHANT_FAMILY,
    /* NPC_FELICIA */ EVENT_NONE,
    /* NPC_TARO */ EVENT_NONE,
    /* NPC_GANNON */ EVENT_THE_MOUNTAIN_OF_A_MAN,
    /* NPC_ELIZA */ EVENT_BEAUTY_AND_THE_BEAST,
    /* NPC_NATHAN */ EVENT_NONE,
    /* NPC_ALISA */ EVENT_A_CHURCH_ON_THE_ISLAND,
    /* NPC_MIRABELLE */ EVENT_NONE,
    /* NPC_REGIS */ EVENT_NONE,
    /* NPC_WADA */ EVENT_NONE,
    /* NPC_HARVEST_GODDESS */ EVENT_NONE,
};
static const EventId npc_departure_event_ids[RESIDENT_COUNT] = {
    /* NPC_MARK */ EVENT_GOODBYE_MARK,
    /* NPC_CHELSEA */ EVENT_GOODBYE_CHELSEA,
    /* NPC_VAUGHN */ EVENT_NONE,
    /* NPC_ELLIOT */ EVENT_NONE,
    /* NPC_DENNY */ EVENT_GOODBYE_DENNY,
    /* NPC_SHEA */ EVENT_NONE,
    /* NPC_PIERRE */ EVENT_GOODBYE_PIERRE,
    /* NPC_JULIA */ EVENT_NONE,
    /* NPC_NATALIE */ EVENT_NONE,
    /* NPC_LANNA */ EVENT_GOODBYE_LANNA,
    /* NPC_SABRINA */ EVENT_GOODBYE_REGIS_AND_SABRINA,
    /* NPC_WITCH_PRINCESS */ EVENT_NONE,
    /* NPC_CHILD_A */ EVENT_NONE,
    /* NPC_CHILD_B */ EVENT_NONE,
    /* NPC_KAREN */ EVENT_UNTIL_NEXT_TIME_FRIENDS,
    /* NPC_POPURI */ EVENT_NONE,
    /* NPC_DR_TRENT */ EVENT_DR_TRENT_GOES_BACK_TO_WORK,
    /* NPC_CLIFF */ EVENT_GOODBYE_CLIFF,
    /* NPC_CHEN */ EVENT_NONE,
    /* NPC_CHARLIE */ EVENT_NONE,
    /* NPC_FELICIA */ EVENT_NONE,
    /* NPC_TARO */ EVENT_NONE,
    /* NPC_GANNON */ EVENT_NONE,
    /* NPC_ELIZA */ EVENT_NONE,
    /* NPC_NATHAN */ EVENT_NONE,
    /* NPC_ALISA */ EVENT_GOODBYE_CHURCH_PEOPLE,
    /* NPC_MIRABELLE */ EVENT_NONE,
    /* NPC_REGIS */ EVENT_NONE,
    /* NPC_WADA */ EVENT_NONE,
    /* NPC_HARVEST_GODDESS */ EVENT_NONE,
};
static const EventId npc_return_event_ids[RESIDENT_COUNT] = {
    /* NPC_MARK */ EVENT_WELCOME_BACK_MARK,
    /* NPC_CHELSEA */ EVENT_WELCOME_BACK_CHELSEA,
    /* NPC_VAUGHN */ EVENT_NONE,
    /* NPC_ELLIOT */ EVENT_NONE,
    /* NPC_DENNY */ EVENT_WELCOME_BACK_DENNY,
    /* NPC_SHEA */ EVENT_NONE,
    /* NPC_PIERRE */ EVENT_WELCOME_BACK_PIERRE,
    /* NPC_JULIA */ EVENT_NONE,
    /* NPC_NATALIE */ EVENT_NONE,
    /* NPC_LANNA */ EVENT_WELCOME_BACK_LANNA,
    /* NPC_SABRINA */ EVENT_REGIS_AND_SABRINA_RETURN,
    /* NPC_WITCH_PRINCESS */ EVENT_NONE,
    /* NPC_CHILD_A */ EVENT_NONE,
    /* NPC_CHILD_B */ EVENT_NONE,
    /* NPC_KAREN */ EVENT_TWO_BEST_FRIENDS_BACK_AGAIN,
    /* NPC_POPURI */ EVENT_NONE,
    /* NPC_DR_TRENT */ EVENT_WELCOME_BACK_DOCTOR,
    /* NPC_CLIFF */ EVENT_WELCOME_BACK_CLIFF,
    /* NPC_CHEN */ EVENT_NONE,
    /* NPC_CHARLIE */ EVENT_NONE,
    /* NPC_FELICIA */ EVENT_NONE,
    /* NPC_TARO */ EVENT_NONE,
    /* NPC_GANNON */ EVENT_NONE,
    /* NPC_ELIZA */ EVENT_NONE,
    /* NPC_NATHAN */ EVENT_NONE,
    /* NPC_ALISA */ EVENT_ALISA_AND_NATHAN_BACK_AGAIN,
    /* NPC_MIRABELLE */ EVENT_NONE,
    /* NPC_REGIS */ EVENT_NONE,
    /* NPC_WADA */ EVENT_NONE,
    /* NPC_HARVEST_GODDESS */ EVENT_NONE,
};

// --------------------
// FUNCTIONS
// --------------------

/* Clears the 102 schedules and the residents' maps. */
InhabitantManager::InhabitantManager()
{
    int i;

    for (i = 0; i < NPC_RECORD_COUNT; i++)
        MI_CpuFill8(&slots[i], 0, sizeof(Schedule));
    for (i = 0; i < RESIDENT_COUNT; i++)
        resident_maps[i] = -1;
}

InhabitantManager::~InhabitantManager()
{
    live_list_release();
    slots_release_all();
}

/* Reload every inhabitant's schedule: the one its record saved. */
void InhabitantManager::reload_all_saved()
{
    slots_release_all();
    ScheduleLoader loader;
    loader.load_all_saved();
}

/* Spawn every inhabitant whose current step stands on `map`; the spouse or a child in bed in the
 * player's house is asleep. */
void InhabitantManager::spawn_scheduled(MapId map)
{
    GameDate date;

    game_date_get(&date);
    for (int slot = 0; slot < NPC_RECORD_COUNT; slot++) {
        if (!has_schedule(slot))
            continue;
        Schedule *entry = &slots[static_cast<u32>(slot)];
        bool asleep = false;
        for (int index = 0; index < entry->step_count; index++) {
            ScheduleStep *step = &entry->steps[index];
            if (!is_step_current(slot, entry, index))
                continue;
            if (InhabitantManager::s_instance->is_resident(slot))
                resident_maps[slot - 1] = npc_place_map_get(step->place);
            if (step->place == NPC_PLACE_PLAYER_HOUSE) {
                if (npc_map_place_get(map) != NPC_PLACE_MY_ROOMS)
                    continue;
                asleep = true;
            } else if (step->place == NPC_PLACE_MINE) {
                if (map != MAP_MINEA_ROOM)
                    continue;
            } else if (step->place != npc_map_place_get(map)) {
                continue;
            }
            new Inhabitant(slot, step);
            if (asleep)
                static_cast<Inhabitant *>(InhabitantManager::s_instance->live_find(slot))
                    ->sleep_begin();
            break;
        }
    }
}

/* Release the live inhabitants' pool. */
void InhabitantManager::live_list_release()
{
    ObjectPool *pool = g_object_manager.pool[POOL_INHABITANT];

    if (pool == 0)
        return;
    pool->release_all();
}

/* A touch on a live inhabitant starts its talk event (EVENT_TALK_BASE + id) or, with
 * an item held, its gift reaction (EVENT_GIFT_BASE + id). */
void InhabitantManager::touch_update()
{
    Inhabitant *inhabitant;
    bool holds_item;
    int id;
    ItemClass item_class;
    int reaction;
    AnimalType animal_type;

    if (GameState::instance()->menu_lock == 1) {
        return;
    }
    if (field_scene()->text_box->is_active()) {
        return;
    }
    inhabitant = touch_select();
    if (inhabitant == 0) {
        return;
    }
    if (!inhabitant->walk->can_be_touched()) {
        return;
    }
    player(); /* unused */
    holds_item = !GameState::instance()->held_item.is_empty();
    if (holds_item && field_scene()->field_mode == FIELD_MODE_NONE) {
        id = player()->held_stack()->item_id;
        item_class = (player()->held_stack())->item_class();
        if (item_class == ITEM_CLASS_ANIMAL) {
            switch (id) {
            case ITEM_DOG:
                animal_type = ANIMAL_DOG;
                break;
            case ITEM_CHICK:
                animal_type = ANIMAL_CHICK;
                break;
            case ITEM_CHICKEN:
                animal_type = ANIMAL_CHICKEN;
                break;
            }
            reaction = animal_reaction_get(inhabitant->id, animal_type);
        } else {
            reaction = item_reaction_get(inhabitant->id, id);
        }
        if (reaction == GIFT_TALK_INSTEAD) {
            NPC_EVENT(EVENT_TALK_BASE + inhabitant->id);
        } else {
            NPC_EVENT(EVENT_GIFT_BASE + inhabitant->id);
        }
        return;
    }
    NPC_EVENT(EVENT_TALK_BASE + inhabitant->id);
}

/* The inhabitant under the stylus: none while the player runs an action, rides or a script runs. Of
 * several, the one nearest the viewer (the largest z). */
Inhabitant *InhabitantManager::touch_select()
{
    Inhabitant *hits[INHABITANT_POOL_BLOCKS];
    int left;
    int right;
    int top;
    int bottom;
    int screen_x;
    int screen_y;
    ObjectPool *list;
    int count;
    Inhabitant *inhabitant;
    int nearest_z;
    int i;

    if ((g_touch_flags & TOUCH_PRESSED) == 0)
        return 0;
    if (GameState::instance()->action_running == 1)
        return 0;
    if (player()->on_horseback())
        return 0;
    if (field_scene()->is_running())
        return 0;

    count = 0;
    list = g_object_manager.pool[POOL_INHABITANT];
    for (inhabitant = static_cast<Inhabitant *>(list->live_head->next);
         inhabitant != list->live_head; inhabitant = static_cast<Inhabitant *>(inhabitant->next)) {
        if (inhabitant->walk->can_be_touched()) {
            inhabitant->screen_hit_rectangle(&left, &right, &top, &bottom);
            if (left <= g_touch_x && g_touch_x <= right && top <= g_touch_y &&
                g_touch_y <= bottom) {
                VecFx32 player_pos = *player()->pos();

                world_to_screen(&player_pos, &screen_x, &screen_y); /* unused */
                hits[count] = inhabitant;
                count++;
            }
        }
    }

    inhabitant = 0;
    if (count != 0) {
        nearest_z = 0x80000000;
        for (i = 0; i < count; i++) {
            Inhabitant *hit = hits[i];

            if (hit->pos()->z > nearest_z) {
                nearest_z = hit->pos()->z;
                inhabitant = hit;
            }
        }
    }
    return inhabitant;
}

/* Apply littering friendship penalties for `map_id` to used, present inhabitants selected by the
 * current map (no proximity check). */
void InhabitantManager::litter_penalty_apply(MapId map_id)
{
    int i;
    GameState *game_state = GameState::instance();

    for (i = 0; i < NPC_RECORD_COUNT; i++) {
        if (!InhabitantManager::s_instance->is_used_id(i))
            continue;
        if (game_state->inhabitant_state_get(i) != INHABITANT_PRESENT)
            continue;

        switch (map_id) {
        /* Littering on the ranch, the rice field or any map without a case here costs nothing. */
        case MAP_MOUNTAINTOP_AREA:
        case MAP_MOUNTAIN_AREA:
        case MAP_FOREST_AREA:
        case MAP_WEST_TOWN_AREA:
        case MAP_EAST_TOWN_AREA:
        case MAP_BEACH_AREA:
        case MAP_JUNGLE_AREA:
        case MAP_MEADOW_AREA:
            if (InhabitantManager::s_instance->is_resident(i))
                game_state->inhabitant_friendship_add(i, -THROW_PENALTY_RESIDENT);
            else
                game_state->inhabitant_friendship_add(i, -THROW_PENALTY_VISITOR);
            break;

        case MAP_CHURCH_ROOM:
            if (i == NPC_NATHAN)
                game_state->inhabitant_friendship_add(NPC_NATHAN, -THROW_PENALTY_HOME);
            if (i == NPC_ALISA)
                game_state->inhabitant_friendship_add(NPC_ALISA, -THROW_PENALTY_HOME);
            break;

        case MAP_WITCH_ROOM:
            if (i == NPC_WITCH_PRINCESS)
                game_state->inhabitant_friendship_add(NPC_WITCH_PRINCESS, -THROW_PENALTY_HOME);
            break;

        case MAP_CHEN_SHOP_ROOM:
            if (i == NPC_CHEN)
                game_state->inhabitant_friendship_add(NPC_CHEN, -THROW_PENALTY_HOME);
            if (i == NPC_CHARLIE)
                game_state->inhabitant_friendship_add(NPC_CHARLIE, -THROW_PENALTY_HOME);
            break;

        case MAP_TARO_HOUSE_ROOM:
            if (i == NPC_NATALIE)
                game_state->inhabitant_friendship_add(NPC_NATALIE, -THROW_PENALTY_HOME);
            if (i == NPC_ELLIOT)
                game_state->inhabitant_friendship_add(NPC_ELLIOT, -THROW_PENALTY_HOME);
            if (i == NPC_FELICIA)
                game_state->inhabitant_friendship_add(NPC_FELICIA, -THROW_PENALTY_HOME);
            if (i == NPC_TARO)
                game_state->inhabitant_friendship_add(NPC_TARO, -THROW_PENALTY_HOME);
            if (i == NPC_PIERRE && game_state->marriage_state(i) == COUPLE_WITH_RIVAL &&
                i == NPC_PIERRE)
                game_state->inhabitant_friendship_add(NPC_PIERRE, -THROW_PENALTY_HOME);
            if (i == NPC_JULIA && game_state->marriage_state(i) == COUPLE_WITH_RIVAL &&
                i == NPC_JULIA)
                game_state->inhabitant_friendship_add(NPC_JULIA, -THROW_PENALTY_HOME);
            break;

        case MAP_CARPENTER_ROOM:
            if (i == NPC_GANNON)
                game_state->inhabitant_friendship_add(NPC_GANNON, -THROW_PENALTY_HOME);
            if (i == NPC_ELIZA)
                game_state->inhabitant_friendship_add(NPC_ELIZA, -THROW_PENALTY_HOME);
            break;

        case MAP_ANIMAL_STORE_ROOM:
            if (i == NPC_JULIA)
                game_state->inhabitant_friendship_add(NPC_JULIA, -THROW_PENALTY_HOME);
            if (i == NPC_MIRABELLE)
                game_state->inhabitant_friendship_add(NPC_MIRABELLE, -THROW_PENALTY_HOME);
            if (i == NPC_ELLIOT && game_state->marriage_state(i) == COUPLE_WITH_RIVAL &&
                i == NPC_ELLIOT)
                game_state->inhabitant_friendship_add(NPC_ELLIOT, -THROW_PENALTY_HOME);
            break;

        case MAP_RICH01_ROOM:
        case MAP_RICH02_ROOM:
        case MAP_RICHUP_ROOM:
            if (i == NPC_SABRINA)
                game_state->inhabitant_friendship_add(NPC_SABRINA, -THROW_PENALTY_HOME);
            if (i == NPC_REGIS)
                game_state->inhabitant_friendship_add(NPC_REGIS, -THROW_PENALTY_HOME);
            if (i == NPC_VAUGHN && game_state->marriage_state(i) == COUPLE_WITH_RIVAL &&
                i == NPC_VAUGHN)
                game_state->inhabitant_friendship_add(NPC_VAUGHN, -THROW_PENALTY_HOME);
            break;

        case MAP_GOURMET_ROOM:
            if (i == NPC_PIERRE)
                game_state->inhabitant_friendship_add(NPC_PIERRE, -THROW_PENALTY_HOME);
            if (i == NPC_NATALIE && game_state->marriage_state(i) == COUPLE_WITH_RIVAL &&
                i == NPC_NATALIE)
                game_state->inhabitant_friendship_add(NPC_NATALIE, -THROW_PENALTY_HOME);
            break;

        case MAP_IDOL_ROOM:
            if (i == NPC_LANNA)
                game_state->inhabitant_friendship_add(NPC_LANNA, -THROW_PENALTY_HOME);
            if (i == NPC_DENNY && game_state->marriage_state(i) == COUPLE_WITH_RIVAL &&
                i == NPC_DENNY)
                game_state->inhabitant_friendship_add(NPC_DENNY, -THROW_PENALTY_HOME);
            break;

        case MAP_FISHER_ROOM:
            if (i == NPC_DENNY)
                game_state->inhabitant_friendship_add(NPC_DENNY, -THROW_PENALTY_HOME);
            if (i == NPC_LANNA && game_state->marriage_state(i) == COUPLE_WITH_RIVAL &&
                i == NPC_LANNA)
                game_state->inhabitant_friendship_add(NPC_LANNA, -THROW_PENALTY_HOME);
            break;

        case MAP_TENT_ROOM:
            if (i == NPC_SHEA)
                game_state->inhabitant_friendship_add(NPC_SHEA, -THROW_PENALTY_HOME);
            if (i == NPC_WADA)
                game_state->inhabitant_friendship_add(NPC_WADA, -THROW_PENALTY_HOME);
            break;

        case MAP_MY01_ROOM:
        case MAP_MY02_ROOM:
        case MAP_MY03_ROOM:
        case MAP_MY04_ROOM:
            if (game_state->stat_get(STAT_MARRIED) != 0 && i == game_state->stat_get(STAT_SPOUSE) &&
                i == game_state->stat_get(STAT_SPOUSE))
                game_state->inhabitant_friendship_add(game_state->stat_get(STAT_SPOUSE),
                                                      -THROW_PENALTY_HOME);

            if (game_state->stat_get(STAT_CHILD_BORN) != 0) {
                if (game_state->stat_get(STAT_CHILD_IS_GIRL) == 0) {
                    if (i == NPC_CHILD_A)
                        game_state->inhabitant_friendship_add(NPC_CHILD_A, -THROW_PENALTY_HOME);
                } else {
                    if (i == NPC_CHILD_B)
                        game_state->inhabitant_friendship_add(NPC_CHILD_B, -THROW_PENALTY_HOME);
                }
            }
            break;
        }
    }
}

/* The live inhabitant with `id`, or 0. */
ObjectNode *InhabitantManager::live_find(int id)
{
    ObjectNode *head;
    ObjectNode *node;
    ObjectPool *list;

    list = g_object_manager.pool[POOL_INHABITANT];
    if (list == 0)
        return 0;
    head = (ObjectNode *)list->live_head;
    for (node = head->next; node != head; node = node->next) {
        if (id == static_cast<Inhabitant *>(node)->id)
            return node;
    }
    return 0;
}

/* Copy a loaded schedule entry into slot `index`, with its own copies of the
 * condition ids and the steps. */
void InhabitantManager::slot_install(int index, Schedule *src)
{
    Schedule *dst = &slots[index];

    dst->day_type = src->day_type;
    dst->weather = src->weather;
    dst->marriage = src->marriage;
    dst->cond_count = src->cond_count;
    dst->step_count = src->step_count;

    if (src->cond_count <= 0) {
        dst->cond_ids = 0;
    } else {
        dst->cond_ids = new ("InhabitantManager.cpp(448)") int[src->cond_count];
        MI_CpuCopy8(src->cond_ids, dst->cond_ids, src->cond_count * sizeof(int));
    }

    dst->steps = new ("InhabitantManager.cpp(455)") ScheduleStep[src->step_count];
    MI_CpuCopy8(src->steps, dst->steps, src->step_count * sizeof(ScheduleStep));
}

/* Free slot `index`'s copies. */
void InhabitantManager::slot_release(int index)
{
    if (!InhabitantManager::s_instance->is_used_id(index))
        return;
    if (slots[index].cond_ids != 0) {
        delete[] slots[index].cond_ids;
        slots[index].cond_ids = 0;
    }
    if (slots[index].steps != 0) {
        delete[] slots[index].steps;
        slots[index].steps = 0;
    }
}

void InhabitantManager::slots_release_all()
{
    int i;

    for (i = 0; i < NPC_RECORD_COUNT; i++)
        slot_release(i);
}

/* Inhabitant `id` arrives on the island for the first time: its first day there. */
void InhabitantManager::presence_arrive(int id)
{
    GameState *game_state = GameState::instance();

    game_state->inhabitant_state_set(id, INHABITANT_PRESENT);
    game_state->inhabitant_days_since_contact_set(id, 0);
    game_state->inhabitant_neglect_set(id, 0);
    game_state->inhabitant_days_on_island_set(id, 1);
}

/* Inhabitant `id` leaves the island. Its nights away count down from 30; when it comes back is up
 * to its return conditions (AppearData::return_conds_hold), which may ask that count. */
void InhabitantManager::presence_leave(int id)
{
    GameState *game_state = GameState::instance();

    game_state->inhabitant_state_set(id, INHABITANT_AWAY);
    game_state->inhabitant_away_days_left_set(id, INHABITANT_AWAY_DAYS_MAX);
}

/* Inhabitant `id` comes back to the island. */
void InhabitantManager::presence_return(int id)
{
    GameState *game_state = GameState::instance();

    game_state->inhabitant_state_set(id, INHABITANT_PRESENT);
    game_state->inhabitant_days_since_contact_set(id, 0);
    game_state->inhabitant_neglect_set(id, 0);
    game_state->inhabitant_away_days_left_set(id, INHABITANT_AWAY_DAYS_MAX);
}

/* The night's relationship rules, for every resident and visitor, on the island or not: a talk or a
 * gift restarts the days since contact, else they go up by one; a talk gives its points; without
 * contact the points may drop (NEGLECT_LOSS_CHANCE); a resident's neglect goes down by one after
 * contact, else up. Then the nights left away and the days on the island are counted, today's talk
 * and gift are cleared, and last the player's child grows. */
void InhabitantManager::relationship_daily_update()
{
    GameDate date;
    int i;
    GameState *game_state = GameState::instance();

    game_date_get(&date);

    for (i = 0; i < NPC_RECORD_COUNT; i++) {
        if (!InhabitantManager::s_instance->is_used_id(i))
            continue;

        if (game_state->inhabitant_talked_today(i) || game_state->inhabitant_gift_today(i))
            game_state->inhabitant_days_since_contact_set(i, 0);
        else
            game_state->inhabitant_days_since_contact_inc(i);

        if (InhabitantManager::s_instance->is_resident(i)) {
            if (game_state->inhabitant_talked_today(i))
                game_state->inhabitant_friendship_add(i, RESIDENT_TALK_FRIENDSHIP);

            if (i == game_state->stat_get(STAT_SPOUSE)) {
                if (game_state->inhabitant_days_since_contact_get(i) >= SPOUSE_NEGLECT_DAYS &&
                    rand_percent(NEGLECT_LOSS_CHANCE))
                    game_state->inhabitant_friendship_add(i, -SPOUSE_NEGLECT_LOSS);
            } else if (i != NPC_VAUGHN) { /* Vaughn loses none, except as the spouse */
                if (game_state->inhabitant_days_since_contact_get(i) >= 1 &&
                    rand_percent(NEGLECT_LOSS_CHANCE))
                    game_state->inhabitant_friendship_add(i, -RESIDENT_NEGLECT_LOSS);
            }

            if (game_state->inhabitant_days_since_contact_get(i) == 0)
                game_state->inhabitant_neglect_set(i, game_state->inhabitant_neglect_get(i) - 1);
            else
                game_state->inhabitant_neglect_set(i, game_state->inhabitant_neglect_get(i) + 1);
        } else if (InhabitantManager::s_instance->is_visitor(i)) {
            if (game_state->inhabitant_talked_today(i))
                game_state->inhabitant_friendship_add(i, VISITOR_TALK_FRIENDSHIP);

            if (game_state->inhabitant_days_since_contact_get(i) >= 1 &&
                rand_percent(NEGLECT_LOSS_CHANCE))
                game_state->inhabitant_friendship_add(i, -VISITOR_NEGLECT_LOSS);
        }

        if (game_state->inhabitant_state_get(i) == INHABITANT_AWAY &&
            game_state->inhabitant_away_days_left_get(i) >= 0)
            game_state->inhabitant_away_days_left_set(
                i, game_state->inhabitant_away_days_left_get(i) - 1);

        if (game_state->inhabitant_state_get(i) == INHABITANT_PRESENT)
            game_state->inhabitant_days_on_island_inc(i);

        game_state->inhabitant_talked_today_set(i, 0);
        game_state->inhabitant_talked_here_set(i, 0);
        game_state->inhabitant_gift_today_set(i, 0);
    }

    if (game_state->stat_get(STAT_CHILD_BORN) != 0)
        game_state->child_growth_tick();
}

/* The appear pass (appear.xbb, AppearData.cpp) over every used inhabitant. */
void InhabitantManager::presence_update_all()
{
    AppearData table;
    int i;

    table.load();
    for (i = 0; i < NPC_RECORD_COUNT; i++) {
        if (InhabitantManager::s_instance->is_used_id(i))
            appear_process(&table, i);
    }
}

/* Reload every inhabitant's schedule: today's. */
void InhabitantManager::reload_all_today()
{
    slots_release_all();
    ScheduleLoader loader;
    loader.load_all_today();
}

/* Reload inhabitant `index`'s schedule: today's. */
void InhabitantManager::reload_one_today(NpcId index)
{
    slot_release(index);
    ScheduleLoader loader;
    loader.load_one_today(index);
}

/* Spawn the inhabitant with `model` at (x, z), despawning a live copy. */
void InhabitantManager::spawn_model(int model, int x, int z, s8 facing)
{
    NpcId id;

    id = inhabitant_of_model(model);
    if (InhabitantManager::s_instance->live_find(id) != 0)
        despawn_by_id(id);
    new Inhabitant(model, x, z, facing);
}

/* Despawn the live inhabitant `id`, if any. */
void InhabitantManager::despawn_if_live(int id)
{
    if (InhabitantManager::s_instance->live_find(id) == 0)
        return;
    despawn_by_id(id);
}

/* Whether inhabitant `id` is a marriage candidate: the spouse once married, else the
 * player's gender's five candidates (the dialogue box shows their hearts). */
bool InhabitantManager::is_marriage_candidate(NpcId id)
{
    unsigned int i;
    GameState *game_state = GameState::instance();

    if (game_state->stat_get(STAT_MARRIED) != 0) {
        if (id == game_state->stat_get(STAT_SPOUSE))
            return true;
    } else if (game_state->stat_get(STAT_PLAYER_IS_GIRL) != 0) {
        for (i = 0; i < MARRIAGE_CANDIDATE_COUNT; i++) {
            if (id == candidate_ids_girl[i])
                return true;
        }
    } else {
        for (i = 0; i < MARRIAGE_CANDIDATE_COUNT; i++) {
            if (id == candidate_ids_boy[i])
                return true;
        }
    }
    return false;
}

/* Step `i` of a schedule. */
static inline const ScheduleStep &step_at(const Schedule &entry, int i)
{
    return entry.steps[i];
}

/* The map index (npc_place_map_get) of a present inhabitant's schedule step at the current time
 * (the first step's when none covers it), or -1. A step runs from its time to the next step's, the
 * last one to SCHEDULE_DAY_END_MINUTES (30:00). */
int InhabitantManager::scheduled_map_get(NpcId index)
{
    int now;
    Schedule *schedule;
    Clock *minute_clock;
    Clock *hour_clock;
    int start;
    int end;
    s32 i;

    if (GameState::instance()->inhabitant_state_get(index) != INHABITANT_PRESENT)
        return -1;
    if (!has_schedule(index))
        return -1;
    minute_clock = game_clock_get();
    hour_clock = game_clock_get();
    schedule = &slots[index];
    now = hour_clock->hour * MINUTES_PER_HOUR + minute_clock->minute;
    for (i = 0; i < schedule->step_count; i++) {
        start = schedule->steps[i].time.hour * MINUTES_PER_HOUR + schedule->steps[i].time.minute;
        if (i >= schedule->step_count - 1)
            end = SCHEDULE_DAY_END_MINUTES;
        else
            end = schedule->steps[i + 1].time.hour * MINUTES_PER_HOUR +
                  schedule->steps[i + 1].time.minute;
        /* BUG: no wrap past midnight, unlike is_step_current. A step that runs past midnight
         * (Vaughn's Thursday Beach, 18:00 to 1:00) never matches, so a later step or the first
         * one answers, and from 0:00 until the day's first step the first one answers too. Doors
         * and heart events then look for the inhabitant in the wrong place: Vaughn's Yellow Heart
         * event 4 does not play on a Thursday evening. */
        if (start <= now && now < end)
            return npc_place_map_get(step_at(*schedule, i).place);
    }
    return npc_place_map_get(schedule->steps[0].place);
}

/* The map index the schedule put resident `id` (1..30) on when the map was last loaded, -1 none
 * (scheduled_map_get asks for now). */
int InhabitantManager::resident_map_get(int id)
{
    return resident_maps[id - 1];
}

/* Whether `id` is a resident or a visitor. */
bool InhabitantManager::is_used_id(int id)
{
    return is_resident(id) || is_visitor(id);
}

/* The 30 residents, NPC_MARK..NPC_HARVEST_GODDESS, and the event models that stand for them,
 * NPC_PLAYER_M.. */
bool InhabitantManager::is_resident(int id)
{
    if (id >= NPC_MARK && id < NPC_NOE)
        return true;
    if (id >= NPC_PLAYER_M && id <= NPC_FALSE_WITCH_PRINCESS)
        return true;
    return false;
}

/* The visitors are ids 31..100. */
bool InhabitantManager::is_visitor(int id)
{
    if (id >= NPC_NOE && id < NPC_HORSE)
        return true;
    return false;
}

/* Whether `id` has a schedule: a resident or a visitor, but not the Harvest Goddess, Noe or an
 * event model. */
bool InhabitantManager::has_schedule(int id)
{
    if (!is_used_id(id))
        return false;
    if (id == NPC_HARVEST_GODDESS)
        return false;
    if (id == NPC_NOE)
        return false;
    if (id >= NPC_PLAYER_M && id <= NPC_FALSE_WITCH_PRINCESS)
        return false;
    return true;
}

/* Whether inhabitant `id`'s own model starts with the sleeping poses: the candidates, Shea and the
 * Witch Princess. set_action_anim doesn't ask for the event models in the list, whose poses it has
 * in a table; the player's child, who has the poses from toddler on, it tests itself. */
bool InhabitantManager::has_sleep_set(int id)
{
    switch (id) {
    case NPC_MARK:
    case NPC_CHELSEA:
    case NPC_VAUGHN:
    case NPC_ELLIOT:
    case NPC_DENNY:
    case NPC_SHEA:
    case NPC_PIERRE:
    case NPC_JULIA:
    case NPC_NATALIE:
    case NPC_LANNA:
    case NPC_SABRINA:
    case NPC_WITCH_PRINCESS:
    case NPC_PLAYER_M:
    case NPC_PLAYER_M_RUN:
    case NPC_PLAYER_M_TOOL:
    case NPC_PLAYER_M_RAISE:
    case NPC_PLAYER_W:
    case NPC_PLAYER_W_RUN:
    case NPC_PLAYER_W_TOOL:
    case NPC_PLAYER_W_RAISE:
    case NPC_PLAYER_W_DANCE:
    case NPC_FALSE_ELLIOT:
    case NPC_FALSE_DENNY:
    case NPC_FALSE_SHEA:
    case NPC_FALSE_PIERRE:
    case NPC_FALSE_PIERRE2:
    case NPC_FALSE_JULIA:
    case NPC_FALSE_JULIA2:
    case NPC_FALSE_NATALIE:
    case NPC_FALSE_NATALIE2:
    case NPC_FALSE_LANNA:
    case NPC_FALSE_LANNA2:
    case NPC_FALSE_SABRINA:
    case NPC_FALSE_SABRINA2:
    case NPC_FALSE_WITCH_PRINCESS:
        return true;
    }
    return false;
}

/* Which of its group's palettes a visitor wears; 0 for the other ids. */
int InhabitantManager::visitor_palette(int id)
{
    int palette = 0;

    if (id >= NPC_NOE && id < NPC_HORSE)
        palette = (unsigned int)(id - NPC_NOE) % VISITOR_PALETTES;
    return palette;
}

/* The cell set ids of NPC_PLAYER_M_TOOL and NPC_PLAYER_W_TOOL, which differ by cell; 0 for any
 * other id. */
const int *InhabitantManager::cell_set_ids(int id)
{
    return npc_cell_set_ids_get(id);
}

/* Whether inhabitant `id` casts the larger ground shadow (Inhabitant::build_model's
 * ActorShadow kind 1); the player's child, the Harvest Sprites and the visitors' babies
 * cast the small one. */
bool InhabitantManager::has_large_shadow(int id)
{
    if (id == NPC_CHILD_A || id == NPC_CHILD_B || (id >= NPC_NOE && id <= NPC_MANFRED) ||
        (id >= NPC_EMMA && id <= NPC_BROOK))
        return false;
    return true;
}

/* The field scene. */
FieldScene *InhabitantManager::field_scene()
{
    return static_cast<FieldScene *>(g_scene_pool_table[WORLD_SCENE_FIELD]->live_head->next);
}

/* The player on the field. */
Player *InhabitantManager::player()
{
    return static_cast<Player *>(g_object_manager.pool[POOL_PLAYER_USER]->live_head->next);
}

/* A schedule step runs until the next step starts, or until 6:00 for the last step. A window can
 * cross midnight. Equal start and end times cover the full day. `unused` (the caller's slot) is not
 * read. */
bool InhabitantManager::is_step_current(int unused, Schedule *entry, int i)
{
    const Clock *minute_clock = game_clock_get();
    const Clock *hour_clock = game_clock_get();
    int now = minute_clock->minute + hour_clock->hour * MINUTES_PER_HOUR;
    const ScheduleStep *steps = entry->steps;
    int start = steps[i].time.hour * MINUTES_PER_HOUR + steps[i].time.minute;
    int end;
    if (i < entry->step_count - 1) {
        const ScheduleStep &next = (steps + i)[1];
        end = next.time.hour * MINUTES_PER_HOUR + next.time.minute;
    } else {
        end = DAY_START_HOUR * MINUTES_PER_HOUR;
    }
    if (start < end) {
        if (now < start || end <= now)
            return false;
    } else if (start > end) {
        if (now < start && end <= now)
            return false;
    }
    return true;
}

/* Delete the live inhabitant `id`, if it is in the live list. */
void InhabitantManager::despawn_by_id(int id)
{
    ObjectNode *node;
    ObjectPool *pool;
    ObjectNode *live;
    ObjectNode *sentinel;
    ObjectNode *prev;

    node = InhabitantManager::s_instance->live_find(id);
    pool = g_object_manager.pool[POOL_INHABITANT];
    sentinel = (ObjectNode *)pool->live_head;
    live = sentinel->next;
    if (live == sentinel)
        return;
    for (;;) {
        if (node == live) {
            prev = live->prev;
            delete prev->next;
            return;
        }
        live = live->next;
        if (live == sentinel)
            return;
    }
}

/* The appear.xbb rules for inhabitant `id` by its presence: whether it arrives,
 * leaves or returns; a resident with a morning scene for the change queues the
 * scene (it plays the change) instead of changing its presence. */
void InhabitantManager::appear_process(AppearData *appear, int id)
{
    GameState *state = GameState::instance();

    switch (state->inhabitant_state_get(id)) {
    case INHABITANT_NOT_COME:
        if (!appear->arrive_conds_hold(id))
            return;
        if (InhabitantManager::s_instance->is_resident(id)) {
            if (npc_arrival_event_ids[id - 1] != EVENT_NONE) {
                state->morning_event_add(npc_arrival_event_ids[id - 1]);
                return;
            }
        } else {
            switch (id) {
            case NPC_VANESSA:
                state->stat_set(STAT_HOTEL_STAGE, DEVELOPMENT_BUILT);
                break;
            case NPC_LUKE:
                state->stat_set(STAT_DINER_STAGE, DEVELOPMENT_BUILT);
                break;
            case NPC_SEAN:
                state->stat_set(STAT_INN_STAGE, DEVELOPMENT_BUILT);
                break;
            case NPC_MADELYNN:
                state->stat_set(STAT_CAFE_STAGE, DEVELOPMENT_BUILT);
                break;
            }
        }
        presence_arrive(id);
        return;

    case INHABITANT_PRESENT:
        if (InhabitantManager::s_instance->is_resident(id)) {
            if (state->engagement_state(id) != COUPLE_NONE)
                return;
            if (state->marriage_state(id) != COUPLE_NONE)
                return;
        }
        if (!appear->leave_conds_hold(id))
            return;
        /* BUG: the engagement is asked only here, when the goodbye scene is queued, and the scene
         * does not ask again. When another scene goes first that morning the goodbye waits a day or
         * more, and someone who gets engaged meanwhile still leaves. The wedding is held all the
         * same, and the player's new spouse is away from the island. */
        if (InhabitantManager::s_instance->is_resident(id)) {
            if (npc_departure_event_ids[id - 1] != EVENT_NONE) {
                state->morning_event_add(npc_departure_event_ids[id - 1]);
                return;
            }
        }
        presence_leave(id);
        return;

    case INHABITANT_AWAY:
        /* BUG: only the wives of the four rival couples wait here until the couple returns with the
         * baby. Pierre and Denny come back alone the morning after they left for the birth when
         * their own return rule holds (a dish cooked, 50 fish shipped this season). */
        if (id == NPC_JULIA) {
            if (state->stat_get(STAT_RIVAL_EVENTS_ELLIOT_JULIA + RIVAL_LEFT_FOR_BIRTH) != 0 &&
                state->stat_get(STAT_RIVAL_ELLIOT_JULIA_RETURNED) == 0)
                return;
        } else if (id == NPC_NATALIE) {
            if (state->stat_get(STAT_RIVAL_EVENTS_PIERRE_NATALIE + RIVAL_LEFT_FOR_BIRTH) != 0 &&
                state->stat_get(STAT_RIVAL_PIERRE_NATALIE_RETURNED) == 0)
                return;
        } else if (id == NPC_LANNA) {
            if (state->stat_get(STAT_RIVAL_EVENTS_DENNY_LANNA + RIVAL_LEFT_FOR_BIRTH) != 0 &&
                state->stat_get(STAT_RIVAL_DENNY_LANNA_RETURNED) == 0)
                return;
        } else if (id == NPC_SABRINA) {
            if (state->stat_get(STAT_RIVAL_EVENTS_VAUGHN_SABRINA + RIVAL_LEFT_FOR_BIRTH) != 0 &&
                state->stat_get(STAT_RIVAL_VAUGHN_SABRINA_RETURNED) == 0)
                return;
        }
        if (!appear->return_conds_hold(id))
            return;
        if (InhabitantManager::s_instance->is_resident(id)) {
            if (npc_return_event_ids[id - 1] != EVENT_NONE) {
                state->morning_event_add(npc_return_event_ids[id - 1]);
                return;
            }
        }
        presence_return(id);
        return;
    }
}
