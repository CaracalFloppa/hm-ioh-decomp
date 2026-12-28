/* ShisanArrow.hpp: the scroll arrows of the assets book lists. */
#ifndef IOH_SHISANARROW_HPP
#define IOH_SHISANARROW_HPP

#include "common/types.h"

#include "ui/menu_widget.hpp"

struct Cell;
struct ShisanListBase;
struct TouchManagerRow;

/* ShisanArrow::direction, and the direction a ShisanListBase::scroll takes. */
enum ShisanArrowDirection {
    SHISAN_ARROW_UP,   /* the arrow above the list: scroll back */
    SHISAN_ARROW_DOWN, /* the arrow below: scroll forward */
    SHISAN_ARROW_COUNT /* a list's arrows (array_create) */
};

/* An assets book list's scroll arrow, a MenuWidget. A ShisanListBase owns two (array_create), the
 * one above the list and the one below; a press calls the owner's scroll(). */
struct ShisanArrow : MenuWidget {
    ShisanArrow();
    virtual ~ShisanArrow();
    virtual bool update(); /* color the arrow and queue it */
    virtual void press();  /* look pressed and scroll the owner */
    static ShisanArrow *array_create(ShisanListBase *owner, int z, u16 touch_key, u8 x, u8 y,
                                     u8 step);
    void init(ShisanListBase *owner, int direction, int z, u16 touch_key, u8 x, u8 y, u8 step);
    void active_set(int active);

    u8 active;         /* active_set */
    u8 direction;      /* a ShisanArrowDirection */
    u8 pressed_frames; /* frames of the pressed look left */
    ShisanListBase *owner;
    Cell *cell;                 /* console_page_skip_sprite_create */
    TouchManagerRow *touch_row; /* TouchManager::row_add */
};

IOH_CHECK_OFFSET(ShisanArrow, active, 0x0E);
IOH_CHECK_OFFSET(ShisanArrow, direction, 0x0F);
IOH_CHECK_OFFSET(ShisanArrow, pressed_frames, 0x10);
IOH_CHECK_OFFSET(ShisanArrow, owner, 0x14);
IOH_CHECK_OFFSET(ShisanArrow, cell, 0x18);
IOH_CHECK_OFFSET(ShisanArrow, touch_row, 0x1C);
IOH_CHECK_SIZE(ShisanArrow, 0x20);

#endif
