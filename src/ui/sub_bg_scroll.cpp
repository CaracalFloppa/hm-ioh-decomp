/* sub_bg_scroll.cpp: SubBgScroll (ui/sub_bg_scroll.hpp), the sub screen's BG3 scroller, a base of
 * the Sub* screens.
 */
#include "ui/sub_bg_scroll.hpp"

#include <nitro/gx/g2.h>

// --------------------
// FUNCTIONS
// --------------------

SubBgScroll::SubBgScroll() : bg3_offset_y(0), bg3_offset_x(0)
{
}

SubBgScroll::~SubBgScroll()
{
    G2S_SetBG3Offset(0, 0);
}

/* One pixel a frame. */
bool SubBgScroll::update()
{
    bg3_offset_x -= 1;
    bg3_offset_y -= 1;
    return true;
}

void SubBgScroll::vblank()
{
    G2S_SetBG3Offset(bg3_offset_x, bg3_offset_y);
}
