/* animal_actor.cpp: the animals' actor AnimalActor (game/animals/animal_actor.hpp). */
#include "game/animals/animal_actor.hpp"

#include <nitro/fx/fx_vec.h>

#include "common/animal_types.hpp"
#include "common/effect_ids.hpp"
#include "common/event_ids.hpp"
#include "common/game_stat_ids.hpp"
#include "common/sound_labels.hpp"

#include "game/animals/animal_manager.hpp"
#include "game/animals/animal_record.hpp"
#include "game/animals/field_actor.hpp"
#include "game/animals/field_actor_step.hpp"
#include "game/field/Game.hpp"
#include "game/field/map3d.hpp"
#include "game/game_state/game_state.hpp"
#include "game/game_state/records_object.hpp"
#include "game/items/item_containers.hpp"
#include "game/player/PlayerUser.hpp"

// --------------------
// CONSTANTS
// --------------------

/* A choice's length (IdleDelayLevel), short for animal_idle_pose_choices: a random number of
 * seconds in the named range. */
enum IdleSeconds {
    S1_3 = IDLE_DELAY_1_3S,
    S2_4 = IDLE_DELAY_2_4S,
    S3_5 = IDLE_DELAY_3_5S,
    S5_10 = IDLE_DELAY_5_10S,
    S10_15 = IDLE_DELAY_10_15S,
    S15_20 = IDLE_DELAY_15_20S,
    NO = IDLE_DELAY_NONE
};

// --------------------
// DATA
// --------------------

/* The per-type tables. */
const u32 animal_kind_actor_counts[ANIMAL_KINDS] = {
    /* ANIMAL_KIND_BARN */ 12,
    /* ANIMAL_KIND_COOP */ 12,
    /* ANIMAL_KIND_PETS */ 2,
    /* ANIMAL_KIND_STRAYDOG */ 1,
    /* ANIMAL_KIND_CRITTERS */ 10,
};

const AnimalPoseInfo animal_pose_info[ANIMAL_POSE_COUNT] = {
    /* the distance walked in a frame, whether the animal is lying */
    /* ANIMAL_POSE_STAND */ {0, 0},
    /* ANIMAL_POSE_LIE_DOWN */ {0, 0},
    /* ANIMAL_POSE_LYING */ {0, 1},
    /* ANIMAL_POSE_GET_UP */ {0, 0},
    /* ANIMAL_POSE_WALK */ {FX32_CONST(0.25), 0},
    /* ANIMAL_POSE_RUN */ {FX32_ONE, 0},
    /* ANIMAL_POSE_EAT */ {0, 0},
    /* ANIMAL_POSE_SLEEP */ {0, 1},
    /* ANIMAL_POSE_ATTACK */ {0, 0},
};

