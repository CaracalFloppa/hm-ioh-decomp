/* NATLogo.cpp: the Natsume logo page of the title screen. */
#include "ui/title/NATLogo.hpp"

#include <nitro/gx/gx_load.h>

#include "common/heap.h"

#include "system/filesystem/File.hpp"
#include "system/filesystem/xbb_file.hpp"
#include "system/sprite/brightness_fade.hpp"

#include "ui/title/title_scene.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* Constructor: load Title_Nat.bin and put the logo's characters, palette and
 * screen into sub BG0. */
NATLogo::NATLogo()
{
    {
        const char *path = "rom/console/Title_Nat.bin";
        File file;

        file.open(path);
        gfx = new ("NATLogo.cpp(46)") u8[file.length()];
        file.read(file.length(), gfx);
        gfx_table = new ("NATLogo.cpp(48)") XbbTable(gfx);
        file.close();
        timer = 0;
        GXS_LoadBG0Char(gfx_table->data_by_name("title_up_NatLogo.kncg"), 0,
                        gfx_table->size_by_name("title_up_NatLogo.kncg"));
        GXS_LoadBGPltt(gfx_table->data_by_name("title_up_NatLogo.kncl"), 0,
                       gfx_table->size_by_name("title_up_NatLogo.kncl"));
        GXS_LoadBG0Scr(gfx_table->data_by_name("title_up_NatLogo.knsc"), 0,
                       gfx_table->size_by_name("title_up_NatLogo.knsc"));
    }
}

/* A deleted page goes back to the title pool. */
NATLogo::~NATLogo()
{
    delete gfx_table;
    delete[] gfx;
}

/* Show the logo for 60 frames, then request the Marvelous logo page once neither screen is still
 * fading. */
bool NATLogo::update()
{
    timer++;
    if (timer < 60)
        return true;
    if (brightness_fade_active(1) || brightness_fade_active(0)) {
        timer--;
        return true;
    }
    title_page_request(TITLE_PAGE_MMV_LOGO, 1);
    return false;
}

/* Nothing (BG0 holds the logo). */
void NATLogo::render()
{
}

/* Nothing. */
void NATLogo::vblank()
{
}
