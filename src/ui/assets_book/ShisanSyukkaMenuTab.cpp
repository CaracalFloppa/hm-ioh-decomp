/* ShisanSyukkaMenuTab.cpp: the six category tabs of the shipping (syukka) page of the assets
 * book; a tab selects its category in the shipping page menu.
 *
 * The class is in ui/assets_book/ShisanSyukkaMenuTab.hpp, its base in ui/menu_widget.hpp.
 */
#include "ui/assets_book/ShisanSyukkaMenuTab.hpp"

#include <nitro/mi/memory.h>
#include <nnsys/g2d/fmt/g2d_Common_data.h>

#include "common/heap.h"
#include "common/sound_labels.hpp"

#include "system/filesystem/xbb_file.hpp"
#include "system/input/TouchManager.hpp"
#include "system/sound/sound.hpp"
#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/sprite.hpp"

#include "ui/assets_book/shisan_touch_keys.hpp"
#include "ui/assets_book/ShisanSyukkaLabel.hpp"
#include "ui/assets_book/ShisanSyukkaMenu.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* The y of category tab `category`. */
unsigned char ShisanSyukkaMenuTab::tab_y(int category)
{
    return (category + 1) * SYUKKA_MENU_TAB_SPACING;
}

ShisanSyukkaMenuTab::ShisanSyukkaMenuTab()
{
    selected = 0;
    title = 0;
    title_tiles = 0;
}

ShisanSyukkaMenuTab::~ShisanSyukkaMenuTab()
{
    int i;

    for (i = 0; i < ARRAY_COUNT(body); i++) {
        CellSprite::destroy(body[i]);
    }
    title_release();
}

/* Render the selected tab and its title, or the unselected tab. */
void ShisanSyukkaMenuTab::render()
{
    BillboardDrawList &draw_list = *BillboardDrawList::instance();
    if (selected != 0) {
        draw_list.submit(body[SYUKKA_BODY_SELECTED]);
        draw_list.submit(title);
    } else {
        draw_list.submit(body[SYUKKA_BODY_UNSELECTED]);
    }
}

/* The six tabs. */
ShisanSyukkaMenuTab *ShisanSyukkaMenuTab::array_create(ShisanSyukkaMenu *menu)
{
    unsigned char i;
    ShisanSyukkaMenuTab *tabs =
        new ("ShisanSyukkaMenuTab.cpp(110)") ShisanSyukkaMenuTab[SHISAN_SYUKKA_CATEGORY_COUNT];

    for (i = 0; i < SHISAN_SYUKKA_CATEGORY_COUNT; i++) {
        tabs[i].init(menu, i);
    }
    return tabs;
}

/* Bind the tab to `menu` as category `category`: its two tab sprites
 * (unselected, selected) and its touch row. */
void ShisanSyukkaMenuTab::init(ShisanSyukkaMenu *menu, int category)
{
    static const char *tile_files[SHISAN_SYUKKA_CATEGORY_COUNT][SYUKKA_BODIES] = {
        /* SHISAN_SYUKKA_CROPS */ {"syukka_crops01.NCBR", "syukka_crops00.NCBR"},
        /* SHISAN_SYUKKA_COOKING */ {"syukka_cooking01.NCBR", "syukka_cooking00.NCBR"},
        /* SHISAN_SYUKKA_ORE */ {"syukka_ore01.NCBR", "syukka_ore00.NCBR"},
        /* SHISAN_SYUKKA_FISH */ {"syukka_fish01.NCBR", "syukka_fish00.NCBR"},
        /* SHISAN_SYUKKA_ANIMAL */ {"syukka_animal01.NCBR", "syukka_animal00.NCBR"},
        /* SHISAN_SYUKKA_OTHER */ {"syukka_other01.NCBR", "syukka_other00.NCBR"},
    };
    static const char *palettes[SHISAN_SYUKKA_CATEGORY_COUNT] = {
        /* SHISAN_SYUKKA_CROPS */ "syukka_crops.NCLR",
        /* SHISAN_SYUKKA_COOKING */ "syukka_cooking.NCLR",
        /* SHISAN_SYUKKA_ORE */ "syukka_ore.NCLR",
        /* SHISAN_SYUKKA_FISH */ "syukka_fish.NCLR",
        /* SHISAN_SYUKKA_ANIMAL */ "syukka_animal.NCLR",
        /* SHISAN_SYUKKA_OTHER */ "syukka_other.NCLR",
    };
    XbbTable *gfx_table;
    int i;

    this->menu = menu;
    this->category = category;
    gfx_table = this->menu->gfx_table_get();
    for (i = 0; i < ARRAY_COUNT(body); i++) {
        int index = this->category;
        NNSG2dBinaryFileHeader *tiles =
            static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(tile_files[index][i]));
        NNSG2dBinaryFileHeader *palette = static_cast<NNSG2dBinaryFileHeader *>(
            gfx_table->data_by_name(palettes[this->category]));
        body[i] = sprite_create_screen_named(tiles, palette, 248, (short)(tab_y(index) + 16),
                                             tile_files[index][i], palettes[index], 0, 1);
        body[i]->set_depth(7);
    }
    this->menu->touch_get()->row_add(this, 232, tab_y(this->category), 20, 23,
                                     SHISAN_TOUCH_KEY_BUTTON);
}

/* On a press of an unselected tab, select its category. */
void ShisanSyukkaMenuTab::press()
{
    if (selected != 0) {
        return;
    }
    if (!press_gate()) {
        return;
    }
    sound_play(SEQ_PAGE_CHANGE, SOUND_VOICE_SE);
    menu->select_category(category);
}

/* Select or unselect the tab; a selected tab shows its category title (its
 * tiles copied into a buffer). */
void ShisanSyukkaMenuTab::selected_set(int selected)
{
    static const char *titles[SHISAN_SYUKKA_CATEGORY_COUNT] = {
        /* SHISAN_SYUKKA_CROPS */ "syukka_title_crops.NCBR",
        /* SHISAN_SYUKKA_COOKING */ "syukka_title_cooking.NCBR",
        /* SHISAN_SYUKKA_ORE */ "syukka_title_ore.NCBR",
        /* SHISAN_SYUKKA_FISH */ "syukka_title_fish.NCBR",
        /* SHISAN_SYUKKA_ANIMAL */ "syukka_title_animal.NCBR",
        /* SHISAN_SYUKKA_OTHER */ "syukka_title_other.NCBR",
    };
    const char *title_name;
    XbbTable *gfx_table;

    this->selected = selected;
    if ((selected & 0xff) != 0) {
        gfx_table = menu->gfx_table_get();
        title_name = titles[category];
        title_tiles = new ("ShisanSyukkaMenuTab.cpp(258)") u8[gfx_table->size_by_name(title_name)];
        MI_CpuCopy8(gfx_table->data_by_name(titles[category]), title_tiles,
                    gfx_table->size_by_name(titles[category]));
        title =
            sprite_create_screen_named(title_tiles, gfx_table->data_by_name("syukka_title.NCLR"),
                                       128, 40, titles[category], "syukka_title.NCLR", 0, 1);
        title->set_depth(6);
        return;
    }
    title_release();
}

/* Release the title sprite and its tiles. */
void ShisanSyukkaMenuTab::title_release()
{
    if (title == 0) {
        return;
    }
    CellSprite::destroy(title);
    title = 0;
    delete[] title_tiles;
    title_tiles = 0;
}
