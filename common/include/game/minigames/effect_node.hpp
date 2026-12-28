/* effect_node.hpp: the class of src/game/minigames/effect_node.cpp. */
#ifndef IOH_EFFECT_NODE_HPP
#define IOH_EFFECT_NODE_HPP

#include "common/types.h"

#include "system/objects/object_node.hpp"

/* EffectNode: the base of the minigames' effects (the icons, the smoke, the wool, the notes,
 * hearts and sparkles), an ObjectNode whose update, render and vblank passes run only while it
 * is visible, through the hooks the subclasses override. */
struct EffectNode : ObjectNode {
    EffectNode();
    virtual ~EffectNode();
    virtual bool update();      /* update_hook while visible */
    virtual void render();      /* render_hook while visible */
    virtual void vblank();      /* vblank_hook while visible */
    virtual void update_hook(); /* empty */
    virtual void render_hook(); /* empty */
    virtual void vblank_hook()
    {
    }
    bool show(); /* makes it visible; true if it was hidden */
    void hide();

    bool visible; /* in ObjectNode's tail padding: show() and hide() */
};
IOH_CHECK_OFFSET(EffectNode, visible, 0x11);
IOH_CHECK_SIZE(EffectNode, 0x14);

#endif
