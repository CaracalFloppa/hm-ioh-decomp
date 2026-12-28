/* end_button_node.cpp: the petting minigame's end button.
 * The class is in game/minigames/end_button_node.hpp. */
#include "game/minigames/end_button_node.hpp"

#include "game/minigames/minigame.hpp"
#include "game/minigames/nadenade_minigame.hpp"

// --------------------
// DATA
// --------------------

static const RegionBox s_region(224, 171, 254, 191); /* screen pixels */

// --------------------
// FUNCTIONS
// --------------------

EndButtonNode::EndButtonNode() : TouchButtonNode(s_region, 1)
{
    cell.create("end_button.NCBR", "end_button.NCER", "end_button.NANR", "end_button.NCLR", 0x100,
                0xC0, SCENE_UI_LAYER_LOW);
}

EndButtonNode::~EndButtonNode()
{
}

void *EndButtonNode::operator new(size_t size)
{
    ObjectPoolEntry &entry = Minigame::instance()->pool_list.pools[NADENADE_POOL_END_BUTTON];
    entry.check();
    return ObjectNode::operator new(size, entry.pool);
}

void EndButtonNode::notify()
{
    Minigame::instance()->next_step();
    Minigame::instance()->finish();
}

/* Never used. Many files have such a word: docs/architecture.md, "Memory". */
static u32 s_unk_02173354;
