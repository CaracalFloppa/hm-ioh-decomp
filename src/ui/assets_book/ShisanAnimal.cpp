/* ShisanAnimal.cpp: the animals page of the assets book and of the animal screens: the item picture
 * bank and the 21 animal icons, the background, the tab menu with its list, the animal panel and
 * (outside the assets book) the shop border.
 *
 * The class is in ui/assets_book/ShisanAnimal.hpp. */
#include "ui/assets_book/ShisanAnimal.hpp"

#include <nnsys/g2d/fmt/g2d_Common_data.h>

#include "common/heap.h"
#include "common/item_ids.hpp"
#include "common/language.hpp"
#include "common/object_manager.hpp"
#include "common/types.h"

#include "system/filesystem/xbb_file.hpp"
#include "system/filesystem/XbbArcManager.hpp"
#include "system/input/TouchManager.hpp"
#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/cell_files.hpp"
#include "system/sprite/sprite.hpp"
#include "system/sprite/sprite_types.hpp"

#include "ui/assets_book/shisan_animal_background.hpp"
#include "ui/assets_book/ShisanAnimalList.hpp"
#include "ui/assets_book/ShisanAnimalMenu.hpp"
#include "ui/assets_book/ShisanBasePart.hpp"
#include "ui/assets_book/ShisanMain.hpp"
#include "ui/assets_book/SubAnimal.hpp"

// --------------------
// DATA
// --------------------

/* The page's graphics file (a .bin of sprite files), by language (only the first is loaded). */
static const char *const s_gfx_paths[LANGUAGE_COUNT] = {
    /* LANGUAGE_ENGLISH */ "rom/console/ShisanAnimal_Eng.bin",
    /* LANGUAGE_FRENCH */ "rom/console/ShisanAnimal_Fre.bin",
    /* LANGUAGE_GERMAN */ "rom/console/ShisanAnimal_Ger.bin",
    /* LANGUAGE_ITALIAN */ "rom/console/ShisanAnimal_Ita.bin",
    /* LANGUAGE_SPANISH */ "rom/console/ShisanAnimal_Spa.bin",
};

/* The shop border's tiles and palette. */
static TileFiles s_border = {"shop_animal.NCBR", "shop_animal.NCLR"};

// --------------------
// CONSTANTS
// --------------------

/* A named screen sprite from the page's gfx table: `tiles` and `palette` are looked up and passed
 * as the sprite's names. */
#define ANIMAL_SPRITE(gfx_table, tiles, palette)                                                   \
    sprite_create_screen_named(gfx_table->data_by_name(tiles), gfx_table->data_by_name(palette),   \
                               0, 0, tiles, palette, 0, 0)

// --------------------
// FUNCTIONS
// --------------------

/* The item picture bank and icons, the background, the animal panel, the menu, the return button
 * and, outside the assets book, the shop border. */
ShisanAnimal::ShisanAnimal(ShisanMain *screen, s32 page_arg)
    : ShisanBasePart(screen, page_arg, s_gfx_paths[LANGUAGE_ENGLISH])
{
    screen_mode = screen->mode_get();
    item_bank = new ("ShisanAnimal.cpp(54)") XbbArcManager("rom/pics/item/item.bin");
    create_icon_sprites();
    background = new ("ShisanAnimal.cpp(59)") ShisanAnimalBackground(this);
    panel = new (g_object_manager.pool[POOL_SUB_ANIMAL]) SubAnimal;
    menu = new ("ShisanAnimal.cpp(69)") ShisanAnimalMenu(this);
    return_button_create(9);
    if (screen_mode == SHISAN_MODE_BOOK) {
        border_sprite = 0;
    } else {
        XbbTable *gfx_table = gfx_table_get();
        const char *palette = s_border.palette;
        border_sprite = sprite_create_screen_named_sized(gfx_table->data_by_name(s_border.tiles),
                                                         gfx_table->data_by_name(palette), 128, 12,
                                                         256, 24, s_border.tiles, palette, 0, 0);
        border_sprite->set_depth(9);
    }
}

ShisanAnimal::~ShisanAnimal()
{
    int i;

    delete panel;
    if (border_sprite != 0)
        CellSprite::destroy(border_sprite);
    delete menu;
    delete background;
    for (i = 0; i < ARRAY_COUNT(icons); i++)
        CellSprite::destroy(icons[i]);
    delete item_bank;
}

/* The touch rows and the return button, then the menu. */
bool ShisanAnimal::update()
{
    ShisanBasePart::update();
    menu->update();
    return true;
}

/* The background, the menu and the border. */
void ShisanAnimal::draw()
{
    background->draw();
    menu->draw();
    if (border_sprite != 0)
        BillboardDrawList::instance()->submit(border_sprite);
}

/* Re-enable the touch rows and take the list's cursor off its row. */
void ShisanAnimal::release_selection()
{
    touch_get()->enabled_set(1);
    menu->list_get()->cursor_clear();
}

/* On an animal screen, hand the chosen animal (its GameState::animals index) to the screen, for the
 * script. */
void ShisanAnimal::select_row(int animal_index)
{
    if (screen_mode == SHISAN_MODE_BOOK)
        return;
    touch_get()->enabled_set(0);
    screen_get()->row_index_set(animal_index);
}

/* In the assets book, back to its first page; on an animal screen, ask for the
 * screen's close. */
