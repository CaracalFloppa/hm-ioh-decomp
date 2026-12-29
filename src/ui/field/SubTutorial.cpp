/* SubTutorial.cpp: the tutorial sub-screen.
 *
 * The class is in ui/field/SubTutorial.hpp.
 */
#include "system/filesystem/File.hpp"
#include "ui/field/SubTutorial.hpp"

#include <nitro/gx/gx.h>
#include <nitro/gx/gx_bgcnt.h>
#include <nitro/gx/gx_load.h>
#include <stdio.h>

#include "common/heap.h"
#include "common/language.hpp"

#include "system/filesystem/xbb_file.hpp"

// --------------------
// CONSTANTS
// --------------------

#define TUTORIAL_PATH_SIZE 64 /* the constructor's file names: the .bin's path, its parts' names */

// --------------------
// DATA
// --------------------

/* The tutorials' .bin files, by language and tutorial (only English is read). */
static const char *sub_tutorial_files[LANGUAGE_COUNT][TUTORIAL_COUNT] = {
    /* LANGUAGE_ENGLISH */ {"SubTutorialKihon_Eng.bin", "SubTutorialIkusei_Eng.bin",
                            "SubTutorialSyukka_Eng.bin", "SubTutorialSizai_Eng.bin",
                            "SubTutorialKatiku_Eng.bin", "SubTutorialFishing_Eng.bin"},
    /* LANGUAGE_FRENCH */
    {"SubTutorialKihon_Fre.bin", "SubTutorialIkusei_Fre.bin", "SubTutorialSyukka_Fre.bin",
     "SubTutorialSizai_Fre.bin", "SubTutorialKatiku_Fre.bin", "SubTutorialFishing_Fre.bin"},
    /* LANGUAGE_GERMAN */
    {"SubTutorialKihon_Ger.bin", "SubTutorialIkusei_Ger.bin", "SubTutorialSyukka_Ger.bin",
     "SubTutorialSizai_Ger.bin", "SubTutorialKatiku_Ger.bin", "SubTutorialFishing_Ger.bin"},
    /* LANGUAGE_ITALIAN */
    {"SubTutorialKihon_Ita.bin", "SubTutorialIkusei_Ita.bin", "SubTutorialSyukka_Ita.bin",
     "SubTutorialSizai_Ita.bin", "SubTutorialKatiku_Ita.bin", "SubTutorialFishing_Ita.bin"},
    /* LANGUAGE_SPANISH */
    {"SubTutorialKihon_Spa.bin", "SubTutorialIkusei_Spa.bin", "SubTutorialSyukka_Spa.bin",
     "SubTutorialSizai_Spa.bin", "SubTutorialKatiku_Spa.bin", "SubTutorialFishing_Spa.bin"},
};

/* The tutorials' resource name prefixes, by tutorial. */
static const char *sub_tutorial_names[TUTORIAL_COUNT] = {
    /* TUTORIAL_BASIC_CONTROLS */ "tutrial_kihon",
    /* TUTORIAL_GROW_CROPS */ "tutrial_ikusei",
    /* TUTORIAL_SHIPPING */ "tutrial_syukka",
    /* TUTORIAL_GETTING_MATERIALS */ "tutrial_sizai",
    /* TUTORIAL_ANIMAL_CARE */ "tutrial_katiku",
    /* TUTORIAL_FISHING */ "tutrial_fishing",
};

// --------------------
// FUNCTIONS
// --------------------

/* Sub BG0 on, then tutorial `page`'s .bin: its palette, characters and screen go to the sub BG0. */
SubTutorial::SubTutorial(TutorialPage page)
{
    File file;
    char name[TUTORIAL_PATH_SIZE] = {0};
    u8 *gfx;
    XbbTable *gfx_table;

    GXS_SetVisiblePlane(GX_PLANEMASK_BG0);
    G2S_SetBG0Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x0800,
                      GX_BG_CHARBASE_0x08000, GX_BG_EXTPLTT_01);
    G2S_SetBG0Priority(0);
    sprintf(name, "rom/console/%s", sub_tutorial_files[LANGUAGE_ENGLISH][page]);
    file.open(name);
    gfx = new ("SubTutorial.cpp(148)") u8[file.length()];
    file.read(file.length(), gfx);
    gfx_table = new ("SubTutorial.cpp(150)") XbbTable(gfx);
    sprintf(name, "%s.kncl", sub_tutorial_names[page]);
    GXS_LoadBGPltt(gfx_table->data_by_name(name), 0, gfx_table->size_by_name(name));
    sprintf(name, "%s.kncg", sub_tutorial_names[page]);
    GXS_LoadBG0Char(gfx_table->data_by_name(name), 0, gfx_table->size_by_name(name));
    sprintf(name, "%s.knsc", sub_tutorial_names[page]);
    GXS_LoadBG0Scr(gfx_table->data_by_name(name), 0, gfx_table->size_by_name(name));
    delete[] gfx;
    delete gfx_table;
}

/* Nothing of its own to free; delete returns the node to its pool. */
SubTutorial::~SubTutorial()
{
}

/* Nothing to do; always true. */
bool SubTutorial::update()
{
    return true;
}

void SubTutorial::render()
{
}

void SubTutorial::vblank()
{
}
