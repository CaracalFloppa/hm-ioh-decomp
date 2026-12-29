/* Inhabitant.cpp: a village inhabitant on the field: its model, walking, facing, talking and its
 * ground shadow. The class is in game/npcs/Inhabitant.hpp. */
#include "game/npcs/Inhabitant.hpp"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <nitro/fx/fx_vec.h>

#include "common/facing.hpp"
#include "common/game_stat_ids.hpp"
#include "common/heap.h"
#include "common/npc_ids.hpp"
#include "common/object_manager.hpp"

#include "game/animals/field_actor.hpp"
#include "game/animals/field_actor_step.hpp"
#include "game/field/Game.hpp"
#include "game/game_state/game_state.hpp"
#include "game/npcs/inhabitant_of_model.hpp"
#include "game/npcs/InhabitantManager.hpp"
#include "game/npcs/npc_action_pattern_walker.hpp"
#include "game/npcs/npc_model.hpp"
#include "game/npcs/npc_places.hpp"
#include "game/npcs/npc_schedule_follower.hpp"
#include "game/npcs/schedule.hpp"
#include "game/player/player.hpp"
#include "game/player/PlayerUser.hpp"

#include "system/render/world_to_screen.hpp"
#include "system/sprite/cell.hpp"
#include "system/text/MsgTalk.hpp"

// --------------------
// DATA
// --------------------

/* Four words no code reads. -100 and -1 are also two values of ScheduleStep::behavior,
 * NPC_BEHAVIOR_NO_SHADOW and NPC_BEHAVIOR_STILL. */
static const s32 s_unk_0219ef0c[] = {-100, -1, -4, 12};

// --------------------
// CONSTANTS
// --------------------

/* Never read: a child's model is in the residents' directory. */
#define CHILD_MODEL_DIRS 2 /* boy, girl */
static const char *s_child_dirs[CHILD_MODEL_DIRS] = {"rom/pics/char/boy/", "rom/pics/char/girl/"};

/* The model directories (build_model: an inhabitant group's shared model, a resident's own, a
 * special model). */
#define NPC_MODEL_PATH_SIZE 256 /* build_model's path: rom/pics/<dir>/<name>.xbb */
enum NpcModelDir { NPC_DIR_CATEGORY, NPC_DIR_RESIDENT, NPC_DIR_SPECIAL, NPC_MODEL_DIRS };
static const char *s_npc_dirs[NPC_MODEL_DIRS] = {
    /* NPC_DIR_CATEGORY */ "rom/pics/char/category/",
    /* NPC_DIR_RESIDENT */ "rom/pics/char/inhabitant/",
    /* NPC_DIR_SPECIAL */ "rom/pics/char/inhabitant/",
};

/* The poses of the special models (rows from NPC_PLAYER_M; NPC_MARK uses NPC_PLAYER_M's row,
 * NPC_CHELSEA NPC_PLAYER_W's), by animation (NpcActionAnim): the model's cell set, in its .xbb's
 * order, or -1 (none). The columns of a row's first line: STOP, WALK, SLEEP, NOD, SHAKE_HEAD, EAT,
 * FISHING_ROD_SWING, FISHING_ROD_STOP, TOOL_6, TOOL_7, TOOL_1, STOP_GIRL; of its second: WALK_GIRL,
 * DANCE_STOP, DANCE_PRE, DANCE, HOLDOUT, TOOL_2, TOOL_3, RAISE_1, RUN_2, RUN_3, RAISE_6, RUN_1. */
