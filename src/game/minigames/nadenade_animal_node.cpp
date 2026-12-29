/* nadenade_animal_node.cpp: the petted animal of the petting minigame, its model and animations.
 * The classes are in game/minigames/nadenade_animal_node.hpp. */
#include "game/minigames/nadenade_animal_node.hpp"

#include <nnsys/g3d/util.h>
#include <nitro/fx/fx_trig.h>
#include <stdio.h>
#include <string.h>
#include <nnsys/g3d/binres/res_struct_accessor.h>

#include "common/animal_types.hpp"
#include "common/facing.hpp"

#include "game/minigames/hand_node.hpp"
#include "game/minigames/minigame.hpp"
#include "game/minigames/minigame_scene.hpp"
#include "game/minigames/nadenade_minigame.hpp"

#include "system/render/world_to_screen.hpp"

// --------------------
// CONSTANTS
// --------------------

/* NadenadeAnimalBody: each body animation's wrapper channels, its intro (when it has one) and then
 * the animation */
#define BODY_ANIM_CHANNELS 2
/* The long idle pose's texture frame (setup_idle_long): fanim.nsbta's last frame, which no
 * progress stage's pose uses. */
#define IDLE_LONG_FACE_FRAME (NADENADE_FACE_FRAMES - 1)
/* The closing pose's turn each frame (NadenadeAnimalNode::turn): a full turn in 256 frames. */
#define CLOSING_TURN ((u16) - 0x100)

// --------------------
// TYPES
// --------------------

/* A sprite of the closing ring: its angle and its distance (by the model's ring radius). */
struct RingPoint {
    u16 angle;
    fx32 distance;
};

/* A sprite placed in the closing pose: the ring point and the effect. */
struct RingEffect {
    int point;  /* -1 ends the list */
    int effect; /* a NadenadeEffect */
};

// --------------------
// DATA
// --------------------

/* The head's node, whose matrix gives the hotspot. */
static const char s_head_null[16] = "head_null";
/* The tables below are by the progress stage (progress_stage). The petting pose's cheeks: */
static const NadenadeCheek s_petted_cheek[NADENADE_PROGRESS_STAGES] = {
    NADENADE_CHEEK_PLAIN, NADENADE_CHEEK_PLAIN, NADENADE_CHEEK_PLAIN, NADENADE_CHEEK_BLUSH,
    NADENADE_CHEEK_BLUSH, NADENADE_CHEEK_BLUSH, NADENADE_CHEEK_BLUSH,
};
/* The petting pose's face: a frame of fanim.nsbta. */
static const int s_petted_frame[NADENADE_PROGRESS_STAGES] = {0, 3, 3, 3, 3, 2, 2};
/* The closing pose's body animation. */
static const NadenadeBodyAnim s_closing_anim[NADENADE_PROGRESS_STAGES] = {
    NADENADE_BODY_SIT, NADENADE_BODY_SIT, NADENADE_BODY_CRY,     NADENADE_BODY_CRY,
    NADENADE_BODY_CRY, NADENADE_BODY_CRY, NADENADE_BODY_CLOSING,
};
/* The closing pose's face. */
static const int s_closing_frame[NADENADE_PROGRESS_STAGES] = {1, 0, 3, 3, 3, 3, 3};
/* The closing ring's ten points, a tenth of a turn apart, and the effects placed on them by
 * progress stage. */
