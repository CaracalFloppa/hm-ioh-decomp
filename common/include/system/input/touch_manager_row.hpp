/* touch_manager_row.hpp: TouchManagerRow (touch_manager_row.cpp), one touchable row of a
 * TouchManager. */
#ifndef IOH_TOUCH_MANAGER_ROW_HPP
#define IOH_TOUCH_MANAGER_ROW_HPP

#include "common/types.h"

#include "system/objects/ManageList.hpp"

struct MenuWidget;

/* One managed touch row: a ManageList node plus the widget it gates. TouchManager::row_add
 * builds it with `new`. */
struct TouchManagerRow : ManageListNode {
    TouchManagerRow(MenuWidget *widget, s16 x, s16 y, u8 width, u8 height, u16 key);
    virtual ~TouchManagerRow();
    virtual void deactivate();
    virtual bool update();

    bool hit_test();    /* the touch is inside the widget's rect */
    void set_outside(); /* an enabled row: the widget's set_outside */
    u8 hover_get();
    void enable_gated(u8 enabled);
    u8 enabled_get();
    MenuWidget *widget_get();

    u8 enabled;         /* 0: TouchManager::update and find_row pass the row over */
    u8 hover;           /* a MenuTouch, as MenuWidget::update_hover leaves it */
    MenuWidget *widget; /* rect owner; cleared by deactivate */
};
IOH_CHECK_OFFSET(TouchManagerRow, key, 0x04);
IOH_CHECK_OFFSET(TouchManagerRow, active, 0x06);
IOH_CHECK_OFFSET(TouchManagerRow, prev, 0x08);
IOH_CHECK_OFFSET(TouchManagerRow, next, 0x0C);
IOH_CHECK_OFFSET(TouchManagerRow, enabled, 0x10);
IOH_CHECK_OFFSET(TouchManagerRow, hover, 0x11);
IOH_CHECK_OFFSET(TouchManagerRow, widget, 0x14);
IOH_CHECK_SIZE(TouchManagerRow, 0x18);

#endif
