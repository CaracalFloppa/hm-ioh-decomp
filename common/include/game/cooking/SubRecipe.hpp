/* SubRecipe.hpp: the SubRecipe screen, the recipe panel the cooking screens drive. */
#ifndef IOH_SUB_RECIPE_HPP
#define IOH_SUB_RECIPE_HPP

#include "common/types.h"

#include "ui/sub_screen_base.hpp"
#include "ui/SubItemDetail.hpp"

/* The recipe panel: a SubScreenBase (mask 0) with the item panel (SubItemDetail) as its second
 * base. */
struct SubRecipe : SubScreenBase, SubItemDetail {
    SubRecipe();
    virtual ~SubRecipe();
    virtual bool update();                         /* the item panel's; 1 */
    virtual void render();                         /* the item panel's */
    virtual void vblank();                         /* the item panel's */
    virtual void set_item_stack(ItemStack *stack); /* CookWindow shows the dish */
    virtual void show_recipe(int recipe);          /* -1 clears the panel */

    u8 *icon_tiles;    /* the ingredient icon's tiles, rearranged (bitmap_inset_to_tiles) */
    u8 *icon_pixels;   /* the icon file's character data (NNSG2dCharacterData::pRawData) */
    u16 *icon_palette; /* its palette (NNSG2dPaletteData::pRawData) */
};

IOH_CHECK_OFFSET(SubRecipe, icon_tiles, 0x160);
IOH_CHECK_OFFSET(SubRecipe, icon_pixels, 0x164);
IOH_CHECK_OFFSET(SubRecipe, icon_palette, 0x168);
IOH_CHECK_SIZE(SubRecipe, 0x16C);

void sub_recipe_hblank_handler(void);

#endif
