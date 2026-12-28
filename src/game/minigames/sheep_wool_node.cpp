/* sheep_wool_node.cpp: the tufts of wool flying off the sheep.
 * The class is in game/minigames/sheep_wool_node.hpp. */
#include "game/minigames/sheep_wool_node.hpp"

#include <nitro/fx/fx_trig.h>
#include <nnsys/g3d/model.h>

#include "game/minigames/minigame.hpp"
#include "game/minigames/sheep_minigame.hpp"

#include "system/math/random.hpp"
#include "system/render/model.hpp"

// --------------------
// FUNCTIONS
// --------------------

SheepWoolNode::SheepWoolNode() : ModelEffectNode("rom/mdls/SHEEP_wool/SHEEP_wool_wool.nsbmd", 0, 0)
{
    alpha = 0;
    reset();
}

SheepWoolNode::~SheepWoolNode()
{
}

void *SheepWoolNode::operator new(size_t size)
{
    ObjectPoolEntry &entry = Minigame::instance()->pool_list.pools[SHEEP_POOL_WOOL];
    entry.check();
    return ObjectNode::operator new(size, entry.pool);
}

void SheepWoolNode::set_position(const VecFx32 *position)
{
    VEC_Set(&pos, position->x, position->y, position->z);
}

void SheepWoolNode::pre_update_hook()
{
    VEC_Add(&pos, &velocity, &pos);
    /* This replaces reset's random upward speed after one frame: each tuft jumps 1..3 units on
     * its first update, then every tuft rises at the same 0.1 a frame. */
    velocity.y = FX32_CONST(0.1);
    model.set_position(&pos);
    NNS_G3dMdlSetMdlAlpha(model.model->model_info, 0, alpha >> FX32_SHIFT);
    alpha -= FX32_CONST(2);
}

void SheepWoolNode::post_update_hook()
{
    if (alpha >= 0)
        return;
    reset();
    hide();
}

void SheepWoolNode::reset()
{
    int angle = rand_range(0, 0xffff);
    unsigned int speed = rand_range(2, 6);

    fx32 x = FX_SinIdx(angle) >> 2;
    fx32 z = FX_CosIdx(angle) >> 2;
    velocity.x = x;
    velocity.y = FX_F32_TO_FX32(0.5f * speed);
    velocity.z = z;
    alpha = FX32_CONST(MODEL_ALPHA_OPAQUE);
}
