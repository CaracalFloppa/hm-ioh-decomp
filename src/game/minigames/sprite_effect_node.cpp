/* sprite_effect_node.cpp: the minigames' sprite effect.
 * The class is in game/minigames/sprite_effect_node.hpp. */
#include "game/minigames/sprite_effect_node.hpp"

// --------------------
// FUNCTIONS
// --------------------

SpriteEffectNode::SpriteEffectNode(const char *tiles, const char *palette, SceneUiLayer layer)
{
    sprite.create(tiles, palette, 0x200, 0x180, layer);
}

SpriteEffectNode::~SpriteEffectNode()
{
    sprite.release();
}

void SpriteEffectNode::render_hook()
{
    sprite.submit();
}

void SpriteEffectNode::update_hook()
{
}
