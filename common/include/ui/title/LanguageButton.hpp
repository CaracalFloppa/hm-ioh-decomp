/* LanguageButton.hpp: LanguageButton (LanguageButton.cpp), the yes/no button of a
 * LanguageWindow. */
#ifndef IOH_LANGUAGE_BUTTON_HPP
#define IOH_LANGUAGE_BUTTON_HPP

#include "common/types.h"

#include "system/sprite/cell_files.hpp"

#include "ui/menu_widget.hpp"

struct Cell;
struct LanguageWindow;

/* LanguageButton::answer, the answer LanguageWindow::choose takes. */
enum LanguageAnswer { LANGUAGE_ANSWER_YES, LANGUAGE_ANSWER_NO, LANGUAGE_ANSWER_COUNT };

/* One yes/no button of a LanguageWindow, a MenuWidget that keeps MenuWidget's render.
 * `answer` is its word, `language` (the window's) the language the word is written in. The window
 * builds the pair with LanguageButton::array_create. */
struct LanguageButton : MenuWidget {
    LanguageButton(); /* the pair's new[] */
    virtual ~LanguageButton();
    virtual bool update(); /* queue the cell */
    virtual void press();
    virtual void outside();
    virtual void not_touching(); /* released inside: choose */
    void init(LanguageWindow *window, int answer);

    static LanguageButton *array_create(LanguageWindow *window);

    bool pressed;
    u8 answer;   /* a LanguageAnswer */
    u8 language; /* the language of its word */
    LanguageWindow *window;
    Cell *cell;
    u8 *cell_files[CELL_TILE_FILE_KIND_COUNT]; /* title_bottom_yes/no .NCBR, .NCER, .NANR copies */
};

IOH_CHECK_SIZE(LanguageButton, 0x28);
IOH_CHECK_OFFSET(LanguageButton, pressed, 0x0E);
IOH_CHECK_OFFSET(LanguageButton, answer, 0x0F);
IOH_CHECK_OFFSET(LanguageButton, language, 0x10);
IOH_CHECK_OFFSET(LanguageButton, window, 0x14);
IOH_CHECK_OFFSET(LanguageButton, cell, 0x18);
IOH_CHECK_OFFSET(LanguageButton, cell_files, 0x1C);

unsigned char language_button_x_get(int answer);

#endif
