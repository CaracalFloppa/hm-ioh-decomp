/* ShisanShisanIcon.hpp: the page icons of the assets book's asset list.
 *
 * The page ShisanShisan owns 18, one per ShisanIcon. Twelve open a page when released; the six
 * stock icons (fodder, bird feed, pet food and the three materials) only show a count
 * (ShisanShisan::icon_has_no_page).
 */
#ifndef IOH_SHISANSHISANICON_HPP
#define IOH_SHISANSHISANICON_HPP

#include "common/types.h"

#include "system/sprite/sprite_types.hpp"

#include "ui/assets_book/ShisanShisan.hpp"
#include "ui/assets_book/SubShisanMain.hpp"
#include "ui/menu_widget.hpp"

struct ShisanShisan;

/* Page icon: a touch widget (MenuWidget, ui/menu_widget.hpp). The page builds 18;
 * the dog's and the horse's stay hidden until the player has one (ShisanShisan::icon_shown). */
struct ShisanShisanIcon : MenuWidget {
    ShisanShisanIcon();
    virtual ~ShisanShisanIcon();
    virtual void render();
    virtual void press();
    virtual void outside();
    virtual void not_touching(); /* opens the page */

    void init(ShisanShisan *page, int index);
    void number_draw();

    static ShisanShisanIcon *array_create(ShisanShisan *page);

    bool shown;         /* ShisanShisan::icon_shown */
    bool available;     /* ShisanShisan::icon_page_available */
    bool pressed;       /* held down: the sprite sits one pixel lower */
    u8 y;               /* sprite y at rest */
    s32 index;          /* a ShisanIcon */
    ShisanShisan *page; /* the asset list */
    CellSprite *sprite; /* the icon */
};
IOH_CHECK_OFFSET(ShisanShisanIcon, shown, 0x0E);
IOH_CHECK_OFFSET(ShisanShisanIcon, available, 0x0F);
IOH_CHECK_OFFSET(ShisanShisanIcon, pressed, 0x10);
IOH_CHECK_OFFSET(ShisanShisanIcon, y, 0x11);
IOH_CHECK_OFFSET(ShisanShisanIcon, index, 0x14);
IOH_CHECK_OFFSET(ShisanShisanIcon, page, 0x18);
IOH_CHECK_OFFSET(ShisanShisanIcon, sprite, 0x1C);
IOH_CHECK_SIZE(ShisanShisanIcon, 0x20);

#endif
