/* TitleLabel.hpp: TitleLabel (TitleLabel.cpp), the title's menu labels. */
#ifndef IOH_TITLELABEL_HPP
#define IOH_TITLELABEL_HPP

#include "common/types.h"

#include "ui/menu_widget.hpp"

struct Cell;
struct TitleBack;

#define TITLE_LABEL_ALPHA 25 /* the labels' cells, a little see-through (of CELL_ALPHA_OPAQUE) */

/* One of the title's three menu labels: New Game, Continue, Wi-Fi; a touch widget. TitleBack keeps
 * the three in an array (TitleLabel::array_create). */
struct TitleLabel : MenuWidget {
    TitleLabel();
    virtual ~TitleLabel();
    virtual void press();        /* pressed, with SEQ_TOUCH */
    virtual void outside();      /* the touch moved off it: no longer pressed */
    virtual void not_touching(); /* released while pressed: chosen */
    bool submit(int input_enabled);
    void init(TitleBack *back, u8 choice, bool has_save);
    void pressed_clear();

    static TitleLabel *array_create(TitleBack *back);

    bool has_save; /* without a save Continue is hidden */
    bool pressed;
    u8 choice; /* a TitleChoice */
    TitleBack *back;
    Cell *cells[2]; /* TitleBack's label cells: normal, pressed */
    Cell *icon;     /* Wi-Fi only: communication_icon */
};
IOH_CHECK_OFFSET(TitleLabel, has_save, 0x0E);
IOH_CHECK_OFFSET(TitleLabel, pressed, 0x0F);
IOH_CHECK_OFFSET(TitleLabel, choice, 0x10);
IOH_CHECK_OFFSET(TitleLabel, back, 0x14);
IOH_CHECK_OFFSET(TitleLabel, cells, 0x18);
IOH_CHECK_OFFSET(TitleLabel, icon, 0x20);
IOH_CHECK_SIZE(TitleLabel, 0x24);

#endif
