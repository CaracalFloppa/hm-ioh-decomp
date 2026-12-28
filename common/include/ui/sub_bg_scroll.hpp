/* sub_bg_scroll.hpp: SubBgScroll, the sub screen's BG3 scroller. */
#ifndef IOH_SUB_BG_SCROLL_H
#define IOH_SUB_BG_SCROLL_H

#include "common/types.h"

/* SubBgScroll: the sub screen's BG3 scroller, a polymorphic base of SubMine, SubExtension,
 * SubBalance and SubItemDetail. The constructor zeroes both offsets; update steps them back by one
 * each frame and vblank writes them to BG3HOFS/BG3VOFS of the sub screen (G2S_SetBG3Offset); the
 * destructor puts them back to 0. */
struct SubBgScroll {
    SubBgScroll();
    virtual ~SubBgScroll();
    virtual bool update(); /* returns 1 */
    virtual void vblank();

    u16 bg3_offset_y; /* BG3VOFS_SUB */
    u16 bg3_offset_x; /* BG3HOFS_SUB */
};

IOH_CHECK_OFFSET(SubBgScroll, bg3_offset_y, 0x04);
IOH_CHECK_OFFSET(SubBgScroll, bg3_offset_x, 0x06);
IOH_CHECK_SIZE(SubBgScroll, 0x08);

#endif
