/* ShisanAnimal.hpp: the animals page of the assets book. The background is in
 * ui/assets_book/shisan_animal_background.hpp, the tab menu in ui/assets_book/ShisanAnimalMenu.hpp,
 * the list in ui/assets_book/ShisanAnimalList.hpp, its rows in
 * ui/assets_book/ShisanAnimalLabel.hpp. */
#ifndef IOH_SHISANANIMAL_HPP
#define IOH_SHISANANIMAL_HPP

#include "common/types.h"

#include "ui/assets_book/ShisanBasePart.hpp"

struct CellSprite;
struct ShisanAnimalBackground;
struct ShisanAnimalMenu;
struct SubAnimal;
struct XbbArcManager;

/* ShisanAnimal::icons: the fodder, bird feed, milk and wool pictures, then the sprites
 * create_icon_sprites makes, named by their .NCBR files (animal_icon_<x>, animal_mentalicon_<x>,
 * animal_seed_<x>, animal_stress*, animal_02). */
enum ShisanAnimalIcon {
    SHISAN_ANIMAL_ICON_CHICK = 4, /* after the item pictures (SHISAN_ANIMAL_ITEM_ICONS) */
    SHISAN_ANIMAL_ICON_CHICKEN,
    SHISAN_ANIMAL_ICON_CALF,
    SHISAN_ANIMAL_ICON_COW,
    SHISAN_ANIMAL_ICON_LAMB,
    SHISAN_ANIMAL_ICON_SHEEP,
    SHISAN_ANIMAL_ICON_SHEEP_NAKED, /* a sheared sheep */
    SHISAN_ANIMAL_ICON_DOG,
    SHISAN_ANIMAL_ICON_HORSE,
    SHISAN_ANIMAL_ICON_STRESS,
    SHISAN_ANIMAL_ICON_STRESS_BAR,
    SHISAN_ANIMAL_ICON_HEALTH,
    SHISAN_ANIMAL_ICON_ANGER,
    SHISAN_ANIMAL_ICON_SICK,
    /* The game's files call these two animal_seed_*; a seed is also a crop's (boy_use_seed). */
    SHISAN_ANIMAL_ICON_PREGNANT_COW,
    SHISAN_ANIMAL_ICON_PREGNANT_SHEEP,
    SHISAN_ANIMAL_ICON_PRODUCT_BACKGROUND,
    SHISAN_ANIMAL_ICON_COUNT
};

/* The animals page, a ShisanBasePart. SHISAN_PAGE_ANIMAL, and the page of the animal
 * screens (SHISAN_MODE_CHICKENS to SHISAN_MODE_SHEEP). */
struct ShisanAnimal : ShisanBasePart {
    ShisanAnimal(ShisanMain *screen, s32 page_arg);
    virtual ~ShisanAnimal();
    virtual bool update();
    virtual void draw();
    virtual void back();
    void release_selection();          /* ShisanMain::release_page */
    void select_row(int animal_index); /* the chosen animal, a GameState::animals index */
    void create_icon_sprites();
    SubAnimal *panel_get();
    XbbArcManager *item_bank_get(); /* the list rows' item pictures */

    u8 screen_mode;           /* a ShisanMode */
    SubAnimal *panel;         /* the animal panel on the upper screen */
    XbbArcManager *item_bank; /* rom/pics/item/item.bin */
    ShisanAnimalBackground
        *background;        /* the console background, the page's and the bottom picture */
    ShisanAnimalMenu *menu; /* the category tabs and the list */
    CellSprite *icons[SHISAN_ANIMAL_ICON_COUNT]; /* create_icon_sprites: ShisanAnimalIcon */
    CellSprite *border_sprite;                   /* shop_animal.NCBR (outside the assets book) */
};

IOH_CHECK_OFFSET(ShisanAnimal, screen_mode, 0x1C);
IOH_CHECK_OFFSET(ShisanAnimal, panel, 0x20);
IOH_CHECK_OFFSET(ShisanAnimal, item_bank, 0x24);
IOH_CHECK_OFFSET(ShisanAnimal, background, 0x28);
IOH_CHECK_OFFSET(ShisanAnimal, menu, 0x2C);
IOH_CHECK_OFFSET(ShisanAnimal, icons, 0x30);
IOH_CHECK_OFFSET(ShisanAnimal, border_sprite, 0x84);
IOH_CHECK_SIZE(ShisanAnimal, 0x88);

#endif