static const s8 s_model_poses[NPC_MARK_STAND - NPC_PLAYER_M][NPC_ACTION_ANIM_COUNT] = {
    /* NPC_PLAYER_M */ {0,  1,  -1, 2,  3,  -1, -1, -1, -1, -1, -1, -1,
                        -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
    /* NPC_PLAYER_M_RUN */ {0,  1,  7,  2,  3, -1, -1, -1, -1, -1, -1, -1,
                            -1, -1, -1, -1, 8, -1, -1, -1, 5,  6,  -1, 4},
    /* NPC_PLAYER_M_TOOL */ {0,  1,  -1, 2,  3,  -1, 7, 8,  9,  10, 4,  -1,
                             -1, -1, -1, -1, -1, 5,  6, -1, -1, -1, -1, -1},
    /* NPC_PLAYER_M_RAISE */ {0,  1,  -1, 2,  3, 8,  -1, -1, -1, -1, -1, -1,
                              -1, -1, -1, -1, 7, -1, -1, 4,  -1, -1, 9,  -1},
    /* NPC_PLAYER_W */ {0,  1,  -1, 2,  3,  -1, -1, -1, -1, -1, -1, -1,
                        -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
    /* NPC_PLAYER_W_RUN */ {0,  1,  7,  2,  3, -1, -1, -1, -1, -1, -1, -1,
                            -1, -1, -1, -1, 8, -1, -1, -1, 5,  6,  -1, 4},
    /* NPC_PLAYER_W_TOOL */ {0,  1,  -1, 2,  3,  -1, -1, -1, -1, -1, 4,  -1,
                             -1, -1, -1, -1, -1, 5,  6,  -1, -1, -1, -1, -1},
    /* NPC_PLAYER_W_RAISE */ {0,  1,  -1, 2,  3, 8,  -1, -1, -1, -1, -1, -1,
                              -1, -1, -1, -1, 7, -1, -1, 4,  -1, -1, 9,  -1},
    /* NPC_PLAYER_W_DANCE */ {1, 2, -1, 3, 4,  -1, -1, -1, -1, -1, -1, 7,
                              8, 5, 6,  0, -1, -1, -1, -1, -1, -1, -1, -1},
    /* NPC_FALSE_VAUGHN */ {1,  2,  -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
                            -1, -1, -1, -1, 0,  -1, -1, -1, -1, -1, -1, -1},
    /* NPC_FALSE_ELLIOT */ {1,  2,  -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
                            -1, -1, -1, -1, 0,  -1, -1, -1, -1, -1, -1, -1},
    /* NPC_FALSE_DENNY */ {1,  2,  -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
                           -1, -1, -1, -1, 0,  -1, -1, -1, -1, -1, -1, -1},
    /* NPC_FALSE_SHEA */ {1,  2,  -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
                          -1, -1, -1, -1, 0,  -1, -1, -1, -1, -1, -1, -1},
    /* NPC_FALSE_PIERRE */ {1,  2,  -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
                            -1, -1, -1, -1, 0,  -1, -1, -1, -1, -1, -1, -1},
    /* NPC_FALSE_PIERRE2 */ {1,  2,  -1, -1, -1, 0,  -1, -1, -1, -1, -1, -1,
                             -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
    /* NPC_FALSE_JULIA */ {1,  2,  -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
                           -1, -1, -1, -1, 0,  -1, -1, -1, -1, -1, -1, -1},
    /* NPC_FALSE_JULIA2 */ {3,  4, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
                            -1, 2, 1,  0,  -1, -1, -1, -1, -1, -1, -1, -1},
    /* NPC_FALSE_NATALIE */ {1,  2,  -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
                             -1, -1, -1, -1, 0,  -1, -1, -1, -1, -1, -1, -1},
    /* NPC_FALSE_NATALIE2 */ {3,  4, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
                              -1, 2, 1,  0,  -1, -1, -1, -1, -1, -1, -1, -1},
    /* NPC_FALSE_LANNA */ {3,  4,  -1, -1, -1, -1, 1,  0,  -1, -1, -1, -1,
                           -1, -1, -1, -1, 2,  -1, -1, -1, -1, -1, -1, -1},
    /* NPC_FALSE_LANNA2 */ {3,  4, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
                            -1, 2, 1,  0,  -1, -1, -1, -1, -1, -1, -1, -1},
    /* NPC_FALSE_SABRINA */ {1,  2,  -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
                             -1, -1, -1, -1, 0,  -1, -1, -1, -1, -1, -1, -1},
    /* NPC_FALSE_SABRINA2 */ {3,  4, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
                              -1, 2, 1,  0,  -1, -1, -1, -1, -1, -1, -1, -1},
    /* NPC_FALSE_WITCH_PRINCESS */ {1,  2,  -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
                                    -1, -1, -1, -1, 0,  -1, -1, -1, -1, -1, -1, -1},
};

// --------------------
// FUNCTIONS
// --------------------

/* Constructor from `step` of inhabitant `id`'s schedule: it stands at the step's
 * place and either follows the schedule or walks an action pattern. */
Inhabitant::Inhabitant(int id, ScheduleStep *step)
    : id(id), model_id(NPC_NONE), talking(0), actor_flags(0), faced_actor(NPC_NONE), z_offset(0),
      anim_speed_mode(0), walk(0)
{
    int wait;
    fx32 z;
    fx32 x;
    NpcSchedulePoint position;

    if (step->place == NPC_PLACE_PLAYER_HOUSE) {
        if (id == NPC_MARK) {
            model_id = NPC_PLAYER_M_RUN;
        } else if (id == NPC_CHELSEA) {
            model_id = NPC_PLAYER_W_RUN;
        }
    }
    if (step->behavior >= 0) {
        wait = step->behavior * 60;
    } else {
        wait = NpcScheduleFollower::wait_never;
    }
    /* step->x / 10 and step->z / 10 are integer divisions: a schedule point drops its tenths
     * (toward zero) and lands on a whole unit, unlike the scripts' positions (pop() / 10.0f). */
    z = FX_F32_TO_FX32(step->z / 10);
    x = FX_F32_TO_FX32(step->x / 10);
    position.vec.x = x;
    position.vec.y = 0;
    position.vec.z = z;
    set_xyz(FX_F32_TO_FX32(step->x / 10), 0, FX_F32_TO_FX32(step->z / 10));
    if (step->behavior >= 0 || step->behavior == NPC_BEHAVIOR_STILL ||
        step->behavior == NPC_BEHAVIOR_NO_SHADOW) {
        walk = new ("Inhabitant.cpp(87)") NpcScheduleFollower(this, step, &position, wait);
    } else {
        walk = new ("Inhabitant.cpp(91)")
            NpcActionPatternWalker(this, abs(step->behavior) - NPC_BEHAVIOR_PATTERN_BASE);
    }
    if (InhabitantManager::instance()->is_resident(this->id) &&
        step->place != NPC_PLACE_PLAYER_HOUSE) {
        if (step->behavior == NPC_BEHAVIOR_STILL || step->behavior == NPC_BEHAVIOR_NO_SHADOW) {
            model_id = this->id + (NPC_MARK_STAND - NPC_MARK); /* the resident's _STAND model */
        }
    }
    setup();
    change_facing(step->facing);
    if (step->behavior == NPC_BEHAVIOR_NO_SHADOW) {
        shadow.hide();
    }
}

/* Constructor; the inhabitant with `model` at (x, z) facing `facing`. */
Inhabitant::Inhabitant(int model, int x, int z, s8 facing)
    : id(inhabitant_of_model(model)), talking(0), actor_flags(0), faced_actor(NPC_NONE),
      z_offset(0), anim_speed_mode(0), walk(0)
{
    NpcGoto *walk;

    if (!npc_is_event_model(model)) {
        model = NPC_NONE;
    }
    model_id = model;
    set_xyz(x, 0, z);
    walk = new ("Inhabitant.cpp(135)") NpcGoto(this);
    this->walk = walk;
    setup();
    change_facing(facing);
}

Inhabitant::~Inhabitant()
{
    delete walk;
}

/* While no message is up, start blocking the player again once the player is out of the way, step
 * the walk and keep facing the actor to face; then show the model and the shadow. */
bool Inhabitant::update()
{
    if (!InhabitantManager::instance()->field_scene()->text_box->is_active() &&
        GameState::instance()->menu_lock != 1) {
        if ((actor_flags & INHABITANT_PASSABLE) != 0 &&
            !is_point_in_reach_of_pool(pos(), POOL_PLAYER_USER)) {
            actor_flags &= ~INHABITANT_PASSABLE;
            reach = default_reach;
        }
        if (!talking && walk != 0) {
            walk->update();
        }
        if ((actor_flags & INHABITANT_TALK_FROZEN) != 0) {
            anim_speed_set(anim_speed_mode);
            actor_flags &= ~INHABITANT_TALK_FROZEN;
        }
        if ((actor_flags & INHABITANT_ASLEEP) != 0) {
            set_action_anim(NPC_ACTION_ANIM_SLEEP);
            motion.cell->set_animation_speed(anim_speed(NPC_ANIM_NORMAL));
        }
        if ((actor_flags & INHABITANT_KEEPS_FACING) != 0) {
            face_actor(faced_actor);
        }
    } else {
        if ((~actor_flags & INHABITANT_TALK_FROZEN) != 0) {
            motion.cell->set_animation_speed(0);
        }
        actor_flags |= INHABITANT_TALK_FROZEN;
    }
    if ((actor_flags & INHABITANT_HIDDEN) == 0) {
        cell_submit();
        shadow.place(pos());
        motion.cell->set_z(motion.cell->world_z + z_offset);
    }
    effect_update();
    return true;
}

/* Nothing. */
void Inhabitant::render()
{
}

/* Nothing. */
void Inhabitant::vblank()
{
}

/* Start talking: the standing pose, face the player and have the player face
 * the inhabitant. */
void Inhabitant::begin_talking()
{
    talking = true;
    set_action_anim(NPC_ACTION_ANIM_STOP);
    face_actor(NPC_PLAYER);
    player_face_toward();
}

/* Records a talk with the inhabitant (today's talk, talked to here, met; the days since the last
 * contact restart) and ends the talk. SCRIPT_CMD_NPC_RECORD_TALK; SCRIPT_CMD_INHABITANT_SET_TALKED
 * does the same by inhabitant id (a remodel's first-visit scene counts as that day's talk). */
bool Inhabitant::record_talk()
{
    GameState *game_state = GameState::instance();

    game_state->inhabitant_talked_today_set(id, 1);
    game_state->inhabitant_talked_here_set(id, 1);
    game_state->inhabitant_days_since_contact_set(id, 0);
    game_state->inhabitant_met_set(id, 1);
    talking = false;
    return false;
}

/* Start a gift talk (the same steps; the script ends it with mark_gift). */
void Inhabitant::begin_gift_talk()
{
    talking = true;
    set_action_anim(NPC_ACTION_ANIM_STOP);
    face_actor(NPC_PLAYER);
    player_face_toward();
}

/* Talking ends; `gift` records a gift given today. */
void Inhabitant::mark_gift(int gift)
{
    if (gift != 0)
        GameState::instance()->inhabitant_gift_today_set(id, 1);
    talking = false;
}

/* Walk along x to `x`. */
void Inhabitant::walk_x(int x, int pace, bool facing_kept)
{
    VecFx32 *here = pos();

    walk_to(x, here->z, pace, facing_kept);
}

/* Walk along z to `z`. */
void Inhabitant::walk_z(int z, int pace, bool facing_kept)
{
    VecFx32 *here = pos();

    walk_to(here->x, z, pace, facing_kept);
}

/* End the walk where the inhabitant stands and keep its present facing from now on (turned back to
 * after two seconds); returns it. */
int Inhabitant::walk_finish()
{
    return static_cast<NpcGoto *>(walk)->arrive();
}

/* Stop the walk. */
void Inhabitant::walk_stop()
{
    static_cast<NpcGoto *>(walk)->reset();
}

/* Face the player (NPC_PLAYER) or the inhabitant `other`. */
void Inhabitant::face_actor(NpcId other)
{
    if (other == NPC_PLAYER) {
        face_player();
        return;
    }
    face_point(static_cast<FieldObject *>(InhabitantManager::instance()->live_find(other))->pos());
}

/* Keeps the inhabitant turned toward `actor`, NPC_PLAYER too; NPC_NONE: no longer. */
void Inhabitant::keep_facing(NpcId actor)
{
    if (actor == NPC_NONE) {
        actor_flags &= ~INHABITANT_KEEPS_FACING;
        faced_actor = NPC_NONE;
    } else {
        actor_flags |= INHABITANT_KEEPS_FACING;
        faced_actor = actor;
    }
}

/* Show or hide the inhabitant and its shadow. */
void Inhabitant::set_visible(int visible)
{
    if (visible != 0) {
        actor_flags &= ~INHABITANT_HIDDEN;
        shadow.show();
    } else {
        actor_flags |= INHABITANT_HIDDEN;
        shadow.hide();
    }
}

/* Show or hide the shadow. */
void Inhabitant::set_shadow_visible(int visible)
{
    if (visible != 0)
        shadow.show();
    else
        shadow.hide();
}

/* Fall asleep: no shadow, and the cell drawn 3 units nearer the viewer, in front of the bed. */
void Inhabitant::sleep_begin()
{
    actor_flags |= INHABITANT_ASLEEP;
    shadow.hide();
    z_offset = FX32_CONST(3);
}

/* The inhabitant's touch rectangle on the screen. */
void Inhabitant::screen_hit_rectangle(int *left, int *right, int *top, int *bottom)
{
    int x;
    int y;

    world_to_screen(pos(), &x, &y);
    *left = x - INHABITANT_HIT_HALF_WIDTH;
    *right = x + INHABITANT_HIT_HALF_WIDTH;
    *top = y - INHABITANT_HIT_ABOVE;
    *bottom = y + INHABITANT_HIT_BELOW;
}

/* Face `to` when it is not the facing already. */
void Inhabitant::change_facing(int to)
{
    if (to != facing)
        set_facing(to);
}

/* Show the animation `anim` (an NpcActionAnim) from the inhabitant's or its model's
 * pose table. */
void Inhabitant::set_action_anim(int anim)
{
    /* The other inhabitants' cell sets for STOP, WALK and SLEEP: <NAME>_stop, _walk; [1] for
     * those whose .xbb holds <NAME>_sleep first (has_sleep_set, and the player's child from toddler
     * on): _sleep, _stop, _walk. A baby has one set for all.
     * Nothing checks `anim`: a later animation reads past the row. */
    static const s8 poses[][3] = {
        {0, 1, -1},
        {1, 2, 0},
    };
    int sel;
    u32 column;
    GameState *game_state;
    int model;
    int pose;
    int idx;

    game_state = GameState::instance();
    model = model_id;
    column = anim;
    if (model == NPC_NONE && (id != NPC_MARK && id != NPC_CHELSEA)) {
        if (InhabitantManager::instance()->has_sleep_set(id) ||
            (id == NPC_CHILD_A && game_state->stat_get(STAT_CHILD_STAGE) >= CHILD_STAGE_TODDLER) ||
            (id == NPC_CHILD_B && game_state->stat_get(STAT_CHILD_STAGE) >= CHILD_STAGE_TODDLER))
            sel = 1;
        else
            sel = 0;
        if ((id == NPC_CHILD_A && game_state->stat_get(STAT_CHILD_STAGE) == CHILD_STAGE_BABY) ||
            (id == NPC_CHILD_B && game_state->stat_get(STAT_CHILD_STAGE) == CHILD_STAGE_BABY))
            column = 0;
        pose = poses[sel][column];
    } else {
        if (model >= NPC_MARK_STAND && model <= NPC_HARVEST_GODDESS_STAND) {
            pose = 0;
        } else {
            if (id == NPC_MARK && model == NPC_NONE)
                idx = NPC_PLAYER_M - NPC_PLAYER_M;
            else if (id == NPC_CHELSEA && model == NPC_NONE)
                idx = NPC_PLAYER_W - NPC_PLAYER_M;
            else
                idx = model - NPC_PLAYER_M;
            pose = s_model_poses[idx][column];
        }
    }
    if (pose == motion.shown)
        return;
    if (anim == NPC_ACTION_ANIM_TOOL_3)
        pose_cell_set(pose, facing == FACING_LEFT ? FACING_DOWN : FACING_LEFT);
    else
        pose_cell_set(pose, facing);
}

/* Set the depth. */
void Inhabitant::set_z_offset(int offset)
{
    z_offset = offset;
}

/* Set the animation speed mode and give the motion cell its speed. */
void Inhabitant::anim_speed_set(int mode)
{
    anim_speed_mode = mode;
    motion.cell->set_animation_speed(anim_speed(mode));
}

/* Take a new inhabitant's memory from the inhabitants' pool. */
void *Inhabitant::operator new(size_t size)
{
    return ObjectNode::operator new(size, g_object_manager.pool[POOL_INHABITANT]);
}

/* Set up: the height of the effects over the head, not talked to on this map yet, and the model. */
void Inhabitant::setup()
{
    actor_flags |= INHABITANT_PASSABLE;
    reach = -1;
    set_effect_height(12);
    GameState::instance()->inhabitant_talked_here_set(id, 0);
    build_model();
}

/* Load the model, rom/pics/<dir>/<name>.xbb, the standing pose and the shadow. */
void Inhabitant::build_model()
{
    char path[NPC_MODEL_PATH_SIZE] = {0};
    int model;

    model = model_id;
    if (model == NPC_NONE)
        model = id;
    if (InhabitantManager::instance()->is_resident(model))
        strcpy(path, s_npc_dirs[NPC_DIR_RESIDENT]);
    else if (!npc_is_event_model(model))
        strcpy(path, s_npc_dirs[NPC_DIR_CATEGORY]);
    else
        strcpy(path, s_npc_dirs[NPC_DIR_SPECIAL]);
    /* path already starts with the directory */
    sprintf(path, "%s%s.xbb", path, npc_model_name_get(model));
    if (InhabitantManager::instance()->cell_set_ids(model) == 0) {
        InhabitantManager *manager = InhabitantManager::instance();
        int value = npc_cell_set_count_get(model);
        cellset_create(path, value, manager->visitor_palette(model), 0, 0);
    } else {
        InhabitantManager *manager = InhabitantManager::instance();
        int value = npc_cell_set_count_get(model);
        cellset_create_from_array(path, value, manager->cell_set_ids(model), 0, 0);
    }
    set_action_anim(NPC_ACTION_ANIM_STOP);
    motion.cell->set_animation_speed(anim_speed(NPC_ANIM_NORMAL));
    shadow.spawn(InhabitantManager::instance()->has_large_shadow(id), -4);
}

/* Walk to (x, z), turned the way it walks, or with `facing_kept` keeping its facing. The walk is
 * one straight line, along x when x differs: a target off that line is reached by a jump at its end
 * (walk_x and walk_z, the only callers, change one axis). */
void Inhabitant::walk_to(int x, int z, int pace, bool facing_kept)
{
    VecFx32 target;
    NpcGoto *goto_walk = static_cast<NpcGoto *>(walk);

    target.x = x;
    target.y = 0;
    target.z = z;
    goto_walk->start(&target, (signed char)pace);
    if (facing_kept) {
        actor_flags |= INHABITANT_WALK_KEEPS_FACING;
        goto_walk->kept_facing = facing;
    }
    if (facing_kept)
        set_facing((signed char)facing);
    else
        set_facing(walk->step_facing);
}

/* The inhabitant's step `dist` long in direction `facing` (a diagonal leaves
 * the angle unset; no caller passes one): the step goes to `step` and the point
 * it reaches from the inhabitant's position to `out`. */
void Inhabitant::step_vector(int facing, int dist, VecFx32 *out, VecFx32 *step)
{
    int angle;

    switch (facing) {
    case FACING_DOWN:
        angle = 0;
        break;
    case FACING_RIGHT:
        angle = ANGLE_90;
        break;
    case FACING_UP:
        angle = ANGLE_180;
        break;
    case FACING_LEFT:
        angle = ANGLE_270;
        break;
    }
    const Vec &vector = vector_from_angle(angle, dist);
    *step = vector.vec;
    VEC_Add(pos(), step, out);
}

/* Whether the inhabitant may step to `point`. Not when another inhabitant is in the way there, nor
 * toward the player when the player is; an inhabitant standing exactly on the player may always
 * step away. */
bool Inhabitant::path_clear(VecFx32 *point, VecFx32 *step)
{
    VecFx32 away;
    VecFx32 dir;
    PlayerUser *player;

    if (VEC_Mag(step) == 0) {
        return false;
    }
    if ((actor_flags & INHABITANT_PASSABLE) == 0) {
        player = InhabitantManager::instance()->field_scene()->player;
        if (player != 0) {
            VEC_Subtract(pos(), player->pos(), &away);
            if (VEC_Mag(&away) > 0) {
                VEC_Normalize(&away, &away);
                VEC_Normalize(step, &dir);
                if (VEC_DotProduct(&dir, &away) < 0) {
                    if (is_point_in_reach_of_pool(point, POOL_PLAYER_USER)) {
                        return false;
                    }
                }
            } else {
                return true;
            }
        }
    }
    return !is_point_in_reach_of_pool(point, POOL_INHABITANT);
}

/* Whether a field cell or the map stops the step. */
bool Inhabitant::step_blocked(VecFx32 *step)
{
    return is_step_blocked(step, 0);
}

/* The motion cell's animation speed for mode `mode`: -1 -> 0x400 (slow), 0 ->
 * 0x1000 (normal), 1 -> 0x2000 (fast), anything else 0. */
int Inhabitant::anim_speed(int mode)
{
    switch (mode) {
    case NPC_ANIM_NORMAL:
        return FX32_ONE;
    case NPC_ANIM_FAST:
        return FX32_CONST(2);
    case NPC_ANIM_SLOW:
        return FX32_CONST(0.25);
    default:
        return 0;
    }
}