const int animal_type_cry_streams[ANIMAL_TYPE_COUNT] = {
    /* ANIMAL_CHICK */ STRM_HEN_S,
    /* ANIMAL_CHICKEN */ STRM_HEN_CRY,
    /* ANIMAL_CALF */ STRM_COW_CRY,
    /* ANIMAL_COW */ STRM_COW_CRY,
    /* ANIMAL_COW_PREGNANT */ STRM_COW_CRY,
    /* ANIMAL_LAMB */ STRM_SHEEP_CRY,
    /* ANIMAL_SHEEP */ STRM_SHEEP_CRY,
    /* ANIMAL_SHEEP_NAKED */ STRM_SHEEP_CRY,
    /* ANIMAL_SHEEP_PREGNANT */ STRM_SHEEP_CRY,
    /* ANIMAL_DOG */ STRM_DOG_CRY,
    /* ANIMAL_HORSE */ STRM_HORSE_CRY,
    /* ANIMAL_BUTTERFLY */ 0,
    /* ANIMAL_CICADA */ 0,
    /* ANIMAL_FIREFLY */ 0,
    /* ANIMAL_DRAGONFLY */ 0,
    /* ANIMAL_DRAGONFLY_RED */ 0,
    /* ANIMAL_FROG */ 0,
    /* ANIMAL_WILD_DOG */ STRM_DOG_CRY,
};
const int animal_type_sound_streams[ANIMAL_TYPE_COUNT] = {
    /* ANIMAL_CHICK */ STRM_HEN_S,
    /* ANIMAL_CHICKEN */ STRM_HEN_CACKLE,
    /* ANIMAL_CALF */ STRM_COW_MOO,
    /* ANIMAL_COW */ STRM_COW_MOO,
    /* ANIMAL_COW_PREGNANT */ STRM_COW_MOO,
    /* ANIMAL_LAMB */ STRM_SHEEP_BLEAT,
    /* ANIMAL_SHEEP */ STRM_SHEEP_BLEAT,
    /* ANIMAL_SHEEP_NAKED */ STRM_SHEEP_BLEAT,
    /* ANIMAL_SHEEP_PREGNANT */ STRM_SHEEP_BLEAT,
    /* ANIMAL_DOG */ STRM_DOG_BARK,
    /* ANIMAL_HORSE */ STRM_HORSE_NEIGH,
    /* ANIMAL_BUTTERFLY */ 0,
    /* ANIMAL_CICADA */ 0,
    /* ANIMAL_FIREFLY */ 0,
    /* ANIMAL_DRAGONFLY */ 0,
    /* ANIMAL_DRAGONFLY_RED */ 0,
    /* ANIMAL_FROG */ 0,
    /* ANIMAL_WILD_DOG */ STRM_DOG_BARK,
};
const AnimalKind animal_type_kinds[ANIMAL_TYPE_COUNT] = {
    /* ANIMAL_CHICK */ ANIMAL_KIND_COOP,
    /* ANIMAL_CHICKEN */ ANIMAL_KIND_COOP,
    /* ANIMAL_CALF */ ANIMAL_KIND_BARN,
    /* ANIMAL_COW */ ANIMAL_KIND_BARN,
    /* ANIMAL_COW_PREGNANT */ ANIMAL_KIND_BARN,
    /* ANIMAL_LAMB */ ANIMAL_KIND_BARN,
    /* ANIMAL_SHEEP */ ANIMAL_KIND_BARN,
    /* ANIMAL_SHEEP_NAKED */ ANIMAL_KIND_BARN,
    /* ANIMAL_SHEEP_PREGNANT */ ANIMAL_KIND_BARN,
    /* ANIMAL_DOG */ ANIMAL_KIND_PETS,
    /* ANIMAL_HORSE */ ANIMAL_KIND_PETS,
    /* ANIMAL_BUTTERFLY */ ANIMAL_KIND_CRITTERS,
    /* ANIMAL_CICADA */ ANIMAL_KIND_CRITTERS,
    /* ANIMAL_FIREFLY */ ANIMAL_KIND_CRITTERS,
    /* ANIMAL_DRAGONFLY */ ANIMAL_KIND_CRITTERS,
    /* ANIMAL_DRAGONFLY_RED */ ANIMAL_KIND_CRITTERS,
    /* ANIMAL_FROG */ ANIMAL_KIND_CRITTERS,
    /* ANIMAL_WILD_DOG */ ANIMAL_KIND_STRAYDOG,
};
const AnimalShadowType animal_type_shadows[ANIMAL_TYPE_COUNT] = {
    /* ANIMAL_CHICK */ ANIMAL_SHADOW_EFFECT,
    /* ANIMAL_CHICKEN */ ANIMAL_SHADOW_EFFECT,
    /* ANIMAL_CALF */ ANIMAL_SHADOW_CELL,
    /* ANIMAL_COW */ ANIMAL_SHADOW_CELL,
    /* ANIMAL_COW_PREGNANT */ ANIMAL_SHADOW_CELL,
    /* ANIMAL_LAMB */ ANIMAL_SHADOW_CELL,
    /* ANIMAL_SHEEP */ ANIMAL_SHADOW_CELL,
    /* ANIMAL_SHEEP_NAKED */ ANIMAL_SHADOW_CELL,
    /* ANIMAL_SHEEP_PREGNANT */ ANIMAL_SHADOW_CELL,
    /* ANIMAL_DOG */ ANIMAL_SHADOW_CELL,
    /* ANIMAL_HORSE */ ANIMAL_SHADOW_CELL,
    /* ANIMAL_BUTTERFLY */ ANIMAL_SHADOW_EFFECT,
    /* ANIMAL_CICADA */ ANIMAL_SHADOW_NONE,
    /* ANIMAL_FIREFLY */ ANIMAL_SHADOW_NONE,
    /* ANIMAL_DRAGONFLY */ ANIMAL_SHADOW_EFFECT,
    /* ANIMAL_DRAGONFLY_RED */ ANIMAL_SHADOW_EFFECT,
    /* ANIMAL_FROG */ ANIMAL_SHADOW_EFFECT,
    /* ANIMAL_WILD_DOG */ ANIMAL_SHADOW_CELL,
};
const int animal_type_motion_cell_counts[ANIMAL_TYPE_COUNT] = {
    /* ANIMAL_CHICK */ 3,
    /* ANIMAL_CHICKEN */ 6,
    /* ANIMAL_CALF */ 7,
    /* ANIMAL_COW */ 7,
    /* ANIMAL_COW_PREGNANT */ 7,
    /* ANIMAL_LAMB */ 7,
    /* ANIMAL_SHEEP */ 7,
    /* ANIMAL_SHEEP_NAKED */ 7,
    /* ANIMAL_SHEEP_PREGNANT */ 7,
    /* ANIMAL_DOG */ 9,
    /* ANIMAL_HORSE */ 4,
    /* ANIMAL_BUTTERFLY */ 2,
    /* ANIMAL_CICADA */ 1,
    /* ANIMAL_FIREFLY */ 1,
    /* ANIMAL_DRAGONFLY */ 2,
    /* ANIMAL_DRAGONFLY_RED */ 2,
    /* ANIMAL_FROG */ 2,
    /* ANIMAL_WILD_DOG */ 3,
};
const int animal_type_effect_heights[ANIMAL_TYPE_COUNT] = {
    /* ANIMAL_CHICK */ 6,
    /* ANIMAL_CHICKEN */ 6,
    /* ANIMAL_CALF */ 9,
    /* ANIMAL_COW */ 12,
    /* ANIMAL_COW_PREGNANT */ 12,
    /* ANIMAL_LAMB */ 9,
    /* ANIMAL_SHEEP */ 12,
    /* ANIMAL_SHEEP_NAKED */ 12,
    /* ANIMAL_SHEEP_PREGNANT */ 12,
    /* ANIMAL_DOG */ 6,
    /* ANIMAL_HORSE */ 12,
    /* ANIMAL_BUTTERFLY */ 6,
    /* ANIMAL_CICADA */ 6,
    /* ANIMAL_FIREFLY */ 6,
    /* ANIMAL_DRAGONFLY */ 6,
    /* ANIMAL_DRAGONFLY_RED */ 6,
    /* ANIMAL_FROG */ 6,
    /* ANIMAL_WILD_DOG */ 6,
};
const int animal_type_shadow_kinds[ANIMAL_TYPE_COUNT] = {
    /* ANIMAL_CHICK */ 0,
    /* ANIMAL_CHICKEN */ 0,
    /* ANIMAL_CALF */ 0,
    /* ANIMAL_COW */ 0,
    /* ANIMAL_COW_PREGNANT */ 0,
    /* ANIMAL_LAMB */ 0,
    /* ANIMAL_SHEEP */ 0,
    /* ANIMAL_SHEEP_NAKED */ 0,
    /* ANIMAL_SHEEP_PREGNANT */ 0,
    /* ANIMAL_DOG */ 0,
    /* ANIMAL_HORSE */ 0,
    /* ANIMAL_BUTTERFLY */ 0,
    /* ANIMAL_CICADA */ 0,
    /* ANIMAL_FIREFLY */ 0,
    /* ANIMAL_DRAGONFLY */ 0,
    /* ANIMAL_DRAGONFLY_RED */ 0,
    /* ANIMAL_FROG */ 0,
    /* ANIMAL_WILD_DOG */ 0,
};

