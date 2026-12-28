/* WifiInit.hpp: the title's Wi-Fi start page. */
#ifndef IOH_WIFIINIT_HPP
#define IOH_WIFIINIT_HPP

#include "common/types.h"

#include "system/objects/object_node.hpp"

struct CellSprite;
struct Msg;
struct XbbTable;

/* WifiInit::state, the steps of update(). */
enum WifiInitState {
    WIFI_INIT_READ_SAVE,       /* read the save's header; a failure shows the read error */
    WIFI_INIT_CHECK_USER_DATA, /* DWC_Init on the WFC user data */
    WIFI_INIT_ERASED_NOTICE,   /* "user information erased": a touch closes it */
    WIFI_INIT_DONE,            /* request the next title page */
    WIFI_INIT_READ_FAILED,     /* the read error stays up */
};

/* The title's Wi-Fi start page, TITLE_PAGE_WIFI_INIT. It checks the Nintendo WFC user data in the
 * save, shows the communication window when it was erased or can't be read, and then requests the
 * license logo page. It owns the text pool g_object_manager.pool[POOL_MSG] while it lives. */
struct WifiInit : ObjectNode {
    WifiInit();
    virtual ~WifiInit();
    virtual bool update();
    virtual void render(); /* the window while a text shows, and the texts */
    virtual void vblank(); /* nothing */

    XbbTable *gfx_table; /* communication_<lang>.bin */
    u8 *gfx;
    CellSprite *window; /* com_window00 */
    Msg *texts[2];      /* only [0] is used */
    s32 state;          /* a WifiInitState */
    s32 wait;           /* frames before a touch closes the message; never set */
};
IOH_CHECK_OFFSET(WifiInit, gfx_table, 0x14);
IOH_CHECK_OFFSET(WifiInit, window, 0x1C);
IOH_CHECK_OFFSET(WifiInit, texts, 0x20);
IOH_CHECK_OFFSET(WifiInit, state, 0x28);
IOH_CHECK_OFFSET(WifiInit, wait, 0x2C);
IOH_CHECK_SIZE(WifiInit, 0x30);

#endif
