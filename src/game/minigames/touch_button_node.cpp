/* touch_button_node.cpp: the touch-screen button of the animal minigames.
 *
 * The class is in game/minigames/touch_button_node.hpp.
 */
#include "game/minigames/touch_button_node.hpp"

#include "system/input/input.hpp"

// --------------------
// FUNCTIONS
// --------------------

TouchButtonNode::TouchButtonNode(const RegionBox &box, int notify_on_release)
    : box(box), notify_on_release(notify_on_release), pressed(0)
{
}

TouchButtonNode::~TouchButtonNode()
{
    cell.release();
}

/* The press inside draws the button pressed (and notifies, unless notify_on_release), the stylus
 * keeps it pressed while it stays inside, the release inside lets it up (and notifies if
 * notify_on_release). */
bool TouchButtonNode::update()
{
    int x = g_touch_x;
    int y = g_touch_y;
    if (g_touch_flags & TOUCH_PRESSED) {
        if (contains(x, y)) {
            pressed = 1;
            if (notify_on_release == 0)
                notify();
        }
    }
    if ((g_touch_flags & TOUCH_DOWN) && pressed)
        pressed = contains(x, y);
    if ((g_touch_flags & TOUCH_RELEASED) && pressed) {
        if (contains(x, y)) {
            pressed = 0;
            if (notify_on_release == 1)
                notify();
        }
    }
    cell.sequence_set(pressed);
    return true;
}

void TouchButtonNode::notify()
{
}

void TouchButtonNode::render()
{
    cell.submit();
}
