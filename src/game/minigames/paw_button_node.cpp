/* paw_button_node.cpp: the milking minigame's button, a cow's paw.
 * The class is in game/minigames/paw_button_node.hpp. */
#include "game/minigames/paw_button_node.hpp"

#include "game/minigames/cow_minigame.hpp"
#include "game/minigames/milk_bottle_row.hpp"
#include "game/minigames/minigame.hpp"

// --------------------
// DATA
// --------------------

static const RegionBox s_region(215, 143, 255, 191); /* screen pixels */

// --------------------
// FUNCTIONS
// --------------------

PawButtonNode::PawButtonNode(MilkBottleRow *row) : TouchButtonNode(s_region, 0), row(row)
{
    cell.create("BUTTON.NCBR", "BUTTON.NCER", "BUTTON.NANR", "BUTTON.NCLR", 0xEC, 0xA8,
                SCENE_UI_LAYER_MIDDLE);
}

PawButtonNode::~PawButtonNode()
{
}

void *PawButtonNode::operator new(size_t size)
{
    ObjectPoolEntry &entry = Minigame::instance()->pool_list.pools[COW_POOL_PAW_BUTTON];
    entry.check();
    return ObjectNode::operator new(size, entry.pool);
}

void PawButtonNode::notify()
{
    row->score_press();
}

/* Never used. Many files have such a word: docs/architecture.md, "Memory". */
static u32 s_unk_0217336c;
