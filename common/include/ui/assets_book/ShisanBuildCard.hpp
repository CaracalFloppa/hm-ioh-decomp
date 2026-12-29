/* ShisanBuildCard.hpp: a building card of the building page. The page is in
 * ui/assets_book/ShisanBuild.hpp. */
#ifndef IOH_SHISANBUILDCARD_HPP
#define IOH_SHISANBUILDCARD_HPP

#include "common/types.h"

#include "game/development/SubExtension.hpp"
#include "ui/menu_widget.hpp"

struct Cell;
struct CellSprite;
struct ShisanBuild;
struct SubExtension;

/* The building page's cards, by building (ShisanBuildCard::kind; extension_page gives its
 * ExtensionPage). */
enum ShisanBuildKind {
    SHISAN_BUILD_HOUSE,
    SHISAN_BUILD_STABLE,
    SHISAN_BUILD_COOP,
    SHISAN_BUILD_BARN,
    SHISAN_BUILD_SUPPLY_SHED,
    SHISAN_BUILD_MAKER_SHED,
    SHISAN_BUILD_GREENHOUSE,
    SHISAN_BUILD_COUNT
};

/* The card icon's animations: one per ShisanBuildKind, then the one for a building not built
 * yet. */
#define SHISAN_BUILD_ICON_NOT_BUILT SHISAN_BUILD_COUNT
/* The card behind the label: see-through (of CELL_ALPHA_OPAQUE). */
#define SHISAN_BUILD_CARD_ALPHA 12

/* The cards' grid (card_x, card_y): four to a row, a column and a row step apart. */
#define SHISAN_BUILD_COLUMNS 4
#define SHISAN_BUILD_LEFT 8
#define SHISAN_BUILD_TOP 46
#define SHISAN_BUILD_COLUMN_WIDTH 56
#define SHISAN_BUILD_ROW_HEIGHT 72

/* A building card: a touch widget (MenuWidget). The page keeps seven, one per building kind;
 * state_update fills in how complete it is and whether it shows. */
struct ShisanBuildCard : MenuWidget {
    ShisanBuildCard(); /* array_create's new[] */
    virtual ~ShisanBuildCard();
    virtual bool update(); /* the icon and the cursor */
    virtual void render(); /* the card */
    virtual void press();  /* the page's cursor onto the card */

    static ShisanBuildCard *array_create(ShisanBuild *owner); /* the page's seven cards */
    void init(ShisanBuild *owner, int kind);

    void state_update();
    static unsigned char building_level(unsigned int kind); /* in percent */
    void cursor_show(Cell *cursor_cell, SubExtension *panel);
    void cursor_clear();
    static u8 card_x(int kind);
    static u8 card_y(int kind);
    static ExtensionPage extension_page(int kind); /* the extension panel's page */

    bool built;         /* the card shows its figure */
    u8 kind;            /* ShisanBuildKind */
    u8 completion;      /* in percent */
    ShisanBuild *owner; /* the building page */
    Cell *icon;         /* zouchiku icon */
    Cell *cursor;       /* the page's cursor while selected
                                    * (cursor_show) */
    CellSprite *plate;  /* the black card behind the figure */
};

IOH_CHECK_OFFSET(ShisanBuildCard, built, 0x0E);
IOH_CHECK_OFFSET(ShisanBuildCard, kind, 0x0F);
IOH_CHECK_OFFSET(ShisanBuildCard, completion, 0x10);
IOH_CHECK_OFFSET(ShisanBuildCard, owner, 0x14);
IOH_CHECK_OFFSET(ShisanBuildCard, icon, 0x18);
IOH_CHECK_OFFSET(ShisanBuildCard, cursor, 0x1C);
IOH_CHECK_OFFSET(ShisanBuildCard, plate, 0x20);
IOH_CHECK_SIZE(ShisanBuildCard, 0x24);

#endif
