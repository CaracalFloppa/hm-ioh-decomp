/* ShisanCookMenuTab.cpp: the six course tabs of the cooking page (assets book), one touch
 * widget per course that selects it in the course menu.
 *
 * The class is in ui/assets_book/ShisanCookMenuTab.hpp.
 */
#include "ui/assets_book/ShisanCookMenuTab.hpp"

#include <nnsys/g2d/fmt/g2d_Common_data.h>

#include "common/heap.h"
#include "common/sound_labels.hpp"

#include "system/filesystem/xbb_file.hpp"
#include "system/input/TouchManager.hpp"
#include "system/sound/sound.hpp"
#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/cell.hpp"
#include "system/sprite/sprite.hpp"

#include "ui/assets_book/shisan_touch_keys.hpp"
#include "ui/assets_book/ShisanCookMenu.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* The y of tab `index`, COOK_MENU_TAB_SPACING apart from one step down. */
u8 ShisanCookMenuTab::tab_y(int index)
{
    return (index + 1) * COOK_MENU_TAB_SPACING;
}

ShisanCookMenuTab::ShisanCookMenuTab()
{
    selected = 0;
    body[0] = 0;
    title = 0;
}

ShisanCookMenuTab::~ShisanCookMenuTab()
{
    int i;
    for (i = 0; i < ARRAY_COUNT(body); i++) {
        if (body[i] != 0) {
            CellSprite::destroy(body[i]);
        }
    }
    if (title != 0) {
        CellSprite::destroy(title);
    }
}

/* On a press, select this course. One without a known recipe gives the warning sound; the selected
 * one does nothing. */
void ShisanCookMenuTab::press()
{
    if (!press_gate()) {
        return;
    }
    if (has_content) {
        if (selected != 0) {
            return;
        }
        sound_play(SEQ_PAGE_CHANGE, SOUND_VOICE_SE);
        menu->select_course(index);
    } else {
        sound_play(SEQ_WARNING, SOUND_VOICE_SE);
    }
}

/* Render the selected body and the title, or the unselected body. */
void ShisanCookMenuTab::render()
{
    BillboardDrawList *draw_list = BillboardDrawList::instance();
    if (selected != 0) {
        draw_list->submit(body[SHISAN_COOK_BODY_SELECTED]);
        draw_list->submit(title);
        return;
    }
    draw_list->submit(body[SHISAN_COOK_BODY_UNSELECTED]);
}

/* The six tabs. */
ShisanCookMenuTab *ShisanCookMenuTab::array_create(ShisanCookMenu *menu)
{
    unsigned char i;
    ShisanCookMenuTab *tabs =
        new ("ShisanCookMenuTab.cpp(133)") ShisanCookMenuTab[SHISAN_COOK_COURSE_COUNT];
    for (i = 0; i < SHISAN_COOK_COURSE_COUNT; i++) {
        tabs[i].init(menu, i);
    }
    return tabs;
}

/* Bind the tab to `menu` as tab `index`, register its touch row and build its sprites:
 * the selected and unselected bodies and the title when the player knows a recipe of the
 * course, else the empty body. */
