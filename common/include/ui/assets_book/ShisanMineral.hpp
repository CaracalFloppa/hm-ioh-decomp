/* ShisanMineral.hpp: the minerals page of the assets book. The background is in
 * ui/assets_book/shisan_mineral_background.hpp.
 *
 * The page ShisanMineral.cpp owns a mineral list (ShisanMineralList, shisan_mineral_list.cpp, a
 * ShisanListBase over rom/shisan/mineral.bin), whose rows are ShisanMineralLabel
 * (ShisanMineralLabel.cpp, ui/assets_book/ShisanMineralLabel.hpp). */
#ifndef IOH_SHISANMINERAL_HPP
#define IOH_SHISANMINERAL_HPP

#include "common/item_ids.hpp"
#include "common/types.h"

#include "ui/assets_book/ShisanBasePart.hpp"

struct CellSprite;
struct ShisanMineralBackground;
struct ShisanMineralList;
struct SubMine;
struct XbbArcManager;

/* ShisanMineral::item_sprites: the minerals' icons by item (ITEM_JUNK_ORE .. ITEM_AMETHYST), then
 * the Lithograph's. */
#define SHISAN_MINERAL_LITHOGRAPH_ICON (ITEM_THE_SPRING_SUN - ITEM_JUNK_ORE)
#define SHISAN_MINERAL_ICONS (SHISAN_MINERAL_LITHOGRAPH_ICON + 1)

/* The minerals page, a ShisanBasePart. SHISAN_PAGE_MINERAL. */
struct ShisanMineral : ShisanBasePart {
    ShisanMineral(ShisanMain *screen, s32 page_arg);
    virtual ~ShisanMineral();
    virtual bool update();
    virtual void draw();
    void create_item_sprites(); /* the item icons */
    CellSprite *item_sprite(int item);

    XbbArcManager *item_bank;            /* rom/pics/item/item.bin */
    ShisanMineralBackground *background; /* the background and the title picture */
    ShisanMineralList *list;
    SubMine *panel; /* the mine panel */
    CellSprite *item_sprites[SHISAN_MINERAL_ICONS];
};

IOH_CHECK_OFFSET(ShisanMineral, item_bank, 0x1C);
IOH_CHECK_OFFSET(ShisanMineral, background, 0x20);
IOH_CHECK_OFFSET(ShisanMineral, list, 0x24);
IOH_CHECK_OFFSET(ShisanMineral, panel, 0x28);
IOH_CHECK_OFFSET(ShisanMineral, item_sprites, 0x2C);
IOH_CHECK_SIZE(ShisanMineral, 0x84);

#endif
