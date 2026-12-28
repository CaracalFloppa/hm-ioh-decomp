/* kemuri_node.cpp: the sheep's puff of smoke (KEMURI), a model effect that plays once.
 * The class is in game/minigames/kemuri_node.hpp. */
#include "game/minigames/kemuri_node.hpp"

#include "game/minigames/minigame.hpp"
#include "game/minigames/sheep_minigame.hpp"

// --------------------
// FUNCTIONS
// --------------------

KemuriNode::KemuriNode()
    : ModelEffectNode("rom/mdls/EFFECT/KEMURI/KEMURI.nsbmd", "rom/mdls/EFFECT/KEMURI/KEMURI.nsbca",
                      "rom/mdls/EFFECT/KEMURI/KEMURI.nsbma")
{
    joint_anm.set_loop(false);
    material_anm.set_loop(false);
}

KemuriNode::~KemuriNode()
{
}

void *KemuriNode::operator new(size_t size)
{
    ObjectPoolEntry &entry = Minigame::instance()->pool_list.pools[SHEEP_POOL_KEMURI];
    entry.check();
    return ObjectNode::operator new(size, entry.pool);
}

void KemuriNode::set_position(const VecFx32 *pos)
{
    model.set_position(pos);
}

void KemuriNode::pre_update_hook()
{
}

void KemuriNode::post_update_hook()
{
    if (!joint_anm.finished())
        return;
    joint_anm.set_frame(0, false);
    material_anm.set_frame(0, false);
    hide();
}
