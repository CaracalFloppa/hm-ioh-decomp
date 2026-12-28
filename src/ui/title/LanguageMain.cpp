/* LanguageMain.cpp: the title's language-select page: a label and a yes / no window for each
 * language, and the change to the title's main page. The game never opens this page. */
#include "ui/title/LanguageMain.hpp"

#include "common/heap.h"
#include "common/sound_labels.hpp"

#include "system/filesystem/File.hpp"
#include "system/filesystem/xbb_file.hpp"
#include "system/sound/sound.hpp"
#include "system/sprite/brightness_fade.hpp"

#include "ui/title/language_back.hpp"
#include "ui/title/LanguageWindow.hpp"
#include "ui/title/title_scene.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* Constructor: read Title_Lan.bin into a buffer and wrap it in an XbbTable, build the
 * background and the five confirmation windows. */
LanguageMain::LanguageMain() : back(0), active_window(0)
{
    int i;
    const char *path = "rom/console/Title_Lan.bin";
    File file;

    file.open(path);
    gfx = new ("LanguageMain.cpp(45)") u8[file.length()];
    file.read(file.length(), gfx);
    gfx_table = new ("LanguageMain.cpp(47)") XbbTable(gfx);
    file.close();
    state = LANGUAGE_MAIN_SELECTING;
    back = new ("LanguageMain.cpp(53)") LanguageBack(this);
    for (i = 0; i < ARRAY_COUNT(windows); i++) {
        windows[i] = new LanguageWindow(gfx_table, i);
    }
}

/* Destructor: the five windows, the background, the XBB table and its buffer. */
LanguageMain::~LanguageMain()
{
    int i;

    for (i = 0; i < ARRAY_COUNT(windows); i++) {
        delete windows[i];
        windows[i] = 0;
    }
    active_window = 0;
    delete back;
    delete gfx_table;
    delete[] gfx;
}

/* While a confirmation window is open, run it (yes: fade out and close, no: drop it) with the
 * labels' touch off; once closing and the fade is done, request the title's main page and end. */
bool LanguageMain::update()
{
    switch (state) {
    case LANGUAGE_MAIN_SELECTING:
        if (active_window != 0) {
            switch (active_window->update()) {
            case LANGUAGE_WINDOW_YES:
                brightness_fade_start(BRIGHTNESS_FADE_TO_WHITE, 0, 1);
                brightness_fade_start(BRIGHTNESS_FADE_TO_WHITE, 0, 0);
                state = LANGUAGE_MAIN_CLOSING;
                active_window = 0;
                break;
            case LANGUAGE_WINDOW_NO:
                active_window = 0;
                break;
            }
            back->labels_submit(0);
        } else {
            back->labels_submit(1);
        }
        break;
    case LANGUAGE_MAIN_CLOSING:
        back->labels_submit(0);
        if (brightness_fade_active(1))
            break;
        if (brightness_fade_active(0))
            break;
        title_page_request_no_release(TITLE_PAGE_TITLE_MAIN);
        return false;
    }
    return true;
}

/* Draw the background and its labels. */
void LanguageMain::render()
{
    if (back == 0)
        return;
    back->render();
}

/* A label was chosen: open that language's confirmation window. */
void LanguageMain::select(int language)
{
    sound_play(SEQ_DECIDE, SOUND_VOICE_SE);
    active_window = windows[language];
    active_window->open();
}

/* The XBB table (the background's constructor reads its pictures from it). */
XbbTable *LanguageMain::gfx_table_get()
{
    return gfx_table;
}
