/* The animal actors: the Behavior base, the actor's pose (AnimalPose), its scripted move
 * (ActorMove), its behavior selector and the selector's behaviors (idle, hit, follow, approach),
 * then the actors' base class AnimalActorBase. The lists of walking and following animals are
 * ActorRegistry globals (game/animals/actor_registry.hpp). */
#ifndef IOH_ANIMAL_BEHAVIOR_HPP
#define IOH_ANIMAL_BEHAVIOR_HPP

#include "common/animal_types.hpp"
#include "common/event_ids.hpp"
#include "common/fixed_list.hpp"
#include "common/fx.hpp"
#include "common/types.h"

#include "game/animals/actor_shadow.hpp"
#include "game/animals/field_actor.hpp"

class AnimalActorBase;
class RegionBox;
struct Cell;
struct CachedFile;
struct AnimalRecord;
struct FieldObject;

/* AnimalActorBase's ranges (target_in_range, range_box_build: the box's half side) count field
 * tiles: a tile is FX32_CONST(4.5) (the ground grid's column, ground.cpp). */
#define ANIMAL_RANGE_STEP FX32_CONST(4.5)

/* A pose request's step (x, y, z) as one array, so it copies as a block; vec is the same three
 * words for the SDK calls. */
union PoseStep {
    s32 v[3];
    VecFx32 vec;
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

/* The base of an animal actor's behaviors, and the actor it drives. */
class Behavior
{
  public:
    Behavior(AnimalActorBase *owner) : owner(owner)
    {
    }
    virtual ~Behavior()
    {
    }
    virtual void update() = 0;

    AnimalActorBase *owner;
};

/* AnimalPose::request's frame count for a pose that does not end. */
#define POSE_FRAMES_ENDLESS 0x7FFFFFFF

/* The actor's pose request: the shown pose mode, a mode queued behind a transition, its frame
 * count, and the step the actor walks this frame (a vector, or a distance along its facing). */
class AnimalPose : public Behavior
{
  public:
    AnimalPose(AnimalActorBase *owner);
    virtual ~AnimalPose();
    virtual void update();

    void request(int pose, int facing, int frame_count, u8 restart);
    void step_set(const VecFx32 *vec);
    void step_clear();
    void step_distance_set(int value);
    void face_step();
    PoseStep step_vector();
    bool is_done();
    bool step_pending();
    bool is_sleeping();
    int pose_step_distance(int pose);
    bool is_lying_pose(int pose);
    AnimalPoseId rest_pose_take();
    int frames_left_get();
    void walk();
    void tick();
    void commit_pending();
    bool has_pending_pose();
    int pose_sequence_get(int slot);
    void walked_distance_clear();

    s32 pose;
    s32 pending_pose;    /* -1 = none */
    s32 frames_left;     /* or POSE_FRAMES_ENDLESS */
    VecFx32 step;        /* step_set */
    s32 step_distance;   /* step distance along the facing (step_distance_set) */
    s32 walked_distance; /* walked_distance_clear */
};
IOH_CHECK_OFFSET(AnimalPose, owner, 0x04);
IOH_CHECK_OFFSET(AnimalPose, pose, 0x08);
IOH_CHECK_OFFSET(AnimalPose, pending_pose, 0x0C);
IOH_CHECK_OFFSET(AnimalPose, frames_left, 0x10);
IOH_CHECK_OFFSET(AnimalPose, step, 0x14);
IOH_CHECK_OFFSET(AnimalPose, step_distance, 0x20);
IOH_CHECK_OFFSET(AnimalPose, walked_distance, 0x24);
IOH_CHECK_SIZE(AnimalPose, 0x28);

/* The actor's scripted move: walks the owner toward a target point, at most `step` per
 * axis and frame; the script commands of ScriptActorPool drive it. */
class ActorMove : public Behavior
{
  public:
    ActorMove(AnimalActorBase *owner, int x, int z);
    virtual ~ActorMove();
    virtual void update();

