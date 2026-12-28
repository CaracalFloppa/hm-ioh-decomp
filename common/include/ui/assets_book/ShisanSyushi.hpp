/* ShisanSyushi.hpp: the balance sheet of the assets book. */
#ifndef IOH_SHISANSYUSHI_HPP
#define IOH_SHISANSYUSHI_HPP

#include "common/types.h"

#include "ui/assets_book/ShisanBasePart.hpp"

struct ShisanSyushiBackground;
struct ShisanSyushiList;
struct SubBalance;

/* The balance sheet of the assets book. */
struct ShisanSyushi : ShisanBasePart {
    ShisanSyushi(ShisanMain *screen, s32 page_arg);
    virtual ~ShisanSyushi();
    virtual bool update();
    virtual void draw();

    ShisanSyushiBackground *background;
    ShisanSyushiList *list;
    SubBalance *panel; /* the balance panel */
};

IOH_CHECK_OFFSET(ShisanSyushi, background, 0x1C);
IOH_CHECK_OFFSET(ShisanSyushi, list, 0x20);
IOH_CHECK_OFFSET(ShisanSyushi, panel, 0x24);
IOH_CHECK_SIZE(ShisanSyushi, 0x28);

#endif