static const RingPoint s_ring_points[NADENADE_RING_POINTS] = {
    {0, FX32_ONE},      {0x1999, FX32_ONE}, {0x3332, FX32_ONE}, {0x4CCB, FX32_ONE},
    {0x6664, FX32_ONE}, {0x7FFD, FX32_ONE}, {0x9996, FX32_ONE}, {0xB32F, FX32_ONE},
    {0xCCC8, FX32_ONE}, {0xE661, FX32_ONE},
};
static const RingEffect s_ring_effects[NADENADE_PROGRESS_STAGES][NADENADE_RING_POINTS] = {
    {{-1, 0}},
    {{-1, 0}},
    {{1, NADENADE_EFFECT_ONPU}, {4, NADENADE_EFFECT_ONPU}, {-1, 0}},
    {{1, NADENADE_EFFECT_ONPU}, {3, NADENADE_EFFECT_ONPU}, {5, NADENADE_EFFECT_ONPU}, {-1, 0}},
    {{1, NADENADE_EFFECT_HEART}, {3, NADENADE_EFFECT_HEART}, {5, NADENADE_EFFECT_HEART}, {-1, 0}},
    {{0, NADENADE_EFFECT_HEART},
     {2, NADENADE_EFFECT_HEART},
     {4, NADENADE_EFFECT_HEART},
     {6, NADENADE_EFFECT_HEART},
     {8, NADENADE_EFFECT_HEART},
     {-1, 0}},
    {{0, NADENADE_EFFECT_HEART},
     {1, NADENADE_EFFECT_KIRAKIRA},
     {2, NADENADE_EFFECT_HEART},
     {3, NADENADE_EFFECT_KIRAKIRA},
     {4, NADENADE_EFFECT_HEART},
     {5, NADENADE_EFFECT_KIRAKIRA},
     {6, NADENADE_EFFECT_HEART},
     {7, NADENADE_EFFECT_KIRAKIRA},
     {8, NADENADE_EFFECT_HEART},
     {9, NADENADE_EFFECT_KIRAKIRA}},
};

// --------------------
// FUNCTIONS
// --------------------

NadenadeAnimalNode::NadenadeAnimalNode(int animal_type)
    : animal_type(animal_type), hotspot_x(0), hotspot_y(0), pose(NADENADE_POSE_PETTED), turn(0)
{
    place_camera();
    load();
}

NadenadeAnimalNode::~NadenadeAnimalNode()
{
    free_parts();
}

bool NadenadeAnimalNode::update()
{
    if (pose == NADENADE_POSE_PETTED)
        update_petted();
    update_parts();
    model.update();
    model.rotate(turn);
    post_update_parts();
    return true;
}

void NadenadeAnimalNode::render()
{
    model.render();
}

void *NadenadeAnimalNode::operator new(size_t size)
{
    ObjectPoolEntry &entry = Minigame::instance()->pool_list.pools[NADENADE_POOL_ANIMAL];
    entry.check();
    return ObjectNode::operator new(size, entry.pool);
}

void NadenadeAnimalNode::set_pose(NadenadePose next)
{
    switch (next) {
    case NADENADE_POSE_PETTED:
        setup_petted();
        break;
    case NADENADE_POSE_IDLE:
        setup_idle();
        break;
    case NADENADE_POSE_IDLE_LONG:
        setup_idle_long();
        break;
    case NADENADE_POSE_CLOSING:
        setup_closing();
        break;
    }
    pose = next;
}

void NadenadeAnimalNode::load()
{
    load_model();
    body.load(&model, animal_type);
    fanim.load(&model, animal_type);
    cheek.load(&model, animal_type);
    watch_head();
}

void NadenadeAnimalNode::free_parts()
{
    cheek.free();
    fanim.free();
    body.free();
    model.free_model();
}

void NadenadeAnimalNode::place_camera()
{
    MinigameScene *scene = Minigame::instance()->scene;
    scene->camera.set_position(camera_position(animal_type));
    scene->camera.set_target(camera_target(animal_type));
}

void NadenadeAnimalNode::load_model()
{
    char path[64];
    model_path(path, animal_type);
    model.load(path);
}

void NadenadeAnimalNode::update_parts()
{
    body.update();
    fanim.update();
    cheek.update();
}

void NadenadeAnimalNode::post_update_parts()
{
    body.post_update();
    fanim.post_update();
    cheek.post_update();
}

void NadenadeAnimalNode::update_petted()
{
    int stage = progress_stage();
    fanim.set_frame(s_petted_frame[stage]);
    cheek.set_state(s_petted_cheek[stage]);
}

void NadenadeAnimalNode::setup_petted()
{
    update_petted();
}

void NadenadeAnimalNode::setup_idle()
{
    fanim.set_frame(0);
    cheek.set_state(NADENADE_CHEEK_PLAIN);
}

