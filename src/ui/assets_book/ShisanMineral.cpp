/* ShisanMineral.cpp: the minerals page of the assets book: the item picture bank and the 22 item
 * icons, the background, the mineral list and the mine panel.
 *
 * The class is in ui/assets_book/ShisanMineral.hpp.
 */
#include "ui/assets_book/ShisanMineral.hpp"

#include <nnsys/g2d/fmt/g2d_Common_data.h>

#include "common/heap.h"
#include "common/item_ids.hpp"
#include "common/language.hpp"
#include "common/object_manager.hpp"
#include "common/types.h"

#include "game/items/item_helpers.hpp"

#include "system/filesystem/XbbArcManager.hpp"
#include "system/sprite/sprite.hpp"
#include "system/sprite/sprite_types.hpp"

#include "ui/assets_book/shisan_mineral_background.hpp"
#include "ui/assets_book/shisan_mineral_list.hpp"
#include "ui/assets_book/ShisanBasePart.hpp"
#include "ui/assets_book/SubMine.hpp"

// --------------------
// DATA
// --------------------

/* The page's graphics file (a .bin of sprite files), by language (only the first is loaded). */
static const char *const s_gfx_paths[LANGUAGE_COUNT] = {
    /* LANGUAGE_ENGLISH */ "rom/console/ShisanMineral_Eng.bin",
    /* LANGUAGE_FRENCH */ "rom/console/ShisanMineral_Fre.bin",
    /* LANGUAGE_GERMAN */ "rom/console/ShisanMineral_Ger.bin",
    /* LANGUAGE_ITALIAN */ "rom/console/ShisanMineral_Ita.bin",
    /* LANGUAGE_SPANISH */ "rom/console/ShisanMineral_Spa.bin",
};

// --------------------
// FUNCTIONS
// --------------------

/* The item picture bank and icons, the return button, the background, the list and the mine
 * panel. */
ShisanMineral::ShisanMineral(ShisanMain *screen, s32 page_arg)
    : ShisanBasePart(screen, page_arg, s_gfx_paths[LANGUAGE_ENGLISH])
{
    item_bank = new ("ShisanMineral.cpp(44)") XbbArcManager("rom/pics/item/item.bin");
    create_item_sprites();
    return_button_create(5);
    background = new ("ShisanMineral.cpp(51)") ShisanMineralBackground(this);
    list = new ("ShisanMineral.cpp(54)") ShisanMineralList(this);
    panel = new (g_object_manager.pool[POOL_SUB_MINE]) SubMine;
}

ShisanMineral::~ShisanMineral()
{
    int i;

    delete panel;
    delete list;
    delete background;
    for (i = 0; i < ARRAY_COUNT(item_sprites); i++)
        CellSprite::destroy(item_sprites[i]);
    delete item_bank;
}

/* The touch rows and the return button, then the list. */
bool ShisanMineral::update()
{
    ShisanBasePart::update();
    list->update();
    return true;
}

/* The list's rows, then the background. */
void ShisanMineral::draw()
{
    list->draw();
    background->draw();
}

/* One icon per mineral item ITEM_JUNK_ORE .. ITEM_AMETHYST from the item bank (outdoors the
 * Alexandrite shows ITEM_ALEXANDRITE_2's picture; ITEM_ALEXANDRITE_2 has none), then the
 * Lithograph's. */
void ShisanMineral::create_item_sprites()
{
    for (unsigned int item = ITEM_JUNK_ORE; item < ITEM_THE_SPRING_SUN; item = (u16)(item + 1)) {
        if (item == ITEM_ALEXANDRITE_2) {
            item_sprites[item - ITEM_JUNK_ORE] = 0;
        } else {
            int id = item;
            if (item == ITEM_ALEXANDRITE && !game_state_map_is_indoor())
                id = item + 1;
            NNSG2dBinaryFileHeader *tiles =
                static_cast<NNSG2dBinaryFileHeader *>(item_bank->segment(id * ITEM_ICON_SEGMENTS));
            NNSG2dBinaryFileHeader *palette = static_cast<NNSG2dBinaryFileHeader *>(
                item_bank->segment(id * ITEM_ICON_SEGMENTS + 1));
            CellSprite *sprite = item_icon_sprite_create(id, tiles, palette, 0, 0, 0, 0);
            item_sprites[item - ITEM_JUNK_ORE] = sprite;
            sprite->set_depth(2);
        }
    }
    NNSG2dBinaryFileHeader *tiles = static_cast<NNSG2dBinaryFileHeader *>(
        item_bank->segment(ITEM_LITHOGRAPH * ITEM_ICON_SEGMENTS));
    NNSG2dBinaryFileHeader *palette = static_cast<NNSG2dBinaryFileHeader *>(
        item_bank->segment(ITEM_LITHOGRAPH * ITEM_ICON_SEGMENTS + 1));
    item_sprites[SHISAN_MINERAL_LITHOGRAPH_ICON] =
        item_icon_sprite_create(ITEM_LITHOGRAPH, tiles, palette, 0, 0, 0, 0);
    item_sprites[SHISAN_MINERAL_LITHOGRAPH_ICON]->set_depth(2);
}

/* The icon of `item` (ShisanMineralLabel::set_mineral). */
CellSprite *ShisanMineral::item_sprite(int item)
{
    switch (item) {
    case ITEM_LITHOGRAPH:
        return item_sprites[SHISAN_MINERAL_LITHOGRAPH_ICON];
    default:
        return item_sprites[item - ITEM_JUNK_ORE];
    }
}
