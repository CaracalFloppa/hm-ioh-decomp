/* InputBirthday.hpp: the birthday entry screen, where the player picks a season and a day and
 * confirms them with the OK button. Its parts have their own headers (the OK button
 * ui/name_entry/input_birthday_ok.hpp, the date ui/name_entry/input_birthday_date.hpp, the buttons
 * ui/name_entry/InputBirthdaySeason.hpp, ui/name_entry/InputBirthdayDay.hpp,
 * ui/name_entry/input_birthday_button.hpp); the background is in
 * ui/name_entry/input_birthday_bg.hpp. */
#ifndef IOH_INPUTBIRTHDAY_HPP
#define IOH_INPUTBIRTHDAY_HPP

#include "common/types.h"

#include "system/objects/object_node.hpp"

struct Cell;
struct FieldScene;
struct Font;
struct InputBirthdayBg;
struct InputBirthdayButton;
struct InputBirthdayDate;
struct InputBirthdayDay;
struct InputBirthdayOk;
struct InputBirthdaySeason;
struct SubNameBirth;
struct XbbTable;

/* The birthday entry screen: loads rom/console/InputBirthday_US.bin, builds its parts and the
 * cursor, and is done when the OK button confirms a complete date. */
struct InputBirthday : ObjectNode {
    InputBirthday(FieldScene *owner);
    virtual ~InputBirthday();
    virtual bool update();
    virtual void render();

    Cell *cursor_take(InputBirthdayButton *button);
    void cursor_create();
    void confirm(); /* released on the OK button */
    int season_get();
    int day_get();
    void set_enabled(int value);
    void restart();
    InputBirthdayDate *date_get();
    XbbTable *gfx_table_get();
    Font *font_get();
    bool is_done();

    bool done; /* the date is confirmed */
    InputBirthdayBg *bg;
    InputBirthdayDate *date;
    InputBirthdaySeason *seasons; /* [4] */
    InputBirthdayDay *days;       /* [30] */
    InputBirthdayOk *ok;
    InputBirthdayButton *cursor_button; /* the button holding the cursor */
    SubNameBirth *sub_name_birth;       /* the upper screen's picture */
    u8 *gfx;                            /* the .bin contents */
    XbbTable *gfx_table;                /* over `gfx` */
    FieldScene *owner;                  /* the scene request's scene (as Calendar's) */
    Font *font;                         /* the date's font: digits and season name */
    Cell *cursor;
};
IOH_CHECK_OFFSET(InputBirthday, done, 0x11);
IOH_CHECK_OFFSET(InputBirthday, bg, 0x14);
IOH_CHECK_OFFSET(InputBirthday, cursor_button, 0x28);
IOH_CHECK_OFFSET(InputBirthday, owner, 0x38);
IOH_CHECK_OFFSET(InputBirthday, cursor, 0x40);
IOH_CHECK_SIZE(InputBirthday, 0x44);

#endif
