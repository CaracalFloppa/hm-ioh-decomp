/* nadenade_closing_node.cpp: the closing pose's timer, which ends the petting minigame.
 * The class is in game/minigames/nadenade_closing_node.hpp. */
#include "game/minigames/nadenade_closing_node.hpp"

#include "game/minigames/minigame.hpp"
#include "game/minigames/nadenade_animal_node.hpp"
#include "game/minigames/nadenade_minigame.hpp"

#include "system/input/input.hpp"

// --------------------
// FUNCTIONS
// --------------------

NadenadeClosingNode::NadenadeClosingNode(NadenadeAnimalNode *model) : model(model), frames(0)
{
}

NadenadeClosingNode::~NadenadeClosingNode()
{
}

bool NadenadeClosingNode::update()
{
    if (frames == 0) {
        model->set_pose(NADENADE_POSE_CLOSING);
    } else if (frames >= 450 || (g_touch_flags & TOUCH_PRESSED) != 0) {
        Minigame::instance()->next_step();
    }
    frames++;
    return true;
}

void *NadenadeClosingNode::operator new(size_t size)
{
    ObjectPoolEntry &entry = Minigame::instance()->pool_list.pools[NADENADE_POOL_CLOSING];
    entry.check();
    return ObjectNode::operator new(size, entry.pool);
}
