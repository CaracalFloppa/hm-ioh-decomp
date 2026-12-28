/* shisan_animal_background.hpp: the animals page's background. */
#ifndef IOH_SHISAN_ANIMAL_BACKGROUND_HPP
#define IOH_SHISAN_ANIMAL_BACKGROUND_HPP

#include "common/types.h"

struct CellSprite;
struct ShisanAnimal;

/* The animals page's background: the console background, the page background and the bottom
 * picture. Created by the page constructor (stored at ShisanAnimal::background) and drawn by the
 * page's draw. */
struct ShisanAnimalBackground {
    ShisanAnimalBackground(ShisanAnimal *page);
    virtual ~ShisanAnimalBackground();
    void draw();

    ShisanAnimal *page;
    CellSprite *console_background; /* the pattern the consoles share */
    CellSprite *sprites[2];         /* the page (animal_00) and the bottom picture (animal_03) */
};

IOH_CHECK_OFFSET(ShisanAnimalBackground, page, 0x04);
IOH_CHECK_OFFSET(ShisanAnimalBackground, console_background, 0x08);
IOH_CHECK_OFFSET(ShisanAnimalBackground, sprites, 0x0C);
IOH_CHECK_SIZE(ShisanAnimalBackground, 0x14);

#endif
