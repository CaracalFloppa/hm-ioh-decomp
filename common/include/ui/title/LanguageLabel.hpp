/* LanguageLabel.hpp: LanguageLabel (LanguageLabel.cpp), one language label of the title's
 * language-select page. */
#ifndef IOH_LANGUAGE_LABEL_HPP
#define IOH_LANGUAGE_LABEL_HPP

#include "common/types.h"

#include "ui/menu_widget.hpp"

struct Cell;
struct LanguageBack;

#define LANGUAGE_LABEL_ALPHA 25 /* the labels' cells, a little see-through (of CELL_ALPHA_OPAQUE) */

/* One language label of the language-select page, a MenuWidget that keeps MenuWidget's update and
 * render. Releasing it inside tells LanguageMain to open that language's confirmation window.
 * LanguageBack builds one per language with array_create and queues them each frame with submit. */
struct LanguageLabel : MenuWidget {
    LanguageLabel(); /* the array's new[] */
    virtual ~LanguageLabel();
    virtual void press(); /* pressed, with its sound */
    virtual void outside();
    virtual void not_touching();    /* released inside: choose */
    bool submit(int input_enabled); /* run the touch (if `input_enabled`), queue the cell */
    void init(LanguageBack *back, int language);

    static LanguageLabel *array_create(LanguageBack *back);

    bool pressed; /* 1 while the stylus holds it */
    u8 language;  /* a Language */
    LanguageBack *back;
    Cell *cells[2]; /* LanguageBack's: normal, pressed */
};

IOH_CHECK_SIZE(LanguageLabel, 0x1C);
IOH_CHECK_OFFSET(LanguageLabel, pressed, 0x0E);
IOH_CHECK_OFFSET(LanguageLabel, language, 0x0F);
IOH_CHECK_OFFSET(LanguageLabel, back, 0x10);
IOH_CHECK_OFFSET(LanguageLabel, cells, 0x14);

#endif
