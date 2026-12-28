/* CookButton.hpp: the make-count window's make and cancel buttons. */
#ifndef IOH_COOKBUTTON_HPP
#define IOH_COOKBUTTON_HPP

#include "common/types.h"

#include "system/sprite/cell_files.hpp"

#include "ui/menu_widget.hpp"

struct Cell;
struct CookWindow; /* game/cooking/CookWindow.hpp */

/* The buttons' x (CookButton::button_x): the first one's, and the step to the next. */
#define COOK_BUTTON_FIRST_X 40
#define COOK_BUTTON_SPACING 120

/* Make or cancel button, a touch widget. The window builds the pair (CookButton::array_create;
 * CookButtonId). Pressed from a touch inside until the stylus moves out or is lifted; lifted while
 * pressed it acts (CookWindow::choose). The cook console's BoxCookButton is this class again with
 * another owner. */
struct CookButton : MenuWidget {
    CookButton();
    virtual ~CookButton();
    virtual bool update();
    virtual void press();
    virtual void outside();
    virtual void not_touching(); /* released on it */
    void init(CookWindow *window, int index);

    static u8 button_x(int index);

    static CookButton *array_create(CookWindow *window);

    bool pressed;
    u8 index;                             /* a CookButtonId (CookWindow::choose) */
    CookWindow *window;                   /* the owner */
    Cell *cell;                           /* the button; sequence 1 while pressed */
    u8 *files[CELL_TILE_FILE_KIND_COUNT]; /* heap copies of its tiles, cells and animation files */
};
IOH_CHECK_OFFSET(CookButton, pressed, 0x0E);
IOH_CHECK_OFFSET(CookButton, index, 0x0F);
IOH_CHECK_OFFSET(CookButton, window, 0x10);
IOH_CHECK_OFFSET(CookButton, cell, 0x14);
IOH_CHECK_OFFSET(CookButton, files, 0x18);
IOH_CHECK_SIZE(CookButton, 0x24);

#endif
