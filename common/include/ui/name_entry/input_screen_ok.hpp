/* input_screen_ok.hpp: the name entry screen's OK button. */
#ifndef IOH_INPUT_SCREEN_OK_HPP
#define IOH_INPUT_SCREEN_OK_HPP

#include "common/types.h"

#include "system/sprite/cell.hpp"

#include "ui/menu_widget.hpp"

struct InputScreen;

/* The OK button (the game's files call this button both decision and ok), built by the InputScreen
 * constructor: a MenuWidget whose owner is the InputScreen; releasing a press on it confirms the
 * entry. */
struct InputScreenOk : MenuWidget {
    InputScreenOk(InputScreen *screen); /* InputScreen's constructor */
    virtual ~InputScreenOk();
    virtual bool update();       /* the frame on the widget list */
    virtual void press();        /* the frame's pressed look */
    virtual void outside();      /* its normal look */
    virtual void not_touching(); /* released: InputScreen::confirm */

    u8 pressed; /* pressed and not yet released; 0 in the ctor */
    InputScreen *screen;
    Cell *cell; /* the button's cell; sequence 1 while pressed */
};

IOH_CHECK_OFFSET(InputScreenOk, pressed, 0x0E);
IOH_CHECK_OFFSET(InputScreenOk, screen, 0x10);
IOH_CHECK_OFFSET(InputScreenOk, cell, 0x14);
IOH_CHECK_SIZE(InputScreenOk, 0x18);

#endif
