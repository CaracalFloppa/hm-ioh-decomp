/* sheep_wool_node.hpp: the class of src/game/minigames/sheep_wool_node.cpp. */
#ifndef IOH_SHEEP_WOOL_NODE_HPP
#define IOH_SHEEP_WOOL_NODE_HPP

#include "common/fx.hpp"
#include "common/types.h"

#include "game/minigames/model_effect_node.hpp"

/* SheepWoolNode: a tuft of wool (SHEEP_wool) flying off the sheep, which SheepNode::touch_update
 * shows. Each frame it drifts by its velocity, rises at a fixed speed and fades out; once faded
 * it draws a new direction and hides itself. */
struct SheepWoolNode : ModelEffectNode {
    SheepWoolNode();
    virtual ~SheepWoolNode();
    static void *operator new(size_t size);
    void set_position(const VecFx32 *position);
    virtual void pre_update_hook();  /* move and fade */
    virtual void post_update_hook(); /* once faded, reset and hide */
    void reset();                    /* a random direction, full alpha */

    VecFx32 pos;
    VecFx32 velocity;
    fx32 alpha; /* 20.12; >> 12 is the G3 polygon alpha (0-31) */
};
IOH_CHECK_OFFSET(SheepWoolNode, pos, 0x70);
IOH_CHECK_OFFSET(SheepWoolNode, velocity, 0x7C);
IOH_CHECK_OFFSET(SheepWoolNode, alpha, 0x88);
IOH_CHECK_SIZE(SheepWoolNode, 0x8C);

#endif