/* The poses: STAND, LIE_DOWN, LYING, GET_UP, WALK, RUN, EAT, SLEEP, ATTACK. */
const s32 animal_pose_sequences[ANIMAL_TYPE_COUNT][ANIMAL_POSE_COUNT] = {
    /* ANIMAL_CHICK */ {1, -1, -1, -1, 2, 2, 0, 1, -1},
    /* ANIMAL_CHICKEN */ {4, 1, 2, 3, 5, 5, 0, 2, -1},
    /* ANIMAL_CALF */ {5, 1, 2, 4, 6, 6, 0, 3, -1},
    /* ANIMAL_COW */ {5, 1, 2, 4, 6, 6, 0, 3, -1},
    /* ANIMAL_COW_PREGNANT */ {5, 1, 2, 4, 6, 6, 0, 3, -1},
    /* ANIMAL_LAMB */ {5, 1, 2, 4, 6, 6, 0, 3, -1},
    /* ANIMAL_SHEEP */ {5, 1, 2, 4, 6, 6, 0, 3, -1},
    /* ANIMAL_SHEEP_NAKED */ {5, 1, 2, 4, 6, 6, 0, 3, -1},
    /* ANIMAL_SHEEP_PREGNANT */ {5, 1, 2, 4, 6, 6, 0, 3, -1},
    /* ANIMAL_DOG */ {7, 3, 4, 6, 8, 2, 1, 5, 0},
    /* ANIMAL_HORSE */ {2, -1, -1, -1, 3, 1, 0, -1, -1},
    /* ANIMAL_BUTTERFLY */ {0, -1, -1, -1, 1, -1, -1, -1, -1},
    /* ANIMAL_CICADA */ {0, -1, -1, -1, -1, -1, -1, -1, -1},
    /* ANIMAL_FIREFLY */ {0, -1, -1, -1, -1, -1, -1, -1, -1},
    /* ANIMAL_DRAGONFLY */ {0, -1, -1, -1, 1, -1, -1, -1, -1},
    /* ANIMAL_DRAGONFLY_RED */ {0, -1, -1, -1, 1, -1, -1, -1, -1},
    /* ANIMAL_FROG */ {0, -1, -1, -1, 1, -1, -1, -1, -1},
    /* ANIMAL_WILD_DOG */ {1, -1, -1, -1, 2, 2, -1, -1, 0},
};

