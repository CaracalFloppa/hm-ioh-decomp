/* sheep_node.cpp: the sheep of the shearing minigame.
 * The class is in game/minigames/sheep_node.hpp. */
#include "game/minigames/sheep_node.hpp"

#include <nnsys/g3d/util.h>
#include <nitro/fx/fx_trig.h>
#include <nitro/fx/fx_vec.h>

#include "common/facing.hpp"
#include "common/sound_labels.hpp"

#include "game/minigames/minigame.hpp"
#include "game/minigames/model_node_index.hpp"
#include "game/minigames/sheep_minigame.hpp"

#include "system/input/input.hpp"
#include "system/math/random.hpp"
#include "system/render/world_to_screen.hpp"
#include "system/sound/sound.hpp"

// --------------------
// DATA
// --------------------

static const char wool_names[SHEEP_WOOL_PIECES][16] = {
    "Wool_1",  "Wool_2",  "Wool_3",  "Wool_4",  "Wool_5",  "Wool_6",  "Wool_7",
    "Wool_8",  "Wool_9",  "Wool_10", "Wool_11", "Wool_12", "Wool_13", "Wool_14",
    "Wool_15", "Wool_16", "Wool_17", "Wool_18", "Wool_19", "Wool_20", "Wool_21",
    "Wool_22", "Wool_23", "Wool_24", "Wool_25",
};

/* The ring of points and the sheep the render callbacks draw. */
static struct {
    VecFx32 directions[FACING_COUNT]; /* one each ANGLE_45 */
    SheepNode *current;
} sheep;

// --------------------
// FUNCTIONS
// --------------------

int sheep_run_speed(int sheared)
{
    const int scales[SHEEP_SHEAR_STAGE_COUNT] = {
        /* SHEEP_SHEAR_EARLY */ FX32_CONST(0.25),
        /* SHEEP_SHEAR_MIDDLE */ FX32_CONST(0.375),
        /* SHEEP_SHEAR_LATE */ FX32_CONST(0.5),
    };
    return scales[sheep_shear_stage(sheared)];
}

int sheep_run_frame_step(int sheared)
{
    const int steps[SHEEP_SHEAR_STAGE_COUNT] = {
        /* SHEEP_SHEAR_EARLY */ FX32_CONST(2),
        /* SHEEP_SHEAR_MIDDLE */ FX32_CONST(3),
        /* SHEEP_SHEAR_LATE */ FX32_CONST(4),
    };
    return steps[sheep_shear_stage(sheared)];
}

int sheep_fanim_frame(int sheared)
{
    const int frames[SHEEP_SHEAR_STAGE_COUNT] = {
        /* SHEEP_SHEAR_EARLY */ 0,
        /* SHEEP_SHEAR_MIDDLE */ 0,
        /* SHEEP_SHEAR_LATE */ FX32_ONE,
    };
    return frames[sheep_shear_stage(sheared)];
}

SheepShearStage sheep_shear_stage(unsigned int sheared)
{
    if (sheared <= SHEEP_SHEAR_EARLY_MAX) {
        return SHEEP_SHEAR_EARLY;
    }
    if (sheared > SHEEP_SHEAR_EARLY_MAX && sheared <= SHEEP_SHEAR_MIDDLE_MAX) {
        return SHEEP_SHEAR_MIDDLE;
    }
    return SHEEP_SHEAR_LATE;
}

void sheep_ring_points_init(void)
{
    VecFx32 *point = sheep.directions;
    for (int angle = 0; angle < FACING_COUNT * ANGLE_45; angle += ANGLE_45) {
        VEC_Set(point++, FX_Mul(FX_SinIdx(angle), FX32_CONST(15)), 0,
                FX_Mul(FX_CosIdx(angle), FX32_CONST(15)));
    }
}

void sheep_ring_points_pick(VecFx32 *start, VecFx32 *target)
{
    int i = rand_range(0, FACING_COUNT - 1);
    int j = facing_opposite(i);
    *start = sheep.directions[i];
    *target = sheep.directions[j];
}

const fx32 SheepNode::start_xz = FX32_CONST(1000);

SheepNode::SheepNode() : sheared(0), shear_cooldown(0)
{
    load_model();
    VEC_Set(&pos, start_xz, 0, start_xz);
    VEC_Set(&direction, 0, 0, 0);
    VEC_Set(&hotspot, start_xz, 0, start_xz);
    sheep_ring_points_init();
    pick_run();
}

SheepNode::~SheepNode()
{
    free_model();
}

bool SheepNode::update()
{
    update_play();
    move();
    update_model();
    return true;
}

void SheepNode::render()
{
    model.render();
}

void *SheepNode::operator new(size_t size)
{
    ObjectPoolEntry &entry = Minigame::instance()->pool_list.pools[SHEEP_POOL_SHEEP];
    entry.check();
    return ObjectNode::operator new(size, entry.pool);
}

int sheep_progress_limit(void)
{
    return SHEEP_PROGRESS_LIMIT;
}

void SheepNode::load_model()
{
    model.load("rom/mdls/SHEEP_wool/SHEEP_wool_model.nsbmd");
    run.bind(model.model, "rom/mdls/SHEEP_wool/SHEEP_wool_run.nsbca");
    run.play(0);
    run.set_loop(true);
    model.set_slot(MODEL_SLOT_JOINT, &run);
    fanim.bind(model.model, "rom/mdls/SHEEP_wool/fanim.nsbta");
    fanim.play(0);
    fanim.hold_frame(0);
    model.set_slot(MODEL_SLOT_TEXTURE_SRT, &fanim);
    register_callbacks();
}

