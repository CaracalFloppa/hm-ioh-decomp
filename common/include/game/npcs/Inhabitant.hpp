/* Inhabitant.hpp: a village inhabitant on the field, a walking, talking NPC (its walk behaviors
 * are in game/npcs/npc_walk_behavior.hpp; they call the step / path members). */
#ifndef IOH_INHABITANT_HPP
#define IOH_INHABITANT_HPP

#include "common/types.h"

#include "game/animals/actor_shadow.hpp"
#include "game/animals/field_actor.hpp"
#include "game/calendar/game_clock.hpp"
#include "game/npcs/npc_goto.hpp" /* Inhabitant::walk */
#include "game/npcs/npc_walk_behavior.hpp"
#include "game/npcs/schedule.hpp"

/* Inhabitant::actor_flags. */
#define INHABITANT_WALK_KEEPS_FACING 0x01 /* walk_to with `facing_kept` sets it; read nowhere */
#define INHABITANT_HIDDEN 0x02            /* set_visible(0) */
#define INHABITANT_KEEPS_FACING 0x04      /* keep_facing */
#define INHABITANT_ASLEEP 0x08      /* sleep_begin: asleep in the player's house (shows SLEEP) */
#define INHABITANT_PASSABLE 0x10    /* setup; cleared once the inhabitant stands free */
#define INHABITANT_TALK_FROZEN 0x20 /* a message is up: the animation is stopped */

/* Inhabitant::screen_hit_rectangle: the touch box around the inhabitant's screen point (pixels). */
#define INHABITANT_HIT_HALF_WIDTH 10
#define INHABITANT_HIT_ABOVE 25
#define INHABITANT_HIT_BELOW 2

/* Inhabitant::anim_speed's modes (anim_speed_set; anim_speed_mode keeps the one a talk froze). */
enum NpcAnimSpeed { NPC_ANIM_SLOW = -1, NPC_ANIM_NORMAL, NPC_ANIM_FAST };

/* Inhabitant::set_action_anim's animations (SCRIPT_CMD_NPC_SET_ANIMATION's operand): the columns
 * of its pose tables. Each model's .xbb (rom/pics/char/inhabitant/) holds one cell set per
 * animation it has; the names are those sets' file names: <NAME>_stop, _walk, _sleep, the event
 * models' (FALSE_*) _holdout, _eat, _DANCE*, FISHING_ROD_*. An animation only the player models
 * (PLAYER_M_*, PLAYER_W_*: Mark and Chelsea in events) have is named after its set there
 * (player_m_tool_3 ...), with what its cells show. NOD and SHAKE_HEAD are named by their cells
 * (player_m_3: the head raised, then bowed; player_m_4: turned one way, then the other).
 * set_action_anim shows TOOL_3 turned. */
enum NpcActionAnim {
    NPC_ACTION_ANIM_STOP,              /* standing: <NAME>_stop */
    NPC_ACTION_ANIM_WALK,              /* <NAME>_walk */
    NPC_ACTION_ANIM_SLEEP,             /* <NAME>_sleep (has_sleep_set's), player_m_run_4 */
    NPC_ACTION_ANIM_NOD,               /* player_m_3 */
    NPC_ACTION_ANIM_SHAKE_HEAD,        /* player_m_4 */
    NPC_ACTION_ANIM_EAT,               /* PIERRE_eat, player_m_raise_5 */
    NPC_ACTION_ANIM_FISHING_ROD_SWING, /* FISHING_ROD_SWING, player_m_tool_4 */
    NPC_ACTION_ANIM_FISHING_ROD_STOP,  /* FISHING_ROD_STOP, player_m_tool_5 */
    NPC_ACTION_ANIM_TOOL_6,            /* player_m_tool_6: a rod raised */
    NPC_ACTION_ANIM_TOOL_7,            /* player_m_tool_7: a rod brought forward */
    NPC_ACTION_ANIM_TOOL_1,            /* player_m/w_tool_1: a wooden tool swung overhead */
    NPC_ACTION_ANIM_STOP_GIRL,         /* player_w_dance_stop_girl */
    NPC_ACTION_ANIM_WALK_GIRL,         /* player_w_dance_walk_girl */
    NPC_ACTION_ANIM_DANCE_STOP,        /* <NAME>_DANCE_STOP, player_w_dance_dancestop */
    NPC_ACTION_ANIM_DANCE_PRE,         /* <NAME>_DANCE_PRE, player_w_dance_pre */
    NPC_ACTION_ANIM_DANCE,             /* <NAME>_DANCE, player_w_dance */
    NPC_ACTION_ANIM_HOLDOUT,           /* <NAME>_holdout, player_m_run_5, player_m_raise_4 */
    NPC_ACTION_ANIM_TOOL_2,            /* player_m/w_tool_2: from behind, a round-headed tool */
    NPC_ACTION_ANIM_TOOL_3,            /* player_m/w_tool_3: a tool swung to the side */
    NPC_ACTION_ANIM_RAISE_1,           /* player_m_raise_1 */
    NPC_ACTION_ANIM_RUN_2,             /* player_m_run_2 */
    NPC_ACTION_ANIM_RUN_3,             /* player_m_run_3 */
    NPC_ACTION_ANIM_RAISE_6,           /* player_m_raise_6 */
    NPC_ACTION_ANIM_RUN_1,             /* player_m_run_1 */
    NPC_ACTION_ANIM_COUNT
};

