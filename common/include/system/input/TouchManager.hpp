/* TouchManager: the touchable-row manager, a ManageList of TouchManagerRow, one per screen widget.
 * The row list is advanced by update (non-virtual). Each screen with
 * such rows allocates its own: the consoles, the shop, the diary, the assets book, InputScreen and
 * others.
 *
 * TouchManagerRow is in system/input/touch_manager_row.hpp. */
#ifndef IOH_TOUCHMANAGER_HPP
#define IOH_TOUCHMANAGER_HPP

#include "common/types.h"

#include "system/input/touch_manager_row.hpp"
#include "system/objects/ManageList.hpp"

struct MenuWidget;

/* The manager. */
struct TouchManager : ManageList {
    TouchManager();
    virtual ~TouchManager();
    virtual void reset();
    void enabled_set(int enabled);
    /* Add a row for `widget` with its rect under `key`. */
    TouchManagerRow *row_add(MenuWidget *widget, short x, short y, unsigned char width,
                             unsigned char height, unsigned short key);
    /* update unless a screen fades or the main screen's brightness is changed */
    bool update_gated();
    bool update();                             /* the per-frame update */
    MenuWidget *find_row(unsigned int target); /* the touched row's widget under target */

    u8 enabled; /* 0 = update returns at once */
};
IOH_CHECK_OFFSET(TouchManager, head, 0x04);
IOH_CHECK_OFFSET(TouchManager, tail, 0x08);
IOH_CHECK_OFFSET(TouchManager, count, 0x0C);
IOH_CHECK_OFFSET(TouchManager, enabled, 0x10);
IOH_CHECK_SIZE(TouchManager, 0x14);

#endif