const AnimalPoseId animal_idle_pose_modes[IDLE_CHOICES] = {
    /* IDLE_STAND */ ANIMAL_POSE_STAND,
    /* IDLE_WALK */ ANIMAL_POSE_WALK,
    /* IDLE_WALK_TO_FOOD */ ANIMAL_POSE_WALK,
    /* IDLE_RUN */ ANIMAL_POSE_RUN,
    /* IDLE_EAT */ ANIMAL_POSE_EAT,
    /* IDLE_LIE */ ANIMAL_POSE_LYING,
    /* IDLE_SLEEP */ ANIMAL_POSE_SLEEP,
};

/* What each animal type does when idle, by day and by night, well and sick: the chance in percent
 * and the length of stand, walk, walk to the food, run, eat, lie and sleep (IdleChoice). */
const IdlePoseChoice
    animal_idle_pose_choices[ANIMAL_TYPE_COUNT][IDLE_POSE_TIMES][IDLE_POSE_HEALTH][IDLE_CHOICES] = {
        /* ANIMAL_CHICK */ {
            {{{10, S1_3}, {40, S2_4}, {20, S3_5}, {0, NO}, {30, S1_3}, {0, NO}, {0, NO}},
             {{60, S5_10}, {10, S1_3}, {10, S1_3}, {0, NO}, {20, S1_3}, {0, NO}, {0, NO}}},
            {{{10, S1_3}, {10, S1_3}, {10, S3_5}, {0, NO}, {0, NO}, {0, NO}, {70, S5_10}},
             {{0, NO}, {0, NO}, {20, S3_5}, {0, NO}, {0, NO}, {0, NO}, {80, S5_10}}},
        },
        /* ANIMAL_CHICKEN */
        {
            {{{10, S1_3}, {20, S2_4}, {20, S3_5}, {0, NO}, {20, S1_3}, {30, S5_10}, {0, NO}},
             {{20, S5_10}, {10, S2_4}, {0, NO}, {0, NO}, {10, S1_3}, {60, S10_15}, {0, NO}}},
            {{{10, S1_3}, {0, NO}, {10, S1_3}, {0, NO}, {0, NO}, {10, S1_3}, {70, S5_10}},
             {{0, NO}, {0, NO}, {20, S3_5}, {0, NO}, {0, NO}, {0, NO}, {80, S10_15}}},
        },
        /* ANIMAL_CALF */
        {
            {{{10, S1_3}, {20, S2_4}, {30, S3_5}, {0, NO}, {20, S1_3}, {20, S10_15}, {0, NO}},
             {{0, NO}, {10, S2_4}, {20, S3_5}, {0, NO}, {0, NO}, {70, S15_20}, {0, NO}}},
            {{{0, NO}, {10, S2_4}, {10, S3_5}, {0, NO}, {0, NO}, {0, NO}, {80, S10_15}},
             {{0, NO}, {0, NO}, {10, S3_5}, {0, NO}, {0, NO}, {0, NO}, {90, S15_20}}},
        },
        /* ANIMAL_COW */
        {
            {{{15, S1_3}, {10, S2_4}, {20, S3_5}, {0, NO}, {20, S1_3}, {35, S10_15}, {0, NO}},
             {{0, NO}, {10, S2_4}, {20, S3_5}, {0, NO}, {0, NO}, {70, S15_20}, {0, NO}}},
            {{{0, NO}, {10, S2_4}, {10, S3_5}, {0, NO}, {0, NO}, {0, NO}, {80, S10_15}},
             {{0, NO}, {0, NO}, {10, S3_5}, {0, NO}, {0, NO}, {0, NO}, {90, S15_20}}},
        },
        /* ANIMAL_COW_PREGNANT */
        {
            {{{10, S10_15}, {0, NO}, {0, NO}, {0, NO}, {20, S1_3}, {70, S15_20}, {0, NO}},
             {{10, S10_15}, {0, NO}, {0, NO}, {0, NO}, {10, S1_3}, {80, S15_20}, {0, NO}}},
            {{{10, S10_15}, {0, NO}, {0, NO}, {0, NO}, {0, NO}, {10, S15_20}, {80, S15_20}},
             {{0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}, {10, S15_20}, {90, S15_20}}},
        },
        /* ANIMAL_LAMB */
        {
            {{{10, S1_3}, {30, S2_4}, {30, S3_5}, {0, NO}, {10, S1_3}, {20, S10_15}, {0, NO}},
             {{0, NO}, {10, S2_4}, {10, S3_5}, {0, NO}, {10, S1_3}, {70, S15_20}, {0, NO}}},
            {{{0, NO}, {10, S2_4}, {10, S3_5}, {0, NO}, {0, NO}, {0, NO}, {80, S10_15}},
             {{0, NO}, {0, NO}, {10, S3_5}, {0, NO}, {0, NO}, {0, NO}, {90, S15_20}}},
        },
        /* ANIMAL_SHEEP */
        {
            {{{15, S1_3}, {15, S2_4}, {30, S3_5}, {0, NO}, {20, S1_3}, {20, S10_15}, {0, NO}},
             {{0, NO}, {10, S2_4}, {20, S3_5}, {0, NO}, {0, NO}, {70, S15_20}, {0, NO}}},
            {{{0, NO}, {10, S2_4}, {10, S3_5}, {0, NO}, {0, NO}, {0, NO}, {80, S10_15}},
             {{0, NO}, {0, NO}, {10, S3_5}, {0, NO}, {0, NO}, {0, NO}, {90, S15_20}}},
        },
        /* ANIMAL_SHEEP_NAKED */
        {
            {{{10, S1_3}, {50, S2_4}, {10, S3_5}, {0, NO}, {15, S1_3}, {15, S10_15}, {0, NO}},
             {{20, S1_3}, {20, S2_4}, {10, S3_5}, {0, NO}, {0, NO}, {50, S15_20}, {0, NO}}},
            {{{0, NO}, {10, S2_4}, {10, S3_5}, {0, NO}, {0, NO}, {0, NO}, {80, S10_15}},
             {{0, NO}, {0, NO}, {10, S3_5}, {0, NO}, {0, NO}, {0, NO}, {90, S15_20}}},
        },
        /* ANIMAL_SHEEP_PREGNANT */
        {
            {{{20, S10_15}, {0, NO}, {0, NO}, {0, NO}, {50, S1_3}, {30, S15_20}, {0, NO}},
             {{15, S10_15}, {0, NO}, {0, NO}, {0, NO}, {15, S1_3}, {70, S15_20}, {0, NO}}},
            {{{0, NO}, {0, NO}, {0, NO}, {0, NO}, {20, S1_3}, {10, S10_15}, {70, S15_20}},
             {{0, NO}, {0, NO}, {0, NO}, {0, NO}, {10, S1_3}, {10, S15_20}, {80, S15_20}}},
        },
        /* ANIMAL_DOG */
        {
            {{{10, S1_3}, {20, S2_4}, {20, S3_5}, {20, S2_4}, {10, S1_3}, {20, S10_15}, {0, NO}},
             {{0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}}},
            {{{0, NO}, {10, S2_4}, {0, NO}, {0, NO}, {0, NO}, {20, S10_15}, {70, S10_15}},
             {{0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}}},
        },
        /* ANIMAL_HORSE */
        {
            {{{20, S1_3}, {10, S2_4}, {20, S3_5}, {40, S2_4}, {10, S1_3}, {0, NO}, {0, NO}},
             {{0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}}},
            {{{40, S1_3}, {20, S2_4}, {20, S3_5}, {10, S2_4}, {10, S1_3}, {0, NO}, {0, NO}},
             {{0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}}},
        },
        /* ANIMAL_BUTTERFLY */
        {
            {{{0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}},
             {{0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}}},
            {{{0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}},
             {{0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}}},
        },
        /* ANIMAL_CICADA */
        {
            {{{0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}},
             {{0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}}},
            {{{0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}},
             {{0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}}},
        },
        /* ANIMAL_FIREFLY */
        {
            {{{0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}},
             {{0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}}},
            {{{0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}},
             {{0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}}},
        },
        /* ANIMAL_DRAGONFLY */
        {
            {{{0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}},
             {{0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}}},
            {{{0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}},
             {{0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}}},
        },
        /* ANIMAL_DRAGONFLY_RED */
        {
            {{{0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}},
             {{0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}}},
            {{{0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}},
             {{0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}}},
        },
        /* ANIMAL_FROG */
        {
            {{{0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}},
             {{0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}}},
            {{{0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}},
             {{0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}}},
        },
        /* ANIMAL_WILD_DOG */
        {
            {{{0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}},
             {{0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}}},
            {{{0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}},
             {{0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}, {0, NO}}},
        },
};

