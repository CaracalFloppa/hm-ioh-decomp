/* end_button_node.hpp: the class of src/game/minigames/end_button_node.cpp. */
#ifndef IOH_END_BUTTON_NODE_HPP
#define IOH_END_BUTTON_NODE_HPP

#include "common/types.h"

#include "game/minigames/touch_button_node.hpp"

/* EndButtonNode: the petting minigame's end button (end_button.*, in the lower right corner),
 * which finishes the minigame when the stylus is released on it. */
struct EndButtonNode : TouchButtonNode {
    EndButtonNode();
    virtual ~EndButtonNode();
    static void *operator new(size_t size); /* a block of NADENADE_POOL_END_BUTTON */
    virtual void notify();                  /* finish the minigame */
};
IOH_CHECK_SIZE(EndButtonNode, 0x34);

#endif
