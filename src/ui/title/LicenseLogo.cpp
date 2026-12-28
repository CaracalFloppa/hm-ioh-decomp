/* LicenseLogo.cpp: the license logo page of the title screen. */
#include "ui/title/LicenseLogo.hpp"

#include <nitro/gx/gx.h>
#include <nitro/gx/gx_bgcnt.h>
#include <nitro/gx/gx_load.h>

#include "common/heap.h"

#include "system/filesystem/File.hpp"
#include "system/filesystem/xbb_file.hpp"
#include "system/sprite/brightness_fade.hpp"

#include "ui/title/title_scene.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* Constructor: load Title_Lic.bin, show only sub BG0 (16-color text, characters at 0x4000,
 * priority 0) and put the logo's characters, palette and screen into it. */
LicenseLogo::LicenseLogo()
{
    {
        const char *path = "rom/console/Title_Lic.bin";
        File file;

        file.open(path);
        gfx = new ("LicenseLogo.cpp(36)") u8[file.length()];
        file.read(file.length(), gfx);
        gfx_table = new ("LicenseLogo.cpp(38)") XbbTable(gfx);
        file.close();
        timer = 0;
        GXS_SetVisiblePlane(GX_PLANEMASK_BG0);
        G2S_SetBG0Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x0000,
                          GX_BG_CHARBASE_0x04000, GX_BG_EXTPLTT_01);
        G2S_SetBG0Priority(0);
        GXS_LoadBG0Char(gfx_table->data_by_name("title_up_license.kncg"), 0,
                        gfx_table->size_by_name("title_up_license.kncg"));
        GXS_LoadBGPltt(gfx_table->data_by_name("title_up_license.kncl"), 0,
                       gfx_table->size_by_name("title_up_license.kncl"));
        GXS_LoadBG0Scr(gfx_table->data_by_name("title_up_license.knsc"), 0,
                       gfx_table->size_by_name("title_up_license.knsc"));
    }
}

/* A deleted page goes back to the title pool. */
LicenseLogo::~LicenseLogo()
{
    delete gfx_table;
    delete[] gfx;
}

/* Show the logo for 60 frames, then request the Natsume logo page once neither screen is still
 * fading. */
bool LicenseLogo::update()
{
    timer++;
    if (timer < 60)
        return true;
    if (brightness_fade_active(1) || brightness_fade_active(0)) {
        timer--;
        return true;
    }
    title_page_request(TITLE_PAGE_NAT_LOGO, 1);
    return false;
}

/* Nothing (BG0 holds the logo). */
void LicenseLogo::render()
{
}

/* Nothing. */
void LicenseLogo::vblank()
{
}
