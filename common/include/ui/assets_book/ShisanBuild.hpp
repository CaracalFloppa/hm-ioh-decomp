/* ShisanBuild.hpp: the building page of the assets book. The cards are in
 * ui/assets_book/ShisanBuildCard.hpp, the background in ui/assets_book/shisan_build_background.hpp.
 *
 * The page ShisanBuild.cpp (a ShisanBasePart) owns seven building cards, ShisanBuildCard
 * (ShisanBuildCard.cpp, ui/assets_book/ShisanBuildCard.hpp), one per building kind; a press on a
 * card moves the zouchiku cursor onto it (ShisanBuild::cursor_move) and opens that kind's page on
 * the extension panel (SubExtension). */
#ifndef IOH_SHISANBUILD_HPP
#define IOH_SHISANBUILD_HPP

#include "common/types.h"

#include "ui/assets_book/ShisanBasePart.hpp"

struct Cell;
struct ShisanBuildCard;
struct ShisanBuildBackground;
struct SubExtension;

/* The building page of the assets book. */
struct ShisanBuild : ShisanBasePart {
    ShisanBuild(ShisanMain *screen, s32 page_arg);
    virtual ~ShisanBuild();
    virtual bool update();                   /* the touch rows, the cards */
    virtual void draw();                     /* the cards, the background */
    void cursor_move(ShisanBuildCard *card); /* the cursor onto `card` */
    static int level_average();              /* the cards' average, in percent */

    ShisanBuildBackground *background;
    ShisanBuildCard *cards;       /* 7 (ShisanBuildCard::array_create) */
    ShisanBuildCard *cursor_card; /* the card the cursor is on (cursor_move) */
    SubExtension *panel;          /* the extension panel */
    Cell *cursor;                 /* zouchiku_cursor */
};

IOH_CHECK_OFFSET(ShisanBuild, background, 0x1C);
IOH_CHECK_OFFSET(ShisanBuild, cards, 0x20);
IOH_CHECK_OFFSET(ShisanBuild, cursor_card, 0x24);
IOH_CHECK_OFFSET(ShisanBuild, panel, 0x28);
IOH_CHECK_OFFSET(ShisanBuild, cursor, 0x2C);
IOH_CHECK_SIZE(ShisanBuild, 0x30);

#endif
