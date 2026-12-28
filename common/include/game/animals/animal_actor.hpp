/* AnimalActor: a farm animal on the field.
 *
 * Player::animal_pick_poll asks the actor whether it was touched, then calls action_handler: an
 * animal that wants to be petted (ANIMAL_MINIGAME_PETTING) starts that minigame once its icon
 * shows; the milking and shearing ones start with the tool. Any other animal goes by its type: a
 * chick, a chicken or the dog is picked up, the horse mounted, any other animal gets the
 * EVENT_ANIMAL_TALK event. AnimalActorBase::record is the animal's AnimalRecord
 * (GameState::animals). */
#ifndef IOH_ANIMAL_ACTOR_H
#define IOH_ANIMAL_ACTOR_H

#include "common/fx.hpp"
#include "common/object_manager.hpp"
#include "common/types.h"

#include "game/animals/actor_shadow.hpp"
#include "game/animals/animal_behavior.hpp"
#include "game/animals/dog_actor_base.hpp"

/* The animal tables. The per-type tables have one entry for each of the 18 animal types
 * (AnimalActorBase::type holds the type, as the record's; animal_type_sprite_names names them:
 * HEN_S, HEN_L, COW_N_S, ... 9 DOG, 10 HORSE, ... 17 STRAYDOG). */
/* The animal kinds (animal_type_kinds: a type's kind; the barn's and the coop's may be the wild
 * dog's targets). */
enum AnimalKind {
    ANIMAL_KIND_BARN, /* the cows and sheep */
    ANIMAL_KIND_COOP, /* the hens */
    ANIMAL_KIND_PETS, /* the dog and the horse */
    ANIMAL_KIND_STRAYDOG,
    ANIMAL_KIND_CRITTERS, /* the insects and the frog */
    ANIMAL_KINDS
};

/* The actor count of each of the five animal kinds, {12, 12, 2, 1, 10}; FieldScene's constructor
 * (Game.cpp) sizes the animal actor pool by their sum. */
extern const u32 animal_kind_actor_counts[ANIMAL_KINDS];

/* What each animal type has. */
extern const int animal_type_motion_cell_counts[ANIMAL_TYPE_COUNT]; /* the cells of its sprite */
extern const int animal_type_effect_heights[ANIMAL_TYPE_COUNT];     /* how high its icon stands */
extern const int animal_type_kinds[ANIMAL_TYPE_COUNT];              /* AnimalKind */
/* What animal_type_shadows gives a type (AnimalActorBase::shadow_load, shadow_place). */
enum AnimalShadowType {
    ANIMAL_SHADOW_NONE,
    ANIMAL_SHADOW_EFFECT, /* the ActorShadow, by the type's animal_type_shadow_kinds kind */
    ANIMAL_SHADOW_CELL,   /* the cell effect "<type name>_shadow.xbb" */
};

extern const int animal_type_shadows[ANIMAL_TYPE_COUNT];       /* AnimalShadowType */
extern const int animal_type_shadow_kinds[ANIMAL_TYPE_COUNT];  /* the ActorShadow's size */
extern const int animal_type_sound_streams[ANIMAL_TYPE_COUNT]; /* its happy call, 0 none */
extern const int animal_type_cry_streams[ANIMAL_TYPE_COUNT];   /* its cry, 0 none */

/* One pose mode's entry. */
struct AnimalPoseInfo {
    s32 step_distance; /* the step distance the mode walks */
    /* A lying pose (ANIMAL_POSE_LYING, _SLEEP): AnimalPose::request passes through
     * ANIMAL_POSE_LIE_DOWN / _GET_UP to enter or leave one (is_lying_pose). */
    u8 lying;
};
IOH_CHECK_SIZE(AnimalPoseInfo, 0x08);

/* The idle choices AnimalIdleBehavior::pose_select draws from (animal_idle_pose_modes' rows: their
 * pose modes). */
enum IdleChoice {
    IDLE_STAND,
    IDLE_WALK,
    /* walk to the record's food (food_position_get), then eat there (walk_to_food) */
    IDLE_WALK_TO_FOOD,
    IDLE_RUN,
    IDLE_EAT,
    IDLE_LIE,
    IDLE_SLEEP,
    IDLE_CHOICES
};

/* The delay levels of the idle choices (IdlePoseChoice::delay_level,
 * AnimalIdleBehavior::idle_frames_roll): a random number of seconds in the named range. */
enum IdleDelayLevel {
    IDLE_DELAY_1_3S,
    IDLE_DELAY_2_4S,
    IDLE_DELAY_3_5S,
    IDLE_DELAY_5_10S,
    IDLE_DELAY_10_15S,
    IDLE_DELAY_15_20S,
    IDLE_DELAY_NONE = 0xFF /* a choice that is never drawn */
};

