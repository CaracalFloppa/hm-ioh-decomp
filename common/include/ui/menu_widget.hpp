/* menu_widget.hpp: MenuWidget (menu_widget.cpp), the touch widget every button and touch row
 * derives from. */
#ifndef IOH_MENU_WIDGET_HPP
#define IOH_MENU_WIDGET_HPP

#include "common/types.h"

/* MenuWidget::hover (update_hover's result): where the touch is this frame. */
enum MenuTouch {
    MENU_TOUCH_INSIDE,  /* in the rectangle: press() */
    MENU_TOUCH_OUTSIDE, /* outside() */
    MENU_TOUCH_NONE,    /* no touch: not_touching() */
};

/* The touch widget: the polymorphic base of the game's buttons and touch rows. update() mirrors the
 * hover state and calls press() while the touch is inside the rectangle, outside() while it is
 * outside and not_touching() with no touch. Derived classes derive from it (`struct X:
 * MenuWidget`); their first member goes in its tail padding. */
struct MenuWidget {
    MenuWidget();
    virtual ~MenuWidget();
    virtual bool update(); /* hover, then one of the three below */
    bool contains_touch(); /* the touch point is in the rectangle */
    int update_hover();    /* MenuWidget::update(), then hover */
    virtual void render(); /* none */
    void set_outside();    /* MENU_TOUCH_OUTSIDE, press_started 0, outside() */
    bool
    repeat_gate(); /* the touch that came down inside is still there and repeats (TOUCH_REPEAT) */
    bool release_gate();   /* lifted this frame (TOUCH_RELEASED), after a frame inside */
    bool press_gate();     /* came down this frame (TOUCH_PRESSED), inside */
    bool touch_released(); /* lifted this frame, wherever it was */
    void rect_set(s16 x, s16 y, u8 width, u8 height);
    virtual void press();        /* the touch is inside */
    virtual void outside();      /* the touch is outside */
    virtual void not_touching(); /* no touch */
    void set_x(s16 x);
    void set_y(s16 y);
    void set_width(u8 width);

    u8 press_started;
    s16 x;
    s16 y;
    u8 width;
    u8 height;
    u8 prev_hover; /* last frame's hover */
    u8 hover;      /* this frame's MenuTouch */
};
IOH_CHECK_SIZE(MenuWidget, 0x10);

/* The members end at 0x0E; the last two bytes are padding that derived classes reuse. */
IOH_CHECK_OFFSET(MenuWidget, press_started, 0x04);
IOH_CHECK_OFFSET(MenuWidget, x, 0x06);
IOH_CHECK_OFFSET(MenuWidget, y, 0x08);
IOH_CHECK_OFFSET(MenuWidget, width, 0x0A);
IOH_CHECK_OFFSET(MenuWidget, height, 0x0B);
IOH_CHECK_OFFSET(MenuWidget, prev_hover, 0x0C);
IOH_CHECK_OFFSET(MenuWidget, hover, 0x0D);

#endif
