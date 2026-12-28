/* 10thLogo.hpp: the 10th-anniversary logo page of the title screen. */
#ifndef IOH_10THLOGO_HPP
#define IOH_10THLOGO_HPP

#include "common/types.h"

#include "system/objects/object_node.hpp"

struct XbbTable;
struct TitleScene;

/* The 10th-anniversary logo page, TITLE_PAGE_10TH_LOGO. It puts Title_10th.bin's title_up_10th.*
 * into sub BG0, shows it for 60 frames and then requests the title's main page. The class is
 * TenthLogo because an identifier cannot start with a digit. */
struct TenthLogo : ObjectNode {
    TenthLogo(TitleScene *scene);
    virtual ~TenthLogo();
    virtual bool update();
    virtual void render(); /* nothing (BG0 holds the logo) */
    virtual void vblank(); /* nothing */

    u8 timer;            /* updates shown; the next page is requested at 60 */
    TitleScene *scene;   /* the title page's owner */
    XbbTable *gfx_table; /* over gfx */
    u8 *gfx;             /* rom/console/Title_10th.bin */
};
IOH_CHECK_OFFSET(TenthLogo, timer, 0x11);
IOH_CHECK_OFFSET(TenthLogo, scene, 0x14);
IOH_CHECK_OFFSET(TenthLogo, gfx_table, 0x18);
IOH_CHECK_OFFSET(TenthLogo, gfx, 0x1C);
IOH_CHECK_SIZE(TenthLogo, 0x20);

#endif
