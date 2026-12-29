/* dog_actor.cpp: the dog's actor DogActor (game/animals/dog_actor.hpp). */
#include "game/animals/dog_actor.hpp"

#include "common/effect_ids.hpp"
#include "common/event_ids.hpp"
#include "common/game_stat_ids.hpp"

#include "game/animals/animal_actor.hpp"
#include "game/animals/animal_manager.hpp"
#include "game/animals/animal_record.hpp"
#include "game/animals/field_actor.hpp"
#include "game/calendar/game_clock.hpp"
#include "game/field/Game.hpp"
#include "game/game_state/game_state.hpp"
#include "game/game_state/records_object.hpp"
#include "game/player/PlayerUser.hpp"

#include "system/math/random.hpp"

// --------------------
// FUNCTIONS
// --------------------

DogActor::DogActor(AnimalRecord *animal)
    : DogActorBase(animal), idle(this), hit_behavior(this), follow(this), answering_bell(0)
{
    selector.assign(BEHAVIOR_IDLE, &idle);
    selector.assign(BEHAVIOR_HIT, &hit_behavior);
    selector.assign(BEHAVIOR_FOLLOW, &follow);
    selector.assign(BEHAVIOR_APPROACH, &approach);
    selector.select(BEHAVIOR_IDLE, 0);
    if (animal->marks[ANIMAL_MARK_HELD] != 0) {
        pick_up();
        follow.set_pose(0);
    }
}

DogActor::~DogActor()
{
    AnimalManager::instance()->dog = 0;
}

bool DogActor::action_handler()
{
    Player *player = AnimalManager::instance()->scene->player;
    bool result = false;

    if (minigame_icon_visible) {
        bool not_empty = !GameState::instance()->held_item.is_empty();

        if (not_empty) {
            player_face_toward();
            action_event(EVENT_PET_ITEM_HELD);
        } else {
            minigame_event();
        }
        answering_bell = 0;
        result = true;
    } else {
        bool not_empty = !GameState::instance()->held_item.is_empty();

        if (!not_empty) {
            int on_horse = player->on_horseback();

            if (!on_horse) {
                pick_up();
                answering_bell = 0;
            }
        }
    }
    return result;
}

bool DogActor::medicine()
{
    action_event(EVENT_ANIMAL_MEDICINE);
    answering_bell = 0;
    return true;
}

bool DogActor::bell_answer()
{
    FieldScene *scene = AnimalManager::instance()->scene;

    approach.set_target(scene->player);
    selector.select(BEHAVIOR_APPROACH, 0);
    if (!record->has_minigame())
        icon_show(EFFECT_MENTALICON_02, 0);
    answering_bell = 1;
    return false;
}

void DogActor::approach_arrived()
{
    selector.select(BEHAVIOR_IDLE, 0);
    if (answering_bell != 0) {
        pose.request(ANIMAL_POSE_STAND, facing, 5 * FRAMES_PER_SECOND, 0);
        if (!record->has_minigame())
            icon_show(EFFECT_MENTALICON_01, 0);
        if (GameState::instance()->wild_dog_is_prowling()) {
            hunting_set();
            chase_target_set(0);
        }
    }
    answering_bell = 0;
}

bool DogActor::hit(int charged, bool by_tool)
{
    selector.select(BEHAVIOR_HIT, 1);
    if (by_tool)
        record->tool_hit_penalty();
    else
        record->bite_penalty();
    answering_bell = 0;
    return false;
}

bool DogActor::can_be_pushed()
{
    return false;
}

bool DogActor::is_not_held()
{
    return (record->marks[ANIMAL_MARK_HELD] == 0);
}

int DogActor::walk_step(const VecFx32 *step, AnimalPoseId new_pose)
{
    int z = step->z;
    int y = step->y;
    int x = step->x;
    VecFx32 target = {x, y, z};

    pose.step_set(&target);
    pose.step_distance_set(0);
    selector.select(BEHAVIOR_FOLLOW, 0);
    follow.set_pose(new_pose);
    answering_bell = 0;
    return WALK_STEP_MOVED;
}

void DogActor::let_go(bool canceled)
{
    if (!selector.is_current(BEHAVIOR_FOLLOW))
        return;
    selector.select(BEHAVIOR_IDLE, 0);
    if (record->marks[ANIMAL_MARK_HELD] != 0 && !canceled) {
        if (record->marks[ANIMAL_MARK_TENDED] == 0) {
            record->add_friendship(1);
            record->set_mark(ANIMAL_MARK_TENDED);
            GameState::instance()->stat_add_clamped(STAT_RANCHER_POINTS, 5);
            icon_show(EFFECT_MENTALICON_01, 0);
            RecordsObject::instance()->animal_petting_add(1);
        }
        call_play();
    }
    record->clear_mark(ANIMAL_MARK_HELD);
    answering_bell = 0;
}

void DogActor::selector_mode_set(DogSelectorMode mode)
{
    AnimalBehavior *behavior = 0;

    switch (mode) {
    case DOG_SELECTOR_IDLE:
        behavior = &idle;
        break;
    case DOG_SELECTOR_CHASE:
        behavior = &chase_pause;
        chase_start();
        break;
    }
    selector.assign(BEHAVIOR_IDLE, behavior);
}

void DogActor::chase_start()
{
    int count;

    if (AnimalManager::instance()->dog_chase_ready()) {
        DogActorBase::chase_start();
        count = rand_range(3, 5) * FRAMES_PER_SECOND;
        hunting_set();
        approach.set_countdown(count);
        return;
    }
    selector_mode_set(DOG_SELECTOR_IDLE);
    selector.select(BEHAVIOR_IDLE, 0);
}

void DogActor::chase_missed()
{
    unsigned int frame = rand_range(2, 3) * FRAMES_PER_SECOND;

    pose.request(ANIMAL_POSE_EAT, facing, frame, 0);
}

bool DogActor::target_reached()
{
    bool result = false;

    if (chase_target != 0 && target_in_range(this, chase_target, 1))
        result = true;
    return result;
}