void NadenadeAnimalNode::setup_idle_long()
{
    fanim.set_frame(IDLE_LONG_FACE_FRAME);
    cheek.set_state(NADENADE_CHEEK_PLAIN);
}

void NadenadeAnimalNode::setup_closing()
{
    int stage;
    MinigameScene *scene;
    const VecFx32 *pos;
    const VecFx32 *look;
    const RingEffect *sprites;
    const VecFx32 *center;
    u32 scale;
    fx32 radius;
    u32 i;

    stage = progress_stage();
    body.queue(s_closing_anim[stage]);
    fanim.set_frame(s_closing_frame[stage]);
    model.set_angle(ANGLE_45);
    turn = CLOSING_TURN;
    scene = Minigame::instance()->scene;
    pos = closing_camera_position(animal_type);
    look = camera_target(animal_type);
    VecFx32 target = {0, look->y, look->z}; /* centered, unlike the horse's own */
    scene->camera.set_position(pos);
    scene->camera.set_target(&target);
    sprites = s_ring_effects[stage];
    center = ring_center(animal_type);
    radius = ring_radius(animal_type);
    scale = ring_scale(animal_type);
    {
        VecFx32 sprite_pos;
        int point;
        /* The last progress stage's row fills all ten points with no -1, so this loop stops on
         * the i bound, after reading one entry past s_ring_effects. */
        for (i = 0; (point = sprites[i].point) != -1 && i < NADENADE_RING_POINTS; i++) {
            const RingPoint *ring_point = &s_ring_points[point];
            fx32 distance = FX_Mul(ring_point->distance, radius);
            int angle = ring_point->angle;
            sprite_pos.x = center->x + FX_Mul(distance, FX_CosIdx(angle));
            sprite_pos.y = center->y + FX_Mul(distance, FX_SinIdx(angle));
            sprite_pos.z = center->z;
            nadenade_effect_show(sprites[i].effect, &sprite_pos, scale);
        }
    }
}

void NadenadeAnimalNode::set_hotspot(int x, int y)
{
    hotspot_x = x;
    hotspot_y = y;
}

/* The node head_callback reports to. */
static NadenadeAnimalNode *s_watched;

void NadenadeAnimalNode::watch_head()
{
    s_watched = this;
    model.set_callback(head_callback, NNS_G3D_SBC_NODEDESC, NNS_G3D_SBC_CALLBACK_TIMING_C);
}

/* At the head's node, the current matrix's translation projected to the screen */
void NadenadeAnimalNode::head_callback(NNSG3dRS *render_state)
{
    MtxFx43 matrix;
    VecFx32 head;
    int x;
    int y;
    int id = node_index(render_state, s_head_null);
    if (id != NNS_G3dRSGetCurrentNodeDescID(render_state))
        return;
    NNS_G3dGetCurrentMtx(&matrix, NULL);
    head.x = matrix._30;
    head.y = matrix._31;
    head.z = matrix._32;
    world_to_screen(&head, &x, &y);
    s_watched->set_hotspot(x, y);
}

/* model_node_index again. */
int NadenadeAnimalNode::node_index(NNSG3dRS *render_state, const char *name)
{
    return NNS_G3dGetResDictIdxByName(&render_state->pRenderObj->resMdl->nodeInfo.dict,
                                      (const NNSG3dResName *)name);
}

NadenadeAnimalPart::NadenadeAnimalPart()
{
}

NadenadeAnimalPart::~NadenadeAnimalPart()
{
    free();
}

void NadenadeAnimalPart::free()
{
    anm()->detach();
}

void NadenadeAnimalPart::update()
{
}

void NadenadeAnimalPart::post_update()
{
}

ModelAnmWrapper *NadenadeAnimalPart::anm()
{
    return &wrapper;
}

NadenadeAnimalBody::NadenadeAnimalBody() : anim(-1), queued(-1), unk_2C(0)
{
    u32 i;
    for (i = 0; i < ARRAY_COUNT(intro); i++)
        intro[i] = 0;
}

NadenadeAnimalBody::~NadenadeAnimalBody()
{
}

