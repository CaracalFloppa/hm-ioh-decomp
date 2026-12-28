/* touch_button_node.hpp: the class of src/game/minigames/touch_button_node.cpp. */
#ifndef IOH_TOUCH_BUTTON_NODE_HPP
#define IOH_TOUCH_BUTTON_NODE_HPP

#include "common/region_box.hpp"
#include "common/types.h"

#include "game/minigames/cell_sprite_handles.hpp"

#include "system/objects/object_node.hpp"

/* TouchButtonNode: a touch-screen button of the animal minigames: a cell and the rectangle it
 * answers in. The cell is drawn pressed while the stylus holds the button; notify runs on the
 * press or on the release inside it (notify_on_release). Abstract in use: the subclasses
 * (PawButtonNode, EndButtonNode) build the cell and override notify. */
struct TouchButtonNode : ObjectNode {
    TouchButtonNode(const RegionBox &box, int notify_on_release);
    virtual ~TouchButtonNode();
    virtual bool update(); /* the press, hold and release */
    virtual void render();
    virtual void notify(); /* empty */

    /* The stylus at (x, y) is inside the rectangle (edges excluded). */
    bool contains(int x, int y)
    {
        return box.left < x && x < box.right && box.top < y && y < box.bottom;
    }

    CellHandle cell;
    RegionBox box;
    int notify_on_release; /* 0: notify on the press, 1: on the release */
    u8 pressed;
};
IOH_CHECK_OFFSET(TouchButtonNode, cell, 0x14);
IOH_CHECK_OFFSET(TouchButtonNode, box, 0x18);
IOH_CHECK_OFFSET(TouchButtonNode, notify_on_release, 0x2C);
IOH_CHECK_OFFSET(TouchButtonNode, pressed, 0x30);
IOH_CHECK_SIZE(TouchButtonNode, 0x34);

#endif
