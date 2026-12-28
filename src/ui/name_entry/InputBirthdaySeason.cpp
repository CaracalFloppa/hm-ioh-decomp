/* InputBirthdaySeason.cpp: the birthday entry screen's four season buttons, each the season's
 * picture, which hand their season to the screen when pressed.
 *
 * The class is in ui/name_entry/InputBirthdaySeason.hpp. */
#include "ui/name_entry/InputBirthdaySeason.hpp"

#include <nnsys/g2d/fmt/g2d_Common_data.h>

#include "common/heap.h"

#include "game/calendar/game_clock.hpp"

#include "system/filesystem/xbb_file.hpp"
#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/sprite.hpp"

#include "ui/name_entry/input_birthday_date.hpp"
#include "ui/name_entry/InputBirthday.hpp"

// --------------------
// FUNCTIONS
// --------------------

InputBirthdaySeason::InputBirthdaySeason()
{
}

/* Destructor; deletes the picture. */
InputBirthdaySeason::~InputBirthdaySeason()
{
    CellSprite::destroy(sprite);
}

/* The four season buttons of `screen`. */
InputBirthdaySeason *InputBirthdaySeason::array_create(InputBirthday *screen)
{
    signed char i;
    InputBirthdaySeason *seasons =
        new ("InputBirthdaySeason.cpp(73)") InputBirthdaySeason[SEASON_COUNT];
    for (i = 0; i < SEASON_COUNT; i++) {
        seasons[i].init(screen, i);
    }
    return seasons;
}

/* A season's picture: its tiles and palette file names. */
struct InputBirthdaySeasonFiles {
    const char *tiles;
    const char *palette;
};

/* The button's screen, season, picture at its place and touch rectangle. */
void InputBirthdaySeason::init(InputBirthday *screen, int index)
{
    static InputBirthdaySeasonFiles s_files[SEASON_COUNT] = {
        /* SEASON_SPRING */ {"birthday_spring.NCBR", "birthday_spring.NCLR"},
        /* SEASON_SUMMER */ {"birthday_summer.NCBR", "birthday_summer.NCLR"},
        /* SEASON_FALL */ {"birthday_autumun.NCBR", "birthday_autumun.NCLR"},
        /* SEASON_WINTER */ {"birthday_winter.NCBR", "birthday_winter.NCLR"},
    };
    XbbTable *gfx_table;
    NNSG2dBinaryFileHeader *tiles;
    NNSG2dBinaryFileHeader *palette;
    int i;

    screen_set(screen);
    this->index = index;
    gfx_table = screen_get()->gfx_table_get();
    i = this->index;
    tiles = static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(s_files[i].tiles));
    palette = static_cast<NNSG2dBinaryFileHeader *>(
        gfx_table->data_by_name(s_files[this->index].palette));
    sprite = sprite_create_screen_named(tiles, palette, (u8)(x() + 16), (u8)(y() + 8),
                                        s_files[i].tiles, s_files[i].palette, 0, 0);
    sprite->set_depth(2);
    rect_set(x(), y(), 32, 16);
}

/* Draw the picture. */
void InputBirthdaySeason::render()
{
    BillboardDrawList::instance()->submit(sprite);
}

/* Set the screen's season. */
void InputBirthdaySeason::apply()
{
    screen_get()->date_get()->season_set(index);
}

/* The cursor's shape (its sequence). */
u16 InputBirthdaySeason::cursor_sequence()
{
    return BIRTHDAY_CURSOR_SEASON;
}

/* The cursor's x. */
int InputBirthdaySeason::cursor_x()
{
    return x() + 16;
}

/* The cursor's y. */
int InputBirthdaySeason::cursor_y()
{
    return y() + 8;
}

/* The button's x. */
u8 InputBirthdaySeason::x()
{
    return index * BIRTHDAY_SEASON_SPACING + BIRTHDAY_SEASON_FIRST_X;
}

/* The button's y. */
u8 InputBirthdaySeason::y()
{
    return BIRTHDAY_SEASON_Y;
}