void NadenadeAnimalBody::load(ModelNode *model, int animal_type)
{
    char path[64];
    int channel;
    u32 i;
    free();
    wrapper.bind_model(model->model, NADENADE_BODY_ANIMS * BODY_ANIM_CHANNELS);
    for (channel = 0, i = 0; i < ARRAY_COUNT(intro); i++, channel += BODY_ANIM_CHANNELS) {
        NadenadeAnimalNode::anim_path(path, animal_type, i, 1);
        if (strlen(path) != 0) {
            wrapper.set_channel(channel, path);
            intro[i] = 1;
        } else {
            intro[i] = 0;
        }
        NadenadeAnimalNode::anim_path(path, animal_type, i, 0);
        wrapper.set_channel(channel + 1, path);
    }
    model->set_slot(MODEL_SLOT_JOINT, &wrapper);
    set_anim(NADENADE_BODY_STOP);
}

void NadenadeAnimalBody::update()
{
}

void NadenadeAnimalBody::post_update()
{
    if (!wrapper.finished())
        return;
    if (queued != -1) {
        set_anim(queued);
        queued = -1;
        return;
    }
    play(false);
}

void NadenadeAnimalBody::queue(int next)
{
    queued = next;
    if (next == -1)
        return;
    wrapper.set_loop(false);
}

void NadenadeAnimalBody::set_anim(int next)
{
    anim = next;
    play(has_intro(next));
}

void NadenadeAnimalBody::play(int with_intro)
{
    wrapper.play(channel(anim, with_intro));
    wrapper.set_loop(with_intro == 0);
}

int NadenadeAnimalBody::channel(int index, int with_intro)
{
    index *= BODY_ANIM_CHANNELS;
    if (with_intro == 0)
        index++;
    return index;
}

u8 NadenadeAnimalBody::has_intro(int index)
{
    return intro[index];
}

NadenadeAnimalFanim::NadenadeAnimalFanim()
{
}

NadenadeAnimalFanim::~NadenadeAnimalFanim()
{
}

void NadenadeAnimalFanim::load(ModelNode *model, int animal_type)
{
    char path[64];
    free();
    NadenadeAnimalNode::fanim_path(path, animal_type);
    wrapper.bind(model->model, path);
    wrapper.play(0);
    model->set_slot(MODEL_SLOT_TEXTURE_SRT, &wrapper);
    set_frame(0);
}

void NadenadeAnimalFanim::set_frame(int index)
{
    s32 frames[NADENADE_FACE_FRAMES] = {0, FX32_ONE, FX32_CONST(2), FX32_CONST(3), FX32_CONST(4)};
    wrapper.hold_frame(frames[index]);
}

NadenadeAnimalCheek::NadenadeAnimalCheek() : hold(0)
{
}

NadenadeAnimalCheek::~NadenadeAnimalCheek()
{
}

void NadenadeAnimalCheek::load(ModelNode *model, int animal_type)
{
    char path[64];
    free();
    NadenadeAnimalNode::cheek_path(path, animal_type);
    wrapper.bind(model->model, path);
    wrapper.play(0);
    wrapper.set_loop(true);
    model->set_slot(MODEL_SLOT_MATERIAL, &wrapper);
    set_state(NADENADE_CHEEK_PLAIN);
}

void NadenadeAnimalCheek::update()
{
    if (wrapper.frame_passed(hold))
        wrapper.pause();
    else
        wrapper.resume();
}

void NadenadeAnimalCheek::post_update()
{
}

void NadenadeAnimalCheek::set_state(NadenadeCheek cheek)
{
    switch (cheek) {
    case NADENADE_CHEEK_BLUSH:
        hold = FX32_CONST(10); /* frame 10 */
        break;
    case NADENADE_CHEEK_PLAIN:
        hold = 0;
        break;
    }
}

