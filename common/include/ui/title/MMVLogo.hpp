/* MMVLogo.hpp: the Marvelous logo page of the title screen. */
#ifndef IOH_MMVLOGO_HPP
#define IOH_MMVLOGO_HPP

#include "common/types.h"

#include "system/objects/object_node.hpp"

struct XbbTable;
struct TitleScene;

/* The Marvelous logo page, TITLE_PAGE_MMV_LOGO. It puts Title_MMV.bin's title_up_mmv.* into sub
 * BG0, shows it for 60 frames and then requests the 10th-anniversary logo page. */
struct MMVLogo : ObjectNode {
    MMVLogo(TitleScene *scene);
    virtual ~MMVLogo();
    virtual bool update();
    virtual void render(); /* nothing (BG0 holds the logo) */
    virtual void vblank(); /* nothing */

    TitleScene *scene;   /* the title page's owner */
    u8 timer;            /* updates shown; the next page is requested at 60 */
    XbbTable *gfx_table; /* over gfx */
    u8 *gfx;             /* rom/console/Title_MMV.bin */
};
IOH_CHECK_OFFSET(MMVLogo, scene, 0x14);
IOH_CHECK_OFFSET(MMVLogo, timer, 0x18);
IOH_CHECK_OFFSET(MMVLogo, gfx_table, 0x1C);
IOH_CHECK_OFFSET(MMVLogo, gfx, 0x20);
IOH_CHECK_SIZE(MMVLogo, 0x24);

#endif