// --------------------
// FUNCTIONS
// --------------------

AnimalActor::AnimalActor(AnimalRecord *animal)
    : AnimalActorBase(animal), idle(this), hit_behavior(this), follow(this), approach(this)
{
    selector.assign(BEHAVIOR_IDLE, &idle);
    selector.assign(BEHAVIOR_HIT, &hit_behavior);
    selector.assign(BEHAVIOR_FOLLOW, &follow);
    selector.assign(BEHAVIOR_APPROACH, &approach);
    selector.select(BEHAVIOR_IDLE, 0);
    wild_dog_target_add();
    /* BUG: a chicken carried out of the coop can be bitten in the farmer's arms. A new actor joins
     * the wild dog's targets, and a held one is then picked up without being taken off them;
     * picking up an animal on the Ranch itself does take it off (action_handler). It is bitten
     * (bite_penalty) until the player goes away, the dog gives up or it is stressed or sick. */
    if (animal->marks[ANIMAL_MARK_HELD] != 0) {
        pick_up();
        follow.set_pose(0);
    }
}

AnimalActor::~AnimalActor()
{
    wild_dog_target_remove();
}

bool AnimalActor::action_handler()
{
    bool done = false;
    AnimalRecord *animal = record;
    Player *player = AnimalManager::instance()->scene->player;
    bool has_item;

    if (animal->offered_minigame() == ANIMAL_MINIGAME_PETTING) {
        if (minigame_icon_visible) {
            has_item = (!GameState::instance()->held_item.is_empty());
            if (has_item) {
                player_face_toward();
                action_event(EVENT_PET_ITEM_HELD);
            } else {
                minigame_event();
            }
            done = true;
        }
    } else {
        switch (type) {
        case ANIMAL_HORSE:
            has_item = (!GameState::instance()->held_item.is_empty());
            if (has_item) {
                player_face_toward();
                action_event(EVENT_HORSE_ITEM_HELD);
                break;
            }
            /* empty hands: the horse is mounted through the same pick_up */
        case ANIMAL_CHICK:
        case ANIMAL_CHICKEN:
        case ANIMAL_DOG:
            has_item = (!GameState::instance()->held_item.is_empty());
            if (has_item)
                break;
            if (player->on_horseback())
                break;
            pick_up();
            wild_dog_target_remove();
            break;
        default:
            player_face_toward();
            action_event(EVENT_ANIMAL_TALK);
            done = true;
            break;
        }
    }
    return done;
}

