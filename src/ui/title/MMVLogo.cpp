/* MMVLogo.cpp: the Marvelous logo page of the title screen. */
#include "ui/title/MMVLogo.hpp"

#include <nitro/gx/gx_load.h>

#include "common/heap.h"

#include "system/filesystem/File.hpp"
#include "system/filesystem/xbb_file.hpp"
#include "system/sprite/brightness_fade.hpp"

#include "ui/title/title_scene.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* Constructor: load Title_MMV.bin and put the logo's characters, palette and
 * screen into sub BG0. */
MMVLogo::MMVLogo(TitleScene *scene) : scene(scene)
{
    timer = 0;
    {
        const char *path = "rom/console/Title_MMV.bin";
        File file;

        file.open(path);
        gfx = new ("MMVLogo.cpp(39)") u8[file.length()];
        file.read(file.length(), gfx);
        gfx_table = new ("MMVLogo.cpp(41)") XbbTable(gfx);
        file.close();
        GXS_LoadBG0Char(gfx_table->data_by_name("title_up_mmv.kncg"), 0,
                        gfx_table->size_by_name("title_up_mmv.kncg"));
        GXS_LoadBGPltt(gfx_table->data_by_name("title_up_mmv.kncl"), 0,
                       gfx_table->size_by_name("title_up_mmv.kncl"));
        GXS_LoadBG0Scr(gfx_table->data_by_name("title_up_mmv.knsc"), 0,
                       gfx_table->size_by_name("title_up_mmv.knsc"));
    }
}

/* A deleted page goes back to the title pool. */
MMVLogo::~MMVLogo()
{
    delete gfx_table;
    delete[] gfx;
}

/* Show the logo for 60 frames, then request the title's 10th-anniversary logo page once neither
 * screen is still fading. */
bool MMVLogo::update()
{
    timer++;
    if (timer < 60)
        return true;
    if (brightness_fade_active(1) || brightness_fade_active(0)) {
        timer--;
        return true;
    }
    title_page_request(TITLE_PAGE_10TH_LOGO, 1);
    return false;
}

/* Nothing (BG0 holds the logo). */
void MMVLogo::render()
{
}

/* Nothing. */
void MMVLogo::vblank()
{
}