/* One of the seven idle choices AnimalIdleBehavior::pose_select draws from: its chance in
 * percent (the weights of a row add up to 100, or are all 0 for a case that never comes up) and
 * its IdleDelayLevel. */
struct IdlePoseChoice {
    u8 weight;
    u8 delay_level;
};

/* The pose modes AnimalPose::request takes (animal_pose_info's rows; animal_pose_sequences gives
 * each type's cell sequence for each, -1 for none). */
enum AnimalPoseId {
    ANIMAL_POSE_STAND,
    ANIMAL_POSE_LIE_DOWN, /* from a standing pose into a lying one */
    ANIMAL_POSE_LYING,    /* IDLE_LIE's, and a pregnant animal's rest (rest_pose_take) */
    ANIMAL_POSE_GET_UP,   /* from a lying pose back up */
    ANIMAL_POSE_WALK,     /* also the player's horse walk, a push */
    ANIMAL_POSE_RUN,      /* also the player's horse run */
    ANIMAL_POSE_EAT,      /* at the food (AnimalIdleBehavior::walk_to_food); the dog's: it barks */
    /* the night idle choice; the Zzz effect goes with it (AnimalPose::is_sleeping) */
    ANIMAL_POSE_SLEEP,
    ANIMAL_POSE_ATTACK, /* the dogs' only: DogActorBase::attack_target */
    ANIMAL_POSE_COUNT
};

/* AnimalActor::walk_step's result (the player's push and ride). */
#define WALK_STEP_NONE 0 /* not admitted to the follow registry */
/* admitted, no step taken (a pregnant animal, no length, a blocked probe) */
#define WALK_STEP_STAYED 1
#define WALK_STEP_MOVED 2 /* the step is under way */

extern const AnimalPoseInfo animal_pose_info[ANIMAL_POSE_COUNT];
/* Each animal type's cell sequence for each pose, -1 = the type has none. */
extern const s32 animal_pose_sequences[ANIMAL_TYPE_COUNT][ANIMAL_POSE_COUNT];
/* The pose mode of each idle choice. */
extern const s32 animal_idle_pose_modes[IDLE_CHOICES];
/* The idle choices' weights by animal type, night (before 6:00 or from 21:00) and sickness. */
#define IDLE_POSE_TIMES 2  /* day, night */
#define IDLE_POSE_HEALTH 2 /* well, sick */
extern const IdlePoseChoice animal_idle_pose_choices[ANIMAL_TYPE_COUNT][IDLE_POSE_TIMES]
                                                    [IDLE_POSE_HEALTH][IDLE_CHOICES];

/* The sprite file name parts, "<prefix><type name>.xbb". */
extern char *animal_sprite_dir;
extern char *animal_type_sprite_names[ANIMAL_TYPE_COUNT];

struct Cell;

struct FieldScene;

struct AnimalActor;
class AnimalActorBase;
struct FieldObject;
struct AnimalRecord;

/* AnimalActor: the actor AnimalManager::spawn_actor builds for every AnimalRecord but the dog's
 * (DogActor). It registers four behaviors with its selector: idle, hit, follow and approach
 * (BehaviorSlot). */
struct AnimalActor : AnimalActorBase {
    AnimalActor(AnimalRecord *animal);
    virtual ~AnimalActor();
    virtual bool action_handler(); /* pick up, mount or talk, by the type */
    virtual bool brush(int sweep);
    virtual bool milk(int sweep);
    virtual bool shear(int sweep);
    virtual bool miracle_potion();
    virtual bool medicine();
    virtual bool bell_answer();
    virtual void approach_arrived();
    virtual bool hit(int charged, bool by_tool);
    virtual bool can_be_pushed();
    virtual bool is_not_held();
    virtual int walk_step(const VecFx32 *step, int new_pose);
    virtual void let_go(bool canceled);
    bool wild_dog_target_add();    /* join the wild dog's targets */
    void wild_dog_target_remove(); /* leave it */
    void door_transfer();          /* through a building door */

    AnimalIdleBehavior idle;         /* BEHAVIOR_IDLE */
    AnimalHitBehavior hit_behavior;  /* BEHAVIOR_HIT */
    AnimalFollowBehavior follow;     /* BEHAVIOR_FOLLOW */
    AnimalApproachBehavior approach; /* BEHAVIOR_APPROACH */
};

IOH_CHECK_OFFSET(AnimalActor, idle, 0xD8);
IOH_CHECK_OFFSET(AnimalActor, hit_behavior, 0xE4);
IOH_CHECK_OFFSET(AnimalActor, follow, 0xF4);
IOH_CHECK_OFFSET(AnimalActor, approach, 0x100);
IOH_CHECK_SIZE(AnimalActor, 0x11C);

#endif