bool AnimalActor::brush(int sweep)
{
    bool accepted = false;

    switch (type) {
    case ANIMAL_CALF:
    case ANIMAL_COW:
    case ANIMAL_COW_PREGNANT:
    case ANIMAL_LAMB:
    case ANIMAL_SHEEP:
    case ANIMAL_SHEEP_NAKED:
    case ANIMAL_SHEEP_PREGNANT:
    case ANIMAL_HORSE:
        if (sweep == 0) {
            action_event(EVENT_BRUSH);
            accepted = true;
        } else {
            if (record->is_sick())
                break;
            if (record->is_pregnant(0))
                break;
            AnimalManager::instance()->script_actors.adopt(this);
            accepted = true;
        }
        break;
    default:
        break;
    }
    return accepted;
}

bool AnimalActor::milk(int sweep)
{
    bool accepted = false;
    bool has_room = true;

    if (!rucksack_has_free_slot()) {
        if (container_free_slots(CONTAINER_TOOLBAR) == 0)
            has_room = false;
    }
    switch (type) {
    case ANIMAL_CALF:
    case ANIMAL_COW:
    case ANIMAL_COW_PREGNANT:
        if (sweep == 0) {
            if (has_room && minigame_icon_visible &&
                record->offered_minigame() == ANIMAL_MINIGAME_MILKING)
                minigame_event();
            else
                action_event(EVENT_MILK);
            accepted = true;
        } else if (has_room) {
            if (!record->is_sick() && !record->is_pregnant(0) &&
                record->marks[ANIMAL_MARK_PRODUCT_READY] != 0 && type != ANIMAL_CALF) {
                AnimalManager::instance()->script_actors.adopt(this);
                accepted = true;
            }
        }
        break;
    default:
        break;
    }
    return accepted;
}

bool AnimalActor::shear(int sweep)
{
    bool accepted = false;
    bool has_room = true;

    /* BUG: a charged swing asks this for each animal before any Wool is stored. With one free place
     * every ready sheep of the swing is shorn, one Wool is kept and the rest is lost; the Milker
     * does the same (milk). */
    if (!rucksack_has_free_slot()) {
        if (container_free_slots(CONTAINER_TOOLBAR) == 0)
            has_room = false;
    }
    switch (type) {
    case ANIMAL_LAMB:
    case ANIMAL_SHEEP:
    case ANIMAL_SHEEP_NAKED:
    case ANIMAL_SHEEP_PREGNANT:
        if (sweep == 0) {
            if (has_room && minigame_icon_visible &&
                record->offered_minigame() == ANIMAL_MINIGAME_SHEARING)
                minigame_event();
            else
                action_event(EVENT_SHEAR);
            accepted = true;
        } else if (has_room) {
            if (!record->is_sick() && !record->is_pregnant(0) &&
                record->marks[ANIMAL_MARK_PRODUCT_READY] != 0 && type != ANIMAL_LAMB) {
                AnimalManager::instance()->script_actors.adopt(this);
                accepted = true;
            }
        }
        break;
    default:
        break;
    }
    return accepted;
}