    void activate();
    void deactivate();
    bool is_active();
    void set_type(u32 type);
    void set_position(int x, int z);
    void set_target_x(int x, int step);
    void set_target_z(int z, int step);
    void set_pose(unsigned int pose);
    void set_facing(unsigned int facing);
    void face_point(FieldObject *target);
    void icon_show(int icon, u8 endless);
    void icon_clear();
    bool effect_alive();
    bool step_pending();
    int position_x();
    int position_z();
    u8 record_serial_get();
    void pose_step_apply(const VecFx32 *delta);
    void pose_step_clear();
    int axis_step(int from, int to, int step);

    bool active;  /* activate / deactivate */
    s32 target_x; /* set_target_x / set_position */
    s32 target_z; /* set_target_z / set_position */
    s32 step;     /* per-frame clamp (axis_step) */
};
IOH_CHECK_OFFSET(ActorMove, owner, 0x04);
IOH_CHECK_OFFSET(ActorMove, active, 0x08);
IOH_CHECK_OFFSET(ActorMove, target_x, 0x0C);
IOH_CHECK_OFFSET(ActorMove, target_z, 0x10);
IOH_CHECK_OFFSET(ActorMove, step, 0x14);
IOH_CHECK_SIZE(ActorMove, 0x18);

class AnimalBehavior;

/* The behavior selector's slots (BehaviorSelector::assign / select / is_current): an animal's idle
 * behavior (a critter's or the wild dog's only one sits there too), what it does when hit,
 * following the player, and its approach. */
enum BehaviorSlot {
    BEHAVIOR_IDLE,
    BEHAVIOR_HIT,
    BEHAVIOR_FOLLOW,
    BEHAVIOR_APPROACH,
    BEHAVIOR_SLOTS
};

/* The actor's behavior selector: four behavior slots, the running one and its slot. Its update
 * runs the current behavior. */
class BehaviorSelector : public Behavior
{
  public:
    BehaviorSelector(AnimalActorBase *owner);
    virtual ~BehaviorSelector();
    virtual void update();

    void assign(BehaviorSlot index, AnimalBehavior *behavior);
    void select(BehaviorSlot index, int restart);
    bool is_current(BehaviorSlot index);
    AnimalBehavior *current_get();

    AnimalBehavior *current;
    BehaviorSlot index; /* current's slot */
    FixedList<AnimalBehavior *, BEHAVIOR_SLOTS> slots;
};
IOH_CHECK_OFFSET(BehaviorSelector, current, 0x08);
IOH_CHECK_OFFSET(BehaviorSelector, index, 0x0C);
IOH_CHECK_OFFSET(BehaviorSelector, slots, 0x10);
IOH_CHECK_SIZE(BehaviorSelector, 0x24);

/* The base of the behaviors an actor's BehaviorSelector switches between (idle, hit, follow,
 * approach). Its defaults do nothing. */
class AnimalBehavior : public Behavior
{
  public:
    AnimalBehavior(AnimalActorBase *owner) : Behavior(owner)
    {
    }
    virtual ~AnimalBehavior()
    {
    }
    virtual void update()
    {
    }
    virtual void start()
    {
    } /* the selector switched to it */
    virtual void stop()
    {
    } /* the selector switched away from it */
    inline virtual int turn_facing_select(); /* defined after AnimalActorBase */
};

/* The idle behavior: the animal stands, walks about, sleeps, and walks to its food (walk_to_food);
 * it is in the idle walkers' list while it walks. */
class AnimalIdleBehavior : public AnimalBehavior
{
  public:
    AnimalIdleBehavior(AnimalActorBase *owner);
    virtual ~AnimalIdleBehavior();
    virtual void update();
    virtual void start();
    virtual void stop();

    void walk_to_food();
    void pose_select();
    int idle_frames_roll(int level);
    bool can_eat();
    void walkers_add();
    void walkers_remove();
    bool walkers_have_room();

