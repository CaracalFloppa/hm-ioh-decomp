/* touch_manager_row.cpp: TouchManagerRow, one touchable row of a TouchManager.
 */
#include "system/input/touch_manager_row.hpp"

#include "ui/menu_widget.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* Enabled, under `key`, gating `widget` with its rect (x, y, width, height). */
TouchManagerRow::TouchManagerRow(MenuWidget *widget, s16 x, s16 y, u8 width, u8 height, u16 key)
{
    enabled = 1;
    key_set(key);
    this->widget = widget;
    this->widget->rect_set(x, y, width, height);
}

/* The ManageListNode base's destructor. */
TouchManagerRow::~TouchManagerRow()
{
}

/* Run the widget's touch dispatch; keep its hover state (a MenuTouch). */
bool TouchManagerRow::update()
{
    hover = widget->update_hover();
    return true;
}

bool TouchManagerRow::hit_test()
{
    return widget->contains_touch();
}

/* An enabled row tells its widget the touch is outside. */
void TouchManagerRow::set_outside()
{
    if (enabled == 0)
        return;
    widget->set_outside();
}

/* Disabled, the widget dropped, then the node's own deactivation. */
void TouchManagerRow::deactivate()
{
    enabled = 0;
    widget = 0;
    ManageListNode::deactivate();
}

u8 TouchManagerRow::hover_get()
{
    return hover;
}

/* Only a live row takes the change. */
void TouchManagerRow::enable_gated(u8 enabled)
{
    if (active_get())
        this->enabled = enabled;
}

u8 TouchManagerRow::enabled_get()
{
    return enabled;
}

MenuWidget *TouchManagerRow::widget_get()
{
    return widget;
}
