/* shisan_return_button.hpp: the assets book pages' return button. */
#ifndef IOH_SHISAN_RETURN_BUTTON_HPP
#define IOH_SHISAN_RETURN_BUTTON_HPP

#include "common/types.h"

#include "ui/menu_widget.hpp"

struct Cell;
struct ShisanBasePart; /* ui/assets_book/ShisanBasePart.hpp */

/* An assets book page's return button: a touch widget (MenuWidget, ui/menu_widget.hpp). Built by
 * ShisanBasePart::return_button_create at the page's depth: pressed from a press inside until the
 * touch moves out or ends; a release on it sends the page back (its back virtual). */
struct ShisanReturnButton : MenuWidget {
    ShisanReturnButton(ShisanBasePart *page, int z);
    virtual ~ShisanReturnButton();
    virtual bool update();
    virtual void press();
    virtual void outside();
    virtual void not_touching(); /* released on it */

    bool pressed;
    ShisanBasePart *page; /* the owner */
    Cell *cell;           /* the consoles' return button picture */
};
IOH_CHECK_OFFSET(ShisanReturnButton, pressed, 0x0E);
IOH_CHECK_OFFSET(ShisanReturnButton, page, 0x10);
IOH_CHECK_OFFSET(ShisanReturnButton, cell, 0x14);
IOH_CHECK_SIZE(ShisanReturnButton, 0x18);

#endif