/* By the model: the camera position, the closing position, the camera target, the closing ring. */
static const VecFx32 s_camera_positions[NADENADE_MODEL_COUNT] = {
    /* NADENADE_MODEL_CHICK */ {0, FX32_CONST(0.7), FX32_CONST(2.5)},
    /* NADENADE_MODEL_CHICKEN */ {0, FX32_ONE, FX32_CONST(3.2)},
    /* NADENADE_MODEL_CALF */ {0, FX32_CONST(1.5), FX32_CONST(5.5)},
    /* NADENADE_MODEL_COW */ {0, FX32_CONST(2), FX32_CONST(7.5)},
    /* NADENADE_MODEL_LAMB */ {0, FX32_ONE, FX32_CONST(3.5)},
    /* NADENADE_MODEL_SHEEP */ {0, FX32_CONST(2), FX32_CONST(4.7)},
    /* NADENADE_MODEL_SHEEP_NAKED */ {0, FX32_CONST(2), FX32_CONST(4.7)},
    /* NADENADE_MODEL_DOG */ {0, FX32_ONE, FX32_CONST(4)},
    /* NADENADE_MODEL_HORSE */ {FX32_CONST(2.5), FX32_CONST(4), FX32_CONST(7)},
};
static const VecFx32 s_closing_camera_positions[NADENADE_MODEL_COUNT] = {
    /* NADENADE_MODEL_CHICK */ {0, FX32_CONST(1.7), FX32_CONST(3.5)},
    /* NADENADE_MODEL_CHICKEN */ {0, FX32_CONST(2), FX32_CONST(4.2)},
    /* NADENADE_MODEL_CALF */ {0, FX32_CONST(2.5), FX32_CONST(6.5)},
    /* NADENADE_MODEL_COW */ {0, FX32_CONST(3), FX32_CONST(8.5)},
    /* NADENADE_MODEL_LAMB */ {0, FX32_CONST(2), FX32_CONST(4.5)},
    /* NADENADE_MODEL_SHEEP */ {0, FX32_CONST(3), FX32_CONST(5.7)},
    /* NADENADE_MODEL_SHEEP_NAKED */ {0, FX32_CONST(3), FX32_CONST(5.7)},
    /* NADENADE_MODEL_DOG */ {0, FX32_CONST(2), FX32_CONST(5)},
    /* NADENADE_MODEL_HORSE */ {0, FX32_CONST(5), FX32_CONST(8)},
};
static const VecFx32 s_camera_targets[NADENADE_MODEL_COUNT] = {
    /* NADENADE_MODEL_CHICK */ {0, FX32_CONST(0.5), 0},
    /* NADENADE_MODEL_CHICKEN */ {0, FX32_CONST(0.8), 0},
    /* NADENADE_MODEL_CALF */ {0, FX32_CONST(1.2), 0},
    /* NADENADE_MODEL_COW */ {0, FX32_CONST(2), 0},
    /* NADENADE_MODEL_LAMB */ {0, FX32_CONST(0.7), 0},
    /* NADENADE_MODEL_SHEEP */ {0, FX32_CONST(1.2), 0},
    /* NADENADE_MODEL_SHEEP_NAKED */ {0, FX32_CONST(1.2), 0},
    /* NADENADE_MODEL_DOG */ {0, FX32_CONST(0.7), 0},
    /* NADENADE_MODEL_HORSE */ {-FX32_ONE, FX32_CONST(3.2), 0},
};
static const VecFx32 s_ring_centers[NADENADE_MODEL_COUNT] = {
    /* NADENADE_MODEL_CHICK */ {0, FX32_CONST(0.7), FX32_CONST(0.9)},
    /* NADENADE_MODEL_CHICKEN */ {0, FX32_ONE, FX32_ONE},
    /* NADENADE_MODEL_CALF */ {0, FX32_CONST(1.9), FX32_CONST(4)},
    /* NADENADE_MODEL_COW */ {0, FX32_CONST(2.5), FX32_CONST(5)},
    /* NADENADE_MODEL_LAMB */ {0, FX32_CONST(1.3), FX32_CONST(2.5)},
    /* NADENADE_MODEL_SHEEP */ {0, FX32_CONST(2.1), FX32_CONST(3)},
    /* NADENADE_MODEL_SHEEP_NAKED */ {0, FX32_CONST(2.1), FX32_CONST(3)},
    /* NADENADE_MODEL_DOG */ {0, FX32_CONST(0.9), FX32_CONST(1.2)},
    /* NADENADE_MODEL_HORSE */ {0, FX32_CONST(4.2), FX32_CONST(5)},
};
static const fx32 s_ring_radii[NADENADE_MODEL_COUNT] = {
    /* NADENADE_MODEL_CHICK */ FX32_CONST(0.7),
    /* NADENADE_MODEL_CHICKEN */ FX32_ONE,
    /* NADENADE_MODEL_CALF */ FX32_CONST(0.8),
    /* NADENADE_MODEL_COW */ FX32_CONST(1.1),
    /* NADENADE_MODEL_LAMB */ FX32_CONST(0.7),
    /* NADENADE_MODEL_SHEEP */ FX32_CONST(0.9),
    /* NADENADE_MODEL_SHEEP_NAKED */ FX32_CONST(0.9),
    /* NADENADE_MODEL_DOG */ FX32_CONST(1.2),
    /* NADENADE_MODEL_HORSE */ FX32_ONE,
};
static const fx32 s_ring_scales[NADENADE_MODEL_COUNT] = {
    /* NADENADE_MODEL_CHICK */ FX32_CONST(0.3),
    /* NADENADE_MODEL_CHICKEN */ FX32_CONST(0.5),
    /* NADENADE_MODEL_CALF */ FX32_CONST(0.4),
    /* NADENADE_MODEL_COW */ FX32_CONST(0.5),
    /* NADENADE_MODEL_LAMB */ FX32_CONST(0.3),
    /* NADENADE_MODEL_SHEEP */ FX32_CONST(0.4),
    /* NADENADE_MODEL_SHEEP_NAKED */ FX32_CONST(0.4),
    /* NADENADE_MODEL_DOG */ FX32_CONST(0.5),
    /* NADENADE_MODEL_HORSE */ FX32_CONST(0.5),
};