    bool walking_to_food; /* walk_to_food runs while set */
};
IOH_CHECK_OFFSET(AnimalIdleBehavior, walking_to_food, 0x08);
IOH_CHECK_SIZE(AnimalIdleBehavior, 0x0C);

/* What the animal does when hit: it reacts (its icon, its cry, the rest pose), then runs about
 * `runs_left` times. */
class AnimalHitBehavior : public AnimalBehavior
{
  public:
    AnimalHitBehavior(AnimalActorBase *owner);
    virtual ~AnimalHitBehavior();
    virtual void update();
    virtual void start();
    virtual void stop();

    /* mode: the reaction (its icon, its cry and the rest pose), then the running about */
    enum Mode { MODE_REACT, MODE_RUN_ABOUT };

    void set_mode(Mode mode);
    void react_start();
    void react_update();
    void run_about_start();
    void run_about_update();
    bool can_run_about(); /* no record, or not pregnant */

    Mode mode;
    s32 runs_left; /* rounds left (start: 4..5) */
};
IOH_CHECK_OFFSET(AnimalHitBehavior, mode, 0x08);
IOH_CHECK_OFFSET(AnimalHitBehavior, runs_left, 0x0C);
IOH_CHECK_SIZE(AnimalHitBehavior, 0x10);

/* Following the player: walks the owner in `pose` after them; the owner is in the follow
 * registry while it walks. */
class AnimalFollowBehavior : public AnimalBehavior
{
  public:
    AnimalFollowBehavior(AnimalActorBase *owner);
    virtual ~AnimalFollowBehavior();
    virtual void update();
    virtual void start();
    virtual void stop();

    void set_pose(int pose);
    bool followers_admit();
    void touch_notify();
    void followers_add();
    void followers_remove();

    s32 pose; /* -1 = none */
};
IOH_CHECK_OFFSET(AnimalFollowBehavior, pose, 0x08);
IOH_CHECK_SIZE(AnimalFollowBehavior, 0x0C);

/* The approach behavior: walks the owner toward its target object, or toward a fixed destination
 * without one, until it is in range (the owner's approach_arrived) or the countdown runs out (back
 * to slot 0). An animal answering the bell walks to the player for AnimalRecord::approach_frames
 * (longer with more hearts); the dogs' chase runs and the wild dog's walk to a random anchor use it
 * too. */
class AnimalApproachBehavior : public AnimalBehavior
{
  public:
    AnimalApproachBehavior(AnimalActorBase *owner);
    virtual ~AnimalApproachBehavior();
    virtual void update();
    virtual void start();
    virtual void stop();
    virtual int turn_facing_select(); /* faces the destination */

    void set_target(FieldObject *target);
    void set_destination(const VecFx32 *pos);
    void set_countdown(int count);
    VecFx32 *destination_get(); /* the target's position, else `destination` */
    void walk_toward();         /* ANIMAL_POSE_WALK for a second, facing it */

    FieldObject *target;
    VecFx32 destination; /* the owner's position at construction */
    s32 countdown;
};
IOH_CHECK_OFFSET(AnimalApproachBehavior, target, 0x08);
IOH_CHECK_OFFSET(AnimalApproachBehavior, destination, 0x0C);
IOH_CHECK_OFFSET(AnimalApproachBehavior, countdown, 0x18);
IOH_CHECK_SIZE(AnimalApproachBehavior, 0x1C);

/* The animal actors' base, a FieldActor allocated from the animal actors' pool
 * g_object_manager.pool[POOL_ANIMAL_ACTOR]: its AnimalRecord, type, pose, scripted move, behavior
 * selector and shadow. The base of AnimalActor, DogActorBase, the field critters (critter.hpp) and
 * the script actors (script_actor.hpp); its behaviors' owner. Its virtuals from action_handler on
 * are inline defaults the subclasses override (AnimalActor's names them). */
class AnimalActorBase : public FieldActor
{
  public:
    static void *operator new(size_t size);

