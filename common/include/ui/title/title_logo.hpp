/* title_logo.hpp: TitleLogo (src/ui/title/title_logo.cpp), the title's logo over the scrolling
 * sky. */
#ifndef IOH_TITLE_LOGO_HPP
#define IOH_TITLE_LOGO_HPP

#include "common/types.h"

struct TitleMain;

/* the logo's slide and blend in, in frames (TitleLogo::intro_frame's end) */
#define TITLE_LOGO_INTRO_FRAMES 120

/* The title's logo, owned by TitleMain: the sky (BG0, scrolling), the logo sliding up with a
 * blend (BG1) and the copyright lines under the logo (BG2) on the sub screen. */
struct TitleLogo {
    TitleLogo(TitleMain *owner);
    virtual ~TitleLogo();
    bool update();
    void intro_skip();
    void logo_intro_start();
    void copyright_load();

    u8 sky_scroll;   /* the sky's offset, a pixel less each frame */
    u8 intro_frame;  /* 0 hidden, then frames up to TITLE_LOGO_INTRO_FRAMES: shown */
    TitleMain *main; /* owner, for the Title_<lang>.bin table */
};
IOH_CHECK_OFFSET(TitleLogo, sky_scroll, 0x04);
IOH_CHECK_OFFSET(TitleLogo, intro_frame, 0x05);
IOH_CHECK_OFFSET(TitleLogo, main, 0x08);
IOH_CHECK_SIZE(TitleLogo, 0xC);

#endif
