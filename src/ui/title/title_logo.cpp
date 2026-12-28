/* title_logo.cpp: the title screen's upper screen, TitleLogo: the sky, the logo that slides up
 * over it and the copyright lines. */
#include "ui/title/title_logo.hpp"

#include <nitro/gx/gx.h>
#include <nitro/gx/gx_bgcnt.h>
#include <nitro/gx/gx_load.h>
#include <nitro/gx/g2.h>

#include "system/filesystem/xbb_file.hpp"
#include "system/render/gx_display_init.hpp"

#include "ui/title/TitleMain.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* Constructor: set up the three layers and show the sky; the logo's tiles are loaded with it, as
 * both are in one file. */
TitleLogo::TitleLogo(TitleMain *owner) : main(owner)
{
    XbbTable *gfx_table;

    intro_frame = 0;
    sky_scroll = 0xff;
    gx_planes_enable_and_bg_scroll_reset(0);
    GXS_SetVisiblePlane(GX_PLANEMASK_BG0);
    G2S_SetBG0Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x0000,
                      GX_BG_CHARBASE_0x08000, GX_BG_EXTPLTT_01);
    G2S_SetBG0Priority(1);
    G2S_SetBG1Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x1000,
                      GX_BG_CHARBASE_0x08000, GX_BG_EXTPLTT_01);
    G2S_SetBG1Priority(0);
    G2S_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x2000,
                          GX_BG_CHARBASE_0x10000);
    G2S_SetBG2Priority(0);
    gfx_table = main->gfx_table_get();
    GXS_LoadBG0Char(gfx_table->data_by_name("title_up_rogo.kncg"), 0,
                    gfx_table->size_by_name("title_up_rogo.kncg"));
    GXS_LoadBGPltt(gfx_table->data_by_name("title_up_rogo.kncl"), 0,
                   gfx_table->size_by_name("title_up_rogo.kncl"));
    GXS_LoadBG0Scr(gfx_table->data_by_name("title_up_sky.knsc"), 0,
                   gfx_table->size_by_name("title_up_sky.knsc"));
}

/* No blend, all four sub BGs visible, no window, BG0 and BG1 offsets reset. */
TitleLogo::~TitleLogo()
{
    G2S_BlendNone();
    GXS_SetVisiblePlane(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2 | GX_PLANEMASK_BG3);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    G2S_SetBG0Offset(0, 0);
    G2S_SetBG1Offset(0, 0);
}

/* Once the logo is fading in, slide BG1 up over TITLE_LOGO_INTRO_FRAMES, opening window 0 and
 * raising the blend with it; load BG2 on the last frame. Scroll the sky one pixel a frame. */
bool TitleLogo::update()
{
    int rows_shown;
    int logo_weight;

    if (intro_frame != 0 && intro_frame < TITLE_LOGO_INTRO_FRAMES) {
        float progress;

        intro_frame++;
        progress = intro_frame / static_cast<float>(TITLE_LOGO_INTRO_FRAMES);
        rows_shown = static_cast<float>(GX_LCD_SIZE_Y) * progress;
        G2S_SetBG1Offset(0, rows_shown - GX_LCD_SIZE_Y);
        G2S_SetWnd0Position(0, GX_LCD_SIZE_Y - rows_shown, 255, GX_LCD_SIZE_Y);
        logo_weight = 16.0f * progress;
        G2S_SetBlendAlpha(GX_BLEND_PLANEMASK_BG1 | GX_BLEND_PLANEMASK_BG2,
                          GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_BG3, logo_weight,
                          16 - logo_weight);
        if (intro_frame == TITLE_LOGO_INTRO_FRAMES)
            copyright_load();
    }
    if (sky_scroll != 0)
        sky_scroll--;
    else
        sky_scroll = 0xff;
    G2S_SetBG0Offset(sky_scroll, 0);
    return true;
}

/* Skip the logo's fade-in: jump to its end, or (not started) load the logo's
 * screen; then load BG2 and mark the fade done. */
void TitleLogo::intro_skip()
{
    if (intro_frame != 0) {
        G2S_BlendNone();
        GXS_SetVisibleWnd(GX_WNDMASK_NONE);
        G2S_SetBG1Offset(0, 0);
    } else {
        XbbTable *gfx_table = main->gfx_table_get();
        GXS_LoadBG1Scr(gfx_table->data_by_name("title_up_rogo.knsc"), 0,
                       gfx_table->size_by_name("title_up_rogo.knsc"));
    }
    copyright_load();
    intro_frame = TITLE_LOGO_INTRO_FRAMES;
}

/* Start the logo's fade-in: BG1 visible only through window 0 (closed at the bottom), BG0
 * everywhere, the logo's screen loaded and blended over the sky, invisible at first. */
void TitleLogo::logo_intro_start()
{
    XbbTable *gfx_table;

    intro_frame = 1;
    GXS_SetVisiblePlane(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1);
    GXS_SetVisibleWnd(GX_WNDMASK_W0);
    G2S_SetWnd0InsidePlane(GX_WND_PLANEMASK_BG0 | GX_WND_PLANEMASK_BG1 | GX_WND_PLANEMASK_BG2,
                           TRUE);
    G2S_SetWndOutsidePlane(GX_WND_PLANEMASK_BG0, FALSE);
    G2S_SetWnd0Position(0, GX_LCD_SIZE_Y, 255, GX_LCD_SIZE_Y);
    gfx_table = main->gfx_table_get();
    GXS_LoadBG1Scr(gfx_table->data_by_name("title_up_rogo.knsc"), 0,
                   gfx_table->size_by_name("title_up_rogo.knsc"));
    G2S_SetBlendAlpha(GX_BLEND_PLANEMASK_BG1 | GX_BLEND_PLANEMASK_BG2,
                      GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_BG3, 0, 16);
}

/* Show BG2 and load the copyright lines (title_up_rogo2). It looks up title_up_rogo.kncg's size
 * first and never uses it. */
void TitleLogo::copyright_load()
{
    XbbTable *gfx_table;

    GXS_SetVisiblePlane(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2);
    gfx_table = main->gfx_table_get();
    gfx_table->size_by_name("title_up_rogo.kncg");
    GXS_LoadBG2Char(gfx_table->data_by_name("title_up_rogo2.kncg"), 0,
                    gfx_table->size_by_name("title_up_rogo2.kncg"));
    GXS_LoadBG2Scr(gfx_table->data_by_name("title_up_rogo2.knsc"), 0,
                   gfx_table->size_by_name("title_up_rogo2.knsc"));
}
