/* 10thLogo.cpp: the 10th-anniversary logo page of the title screen. */
#include "ui/title/10thLogo.hpp"

#include <nitro/gx/gx_load.h>

#include "common/heap.h"

#include "system/filesystem/File.hpp"
#include "system/filesystem/xbb_file.hpp"
#include "system/sprite/brightness_fade.hpp"

#include "ui/title/title_scene.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* Constructor: load Title_10th.bin and put the logo's characters, palette and
 * screen into sub BG0. */
TenthLogo::TenthLogo(TitleScene *scene) : scene(scene)
{
    timer = 0;
    {
        const char *path = "rom/console/Title_10th.bin";
        File file;

        file.open(path);
        gfx = new ("10thLogo.cpp(46)") u8[file.length()];
        file.read(file.length(), gfx);
        gfx_table = new ("10thLogo.cpp(48)") XbbTable(gfx);
        file.close();
        GXS_LoadBG0Char(gfx_table->data_by_name("title_up_10th.kncg"), 0,
                        gfx_table->size_by_name("title_up_10th.kncg"));
        GXS_LoadBGPltt(gfx_table->data_by_name("title_up_10th.kncl"), 0,
                       gfx_table->size_by_name("title_up_10th.kncl"));
        GXS_LoadBG0Scr(gfx_table->data_by_name("title_up_10th.knsc"), 0,
                       gfx_table->size_by_name("title_up_10th.knsc"));
    }
}

/* A deleted page goes back to the title pool. */
TenthLogo::~TenthLogo()
{
    delete gfx_table;
    delete[] gfx;
}

/* Show the logo for 60 frames, then request the title's main page once neither screen is still
 * fading. */
bool TenthLogo::update()
{
    timer++;
    if (timer < 60)
        return true;
    if (brightness_fade_active(1) || brightness_fade_active(0)) {
        timer--;
        return true;
    }
    title_page_request(TITLE_PAGE_TITLE_MAIN, 1);
    return false;
}

/* Nothing (BG0 holds the logo). */
void TenthLogo::render()
{
}

/* Nothing. */
void TenthLogo::vblank()
{
}