bool AnimalActor::miracle_potion()
{
    bool result = false;

    switch (type) {
    case ANIMAL_CHICK:
    case ANIMAL_CHICKEN:
        break;
    case ANIMAL_CALF:
    case ANIMAL_COW:
    case ANIMAL_COW_PREGNANT:
    case ANIMAL_LAMB:
    case ANIMAL_SHEEP:
    case ANIMAL_SHEEP_NAKED:
    case ANIMAL_SHEEP_PREGNANT:
        action_event(EVENT_MIRACLE_POTION);
        result = true;
        break;
    }
    return result;
}

bool AnimalActor::medicine()
{
    action_event(EVENT_ANIMAL_MEDICINE);
    return true;
}

bool AnimalActor::bell_answer()
{
    AnimalManager *manager = AnimalManager::instance();

    approach.set_target(manager->scene->player);
    selector.select(BEHAVIOR_APPROACH, 0);
    if (!record->has_minigame())
        icon_show(EFFECT_MENTALICON_02, 0);
    return false;
}

void AnimalActor::approach_arrived()
{
    selector.select(BEHAVIOR_IDLE, 0);
    pose.request(ANIMAL_POSE_STAND, facing, 5 * FRAMES_PER_SECOND, 0);
    if (!record->has_minigame())
        icon_show(EFFECT_MENTALICON_01, 0);
}

bool AnimalActor::hit(int charged, bool by_tool)
{
    AnimalRecord *animal;

    selector.select(BEHAVIOR_HIT, 1);
    if (by_tool)
        record->tool_hit_penalty();
    else
        record->bite_penalty();
    animal = record;
    if (animal->condition != ANIMAL_HEALTHY)
        wild_dog_target_remove();
    return false;
}

bool AnimalActor::can_be_pushed()
{
    bool result = false;

    switch (type) {
    case ANIMAL_CHICK:
    case ANIMAL_CHICKEN:
    case ANIMAL_DOG:
        break;
    case ANIMAL_CALF:
    case ANIMAL_COW:
    case ANIMAL_COW_PREGNANT:
    case ANIMAL_LAMB:
    case ANIMAL_SHEEP:
    case ANIMAL_SHEEP_NAKED:
    case ANIMAL_SHEEP_PREGNANT:
    case ANIMAL_HORSE:
        result = true;
        break;
    }
    return result;
}

bool AnimalActor::is_not_held()
{
    return (record->marks[ANIMAL_MARK_HELD] == 0);
}

int AnimalActor::walk_step(const VecFx32 *step, AnimalPoseId new_pose)
{
    int result = WALK_STEP_NONE;
    fx32 length = VEC_Mag(step);
    VecFx32 dir;

    switch (type) {
    case ANIMAL_COW_PREGNANT:
    case ANIMAL_SHEEP_PREGNANT:
        result = WALK_STEP_STAYED;
        break;
    default:
        if (follow.followers_admit()) {
            pose.step_clear();
            pose.step_distance_set(result);
            selector.select(BEHAVIOR_FOLLOW, 0);
            result = WALK_STEP_STAYED;
            if (length > 0) {
                VEC_Normalize(step, &dir);
                dir.x = FX_Mul(dir.x, FX32_CONST(1.3));
                dir.z = FX_Mul(dir.z, FX32_CONST(1.3));
                dir.y = 0;
                if (!((type != ANIMAL_HORSE ? is_step_blocked(&dir, 0)
                                            : is_step_blocked_ground(&dir, 0)))) {
                    pose.step_set(step);
                    door_transfer();
                    if (pose.step_pending())
                        result = WALK_STEP_MOVED;
                }
            }
            follow.set_pose(new_pose);
        }
        break;
    }
    return result;
}

void AnimalActor::let_go(bool canceled)
{
    AnimalRecord *animal;
    bool awarded;
    int effect;

    if (!selector.is_current(BEHAVIOR_FOLLOW))
        return;
    selector.select(BEHAVIOR_IDLE, 0);
    animal = record;
    if (animal->marks[ANIMAL_MARK_HELD] != 0) {
        wild_dog_target_add();
        if (!canceled) {
            animal = record;
            awarded = false;
            if (animal->marks[ANIMAL_MARK_TENDED] == 0) {
                animal->add_friendship(1);
                record->set_mark(ANIMAL_MARK_TENDED);
                GameState::instance()->stat_add_clamped(STAT_RANCHER_POINTS, 5);
                awarded = true;
                RecordsObject::instance()->animal_petting_add(1);
            }
            effect = -1;
            switch (type) {
            case ANIMAL_CHICK:
            case ANIMAL_CHICKEN:
                switch (record->condition) {
                case ANIMAL_HEALTHY:
                    effect = (awarded) ? EFFECT_MENTALICON_01 : -1;
                    break;
                case ANIMAL_STRESSED:
                    effect = EFFECT_MENTALICON_06;
                    break;
                case ANIMAL_SICK:
                    effect = EFFECT_MENTALICON_07;
                    break;
                }
                break;
            case ANIMAL_DOG:
            case ANIMAL_HORSE:
                effect = (awarded) ? EFFECT_MENTALICON_01 : -1;
                break;
            }
            if (effect != -1)
                icon_show(effect, 0);
            if (!record->is_sick())
                call_play();
            else
                cry_play();
        }
    }
    record->clear_mark(ANIMAL_MARK_HELD);
}

