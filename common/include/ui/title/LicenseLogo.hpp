/* LicenseLogo.hpp: the license logo page of the title screen. */
#ifndef IOH_LICENSE_LOGO_HPP
#define IOH_LICENSE_LOGO_HPP

#include "common/types.h"

#include "system/objects/object_node.hpp"

struct XbbTable;

/* The license logo page, TITLE_PAGE_LICENSE_LOGO. It puts Title_Lic.bin's title_up_license.*
 * into sub BG0, shows it for 60 frames and then requests the Natsume logo page. */
struct LicenseLogo : ObjectNode {
    LicenseLogo();
    virtual ~LicenseLogo();
    virtual bool update();
    virtual void render(); /* nothing (BG0 holds the logo) */
    virtual void vblank(); /* nothing */

    XbbTable *gfx_table; /* over gfx */
    u8 *gfx;             /* rom/console/Title_Lic.bin */
    u8 timer;            /* updates shown; the next page is requested at 60 */
};
IOH_CHECK_OFFSET(LicenseLogo, gfx_table, 0x14);
IOH_CHECK_OFFSET(LicenseLogo, gfx, 0x18);
IOH_CHECK_OFFSET(LicenseLogo, timer, 0x1C);
IOH_CHECK_SIZE(LicenseLogo, 0x20);

#endif