/* A village inhabitant on the field: a FieldActor that overrides the destructors, update
 * and the empty render and vblank. */
struct Inhabitant : FieldActor {
    static void *operator new(size_t size);

    /* `id` and `model` are NpcIds. */
    Inhabitant(int id, ScheduleStep *step);         /* from a schedule step */
    Inhabitant(int model, int x, int z, s8 facing); /* at (x, z) */
    virtual ~Inhabitant();
    virtual bool update();
    virtual void render(); /* nothing */
    virtual void vblank(); /* nothing */

    void walk_to(int x, int z, int pace, bool facing_kept);
    void step_vector(int facing, int dist, VecFx32 *out, VecFx32 *step);
    bool path_clear(VecFx32 *point, VecFx32 *step);
    bool step_blocked(VecFx32 *step);
    int anim_speed(int mode);

    /* Talking (the script commands). */
    void begin_talking();
    bool record_talk();
    void begin_gift_talk();
    void mark_gift(int gift);
    /* Walking. */
    void walk_x(int x, int pace, bool facing_kept);
    void walk_z(int z, int pace, bool facing_kept);
    int walk_finish();
    void walk_stop();
    /* Facing, poses and showing. */
    void face_actor(NpcId other);
    void keep_facing(NpcId actor);
    void set_visible(int visible);
    void set_shadow_visible(int visible);
    void sleep_begin();
    void screen_hit_rectangle(int *left, int *right, int *top, int *bottom);
    void change_facing(int to);
    void set_action_anim(int anim); /* anim an NpcActionAnim */
    void set_z_offset(int offset);
    void anim_speed_set(int mode);
    void setup();
    void build_model();

    s32 id;       /* the inhabitant (inhabitant_of_model) */
    s32 model_id; /* the model's id, NPC_NONE: the inhabitant's own */
    bool talking;
    u32 actor_flags;    /* INHABITANT_* bits */
    NpcId faced_actor;  /* NPC_NONE: none */
    s32 z_offset;       /* added to the cell's depth (set_z_offset); 3 while asleep */
    s8 anim_speed_mode; /* the animation speed mode, anim_speed_set */
    NpcWalkBehavior *walk;
    ActorShadow shadow; /* the ground shadow */
};
IOH_CHECK_OFFSET(Inhabitant, id, 0x54);
IOH_CHECK_OFFSET(Inhabitant, model_id, 0x58);
IOH_CHECK_OFFSET(Inhabitant, talking, 0x5C);
IOH_CHECK_OFFSET(Inhabitant, actor_flags, 0x60);
IOH_CHECK_OFFSET(Inhabitant, faced_actor, 0x64);
IOH_CHECK_OFFSET(Inhabitant, z_offset, 0x68);
IOH_CHECK_OFFSET(Inhabitant, anim_speed_mode, 0x6C);
IOH_CHECK_OFFSET(Inhabitant, walk, 0x70);
IOH_CHECK_OFFSET(Inhabitant, shadow, 0x74);
IOH_CHECK_SIZE(Inhabitant, 0x7C);

#endif