/* Makes the animal one of the wild dog's targets: only a healthy barn or coop animal. */
bool AnimalActor::wild_dog_target_add()
{
    AnimalKind kind = animal_type_kinds[type];
    WildDogTargetPool *targets = &AnimalManager::instance()->wild_dog_targets;
    bool result = false;

    switch (kind) {
    case ANIMAL_KIND_BARN:
    case ANIMAL_KIND_COOP:
        /* Only a healthy animal is offered, so the wild dog never goes after a stressed or sick
         * one; hit() takes an animal out once a bite leaves it stressed. */
        if (record->condition != ANIMAL_HEALTHY)
            break;
        if (!targets->contains(this))
            result = targets->insert(this);
        break;
    }
    return result;
}

/* Takes the animal out of the wild dog's targets. */
void AnimalActor::wild_dog_target_remove()
{
    AnimalManager::instance()->wild_dog_targets.remove(this);
}

/* Leads the animal through a door it was pushed into: the stable, barn or coop takes only its own
 * kind, the ways out lead to the Ranch. A chick, calf or lamb may not go. */
void AnimalActor::door_transfer()
{
    const MapId barn_maps[BARN_SIZE_COUNT] = {
        /* BARN_SIZE_SMALL */ MAP_BARN_SMALL_ROOM,
        /* BARN_SIZE_MEDIUM */ MAP_BARN_MEDIUM_ROOM,
        /* BARN_SIZE_XL */ MAP_BARN_XL_ROOM,
    };
    const MapId coop_maps[COOP_SIZE_COUNT] = {
        /* COOP_SIZE_SMALL */ MAP_COOP_SMALL_ROOM,
        /* COOP_SIZE_MEDIUM */ MAP_COOP_MEDIUM_ROOM,
        /* COOP_SIZE_XL */ MAP_COOP_XL_ROOM,
    };
    MapId dest = MAP_NONE;
    Map3d *map = AnimalManager::instance()->scene->map3d;

    if (map != 0 && record->marks[ANIMAL_MARK_HELD] == 0 && can_be_pushed()) {
        VecFx32 probe;
        int target;
        PoseStep ahead = pose.step_vector();

        if (VEC_Mag(&ahead.vec) > 0) {
            VEC_Normalize(&ahead.vec, &ahead.vec);
            ahead.vec.x = FX_Mul(ahead.vec.x, FX32_CONST(4.5));
            ahead.vec.y = 0;
            ahead.vec.z = FX_Mul(ahead.vec.z, FX32_CONST(4.5));
        }
        VEC_Add(pos(), &ahead.vec, &probe);
        target = map->script_event_under(&probe);
        if (is_animal_door_open(target)) {
            AnimalKind kind = animal_type_kinds[type];

            switch (target) {
            case EVENT_DOOR_STABLE:
                if (kind == ANIMAL_KIND_PETS)
                    dest = MAP_STABLE_ROOM;
                break;
            case EVENT_DOOR_BARN:
                if (kind == ANIMAL_KIND_BARN)
                    dest = barn_maps[GameState::instance()->stat_get(STAT_BARN_SIZE)];
                break;
            case EVENT_DOOR_COOP:
                if (kind == ANIMAL_KIND_COOP)
                    dest = coop_maps[GameState::instance()->stat_get(STAT_COOP_SIZE)];
                break;
            case EVENT_DOOR_STABLE_OUT:
            case EVENT_DOOR_BARN_OUT:
            case EVENT_DOOR_COOP_OUT:
                dest = MAP_RANCH_AREA;
                break;
            default:
                pose.step_clear();
                break;
            }
        }
    }
    if (dest == MAP_NONE)
        return;
    switch (type) {
    case ANIMAL_CHICK:
    case ANIMAL_CALF:
    case ANIMAL_LAMB:
        action_event(EVENT_YOUNG_ANIMAL_AT_DOOR);
        pose.step_clear();
        return;
    }
    release = 1;
    record->set_map_id(dest);
}
