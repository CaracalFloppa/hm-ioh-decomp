/* paw_button_node.hpp: the class of src/game/minigames/paw_button_node.cpp. */
#ifndef IOH_PAW_BUTTON_NODE_HPP
#define IOH_PAW_BUTTON_NODE_HPP

#include "common/types.h"

#include "game/minigames/touch_button_node.hpp"

class MilkBottleRow;

/* PawButtonNode: the milking minigame's button, a cow's paw in the lower right corner (BUTTON):
 * a press takes the milk bottle under the arrow. */
struct PawButtonNode : TouchButtonNode {
    PawButtonNode(MilkBottleRow *row);
    virtual ~PawButtonNode();
    static void *operator new(size_t size); /* a block of COW_POOL_PAW_BUTTON */
    virtual void notify();                  /* MilkBottleRow::score_press */

    MilkBottleRow *row;
};
IOH_CHECK_OFFSET(PawButtonNode, row, 0x34);
IOH_CHECK_SIZE(PawButtonNode, 0x38);

#endif
