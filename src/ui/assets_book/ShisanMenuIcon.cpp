/* ShisanMenuIcon.cpp: the nine page icons along the top of the assets book (shisan), one touch
 * widget per page that requests its page from the page menu.
 *
 * The class is in ui/assets_book/ShisanMenuIcon.hpp, its base in ui/menu_widget.hpp.
 */
#include "ui/assets_book/ShisanMenuIcon.hpp"

#include <nitro/mi/memory.h>

#include "common/heap.h"
#include "common/sound_labels.hpp"

#include "system/filesystem/xbb_file.hpp"
#include "system/sound/sound.hpp"
#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/sprite.hpp"

#include "ui/assets_book/ShisanMain.hpp"
#include "ui/assets_book/ShisanMenu.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* The x of page `page`'s icon. */
u8 ShisanMenuIcon::icon_x(u8 page)
{
    return page * SHISAN_MENU_ICON_SPACING + SHISAN_MENU_ICON_FIRST_X;
}

ShisanMenuIcon::ShisanMenuIcon()
{
    int i;

    selected = 0;
    sprite = 0;
    for (i = 0; i < ARRAY_COUNT(sprite_data); i++) {
        sprite_data[i] = 0;
    }
}

ShisanMenuIcon::~ShisanMenuIcon()
{
    sprite_release();
}

/* On a press, request this icon's page if it has content and is not the
 * selected one. */
void ShisanMenuIcon::press()
{
    if (press_gate() && page_has_content) {
        if (sprite == 0) {
            menu->request_page(page);
            sound_play(SEQ_DECIDE, SOUND_VOICE_SE);
        }
    }
}

void ShisanMenuIcon::render()
{
    if (sprite != 0) {
        BillboardDrawList::instance()->submit(sprite);
    }
}

/* The nine icons. */
ShisanMenuIcon *ShisanMenuIcon::array_create(ShisanMenu *menu)
{
    u8 i;
    ShisanMenuIcon *icons = new ("ShisanMenuIcon.cpp(100)") ShisanMenuIcon[SHISAN_PAGE_COUNT];

    for (i = 0; i < SHISAN_PAGE_COUNT; i++) {
        icons[i].init(menu, i);
    }
    return icons;
}

/* Bind the icon to `menu` as page `page`; a page without content shows the grayed icon
 * (there is none for the first two pages and the inhabitants page). */
void ShisanMenuIcon::init(ShisanMenu *menu, int page)
{
    static const char *grayed[SHISAN_PAGE_COUNT] = {
        /* SHISAN_PAGE_SHISAN */ 0,
        /* SHISAN_PAGE_BALANCE_SHEET */ 0,
        /* SHISAN_PAGE_ANIMAL */ "menu_i_animal_non_choice.NCBR",
        /* SHISAN_PAGE_COOK */ "menu_i_cooking_non_choice.NCBR",
        /* SHISAN_PAGE_FISH */ "menu_i_fishing_non_choice.NCBR",
        /* SHISAN_PAGE_SHIPPED */ "menu_i_syukka_non_choice.NCBR",
        /* SHISAN_PAGE_INHABITANT */ 0,
        /* SHISAN_PAGE_MINERAL */ "menu_i_ore_non_choice.NCBR",
        /* SHISAN_PAGE_BUILD */ "menu_i_zouchiku_non_choice.NCBR",
    };
    static const char *palette = "menu_i_bar.NCLR";
    XbbTable *gfx_table;

    this->menu = menu;
    this->page = page;
    page_has_content = this->menu->page_has_content(this->page);
    if (!page_has_content) {
        gfx_table = this->menu->gfx_table_get();
        sprite_data[0] =
            new ("ShisanMenuIcon.cpp(141)") u8[gfx_table->size_by_name(grayed[this->page])];
        MI_CpuCopy8(gfx_table->data_by_name(grayed[this->page]), sprite_data[0],
                    gfx_table->size_by_name(grayed[this->page]));
        sprite_data[1] = new ("ShisanMenuIcon.cpp(144)") u8[gfx_table->size_by_name(palette)];
        MI_CpuCopy8(gfx_table->data_by_name(palette), sprite_data[1],
                    gfx_table->size_by_name(palette));
        sprite = sprite_create_screen_named(sprite_data[0], sprite_data[1],
                                            (u8)(icon_x(this->page) + 11), 12, grayed[this->page],
                                            palette, 0, 0);
        sprite->set_depth(33);
    }
    rect_set(icon_x(this->page), 2, 22, 20);
}

