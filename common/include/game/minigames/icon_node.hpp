/* icon_node.hpp: the classes of src/game/minigames/icon_node.cpp. */
#ifndef IOH_ICON_NODE_HPP
#define IOH_ICON_NODE_HPP

#include "common/types.h"

#include "game/minigames/sprite_effect_node.hpp"

/* The alpha an icon loses a frame (IconNode::update_hook). */
#define ICON_FADE_STEP 2

/* IconNode: a SpriteEffectNode on SCENE_UI_LAYER_TOP that, once placed, rises one pixel a frame
 * while its alpha counts down by ICON_FADE_STEP (a fade out), then hides. */
struct IconNode : SpriteEffectNode {
    IconNode(const char *tiles, const char *palette);
    virtual ~IconNode();
    void place(int x, int y);   /* at (x, y), alpha 31 (opaque) */
    virtual void update_hook(); /* rise and fade, then hide */
};
IOH_CHECK_SIZE(IconNode, 0x18);

/* GoodIconNode: the milking minigame's GOOD icon, over a bottle that scored. */
struct GoodIconNode : IconNode {
    GoodIconNode();
    virtual ~GoodIconNode();
    static void *operator new(size_t size); /* a block of COW_POOL_GOOD_ICONS */
};
IOH_CHECK_SIZE(GoodIconNode, 0x18);

/* BadIconNode: the milking minigame's BAD icon, for a press that hit no bottle.
 * rom/console/MiniLowerCow_Eng.bin holds no BAD.NCLR: the two icons share GOOD's palette, as the
 * bottles' frames share FRAME.NCLR and the bottles MILK.NCLR (milk_bottle_row.cpp). */
struct BadIconNode : IconNode {
    BadIconNode();
    virtual ~BadIconNode();
    static void *operator new(size_t size); /* a block of COW_POOL_BAD_ICONS */
};
IOH_CHECK_SIZE(BadIconNode, 0x18);

#endif
