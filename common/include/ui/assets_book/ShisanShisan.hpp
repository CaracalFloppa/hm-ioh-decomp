/* ShisanShisan.hpp: the asset list, the first page of the assets book. The icons are in
 * ui/assets_book/ShisanShisanIcon.hpp. */
#ifndef IOH_SHISANSHISAN_HPP
#define IOH_SHISANSHISAN_HPP

#include "common/types.h"

#include "ui/assets_book/ShisanBasePart.hpp"

/* The first page's icons, by their picture (ShisanShisanIcon's shisan_icon_<name> files) and the
 * page each opens (ShisanShisan::page_open); the six stock icons (the feeds and the materials) open
 * no page. */
enum ShisanIcon {
    SHISAN_ICON_BALANCE_SHEET, /* shisan_icon_money: opens SHISAN_PAGE_BALANCE_SHEET */
    SHISAN_ICON_COWS,
    SHISAN_ICON_SHEEP,
    SHISAN_ICON_CHICKENS,
    SHISAN_ICON_DOG,
    SHISAN_ICON_HORSE,
    SHISAN_ICON_SHIPPED, /* shisan_icon_syukkabako: opens SHISAN_PAGE_SHIPPED */
    SHISAN_ICON_COOK,
    SHISAN_ICON_FISH,
    SHISAN_ICON_MINERAL,
    SHISAN_ICON_INHABITANT,
    SHISAN_ICON_FODDER,
    SHISAN_ICON_BIRD_FEED,
    SHISAN_ICON_PET_FOOD,
    SHISAN_ICON_BUILD, /* shisan_icon_zouchiku: the extensions */
    SHISAN_ICON_LUMBER,
    SHISAN_ICON_MATERIAL_STONE,
    SHISAN_ICON_GOLD_LUMBER,
    SHISAN_ICON_COUNT,
};

struct ShisanShisanBackground;
struct ShisanShisanIcon;
struct SubShisanMain;

/* The asset list of the assets book. */
struct ShisanShisan : ShisanBasePart {
    ShisanShisan(ShisanMain *screen, s32 page_arg);
    virtual ~ShisanShisan();
    virtual void draw();
    virtual void back();                 /* leave the assets book */
    void page_open(int index);           /* an icon was released */
    bool icon_has_no_page(int index);    /* icon `index` has no page */
    bool icon_page_available(int index); /* icon `index`'s page can be opened */
    bool icon_shown(int index);          /* icon `index` is shown */

    ShisanShisanBackground *background;
    ShisanShisanIcon *icons; /* SHISAN_ICON_COUNT */
    SubShisanMain *panel;    /* the assets panel */
};

IOH_CHECK_OFFSET(ShisanShisan, background, 0x1C);
IOH_CHECK_OFFSET(ShisanShisan, icons, 0x20);
IOH_CHECK_OFFSET(ShisanShisan, panel, 0x24);
IOH_CHECK_SIZE(ShisanShisan, 0x28);

#endif