void SheepNode::free_model()
{
    fanim.detach();
    run.detach();
    model.free_model();
}

void SheepNode::update_play()
{
    if (Minigame::instance()->finished != 0)
        return;
    touch_update();
    Minigame::instance()->tick_countdown();
    if (Minigame::instance()->finished == 0)
        return;
    Minigame::instance()->next_step();
}

void SheepNode::move()
{
    fx32 speed = sheep_run_speed(sheared_count());
    VecFx32 step;

    VEC_Set(&step, FX_Mul(direction.x, speed), 0, FX_Mul(direction.z, speed));
    VEC_Add(&pos, &step, &pos);
    if (!target_passed())
        return;
    pick_run();
    if (Minigame::instance()->finished == 0)
        return;
    ObjectPoolEntry &entry = Minigame::instance()->pool_list.pools[SHEEP_POOL_SHEEP];
    entry.update_enabled = false;
    entry.render_enabled = false;
}

void SheepNode::update_model()
{
    run.set_frame_step(sheep_run_frame_step(sheared_count()));
    fanim.hold_frame(sheep_fanim_frame(sheared_count()));
    model.set_position(&pos);
    model.update();
    if (!run.frame_passed(FX32_CONST(19)))
        return;
    sheep_kemuri_effect_show(&pos);
    if (Minigame::instance()->finished != 0)
        return;
    sound_play(SEQ_SHEEP_RUN, SOUND_VOICE_SE);
}

void SheepNode::touch_update()
{
    if (shear_cooldown == 0) {
        int x;
        int y;
        int dx;
        int dy;
        if (!(g_touch_flags & TOUCH_PRESSED))
            return;
        world_to_screen(&hotspot, &x, &y);
        dx = g_touch_x - x;
        dy = g_touch_y - y;
        if (dx * dx + dy * dy >= SHEEP_TOUCH_RADIUS * SHEEP_TOUCH_RADIUS)
            return;
        sound_play(SEQ_SHEEP_ANGRY, SOUND_VOICE_SE);
        /* shear() cannot fail here: the last piece brings the progress to its limit, which
         * finishes the minigame and stops touch_update. */
        if (!shear())
            return;
        Minigame::instance()->advance_progress(SHEEP_PIECE_POINTS);
        sheep_wool_effects_show(&hotspot);
        shear_cooldown = SHEEP_SHEAR_COOLDOWN;
        sound_play(SEQ_SHEEP_FASA, SOUND_VOICE_SE);
    } else {
        shear_cooldown--;
    }
}

void SheepNode::pick_run()
{
    sheep_ring_points_pick(&pos, &target);
    direction = direction_to_target();
    model.set_angle(FX_Atan2Idx(target.x - pos.x, target.z - pos.z));
}

bool SheepNode::target_passed()
{
    if (at_target())
        return true;
    VecFx32 to_target = direction_to_target();
    return VEC_DotProduct(&direction, &to_target) < 0;
}

bool SheepNode::at_target()
{
    return pos.x == target.x && pos.y == target.y && pos.z == target.z;
}

VecFx32 SheepNode::direction_to_target()
{
    VecFx32 to_target;
    VEC_Subtract(&target, &pos, &to_target);
    VEC_Normalize(&to_target, &to_target);
    return to_target;
}

bool SheepNode::shear()
{
    bool cut = false;
    if (can_shear()) {
        sheared++;
        cut = true;
    }
    return cut;
}

bool SheepNode::can_shear()
{
    return sheared_count() < SHEEP_WOOL_PIECES;
}

u32 SheepNode::sheared_count()
{
    return sheared;
}

void SheepNode::register_callbacks()
{
    sheep.current = this;
    model.set_init_func(sheep_render_callbacks_set);
}

/* The model's render init (NNSG3dRS): the per-node callbacks */
void sheep_render_callbacks_set(NNSG3dRS *render_state)
{
    NNS_G3dRSSetCallBack(render_state, sheep_hotspot_capture, NNS_G3D_SBC_NODEDESC,
                         NNS_G3D_SBC_CALLBACK_TIMING_C);
    NNS_G3dRSSetCallBack(render_state, sheep_sheared_wool_hide, NNS_G3D_SBC_NODE,
                         NNS_G3D_SBC_CALLBACK_TIMING_B);
}

/* At the body node, the current matrix's translation is the sheep's hotspot */
void sheep_hotspot_capture(NNSG3dRS *render_state)
{
    static const char body_null[16] = "body_null";
    MtxFx43 matrix;
    int id = model_node_index(render_state, body_null);
    if (id != NNS_G3dRSGetCurrentNodeDescID(render_state))
        return;
    NNS_G3dGetCurrentMtx(&matrix, NULL);
    VEC_Set(&sheep.current->hotspot, matrix._30, matrix._31, matrix._32);
}

/* Hides the first `sheared` wool pieces */
void sheep_sheared_wool_hide(NNSG3dRS *render_state)
{
    unsigned int i;
    unsigned int count;
    int id;
    count = sheep.current->sheared;
    for (i = 0; i < count; i++) {
        id = model_node_index(render_state, wool_names[i]);
        if (id == NNS_G3dRSGetCurrentNodeID(render_state))
            render_state->pVisAnmResult->isVisible = FALSE;
    }
}