/* Select or unselect the icon; a selected icon shows its page's sprite. */
void ShisanMenuIcon::selected_set(int selected)
{
    static const char *tile_files[SHISAN_PAGE_COUNT] = {
        /* SHISAN_PAGE_SHISAN */ "menu_i_shisan.NCBR",
        /* SHISAN_PAGE_BALANCE_SHEET */ "menu_i_syushi.NCBR",
        /* SHISAN_PAGE_ANIMAL */ "menu_i_animal.NCBR",
        /* SHISAN_PAGE_COOK */ "menu_i_cooking.NCBR",
        /* SHISAN_PAGE_FISH */ "menu_i_fishing.NCBR",
        /* SHISAN_PAGE_SHIPPED */ "menu_i_syukka.NCBR",
        /* SHISAN_PAGE_INHABITANT */ "menu_i_inhabitant.NCBR",
        /* SHISAN_PAGE_MINERAL */ "menu_i_ore.NCBR",
        /* SHISAN_PAGE_BUILD */ "menu_i_zouchiku.NCBR",
    };
    static const char *palettes[SHISAN_PAGE_COUNT] = {
        /* SHISAN_PAGE_SHISAN */ "menu_i_shisan.NCLR",
        /* SHISAN_PAGE_BALANCE_SHEET */ "menu_i_syushi.NCLR",
        /* SHISAN_PAGE_ANIMAL */ "menu_i_animal.NCLR",
        /* SHISAN_PAGE_COOK */ "menu_i_cooking.NCLR",
        /* SHISAN_PAGE_FISH */ "menu_i_fishing.NCLR",
        /* SHISAN_PAGE_SHIPPED */ "menu_i_syukka.NCLR",
        /* SHISAN_PAGE_INHABITANT */ "menu_i_inhabitant.NCLR",
        /* SHISAN_PAGE_MINERAL */ "menu_i_ore.NCLR",
        /* SHISAN_PAGE_BUILD */ "menu_i_zouchiku.NCLR",
    };
    XbbTable *gfx_table;

    this->selected = selected;
    if ((selected & 0xff) != 0) {
        gfx_table = menu->gfx_table_get();
        sprite_data[0] =
            new ("ShisanMenuIcon.cpp(198)") u8[gfx_table->size_by_name(tile_files[page])];
        MI_CpuCopy8(gfx_table->data_by_name(tile_files[page]), sprite_data[0],
                    gfx_table->size_by_name(tile_files[page]));
        sprite_data[1] =
            new ("ShisanMenuIcon.cpp(201)") u8[gfx_table->size_by_name(palettes[page])];
        MI_CpuCopy8(gfx_table->data_by_name(palettes[page]), sprite_data[1],
                    gfx_table->size_by_name(palettes[page]));
        sprite = sprite_create_screen_named(sprite_data[0], sprite_data[1], (u8)(icon_x(page) + 11),
                                            12, tile_files[page], palettes[page], 0, 0);
        sprite->set_depth(33);
        return;
    }
    sprite_release();
}

/* Delete the sprite and its copied data. */
void ShisanMenuIcon::sprite_release()
{
    int i;

    if (sprite == 0) {
        return;
    }
    CellSprite::destroy(sprite);
    sprite = 0;
    for (i = 0; i < ARRAY_COUNT(sprite_data); i++) {
        delete[] sprite_data[i];
        sprite_data[i] = 0;
    }
}
