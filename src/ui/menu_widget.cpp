/* menu_widget.cpp: the touch widget every button and touch row derives from. The class is
 * MenuWidget (ui/menu_widget.hpp). */
#include "ui/menu_widget.hpp"

#include "common/types.h"

#include "system/input/input.hpp"

// --------------------
// FUNCTIONS
// --------------------

MenuWidget::MenuWidget()
{
    prev_hover = MENU_TOUCH_NONE;
    hover = MENU_TOUCH_NONE;
    press_started = 0;
}

MenuWidget::~MenuWidget()
{
}

/* Mirror the hover state, then press() while the touch is inside the rectangle,
 * outside() while it is outside, not_touching() with no touch. */
bool MenuWidget::update()
{
    prev_hover = hover;
    if ((g_touch_flags & TOUCH_DOWN) == 0) {
        hover = MENU_TOUCH_NONE;
        press_started = 0;
        not_touching();
    } else if (g_touch_x >= x && g_touch_x <= x + width && g_touch_y >= y &&
               g_touch_y <= y + height) {
        hover = MENU_TOUCH_INSIDE;
        if ((g_touch_flags & TOUCH_PRESSED) != 0)
            press_started = 1;
        press();
    } else {
        hover = MENU_TOUCH_OUTSIDE;
        press_started = 0;
        outside();
    }
    return true;
}

/* Whether the touch point lies in the rectangle. */
bool MenuWidget::contains_touch()
{
    if (g_touch_x >= x && g_touch_x <= x + width && g_touch_y >= y && g_touch_y <= y + height) {
        return true;
    }
    return false;
}

/* Run the base update, return the hover state. */
int MenuWidget::update_hover()
{
    MenuWidget::update();
    return hover;
}

void MenuWidget::render()
{
}

/* Treat the touch as outside. */
void MenuWidget::set_outside()
{
    prev_hover = hover;
    hover = MENU_TOUCH_OUTSIDE;
    press_started = 0;
    outside();
}

bool MenuWidget::repeat_gate()
{
    if (press_started != 0 && (g_touch_flags & TOUCH_REPEAT) != 0)
        return true;
    return false;
}

bool MenuWidget::release_gate()
{
    if ((g_touch_flags & TOUCH_RELEASED) != 0 && prev_hover == MENU_TOUCH_INSIDE)
        return true;
    return false;
}

bool MenuWidget::press_gate()
{
    if ((g_touch_flags & TOUCH_PRESSED) != 0 && hover == MENU_TOUCH_INSIDE)
        return true;
    return false;
}

bool MenuWidget::touch_released()
{
    return (g_touch_flags & TOUCH_RELEASED) != 0;
}

void MenuWidget::rect_set(s16 x, s16 y, u8 width, u8 height)
{
    this->x = x;
    this->y = y;
    this->width = width;
    this->height = height;
}

void MenuWidget::press()
{
}

void MenuWidget::outside()
{
}

void MenuWidget::not_touching()
{
}

void MenuWidget::set_x(s16 x)
{
    this->x = x;
}

void MenuWidget::set_y(s16 y)
{
    this->y = y;
}

void MenuWidget::set_width(u8 width)
{
    this->width = width;
}
