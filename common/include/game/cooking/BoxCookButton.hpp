/* BoxCookButton.hpp: the cook console's two cook buttons. */
#ifndef IOH_BOX_COOK_BUTTON_HPP
#define IOH_BOX_COOK_BUTTON_HPP

#include "common/types.h"

#include "system/sprite/cell_files.hpp"

#include "ui/menu_widget.hpp"

struct BoxCook;
struct Cell;

/* The buttons' x (BoxCookButton::button_x): the first one's, and the step to the next. */
#define BOX_COOK_BUTTON_FIRST_X 40
#define BOX_COOK_BUTTON_SPACING 120

/* A cook button of the cook console, a touch widget. BoxCook builds the pair
 * (BoxCookButton::array_create; BoxCookButtonId). Pressed from a touch inside until the stylus
 * moves out or is lifted; lifted while pressed it chooses (BoxCook::choose). The make-count
 * window's CookButton is this class again with another owner. */
struct BoxCookButton : MenuWidget {
    BoxCookButton();
    virtual ~BoxCookButton();
    virtual bool update();
    virtual void press();
    virtual void outside();
    virtual void not_touching();
    void init(BoxCook *console, int index);

    static u8 button_x(int index);

    static BoxCookButton *array_create(BoxCook *console);

    u8 pressed; /* pressed and not yet released */
    u8 index;   /* a BoxCookButtonId */
    BoxCook *console;
    Cell *cell;                           /* the button; sequence 1 while pressed */
    u8 *files[CELL_TILE_FILE_KIND_COUNT]; /* heap copies of its tiles, cells and animation files */
};

IOH_CHECK_OFFSET(BoxCookButton, pressed, 0x0E);
IOH_CHECK_OFFSET(BoxCookButton, index, 0x0F);
IOH_CHECK_OFFSET(BoxCookButton, console, 0x10);
IOH_CHECK_OFFSET(BoxCookButton, cell, 0x14);
IOH_CHECK_OFFSET(BoxCookButton, files, 0x18);
IOH_CHECK_SIZE(BoxCookButton, 0x24);

#endif
