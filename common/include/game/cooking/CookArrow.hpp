/* CookArrow.hpp: the make-count window's count arrows. */
#ifndef IOH_COOKARROW_HPP
#define IOH_COOKARROW_HPP

#include "common/types.h"

#include "system/sprite/cell.hpp"

#include "ui/menu_widget.hpp"

struct CookWindow; /* game/cooking/CookWindow.hpp */

/* Count arrow, a touch widget. The window builds two, or four when ten or more can be made, and
 * none when only one can. The index is a CookArrowId: up or down, in the ones column or in the tens
 * column left of it. */
class CookArrow : public MenuWidget
{
  public:
    CookArrow();
    virtual ~CookArrow();
    virtual bool update(); /* the cell, in its pressed look while pressed_frames lasts */
    virtual void press();  /* look pressed and step the window's count */
    void init(CookWindow *window, u32 index); /* the cell and the touch rectangle */

    /* The window's arrows. */
    static CookArrow *array_create(CookWindow *window, unsigned int count);

    u8 pressed_frames;  /* frames of the pressed look left */
    u8 index;           /* a CookArrowId */
    CookWindow *window; /* the owner */
    Cell *cell;         /* console_page_skip_sprite_create */
};
IOH_CHECK_OFFSET(CookArrow, pressed_frames, 0x0E);
IOH_CHECK_OFFSET(CookArrow, index, 0x0F);
IOH_CHECK_OFFSET(CookArrow, window, 0x10);
IOH_CHECK_OFFSET(CookArrow, cell, 0x14);
IOH_CHECK_SIZE(CookArrow, 0x18);

#endif