    AnimalActorBase(AnimalRecord *animal);
    AnimalActorBase(AnimalType type, int x, int z); /* no record */
    virtual ~AnimalActorBase();
    virtual bool update();
    virtual void render();
    virtual void vblank();
    virtual void set_pos(VecFx32 *pos);
    virtual void set_xyz(int x, int y, int z);
    virtual bool touched(); /* the stylus pressed on it */
    virtual bool action_handler()
    {
        return false;
    }
    virtual bool brush(int sweep)
    {
        return false;
    }
    virtual bool milk(int sweep)
    {
        return false;
    }
    virtual bool shear(int sweep)
    {
        return false;
    }
    virtual bool miracle_potion()
    {
        return false;
    }
    virtual bool medicine()
    {
        return false;
    }
    virtual bool bell_answer() /* the bell rang and the animal answers (animals_call_by_bell) */
    {
        return false;
    }
    virtual void approach_arrived() /* AnimalApproachBehavior reached its destination */
    {
    }
    virtual bool hit(int charged, bool by_tool)
    {
        return false;
    }
    virtual bool can_be_pushed()
    {
        return false;
    }
    virtual bool is_not_held()
    {
        return true;
    }
    virtual int walk_step(const VecFx32 *step, AnimalPoseId new_pose)
    {
        return 0;
    }
    virtual void let_go(bool canceled)
    {
    }

    void held_draw_update(); /* the held animal's draw depth and shadow */

    bool touch_release_test(); /* the stylus lifted on it */
    bool hears_bell();
    void type_set(AnimalType new_type);
    void call_play(); /* the type's happy call */
    void cry_play();  /* the type's cry */
    void pick_up();
    void action_event(EventId event);
    void minigame_event();
    int facing_random();
    static void facing_swap(int *first, int *second);
    int facing_select(VecFx32 *target, bool away_check);
    bool step_allowed(int dir);
    static bool target_in_range(FieldObject *owner, FieldObject *target, int range);
    static bool point_in_range(FieldObject *center, VecFx32 *point, int range);
    static RegionBox range_box_build(FieldObject *center, int range);
    void icon_show(int icon, u8 endless);
    void icon_hide(); /* the same as icon_clear */
    void pose_init();
    void sprite_load();
    void shadow_load();
    void shadow_place();
    void blocked_spot_leave();
    void icon_update();
    void minigame_result_event();
    void icon_clear();
    bool can_act();

    AnimalRecord
        *record; /* the animal's record in GameState::animals; 0 for a critter or a script actor */
    AnimalType type; /* indexes animal_type_sprite_names */
    AnimalPose pose;
    ActorMove move;
    BehaviorSelector selector;
    ActorShadow shadow;
    CellShadow cell_shadow;
    bool ignore_doors; /* nonzero: step_allowed lets a step onto a map door */
    bool touch_result; /* the last touched() result */
    bool minigame_icon_visible;
    bool sleep_icon_visible;
};
IOH_CHECK_OFFSET(AnimalActorBase, record, 0x54);
IOH_CHECK_OFFSET(AnimalActorBase, type, 0x58);
IOH_CHECK_OFFSET(AnimalActorBase, pose, 0x5C);
IOH_CHECK_OFFSET(AnimalActorBase, move, 0x84);
IOH_CHECK_OFFSET(AnimalActorBase, selector, 0x9C);
IOH_CHECK_OFFSET(AnimalActorBase, shadow, 0xC0);
IOH_CHECK_OFFSET(AnimalActorBase, cell_shadow, 0xC8);
IOH_CHECK_OFFSET(AnimalActorBase, ignore_doors, 0xD4);
IOH_CHECK_OFFSET(AnimalActorBase, minigame_icon_visible, 0xD6);
IOH_CHECK_SIZE(AnimalActorBase, 0xD8);

/* The animal behaviors' default facing: a random one the actor can step to. */
inline int AnimalBehavior::turn_facing_select()
{
    int facing = owner->facing_random();
    return facing;
}

/* The lists of walking and following animals, and which animals were asleep (animal_asleep). */
void animal_walkers_clear(void);
void animal_walk_state_reset(void);
void animal_asleep_clear(void);
/* Whether the building behind `door` (an EVENT_DOOR_) stands: its stat in s_door_stats; true for a
 * door without one. */
bool is_animal_door_open(int door);
unsigned int walk_step_result_max(unsigned int current, unsigned int value);

#endif