const VecFx32 *NadenadeAnimalNode::camera_position(int animal_type)
{
    return &s_camera_positions[model_of(animal_type)];
}

const VecFx32 *NadenadeAnimalNode::closing_camera_position(int animal_type)
{
    return &s_closing_camera_positions[model_of(animal_type)];
}

const VecFx32 *NadenadeAnimalNode::camera_target(int animal_type)
{
    return &s_camera_targets[model_of(animal_type)];
}

const VecFx32 *NadenadeAnimalNode::ring_center(int animal_type)
{
    return &s_ring_centers[model_of(animal_type)];
}

fx32 NadenadeAnimalNode::ring_radius(int animal_type)
{
    return s_ring_radii[model_of(animal_type)];
}

fx32 NadenadeAnimalNode::ring_scale(int animal_type)
{
    return s_ring_scales[model_of(animal_type)];
}

/* The models' directories, the model files, the body animations by model and animation ({intro,
 * loop}; "" none), the texture and cheek animations. */
static char *s_dir = "rom/mdls/NADENADE/";
static char *s_dirs[NADENADE_MODEL_COUNT] = {
    /* NADENADE_MODEL_CHICK */ "HIYOKO/",
    /* NADENADE_MODEL_CHICKEN */ "NIWA/",
    /* NADENADE_MODEL_CALF */ "COW_S/",
    /* NADENADE_MODEL_COW */ "COW/",
    /* NADENADE_MODEL_LAMB */ "LAMB/",
    /* NADENADE_MODEL_SHEEP */ "SHEEP_b/",
    /* NADENADE_MODEL_SHEEP_NAKED */ "SHEEP_a/",
    /* NADENADE_MODEL_DOG */ "DOG/",
    /* NADENADE_MODEL_HORSE */ "HORSE/",
};
static char *s_model_name = "model.nsbmd";
static char *s_anim_names[NADENADE_MODEL_COUNT][NADENADE_BODY_ANIMS][2] = {
    /* NADENADE_MODEL_CHICK */
    {{"", "stop.nsbca"},
     {"sitdown.nsbca", "sitdown_stop.nsbca"},
     {"", "naki.nsbca"},
     {"", "habataki.nsbca"}},
    /* NADENADE_MODEL_CHICKEN */
    {{"", "stop.nsbca"},
     {"sitdown.nsbca", "sitdown_stop.nsbca"},
     {"", "naki.nsbca"},
     {"", "habataki.nsbca"}},
    /* NADENADE_MODEL_CALF */
    {{"", "stop.nsbca"},
     {"sitdown.nsbca", "sitdown_stop.nsbca"},
     {"", "naki.nsbca"},
     {"", "kanjyo.nsbca"}},
    /* NADENADE_MODEL_COW */
    {{"", "stop.nsbca"},
     {"sitdown.nsbca", "sitdown_stop.nsbca"},
     {"", "naki.nsbca"},
     {"", "kanjyo.nsbca"}},
    /* NADENADE_MODEL_LAMB */
    {{"", "stop.nsbca"},
     {"sitdown.nsbca", "sitdown_stop.nsbca"},
     {"", "naki.nsbca"},
     {"", "kanjyo.nsbca"}},
    /* NADENADE_MODEL_SHEEP */
    {{"", "stop.nsbca"},
     {"sitdown.nsbca", "sitdown_stop.nsbca"},
     {"", "naki.nsbca"},
     {"", "kanjyo.nsbca"}},
    /* NADENADE_MODEL_SHEEP_NAKED */
    {{"", "stop.nsbca"},
     {"sitdown.nsbca", "sitdown_stop.nsbca"},
     {"", "naki.nsbca"},
     {"", "kanjyo.nsbca"}},
    /* NADENADE_MODEL_DOG */
    {{"", "stop.nsbca"},
     {"", "mimitare.nsbca"},
     {"sitdown.nsbca", "sitdown_stop.nsbca"},
     {"", "kanjyo.nsbca"}},
    /* NADENADE_MODEL_HORSE */
    {{"", "stop.nsbca"}, {"", "buruburu.nsbca"}, {"", "furimuki.nsbca"}, {"", "kanjyo.nsbca"}},
};
static char *s_fanim_name = "fanim.nsbta";
static char *s_cheek_name = "cheek.nsbma";

