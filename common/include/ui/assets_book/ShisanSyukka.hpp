/* ShisanSyukka.hpp: the shipping page of the assets book. */
#ifndef IOH_SHISANSYUKKA_HPP
#define IOH_SHISANSYUKKA_HPP

#include "common/types.h"

#include "ui/assets_book/ShisanBasePart.hpp"

struct ShisanSyukkaBackground;
struct ShisanSyukkaMenu;

/* The shipping page of the assets book. */
struct ShisanSyukka : ShisanBasePart {
    ShisanSyukka(ShisanMain *screen, s32 page_arg);
    virtual ~ShisanSyukka();
    virtual bool update();
    virtual void draw();

    ShisanSyukkaBackground *background;
    ShisanSyukkaMenu *menu;
};

IOH_CHECK_OFFSET(ShisanSyukka, background, 0x1C);
IOH_CHECK_OFFSET(ShisanSyukka, menu, 0x20);
IOH_CHECK_SIZE(ShisanSyukka, 0x24);

#endif
