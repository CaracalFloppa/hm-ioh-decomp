/* looping_effect_node.cpp: the petting minigame's effects, the musical notes, the heart and the
 * sparkle.
 * The classes are in game/minigames/looping_effect_node.hpp. */
#include "game/minigames/looping_effect_node.hpp"

#include <string.h>

#include "game/minigames/minigame.hpp"
#include "game/minigames/nadenade_minigame.hpp"

// --------------------
// FUNCTIONS
// --------------------

LoopingEffectNode::LoopingEffectNode(char *model_path, char *joint_anm_path,
                                     char *material_anm_path)
    : ModelEffectNode(model_path, joint_anm_path, material_anm_path)
{
    if (joint_anm_path != 0 && strlen(joint_anm_path) != 0)
        joint_anm.set_loop(true);
    if (material_anm_path != 0 && strlen(material_anm_path) != 0)
        material_anm.set_loop(true);
}

LoopingEffectNode::~LoopingEffectNode()
{
}

void LoopingEffectNode::set_position(const VecFx32 *pos)
{
    model.set_position(pos);
}

void LoopingEffectNode::set_scale(s32 scale)
{
    model.set_scale(scale, scale, scale);
}

static char *onpu_models[] = {
    "rom/mdls/EFFECT/ONPU_HEART/ONPU_green.nsbmd",  "rom/mdls/EFFECT/ONPU_HEART/ONPU_pink.nsbmd",
    "rom/mdls/EFFECT/ONPU_HEART/ONPU_blue.nsbmd",   "rom/mdls/EFFECT/ONPU_HEART/ONPU_orange.nsbmd",
    "rom/mdls/EFFECT/ONPU_HEART/ONPU_purple.nsbmd", "rom/mdls/EFFECT/ONPU_HEART/ONPU_yellow.nsbmd",
};
static char *onpu_anm = "rom/mdls/EFFECT/ONPU_HEART/ONPU_green_a.nsbca";

OnpuNode::OnpuNode(OnpuColor color) : LoopingEffectNode(onpu_models[color], onpu_anm, 0)
{
}

OnpuNode::~OnpuNode()
{
}

void *OnpuNode::operator new(size_t size)
{
    ObjectPoolEntry &entry = Minigame::instance()->pool_list.pools[NADENADE_POOL_ONPU];
    entry.check();
    return ObjectNode::operator new(size, entry.pool);
}

static EffectModelFiles heart_files = {
    "rom/mdls/EFFECT/ONPU_HEART/heart_an.nsbmd",
    "rom/mdls/EFFECT/ONPU_HEART/heart_an.nsbca",
    "rom/mdls/EFFECT/ONPU_HEART/heart_an.nsbma",
};

HeartNode::HeartNode()
    : LoopingEffectNode(heart_files.model, heart_files.joint_anm, heart_files.material_anm)
{
}

HeartNode::~HeartNode()
{
}

void *HeartNode::operator new(size_t size)
{
    ObjectPoolEntry &entry = Minigame::instance()->pool_list.pools[NADENADE_POOL_HEARTS];
    entry.check();
    return ObjectNode::operator new(size, entry.pool);
}

static EffectModelFiles kirakira_files = {
    "rom/mdls/EFFECT/KIRAKIRA/KIRAKIRA.nsbmd",
    "rom/mdls/EFFECT/KIRAKIRA/KIRAKIRA.nsbca",
    "rom/mdls/EFFECT/KIRAKIRA/KIRAKIRA.nsbma",
};

KirakiraNode::KirakiraNode()
    : LoopingEffectNode(kirakira_files.model, kirakira_files.joint_anm, kirakira_files.material_anm)
{
}

KirakiraNode::~KirakiraNode()
{
}

void *KirakiraNode::operator new(size_t size)
{
    ObjectPoolEntry &entry = Minigame::instance()->pool_list.pools[NADENADE_POOL_KIRAKIRA];
    entry.check();
    return ObjectNode::operator new(size, entry.pool);
}
