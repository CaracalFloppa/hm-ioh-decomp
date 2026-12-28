/* diary_return_button.hpp: DiaryReturnButton (diary_return_button.cpp), the save/load screen's
 * return button. */
#ifndef IOH_DIARY_RETURN_BUTTON_HPP
#define IOH_DIARY_RETURN_BUTTON_HPP

#include "common/types.h"

#include "ui/menu_widget.hpp"

struct Cell;
struct TouchManagerRow;
struct DiaryScreen;

/* The return button in the diary's lower right corner, a MenuWidget: releasing it inside selects
 * it (DiaryScreen reads tapped_get). */
struct DiaryReturnButton : MenuWidget {
    DiaryReturnButton(DiaryScreen *owner);
    virtual ~DiaryReturnButton();
    virtual bool update(); /* queue the cell, return true */
    virtual void press();
    virtual void outside();
    virtual void not_touching(); /* released inside: tapped */
    bool tapped_get();

    bool pressed;
    bool tapped; /* set when released inside */
    DiaryScreen *owner;
    TouchManagerRow *touch_row;
    Cell *cell;
};
IOH_CHECK_OFFSET(DiaryReturnButton, pressed, 0x0E);
IOH_CHECK_OFFSET(DiaryReturnButton, tapped, 0x0F);
IOH_CHECK_OFFSET(DiaryReturnButton, owner, 0x10);
IOH_CHECK_OFFSET(DiaryReturnButton, touch_row, 0x14);
IOH_CHECK_OFFSET(DiaryReturnButton, cell, 0x18);
IOH_CHECK_SIZE(DiaryReturnButton, 0x1C);

#endif
