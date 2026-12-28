/* InputScreen.cpp: the name / text entry screen: its constructor and destructors, the update and
 * render slots, confirming and closing, and the getters its parts use.
 *
 * The class is in ui/name_entry/InputScreen.hpp. */
#include "system/filesystem/File.hpp"
#include "ui/name_entry/InputScreen.hpp"

#include "common/game_stat_ids.hpp"
#include "common/heap.h"
#include "common/object_manager.hpp"
#include "common/sound_labels.hpp"
#include "common/types.h"

#include "game/game_state/game_state.hpp"

#include "system/input/TouchManager.hpp"
#include "system/sound/sound.hpp"
#include "system/text/Font.hpp"

#include "ui/name_entry/input_screen_bg.hpp"
#include "ui/name_entry/input_screen_keyboard.hpp"
#include "ui/name_entry/input_screen_ok.hpp"
#include "ui/name_entry/InputScreenDisp.hpp"
#include "ui/name_entry/SubNameBirth.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* The constructor: the upper screen for what `mode` names, the pictures
 * (rom/console/InputScreen_US.bin) and their table, then the touch rows, the font, the background,
 * the display row, the keyboard and the OK button. */
InputScreen::InputScreen(u8 mode)
{
    u8 type;

    this->mode = mode;
    state = INPUT_SCREEN_ENTRY;
    type = SUB_NAME_BIRTH_COW_S;
    switch (this->mode) {
    case INPUT_MODE_NAME:
    case INPUT_MODE_NICKNAME:
    case INPUT_MODE_CHILD_NAME:
    case INPUT_MODE_ISLAND_NAME:
    case INPUT_MODE_RANCH_NAME:
    case INPUT_MODE_FRIEND_NAME:
    case INPUT_MODE_FRIEND_RANCH_NAME:
        if (GameState::instance()->stat_get(STAT_PLAYER_IS_GIRL) == 0)
            type = SUB_NAME_BIRTH_HERO;
        else
            type = SUB_NAME_BIRTH_HEROINE;
        break;
    case INPUT_MODE_DOG_NAME:
        type = SUB_NAME_BIRTH_DOG;
        break;
    case INPUT_MODE_HORSE_NAME:
        type = SUB_NAME_BIRTH_HORSE;
        break;
    case INPUT_MODE_CHICK_NAME:
        type = SUB_NAME_BIRTH_HEN_S;
        break;
    case INPUT_MODE_CHICKEN_NAME:
        type = SUB_NAME_BIRTH_HEN_L;
        break;
    case INPUT_MODE_CALF_NAME:
        type = SUB_NAME_BIRTH_COW_S;
        break;
    case INPUT_MODE_COW_NAME:
        type = SUB_NAME_BIRTH_COW_L;
        break;
    case INPUT_MODE_LAMB_NAME:
        type = SUB_NAME_BIRTH_SHEEP_S;
        break;
    case INPUT_MODE_SHEEP_NAME:
        type = SUB_NAME_BIRTH_SHEEP_L;
        break;
    case INPUT_MODE_TEST:
        break;
    }
    sub_name_birth = new (g_object_manager.pool[POOL_SUB_NAME_BIRTH]) SubNameBirth(type, 1);
    {
        const char *path = "rom/console/InputScreen_US.bin";
        File file;

        file.open(path);
        gfx = new ("InputScreen.cpp(123)") u8[file.length()];
        file.read(file.length(), gfx);
        gfx_table = new ("InputScreen.cpp(125)") XbbTable(gfx);
    }
    touch = new ("InputScreen.cpp(129)") TouchManager;
    font = new ("InputScreen.cpp(132)") Font;
    bg = new ("InputScreen.cpp(138)") InputScreenBg(0, gfx_table, 1);
    display = new ("InputScreen.cpp(143)") InputScreenDisp(this);
    keyboard = new ("InputScreen.cpp(146)") InputScreenKeyboard(this);
    ok = new ("InputScreen.cpp(149)") InputScreenOk(this);
}

/* Delete every part, then the node; a deleted screen goes back to its pool. */
InputScreen::~InputScreen()
{
    delete keyboard;
    delete display;
    delete ok;
    delete bg;
    delete font;
    delete touch;
    delete[] gfx;
    delete gfx_table;
    delete sub_name_birth;
}

/* Update the parts, then count down the wait after OK. */
bool InputScreen::update()
{
    touch->update();
    display->update();
    keyboard->update();
    ok->update();
    if (state == INPUT_SCREEN_CONFIRMING) {
        if (--confirm_timer == 0)
            state = INPUT_SCREEN_DONE;
    }
    return true;
}

/* Draw the background, the display and the keyboard. */
void InputScreen::render()
{
    bg->render();
    display->render();
    keyboard->render();
}

/* Released on OK: refuse an empty entry, otherwise lock the touch rows and start the wait. */
void InputScreen::confirm()
{
    if (!display->confirm()) {
        sound_play(SEQ_WARNING, SOUND_VOICE_SE);
        return;
    }
    sound_play(SEQ_DECIDE, SOUND_VOICE_SE);
    touch->enabled_set(0);
    confirm_timer = INPUT_SCREEN_CONFIRM_FRAMES;
    state = INPUT_SCREEN_CONFIRMING;
}

/* Back to entry: free the built name and unlock the touch rows; the typed text stays. */
void InputScreen::restart()
{
    state = INPUT_SCREEN_ENTRY;
    display->name_release();
    touch->enabled_set(1);
}

/* The entered text. */
char *InputScreen::name_get()
{
    return display->name_get();
}

TouchManager *InputScreen::touch_get()
{
    return touch;
}

/* 1 once the wait after OK has run out, else 0. */
bool InputScreen::is_done()
{
    u8 state = this->state;
    bool result = false;

    if (state == INPUT_SCREEN_ENTRY)
        return result;
    switch (state) {
    case INPUT_SCREEN_DONE:
        result = true;
        break;
    case INPUT_SCREEN_CONFIRMING:
        result = false;
        break;
    }
    return result;
}

u8 InputScreen::mode_get()
{
    return mode;
}

InputScreenDisp *InputScreen::display_get()
{
    return display;
}

Font *InputScreen::font_get()
{
    return font;
}

XbbTable *InputScreen::gfx_table_get()
{
    return gfx_table;
}
