/* console_background.hpp: ConsoleBackground, the background a console owns (ConsoleBase's
 * constructor makes it). */
#ifndef IOH_CONSOLE_BACKGROUND_HPP
#define IOH_CONSOLE_BACKGROUND_HPP

#include "common/types.h"

#include "ui/menu_widget.hpp"

struct CellSprite;
struct ConsoleBase;

/* The background: a MenuWidget over the whole screen showing the console's background; a press
 * there drops the held item cell. */
struct ConsoleBackground : MenuWidget {
    ConsoleBackground(ConsoleBase *console);
    virtual ~ConsoleBackground();
    virtual void render(); /* draw the background */
    virtual void press();  /* drop the held cell */
    void touch_register();

    ConsoleBase *console;
    CellSprite *sprite; /* the background; CellSprite::destroy in the destructor */
};
IOH_CHECK_OFFSET(ConsoleBackground, console, 0x10);
IOH_CHECK_OFFSET(ConsoleBackground, sprite, 0x14);
IOH_CHECK_SIZE(ConsoleBackground, 0x18);

#endif
