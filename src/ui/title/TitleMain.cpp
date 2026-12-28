/* TitleMain.cpp: the title screen's main page. One class, TitleMain (ui/title/TitleMain.hpp): it
 * owns the background with its people and menu labels (TitleBack.cpp), the logo (title_logo.cpp)
 * and the title's Title_<lang>.bin table. Those parts call its getters, logo_intro_start and
 * prompt_start. */
#include "system/filesystem/File.hpp"
#include "ui/title/TitleMain.hpp"

#include "common/heap.h"
#include "common/language.hpp"
#include "common/sound_labels.hpp"

#include "system/filesystem/xbb_file.hpp"
#include "system/input/input.hpp"
#include "system/save/save_data.hpp"
#include "system/sound/sound.hpp"
#include "system/sprite/brightness_fade.hpp"

#include "ui/diary/Diary.hpp"
#include "ui/title/title_logo.hpp"
#include "ui/title/title_scene.hpp"
#include "ui/title/TitleBack.hpp"

// --------------------
// DATA
// --------------------

/* The title tables per language (Eng, Fre, Ger, Ita, Spa); this build reads the first. */
static const char *const title_main_gfx_paths[LANGUAGE_COUNT] = {
    /* LANGUAGE_ENGLISH */ "rom/console/Title_Eng.bin",
    /* LANGUAGE_FRENCH */ "rom/console/Title_Fre.bin",
    /* LANGUAGE_GERMAN */ "rom/console/Title_Ger.bin",
    /* LANGUAGE_ITALIAN */ "rom/console/Title_Ita.bin",
    /* LANGUAGE_SPANISH */ "rom/console/Title_Spa.bin",
};

// --------------------
// FUNCTIONS
// --------------------

/* Constructor: load Title_Eng.bin, build the background, the labels and the logo and start the
 * title music. */
TitleMain::TitleMain(TitleScene *scene)
{
    File file;

    file.open(title_main_gfx_paths[LANGUAGE_ENGLISH]);
    gfx = new ("TitleMain.cpp(62)") u8[file.length()];
    file.read(file.length(), gfx);
    gfx_table = new ("TitleMain.cpp(64)") XbbTable(gfx);
    file.close();

    this->scene = scene;
    state = TITLE_MAIN_INTRO;
    has_save = title_main_save_probe();
    back = new ("TitleMain.cpp(74)") TitleBack(this);
    logo = new ("TitleMain.cpp(77)") TitleLogo(this);

    sound_heap_restore_state();
    sound_load_sequence(SEQ_TITLE);
    sound_play(SEQ_TITLE, SOUND_VOICE_BGM);
}

/* A deleted page goes back to the title pool. */
TitleMain::~TitleMain()
{
    delete back;
    delete logo;
    delete gfx_table;
    delete[] gfx;
}

/* Update: the TitleMainState steps. */
bool TitleMain::update()
{
    back->update();

    switch (state) {
    case TITLE_MAIN_INTRO:
        if (brightness_fade_active(1))
            break;
        if (brightness_fade_active(0))
            break;
        if ((g_touch_flags & TOUCH_PRESSED) != 0) {
            sound_play(SEQ_TOUCH, SOUND_VOICE_SE);
            state = TITLE_MAIN_INTRO_TOUCHED;
        }
        break;
    case TITLE_MAIN_INTRO_TOUCHED:
        if ((g_touch_flags & TOUCH_RELEASED) != 0) {
            menu_frames = 0;
            state = TITLE_MAIN_MENU;
            back->intro_skip();
            logo->intro_skip();
            back->labels_submit(0);
        }
        break;
    case TITLE_MAIN_PROMPT:
        if ((g_touch_flags & TOUCH_PRESSED) != 0) {
            sound_play(SEQ_TOUCH, SOUND_VOICE_SE);
            state = TITLE_MAIN_PROMPT_TOUCHED;
        }
        back->prompt_blink();
        break;
    case TITLE_MAIN_PROMPT_TOUCHED:
        if ((g_touch_flags & TOUCH_RELEASED) != 0) {
            menu_frames = 0;
            state = TITLE_MAIN_MENU;
            back->labels_submit(0);
        } else {
            back->prompt_blink();
        }
        break;
    case TITLE_MAIN_MENU:
        menu_frames++;
        if (menu_frames >= TITLE_MENU_FRAMES) {
            state = TITLE_MAIN_PROMPT;
            back->labels_submit(1);
            back->labels_pressed_clear();
        } else {
            back->labels_submit(1);
        }
        break;
    case TITLE_MAIN_CHOSEN:
        back->labels_submit(0);
        break;
    }

    logo->update();
    return true;
}

/* Render: the background. */
void TitleMain::render()
{
    back->render();
}

/* The background's fades are done: start the logo's slide (TitleBack's update calls this). */
void TitleMain::logo_intro_start()
{
    logo->logo_intro_start();
}

/* Wait for a touch (TitleBack's update, after its 120 frames). */
void TitleMain::prompt_start()
{
    state = TITLE_MAIN_PROMPT;
}

/* A menu entry was chosen: confirm sound, stop the page and hand the choice to
 * the title scene. */
void TitleMain::choice_confirm(u8 choice)
{
    sound_play(SEQ_DECIDE, SOUND_VOICE_SE);
    state = TITLE_MAIN_CHOSEN;
    scene->choice_confirm(choice);
}

/* The Title_*.bin table. */
XbbTable *TitleMain::gfx_table_get()
{
    return gfx_table;
}

/* Whether a save exists (Continue is offered). */
bool TitleMain::has_save_get()
{
    return has_save;
}

/* Whether either of the two save slots has a header that reads and checks. */
bool title_main_save_probe(void)
{
    SaveSlotRecord *slot_record = new ("TitleMain.cpp(243)") SaveSlotRecord;
    int i;

    for (i = 0; i < SAVE_SLOT_COUNT; i++) {
        switch (save_slot_record_read(i, slot_record, sizeof(SaveSlotRecord))) {
        case SAVE_LOAD_CARD_ERROR:
        case SAVE_LOAD_BAD_CHECKSUM:
        case SAVE_LOAD_BAD_TAG:
            break;
        case SAVE_LOAD_OK:
            if (DiaryScreen::slot_record_check(slot_record)) {
                delete slot_record;
                return true;
            }
            break;
        }
    }
    delete slot_record;
    return false;
}
