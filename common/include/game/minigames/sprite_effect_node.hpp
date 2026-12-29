/* sprite_effect_node.hpp: the class of src/game/minigames/sprite_effect_node.cpp. */
#ifndef IOH_SPRITE_EFFECT_NODE_HPP
#define IOH_SPRITE_EFFECT_NODE_HPP

#include "common/types.h"

#include "game/minigames/cell_sprite_handles.hpp"
#include "game/minigames/effect_node.hpp"

/* SpriteEffectNode: an EffectNode drawing one sprite (made off the screen, then placed), the
 * base of the icons. */
struct SpriteEffectNode : EffectNode {
    SpriteEffectNode(const char *tiles, const char *palette, SceneUiLayer layer);
    virtual ~SpriteEffectNode();
    virtual void update_hook(); /* empty */
    virtual void render_hook(); /* the sprite */

    SpriteHandle sprite;
};
IOH_CHECK_OFFSET(SpriteEffectNode, sprite, 0x14);
IOH_CHECK_SIZE(SpriteEffectNode, 0x18);

#endif
