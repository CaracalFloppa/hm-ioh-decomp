/* ShisanFish.hpp: the fish page of the assets book. */
#ifndef IOH_SHISANFISH_HPP
#define IOH_SHISANFISH_HPP

#include "common/types.h"

#include "ui/assets_book/ShisanBasePart.hpp"

struct ShisanFishBackground;
struct ShisanFishList;
struct SubFishing;
struct XbbArcManager;

/* The fish book page of the assets book. */
struct ShisanFish : ShisanBasePart {
    ShisanFish(ShisanMain *screen, s32 page_arg);
    virtual ~ShisanFish();
    virtual bool update();
    virtual void draw();
    XbbArcManager *item_bank_get();
    SubFishing *panel_get();

    XbbArcManager *item_bank; /* rom/pics/item/item.bin */
    ShisanFishBackground *background;
    ShisanFishList *list;
    SubFishing *panel; /* the fishing panel */
};

IOH_CHECK_OFFSET(ShisanFish, item_bank, 0x1C);
IOH_CHECK_OFFSET(ShisanFish, background, 0x20);
IOH_CHECK_OFFSET(ShisanFish, list, 0x24);
IOH_CHECK_OFFSET(ShisanFish, panel, 0x28);
IOH_CHECK_SIZE(ShisanFish, 0x2C);

#endif
