/* console_return_button.hpp: ConsoleReturnButton, the return button a console owns
 * (ConsoleBase::return_button_create), and its descriptor. */
#ifndef IOH_CONSOLE_RETURN_BUTTON_HPP
#define IOH_CONSOLE_RETURN_BUTTON_HPP

#include "common/types.h"

#include "ui/menu_widget.hpp"

struct Cell;
struct ConsoleBase;

/* The return button's place and look: a constant of each console that has one; the constructor
 * copies it into the button. */
struct ConsoleReturnButtonDesc {
    int z;   /* the depth */
    u16 key; /* the touch row's key */
    u8 x;    /* the touch row's left edge; the sprite sits at x + 32 */
    u8 y;    /* the touch row's top edge; the sprite sits at y + 24 */
};
IOH_CHECK_OFFSET(ConsoleReturnButtonDesc, key, 0x04);
IOH_CHECK_OFFSET(ConsoleReturnButtonDesc, x, 0x06);
IOH_CHECK_OFFSET(ConsoleReturnButtonDesc, y, 0x07);
IOH_CHECK_SIZE(ConsoleReturnButtonDesc, 0x08);

/* The button: it shows a touch, and a release inside calls its console's back(). */
struct ConsoleReturnButton : MenuWidget {
    ConsoleReturnButton(ConsoleBase *owner, const ConsoleReturnButtonDesc *desc);
    virtual ~ConsoleReturnButton();
    virtual bool update();       /* draw the sprite */
    virtual void press();        /* the pressed look */
    virtual void outside();      /* the normal look */
    virtual void not_touching(); /* released on it: owner->back() */
    void touch_register();       /* the touch row */

    bool pressed;
    int z;   /* the depth */
    u16 key; /* a ConsoleTouchKey */
    u8 x;
    u8 y;
    Cell *sprite; /* console_return_button_sprite_create */
    ConsoleBase *console;
};
IOH_CHECK_OFFSET(ConsoleReturnButton, pressed, 0x0E);
IOH_CHECK_OFFSET(ConsoleReturnButton, z, 0x10);
IOH_CHECK_OFFSET(ConsoleReturnButton, key, 0x14);
IOH_CHECK_OFFSET(ConsoleReturnButton, x, 0x16);
IOH_CHECK_OFFSET(ConsoleReturnButton, y, 0x17);
IOH_CHECK_OFFSET(ConsoleReturnButton, sprite, 0x18);
IOH_CHECK_OFFSET(ConsoleReturnButton, console, 0x1C);
IOH_CHECK_SIZE(ConsoleReturnButton, 0x20);

#endif
