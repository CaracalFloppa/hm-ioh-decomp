/* icon_node.cpp: the milking minigame's GOOD and BAD icons.
 * The classes are in game/minigames/icon_node.hpp. */
#include "game/minigames/icon_node.hpp"

#include "game/minigames/cow_minigame.hpp"
#include "game/minigames/minigame.hpp"

// --------------------
// FUNCTIONS
// --------------------

IconNode::IconNode(const char *tiles, const char *palette)
    : SpriteEffectNode(tiles, palette, SCENE_UI_LAYER_TOP)
{
}

IconNode::~IconNode()
{
}

void IconNode::place(int x, int y)
{
    sprite.set_pos(x, y);
    sprite.set_alpha(CELL_ALPHA_OPAQUE);
}

void IconNode::update_hook()
{
    int x;
    int y;
    int alpha;

    sprite.get_pos(&x, &y);
    y--;
    sprite.set_pos(x, y);
    alpha = sprite.get_alpha();
    /* still between 1 and opaque */
    if (alpha - ICON_FADE_STEP != 0 && (unsigned)(alpha - ICON_FADE_STEP) <= CELL_ALPHA_OPAQUE)
        sprite.set_alpha(alpha - ICON_FADE_STEP);
    else
        hide();
}

GoodIconNode::GoodIconNode() : IconNode("GOOD.NCBR", "GOOD.NCLR")
{
}

GoodIconNode::~GoodIconNode()
{
}

void *GoodIconNode::operator new(size_t size)
{
    ObjectPoolEntry &entry = Minigame::instance()->pool_list.pools[COW_POOL_GOOD_ICONS];
    entry.check();
    return ObjectNode::operator new(size, entry.pool);
}

BadIconNode::BadIconNode() : IconNode("BAD.NCBR", "GOOD.NCLR")
{
}

BadIconNode::~BadIconNode()
{
}

void *BadIconNode::operator new(size_t size)
{
    ObjectPoolEntry &entry = Minigame::instance()->pool_list.pools[COW_POOL_BAD_ICONS];
    entry.check();
    return ObjectNode::operator new(size, entry.pool);
}
