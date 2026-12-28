/* nadenade_closing_node.hpp: the class of src/game/minigames/nadenade_closing_node.cpp. */
#ifndef IOH_NADENADE_CLOSING_NODE_HPP
#define IOH_NADENADE_CLOSING_NODE_HPP

#include "common/types.h"

#include "game/minigames/nadenade_animal_node.hpp"

#include "system/objects/object_node.hpp"

/* NadenadeClosingNode: the petting minigame's last step. Its first update puts the animal in its
 * closing pose; then, after 450 frames or on a touch, it moves the minigame to its next step,
 * which ends it. */
struct NadenadeClosingNode : ObjectNode {
    NadenadeClosingNode(NadenadeAnimalNode *model);
    virtual ~NadenadeClosingNode();
    virtual bool update();
    static void *operator new(size_t size); /* a block of NADENADE_POOL_CLOSING */

    NadenadeAnimalNode *model;
    u32 frames;
};
IOH_CHECK_OFFSET(NadenadeClosingNode, model, 0x14);
IOH_CHECK_OFFSET(NadenadeClosingNode, frames, 0x18);
IOH_CHECK_SIZE(NadenadeClosingNode, 0x1C);

#endif
