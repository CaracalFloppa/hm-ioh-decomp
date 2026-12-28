/* NATLogo.hpp: the Natsume logo page of the title screen. */
#ifndef IOH_NAT_LOGO_HPP
#define IOH_NAT_LOGO_HPP

#include "common/types.h"

#include "system/objects/object_node.hpp"

struct XbbTable;

/* The Natsume logo page, TITLE_PAGE_NAT_LOGO. It puts Title_Nat.bin's title_up_NatLogo.* into
 * sub BG0, shows it for 60 frames and then requests the Marvelous logo page. */
struct NATLogo : ObjectNode {
    NATLogo();
    virtual ~NATLogo();
    virtual bool update();
    virtual void render(); /* nothing (BG0 holds the logo) */
    virtual void vblank(); /* nothing */

    XbbTable *gfx_table; /* over gfx */
    u8 *gfx;             /* rom/console/Title_Nat.bin */
    u8 timer;            /* updates shown; the next page is requested at 60 */
};
IOH_CHECK_OFFSET(NATLogo, gfx_table, 0x14);
IOH_CHECK_OFFSET(NATLogo, gfx, 0x18);
IOH_CHECK_OFFSET(NATLogo, timer, 0x1C);
IOH_CHECK_SIZE(NATLogo, 0x20);

#endif
