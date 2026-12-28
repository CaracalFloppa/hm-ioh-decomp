/* BoxCookChange.hpp: the cook console's change buttons. */
#ifndef IOH_BOX_COOK_CHANGE_HPP
#define IOH_BOX_COOK_CHANGE_HPP

#include "common/types.h"

#include "ui/menu_widget.hpp"

struct BoxCook;

/* The buttons' x (BoxCookChange::button_x): the first one's, and the step to the next. */
#define COOK_CHANGE_BUTTON_FIRST_X 202
#define COOK_CHANGE_BUTTON_SPACING 26

/* A change button of the cook console, a touch widget. BoxCook builds the pair
 * (BoxCookChange::array_create): one shows the rucksack pages, one the refrigerator's
 * (CookSource). */
struct BoxCookChange : MenuWidget {
    BoxCookChange();
    virtual ~BoxCookChange();
    virtual void press();
    void init(BoxCook *console, int index);
    void disabled_set(int disabled);

    static u8 button_x(int index);

    static BoxCookChange *array_create(BoxCook *console);

    u8 disabled;
    u8 index; /* a CookSource */
    BoxCook *console;
};

IOH_CHECK_OFFSET(BoxCookChange, disabled, 0x0E);
IOH_CHECK_OFFSET(BoxCookChange, index, 0x0F);
IOH_CHECK_OFFSET(BoxCookChange, console, 0x10);
IOH_CHECK_SIZE(BoxCookChange, 0x14);

#endif
