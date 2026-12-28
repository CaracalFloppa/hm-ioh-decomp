/* InputBirthday.cpp: the birthday entry screen, where the player picks a season and a day and
 * confirms them with the OK button.
 *
 * The class is in ui/name_entry/InputBirthday.hpp, the background in
 * ui/name_entry/input_birthday_bg.hpp. */
#include "system/filesystem/File.hpp"
#include "ui/name_entry/InputBirthday.hpp"

#include <nnsys/g2d/fmt/g2d_Common_data.h>

#include "common/game_stat_ids.hpp"
#include "common/heap.h"
#include "common/language.hpp"
#include "common/object_manager.hpp"
#include "common/sound_labels.hpp"
#include "common/types.h"

#include "game/game_state/game_state.hpp"

#include "system/filesystem/xbb_file.hpp"
#include "system/filesystem/xbb_table.hpp"
#include "system/sound/sound.hpp"
#include "system/sprite/cell.hpp"
#include "system/sprite/cell_files.hpp"
#include "system/sprite/sprite_types.hpp"
#include "system/text/Font.hpp"

#include "ui/name_entry/input_birthday_bg.hpp"
#include "ui/name_entry/input_birthday_button.hpp"
#include "ui/name_entry/input_birthday_date.hpp"
#include "ui/name_entry/input_birthday_ok.hpp"
#include "ui/name_entry/InputBirthdayDay.hpp"
#include "ui/name_entry/InputBirthdaySeason.hpp"
#include "ui/name_entry/SubNameBirth.hpp"

// --------------------
// DATA
// --------------------

/* The screen's graphics file (a .bin of sprite files), by language (only the first is loaded). */
static const char *const s_gfx_paths[LANGUAGE_COUNT] = {
    /* LANGUAGE_ENGLISH */ "rom/console/InputBirthday_US.bin",
    /* LANGUAGE_FRENCH */ "rom/console/InputBirthday_Fre.bin",
    /* LANGUAGE_GERMAN */ "rom/console/InputBirthday_Ger.bin",
    /* LANGUAGE_ITALIAN */ "rom/console/InputBirthday_Ita.bin",
    /* LANGUAGE_SPANISH */ "rom/console/InputBirthday_Spa.bin",
};

// --------------------
// FUNCTIONS
// --------------------

/* The screen's pictures, the digits' font, the background, the date, the buttons, the OK button,
 * the cursor and the upper screen's picture. */
InputBirthday::InputBirthday(FieldScene *owner)
{
    this->owner = owner;
    done = 0;
    {
        File file;

        file.open(s_gfx_paths[LANGUAGE_ENGLISH]);
        gfx = new ("InputBirthday.cpp(55)") u8[file.length()];
        file.read(file.length(), gfx);
        gfx_table = new ("InputBirthday.cpp(57)") XbbTable(gfx);
    }
    font = new ("InputBirthday.cpp(61)") Font;
    bg = new ("InputBirthday.cpp(64)") InputBirthdayBg(this);
    date = new ("InputBirthday.cpp(67)") InputBirthdayDate(this);
    seasons = InputBirthdaySeason::array_create(this);
    days = InputBirthdayDay::array_create(this);
    ok = new ("InputBirthday.cpp(76)") InputBirthdayOk(this);
    cursor_create();
    sub_name_birth = new (g_object_manager.pool[POOL_SUB_NAME_BIRTH]) SubNameBirth(
        GameState::instance()->stat_get(STAT_PLAYER_IS_GIRL) == 0 ? SUB_NAME_BIRTH_HERO
                                                                  : SUB_NAME_BIRTH_HEROINE,
        0);
}

InputBirthday::~InputBirthday()
{
    Cell::release(cursor, 1);
    delete ok;
    delete[] days;
    delete[] seasons;
    delete date;
    delete bg;
    delete[] gfx;
    delete gfx_table;
    delete font;
    delete sub_name_birth;
}

/* Update the buttons. */
bool InputBirthday::update()
{
    int i;
    int j;

    for (i = 0; i < SEASON_COUNT; i++) {
        seasons[i].update();
    }
    for (j = 0; j < SEASON_DAY_COUNT; j++) {
        days[j].update();
    }
    ok->update();
    return true;
}

/* Draw the background, the date and the buttons. */
void InputBirthday::render()
{
    int i;
    int j;

    bg->render();
    date->render();
    for (i = 0; i < SEASON_COUNT; i++) {
        seasons[i].render();
    }
    for (j = 0; j < SEASON_DAY_COUNT; j++) {
        days[j].render();
    }
}

/* Hand the cursor to `button`, taking it from the button that held it. */
Cell *InputBirthday::cursor_take(InputBirthdayButton *button)
{
    if (cursor_button != 0)
        cursor_button->clear_cursor();
    cursor_button = button;
    return cursor;
}

/* The cursor cell, at the center of the screen until a button takes it. */
void InputBirthday::cursor_create()
{
    static CellFiles s_cursor = {"birthday_cursor.NCBR", "birthday_cursor.NCLR",
                                 "birthday_cursor.NCER", "birthday_cursor.NANR"};
    const char *anims_name;
    NNSG2dBinaryFileHeader *tiles;
    NNSG2dBinaryFileHeader *palette;
    NNSG2dBinaryFileHeader *cells;
    NNSG2dBinaryFileHeader *anims;

    anims_name = s_cursor.anims;
    tiles = static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(s_cursor.tiles));
    palette = static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(s_cursor.palette));
    cells = static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(s_cursor.cells));
    anims = static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(anims_name));
    cursor = cell_create_data_animated(tiles, palette, cells, anims, s_cursor.tiles,
                                       s_cursor.palette, s_cursor.cells, anims_name, 128, 96);
    cursor->sequence_set(0);
    cursor->set_depth(3);
    cursor_button = 0;
}

/* The OK button's confirm: done when the date is complete. */
void InputBirthday::confirm()
{
    if (!date->is_chosen()) {
        sound_play(SEQ_WARNING, SOUND_VOICE_SE);
        return;
    }
    sound_play(SEQ_DECIDE, SOUND_VOICE_SE);
    done = 1;
    set_enabled(0);
}

/* The chosen season. */
int InputBirthday::season_get()
{
    return date->season_get();
}

/* The chosen day. */
int InputBirthday::day_get()
{
    return date->day_get();
}

/* Enable or disable the buttons. */
void InputBirthday::set_enabled(int value)
{
    int i;
    int j;

    for (i = 0; i < SEASON_COUNT; i++) {
        seasons[i].set_enabled(value);
    }
    for (j = 0; j < SEASON_DAY_COUNT; j++) {
        days[j].set_enabled(value);
    }
    ok->set_enabled(value);
}

/* Take the input again. */
void InputBirthday::restart()
{
    done = 0;
    set_enabled(1);
}

/* The date. */
InputBirthdayDate *InputBirthday::date_get()
{
    return date;
}

/* The .bin's table. */
XbbTable *InputBirthday::gfx_table_get()
{
    return gfx_table;
}

/* The digits' font. */
Font *InputBirthday::font_get()
{
    return font;
}

/* Whether the date is confirmed. */
bool InputBirthday::is_done()
{
    return done;
}
