/* hand_node.cpp: the hand of the petting minigame.
 * The class is in game/minigames/hand_node.hpp. */
#include "game/minigames/hand_node.hpp"

#include <nitro/fx/fx_cp.h>

#include "game/minigames/minigame.hpp"
#include "game/minigames/nadenade_animal_node.hpp"
#include "game/minigames/nadenade_minigame.hpp"

#include "system/input/input.hpp"

// --------------------
// DATA
// --------------------

/* The progress at which each progress stage ends. */
static const int s_stage_ends[NADENADE_PROGRESS_STAGES] = {200,  2000, 4000, 6000,
                                                           8000, 9999, 10000};

// --------------------
// FUNCTIONS
// --------------------

HandNode::HandNode(NadenadeAnimalNode *model)
    : model(model), last_x(0), last_y(0), idle_frames(0), touching(0), near_head(0)
{
    create_sprite();
}

HandNode::~HandNode()
{
    release_sprite();
}

bool HandNode::update()
{
    track_touch();
    if (Minigame::instance()->finished == 0) {
        if (touching) {
            track_touch();
            measure_stroke();
        }
        update_idle();
    }
    update_hook();
    return true;
}

void HandNode::render()
{
    if (!touching)
        return;
    hand.submit();
}

void *HandNode::operator new(size_t size)
{
    ObjectPoolEntry &entry = Minigame::instance()->pool_list.pools[NADENADE_POOL_HAND];
    entry.check();
    return ObjectNode::operator new(size, entry.pool);
}

int nadenade_progress_limit(void)
{
    return NADENADE_PROGRESS_LIMIT;
}

/* The petted animal's progress stage, the first threshold the progress has not passed. */
int NadenadeAnimalNode::progress_stage()
{
    unsigned int i;

    for (i = 0; i < NADENADE_PROGRESS_STAGES; i++) {
        if (Minigame::instance()->progress <= s_stage_ends[i])
            return i;
    }
    return 0;
}

void HandNode::create_sprite()
{
    release_sprite();
    hand.create("HAND.NCBR", "HAND.NCLR", 0x80, 0x60, SCENE_UI_LAYER_TOP);
}

void HandNode::release_sprite()
{
    hand.release();
}

void HandNode::track_touch()
{
    touching = (g_touch_flags & TOUCH_DOWN) != 0;
    if (touching)
        hand.set_pos(g_touch_x, g_touch_y);
}

void HandNode::measure_stroke()
{
    unsigned short x;
    unsigned short y;
    int distance_sq;
    int dx;
    int dy;

    x = g_touch_x;
    y = g_touch_y;
    /* BUG: near_head survives a stylus lift, so a new press near the hotspot counts the jump
     * from the last touched point as a stroke: tapping at alternate spots by the head raises the
     * progress without stroking. */
    if (!near_head) {
        last_x = x;
        last_y = y;
    }
    dx = (int)x - model->hotspot_x;
    dy = (int)y - model->hotspot_y;
    near_head = dx * dx + dy * dy < NADENADE_STROKE_RADIUS * NADENADE_STROKE_RADIUS;
    if (near_head) {
        dx = (int)x - last_x;
        dy = (int)y - last_y;
        distance_sq = dx * dx + dy * dy;
        add_stroke((int)FX_FX32_TO_F32(FX_Sqrt(FX_F32_TO_FX32(distance_sq))));
    }
    last_x = x;
    last_y = y;
}

void HandNode::add_stroke(int distance)
{
    if (distance <= 1)
        return;
    Minigame::instance()->advance_progress(distance);
    if (Minigame::instance()->finished != 0)
        Minigame::instance()->next_step();
    idle_frames = 0;
}

void HandNode::update_idle()
{
    int frames = ++idle_frames;
    if (frames < NADENADE_IDLE_FRAMES) {
        model->set_pose(NADENADE_POSE_PETTED);
        return;
    }
    if (frames == NADENADE_IDLE_FRAMES) {
        model->set_pose(NADENADE_POSE_IDLE);
        return;
    }
    if (frames == NADENADE_IDLE_LONG_FRAMES) {
        model->set_pose(NADENADE_POSE_IDLE_LONG);
        return;
    }
    if (frames <= NADENADE_IDLE_LONG_FRAMES)
        return;
    /* NADENADE_IDLE_LONG_FRAMES itself has returned above, so the first drain comes one second
     * later, at 7 seconds without a counted stroke. */
    if (frames % FRAMES_PER_SECOND == 0)
        Minigame::instance()->advance_progress(NADENADE_IDLE_DRAIN);
}

void HandNode::update_hook()
{
}

/* Unused. They equal the two idle limits. */
static const s32 s_unk_021716a0[] = {180, 90};
