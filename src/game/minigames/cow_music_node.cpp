/* cow_music_node.cpp: the dancing cow of the milking minigame, its model and animations.
 * The classes are in game/minigames/cow_music_node.hpp. */
#include "game/minigames/cow_music_node.hpp"

#include "common/facing.hpp"

#include "game/minigames/cow_minigame.hpp"
#include "game/minigames/milk_bottle_row.hpp"
#include "game/minigames/minigame.hpp"

// --------------------
// CONSTANTS
// --------------------

/* The model's turn each frame: a full turn in 512 frames. */
#define COW_MUSIC_TURN ((u16) - 0x80)

// --------------------
// DATA
// --------------------

/* The model, the body animations (by the row's speed stage) and the texture animation. */
static char *model_path = "rom/mdls/COW_music/COW_music_model.nsbmd";
static char *anim_names[] = {
    "rom/mdls/COW_music/COW_music_stop.nsbca",   "rom/mdls/COW_music/COW_music_s.nsbca",
    "rom/mdls/COW_music/COW_music_m.nsbca",      "rom/mdls/COW_music/COW_music_l.nsbca",
    "rom/mdls/COW_music/COW_music_kanjyo.nsbca",
};
static char *fanim_path = "rom/mdls/COW_music/COW_music_fanim.nsbta";
/* The texture animation's frame, by body animation. */
static const s32 s_frames[] = {0, FX32_ONE, FX32_ONE, FX32_ONE, FX32_ONE};

// --------------------
// FUNCTIONS
// --------------------

CowMusicNode::CowMusicNode(MilkBottleRow *row) : anim(this), fanim(this), row(row)
{
    load_model();
}

CowMusicNode::~CowMusicNode()
{
    free_model();
}

bool CowMusicNode::update()
{
    update_parts();
    model.rotate(COW_MUSIC_TURN);
    model.update();
    post_update_parts();
    return true;
}

void CowMusicNode::render()
{
    model.render();
}

void *CowMusicNode::operator new(size_t size)
{
    ObjectPoolEntry &entry = Minigame::instance()->pool_list.pools[COW_POOL_COW_MUSIC];
    entry.check();
    return ObjectNode::operator new(size, entry.pool);
}

void CowMusicNode::load_model()
{
    model.load(model_path);
    model.set_angle(ANGLE_90);
    anim.load(&model);
    fanim.load(&model);
}

void CowMusicNode::free_model()
{
    fanim.free();
    anim.free();
    model.free_model();
}

void CowMusicNode::update_parts()
{
    anim.update();
    fanim.update();
}

void CowMusicNode::post_update_parts()
{
    anim.post_update();
    fanim.post_update();
}

MilkBottleRow *CowMusicNode::row_get()
{
    return row;
}

CowMusicPart::CowMusicPart(CowMusicNode *owner) : owner(owner)
{
}

CowMusicPart::~CowMusicPart()
{
    free();
}

void CowMusicPart::free()
{
    anm()->detach();
}

ModelAnmWrapper *CowMusicPart::anm()
{
    return &wrapper;
}

CowMusicAnim::CowMusicAnim(CowMusicNode *owner) : CowMusicPart(owner), index(0), queued(-1)
{
}

CowMusicAnim::~CowMusicAnim()
{
}

void CowMusicAnim::load(ModelNode *model)
{
    free();
    wrapper.bind(model->model, anim_names, ARRAY_COUNT(anim_names));
    wrapper.play(0);
    model->set_slot(MODEL_SLOT_JOINT, &wrapper);
    play(0);
}

void CowMusicAnim::update()
{
    int stage = owner->row_get()->speed_stage();
    if (index == stage)
        return;
    queue(stage);
}

void CowMusicAnim::post_update()
{
    if (wrapper.finished() && queued != -1)
        play(queued);
}

void CowMusicAnim::queue(int next)
{
    queued = next;
    if (next == -1)
        return;
    wrapper.set_loop(false);
}

void CowMusicAnim::play(int next)
{
    index = next;
    queued = -1;
    wrapper.play(next);
    wrapper.set_loop(true);
}

CowMusicFanim::CowMusicFanim(CowMusicNode *owner) : CowMusicPart(owner)
{
}

CowMusicFanim::~CowMusicFanim()
{
}

void CowMusicFanim::load(ModelNode *model)
{
    free();
    wrapper.bind(model->model, fanim_path);
    wrapper.play(0);
    model->set_slot(MODEL_SLOT_TEXTURE_SRT, &wrapper);
    wrapper.hold_frame(0);
}

void CowMusicFanim::update()
{
    wrapper.hold_frame(s_frames[owner->anim.index]);
}

void CowMusicFanim::post_update()
{
}
