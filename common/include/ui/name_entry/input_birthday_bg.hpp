/* input_birthday_bg.hpp: the birthday entry screen's background. */
#ifndef IOH_INPUT_BIRTHDAY_BG_HPP
#define IOH_INPUT_BIRTHDAY_BG_HPP

#include "common/types.h"

#include "system/sprite/sprite_types.hpp"

struct InputBirthday;

/* InputBirthdayBg::sprites, by their files. */
enum InputBirthdaySprite {
    BIRTHDAY_SPRITE_BG,    /* birthday_bg: the scrolling background */
    BIRTHDAY_SPRITE_BOARD, /* birthday00 */
    BIRTHDAY_SPRITE_TITLE, /* birthday02 */
    BIRTHDAY_SPRITE_COUNT
};

/* The screen's background: the birthday_bg, birthday00 and birthday02 pictures from the screen's
 * .bin. The screen builds it (InputBirthday.cpp's constructor) and draws it from its render. */
struct InputBirthdayBg {
    InputBirthdayBg(InputBirthday *screen);
    virtual ~InputBirthdayBg();

    void render();

    InputBirthday *screen;
    CellSprite *sprites[BIRTHDAY_SPRITE_COUNT];
};
IOH_CHECK_OFFSET(InputBirthdayBg, screen, 0x04);
IOH_CHECK_OFFSET(InputBirthdayBg, sprites, 0x08);
IOH_CHECK_SIZE(InputBirthdayBg, 0x14);

#endif