void ShisanAnimal::back()
{
    if (screen_mode == SHISAN_MODE_BOOK) {
        ShisanBasePart::back();
        return;
    }
    touch_get()->enabled_set(0);
    screen_get()->request_set(SHISAN_REQUEST_CLOSE);
}

/* The animal, mood, pregnancy and stress icons from the page's gfx table, and
 * the fodder, bird feed, milk and wool pictures from the item bank. */
void ShisanAnimal::create_icon_sprites()
{
    XbbTable *gfx_table = gfx_table_get();
    icons[SHISAN_ANIMAL_ICON_CHICK] =
        ANIMAL_SPRITE(gfx_table, "animal_icon_hen_s.NCBR", "animal_icon_hen_s.NCLR");
    icons[SHISAN_ANIMAL_ICON_CHICKEN] =
        ANIMAL_SPRITE(gfx_table, "animal_icon_hen_l.NCBR", "animal_icon_hen_l.NCLR");
    icons[SHISAN_ANIMAL_ICON_CALF] =
        ANIMAL_SPRITE(gfx_table, "animal_icon_cow_s.NCBR", "animal_icon_cow.NCLR");
    icons[SHISAN_ANIMAL_ICON_COW] =
        ANIMAL_SPRITE(gfx_table, "animal_icon_cow_l.NCBR", "animal_icon_cow.NCLR");
    icons[SHISAN_ANIMAL_ICON_LAMB] =
        ANIMAL_SPRITE(gfx_table, "animal_icon_sheep_s.NCBR", "animal_icon_sheep.NCLR");
    icons[SHISAN_ANIMAL_ICON_SHEEP] =
        ANIMAL_SPRITE(gfx_table, "animal_icon_sheep_l.NCBR", "animal_icon_sheep.NCLR");
    icons[SHISAN_ANIMAL_ICON_SHEEP_NAKED] =
        ANIMAL_SPRITE(gfx_table, "animal_icon_sheep_naked.NCBR", "animal_icon_sheep.NCLR");
    icons[SHISAN_ANIMAL_ICON_DOG] =
        ANIMAL_SPRITE(gfx_table, "animal_icon_dog.NCBR", "animal_icon_dog.NCLR");
    icons[SHISAN_ANIMAL_ICON_HORSE] =
        ANIMAL_SPRITE(gfx_table, "animal_icon_horse.NCBR", "animal_icon_horse.NCLR");

    icons[SHISAN_ANIMAL_ICON_HEALTH] =
        ANIMAL_SPRITE(gfx_table, "animal_mentalicon_health.NCBR", "animal_mentalicon.NCLR");
    icons[SHISAN_ANIMAL_ICON_ANGER] =
        ANIMAL_SPRITE(gfx_table, "animal_mentalicon_anger.NCBR", "animal_mentalicon.NCLR");
    icons[SHISAN_ANIMAL_ICON_SICK] =
        ANIMAL_SPRITE(gfx_table, "animal_mentalicon_sick.NCBR", "animal_mentalicon.NCLR");
    icons[SHISAN_ANIMAL_ICON_PREGNANT_COW] =
        ANIMAL_SPRITE(gfx_table, "animal_seed_cow.NCBR", "animal_seed_cow.NCLR");
    icons[SHISAN_ANIMAL_ICON_PREGNANT_SHEEP] =
        ANIMAL_SPRITE(gfx_table, "animal_seed_sheep.NCBR", "animal_seed_sheep.NCLR");
    icons[SHISAN_ANIMAL_ICON_PRODUCT_BACKGROUND] =
        ANIMAL_SPRITE(gfx_table, "animal_02.NCBR", "animal_01.NCLR");

    icons[SHISAN_ANIMAL_ICON_STRESS] =
        ANIMAL_SPRITE(gfx_table, "animal_stress.NCBR", "animal_01.NCLR");
    icons[SHISAN_ANIMAL_ICON_STRESS_BAR] =
        ANIMAL_SPRITE(gfx_table, "animal_stress_bar.NCBR", "animal_01.NCLR");

    /* The fodder, bird feed, milk and wool pictures. Nothing draws the page's icons: each row
     * builds its own sprites. */
    static const u32 s_icon_items[SHISAN_ANIMAL_ITEM_ICONS] = {ITEM_FODDER, ITEM_BIRD_FEED_2,
                                                               ITEM_MILK, ITEM_WOOL};
    const u32 *icon_items = s_icon_items;
    for (int i = 0; i < SHISAN_ANIMAL_ITEM_ICONS; i++) {
        u32 segment = icon_items[i] * ITEM_ICON_SEGMENTS;
        NNSG2dBinaryFileHeader *tiles =
            static_cast<NNSG2dBinaryFileHeader *>(item_bank->segment(segment));
        NNSG2dBinaryFileHeader *palette =
            static_cast<NNSG2dBinaryFileHeader *>(item_bank->segment(segment + 1));
        icons[i] = item_icon_sprite_create(icon_items[i], tiles, palette, 0, 0, 0, 0);
    }
}

/* The animal panel. */
SubAnimal *ShisanAnimal::panel_get()
{
    return panel;
}

/* The item picture bank (the list rows' pictures). */
XbbArcManager *ShisanAnimal::item_bank_get()
{
    return item_bank;
}