void NadenadeAnimalNode::model_path(char *path, int animal_type)
{
    model_dir(path, animal_type);
    strcat(path, s_model_name);
}

void NadenadeAnimalNode::anim_path(char *path, int animal_type, int anim, bool intro)
{
    char *name = s_anim_names[model_of(animal_type)][anim][!intro];
    if (name != NULL && strlen(name) != 0) {
        model_dir(path, animal_type);
        strcat(path, name);
        return;
    }
    sprintf(path, "");
}

void NadenadeAnimalNode::fanim_path(char *path, int animal_type)
{
    model_dir(path, animal_type);
    strcat(path, s_fanim_name);
}

void NadenadeAnimalNode::cheek_path(char *path, int animal_type)
{
    model_dir(path, animal_type);
    strcat(path, s_cheek_name);
}

int NadenadeAnimalNode::model_of(int animal_type)
{
    switch (animal_type) {
    case ANIMAL_CHICK:
        return NADENADE_MODEL_CHICK;
    case ANIMAL_CHICKEN:
        return NADENADE_MODEL_CHICKEN;
    case ANIMAL_CALF:
        return NADENADE_MODEL_CALF;
    case ANIMAL_COW:
    case ANIMAL_COW_PREGNANT:
        return NADENADE_MODEL_COW;
    case ANIMAL_LAMB:
        return NADENADE_MODEL_LAMB;
    case ANIMAL_SHEEP:
    case ANIMAL_SHEEP_PREGNANT:
        return NADENADE_MODEL_SHEEP;
    case ANIMAL_SHEEP_NAKED:
        return NADENADE_MODEL_SHEEP_NAKED;
    case ANIMAL_DOG:
        return NADENADE_MODEL_DOG;
    case ANIMAL_HORSE:
        return NADENADE_MODEL_HORSE;
    }
    /* Any other type is taken as a model number: past ANIMAL_HORSE it reads past the model
     * tables. */
    return animal_type;
}

void NadenadeAnimalNode::model_dir(char *path, int animal_type)
{
    sprintf(path, "%s", s_dir);
    strcat(path, s_dirs[model_of(animal_type)]);
}

/* Never used. Many files have such a word: docs/architecture.md, "Memory". */
static u32 s_unk_0217335c;
