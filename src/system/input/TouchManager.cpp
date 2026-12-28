/* TouchManager.cpp: the touchable-row manager, a ManageList of TouchManagerRow (one per screen
 * widget): its constructor and destructors, adding a row, the per-frame update, the row lookup and
 * the reset.
 *
 * The classes are in system/input/TouchManager.hpp. The rows are TouchManagerRow
 * (touch_manager_row.cpp), built with `new`.
 */
#include "system/input/TouchManager.hpp"

#include <nitro/gx/gx.h>

#include "common/heap.h"

#include "system/sprite/brightness_fade.hpp"

#include "ui/menu_widget.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* The ManageList base; enabled. */
TouchManager::TouchManager()
{
    enabled = 1;
}

/* Nothing of its own; the ManageList base's destructor. */
TouchManager::~TouchManager()
{
}

/* Add a row for `widget` with its rect (x, y, width, height) under `key`. */
TouchManagerRow *TouchManager::row_add(MenuWidget *widget, short x, short y, unsigned char width,
                                       unsigned char height, unsigned short key)
{
    TouchManagerRow *row =
        new ("TouchManager.cpp(47)") TouchManagerRow(widget, x, y, width, height, key);
    insert(row);
    return row;
}

/* The update, unless a brightness fade runs on either screen or the main engine's master
 * brightness is not normal; always 1. */
bool TouchManager::update_gated()
{
    if (!brightness_fade_active(FADE_SCREEN_MAIN) && !brightness_fade_active(FADE_SCREEN_SUB) &&
        GX_GetMasterBrightness() == 0)
        update();
    return true;
}

/* Run the rows key group by key group (each enabled row's update) until a group has a row with
 * the touch inside it; then tell the widgets of the later groups the touch is outside them,
 * and drop the rows deactivated meanwhile. Always 1; a disabled manager does nothing. */
bool TouchManager::update()
{
    bool touched;
    TouchManagerRow *row;

    if (enabled == 0)
        return true;
    touched = false;
    row = (TouchManagerRow *)head_get()->next_get();
    while (row->key_get() < MANAGE_LIST_TAIL_KEY && !touched) {
        unsigned short key = row->key_get();

        while (key == row->key_get()) {
            if (row->enabled_get() != 0) {
                row->update();
                if (row->hover_get() == MENU_TOUCH_INSIDE)
                    touched = true;
            }
            row = (TouchManagerRow *)row->next_get();
        }
    }
    if (touched) {
        while (row->key_get() < MANAGE_LIST_TAIL_KEY) {
            row->set_outside();
            row = (TouchManagerRow *)row->next_get();
        }
    }
    remove_inactive();
    return true;
}

/* The widget of the first enabled row under `target` whose rect is touched, or
 * 0. The rows are kept in key order. */
MenuWidget *TouchManager::find_row(unsigned int target)
{
    TouchManagerRow *row = (TouchManagerRow *)head_get()->next_get();

    while (row->key_get() < target)
        row = (TouchManagerRow *)row->next_get();
    if (row->key_get() > target)
        return 0;
    while (row->key_get() == target) {
        if (row->enabled_get() != 0 && row->hit_test())
            return row->widget_get();
        row = (TouchManagerRow *)row->next_get();
    }
    return 0;
}

/* Empty the row list and enable the manager again. */
void TouchManager::reset()
{
    ManageList::reset();
    enabled = 1;
}

/* Enable or disable the whole manager (update returns at once while 0). */
void TouchManager::enabled_set(int enabled)
{
    this->enabled = enabled;
}