void ShisanCookMenuTab::init(ShisanCookMenu *menu, int index)
{
    /* The tabs' tiles, by course (ShisanCookTabBody). */
    static const char *s_body_files[SHISAN_COOK_COURSE_COUNT][SHISAN_COOK_BODY_FILES] = {
        /* SHISAN_COOK_SALAD */ {"cooking_salad00.NCBR", "cooking_salad01.NCBR",
                                 "cooking_salad02.NCBR"},
        /* SHISAN_COOK_SOUP */
        {"cooking_soup00.NCBR", "cooking_soup01.NCBR", "cooking_soup02.NCBR"},
        /* SHISAN_COOK_APPETIZER */
        {"cooking_hors_o_oeuvres00.NCBR", "cooking_hors_o_oeuvres01.NCBR",
         "cooking_hors_o_oeuvres02.NCBR"},
        /* SHISAN_COOK_MAIN */
        {"cooking_main00.NCBR", "cooking_main01.NCBR", "cooking_main02.NCBR"},
        /* SHISAN_COOK_DESSERT */
        {"cooking_dessart00.NCBR", "cooking_dessart01.NCBR", "cooking_dessart02.NCBR"},
        /* SHISAN_COOK_OTHER */
        {"cooking_other00.NCBR", "cooking_other01.NCBR", "cooking_other02.NCBR"},
    };
    /* Their palettes (ShisanCookTabPalette). */
    static const char *s_body_palettes[SHISAN_COOK_COURSE_COUNT][SHISAN_COOK_PALETTES] = {
        /* SHISAN_COOK_SALAD */ {"cooking_salad_a.NCLR", "cooking_salad_b.NCLR"},
        /* SHISAN_COOK_SOUP */ {"cooking_soup_a.NCLR", "cooking_soup_b.NCLR"},
        /* SHISAN_COOK_APPETIZER */
        {"cooking_hors_o_oeuvres_a.NCLR", "cooking_hors_o_oeuvres_b.NCLR"},
        /* SHISAN_COOK_MAIN */ {"cooking_main_a.NCLR", "cooking_main_b.NCLR"},
        /* SHISAN_COOK_DESSERT */ {"cooking_dessart_a.NCLR", "cooking_dessart_b.NCLR"},
        /* SHISAN_COOK_OTHER */ {"cooking_other_a.NCLR", "cooking_other_b.NCLR"},
    };
    /* The course titles. */
    static const char *s_title_files[SHISAN_COOK_COURSE_COUNT] = {
        /* SHISAN_COOK_SALAD */ "cooking_title_salad.NCBR",
        /* SHISAN_COOK_SOUP */ "cooking_title_soup.NCBR",
        /* SHISAN_COOK_APPETIZER */ "cooking_title_hors_o_oeuvres.NCBR",
        /* SHISAN_COOK_MAIN */ "cooking_title_main.NCBR",
        /* SHISAN_COOK_DESSERT */ "cooking_title_dessart.NCBR",
        /* SHISAN_COOK_OTHER */ "cooking_title_other.NCBR",
    };

    XbbTable *gfx_table;

    this->menu = menu;
    this->index = index;
    has_content = this->menu->course_known_recipe_check(this->index);
    gfx_table = this->menu->gfx_table_get();
    TouchManager *touch = this->menu->touch_get();
    u8 y = tab_y(this->index);
    touch->row_add(this, 232, y, 20, 23, SHISAN_TOUCH_KEY_BUTTON);
    if (!has_content) {
        int idx = this->index;
        NNSG2dBinaryFileHeader *tiles = static_cast<NNSG2dBinaryFileHeader *>(
            gfx_table->data_by_name(s_body_files[this->index][SHISAN_COOK_BODY_EMPTY]));
        NNSG2dBinaryFileHeader *palette = static_cast<NNSG2dBinaryFileHeader *>(
            gfx_table->data_by_name(s_body_palettes[this->index][SHISAN_COOK_PALETTE_EMPTY]));
        body[1] = sprite_create_screen_named(tiles, palette, 248, (short)(tab_y(idx) + 16),
                                             s_body_files[idx][SHISAN_COOK_BODY_EMPTY],
                                             s_body_palettes[idx][SHISAN_COOK_PALETTE_EMPTY], 0, 1);
        body[1]->set_depth(7);
    } else {
        int i;
        for (i = 0; i < ARRAY_COUNT(body); i++) {
            int idx = this->index;
            NNSG2dBinaryFileHeader *tiles = static_cast<NNSG2dBinaryFileHeader *>(
                gfx_table->data_by_name(s_body_files[this->index][i]));
            NNSG2dBinaryFileHeader *palette = static_cast<NNSG2dBinaryFileHeader *>(
                gfx_table->data_by_name(s_body_palettes[this->index][SHISAN_COOK_PALETTE_FILLED]));
            body[i] = sprite_create_screen_named(
                tiles, palette, 248, (short)(tab_y(idx) + 16), s_body_files[idx][i],
                s_body_palettes[idx][SHISAN_COOK_PALETTE_FILLED], 0, 1);
            body[i]->set_depth(7);
        }
        NNSG2dBinaryFileHeader *tiles = static_cast<NNSG2dBinaryFileHeader *>(
            gfx_table->data_by_name(s_title_files[this->index]));
        NNSG2dBinaryFileHeader *palette =
            static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name("cooking_00.NCLR"));
        title = sprite_create_screen_named(tiles, palette, 128, 40, s_title_files[this->index],
                                           "cooking_00.NCLR", 0, 1);
        title->set_depth(5);
    }
}

/* Whether the course can be selected. */
bool ShisanCookMenuTab::has_content_get()
{
    return has_content;
}

/* Select or deselect the tab. */
void ShisanCookMenuTab::selected_set(int selected)
{
    this->selected = selected;
}
