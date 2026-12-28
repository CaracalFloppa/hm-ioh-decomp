/* ShisanAnimalMenuTab.cpp: the four category tabs of the animals page (assets book), one touch
 * widget per category that selects it in the tab menu.
 *
 * The class is in ui/assets_book/ShisanAnimalMenuTab.hpp.
 */
#include "ui/assets_book/ShisanAnimalMenuTab.hpp"

#include <nnsys/g2d/fmt/g2d_Common_data.h>

#include "common/heap.h"
#include "common/sound_labels.hpp"

#include "game/game_state/game_state.hpp"

#include "system/filesystem/xbb_file.hpp"
#include "system/input/TouchManager.hpp"
#include "system/sound/sound.hpp"
#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/cell.hpp"
#include "system/sprite/sprite.hpp"

#include "ui/assets_book/shisan_touch_keys.hpp"
#include "ui/assets_book/ShisanAnimal.hpp"
#include "ui/assets_book/ShisanAnimalList.hpp"
#include "ui/assets_book/ShisanAnimalMenu.hpp"
#include "ui/assets_book/ShisanMain.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* The y of tab `index`. */
u8 ShisanAnimalMenuTab::tab_y(int index)
{
    return index * ANIMAL_MENU_TAB_SPACING + ANIMAL_MENU_TAB_FIRST_Y;
}

ShisanAnimalMenuTab::ShisanAnimalMenuTab()
{
    int i;
    selected = 0;
    for (i = 0; i < ARRAY_COUNT(body); i++) {
        body[i] = 0;
    }
    title = 0;
}

ShisanAnimalMenuTab::~ShisanAnimalMenuTab()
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

/* On a press, select this tab if its category has animals and it is not the selected one; an
 * empty category gives the warning sound. */
void ShisanAnimalMenuTab::press()
{
    if (!press_gate()) {
        return;
    }
    if (has_content) {
        if (selected != 0) {
            return;
        }
        sound_play(SEQ_PAGE_CHANGE, SOUND_VOICE_SE);
        menu->select_tab(index);
    } else {
        sound_play(SEQ_WARNING, SOUND_VOICE_SE);
    }
}

/* Render the selected body and the title, or the unselected body. */
void ShisanAnimalMenuTab::render()
{
    BillboardDrawList *draw_list = BillboardDrawList::instance();
    if (selected != 0) {
        draw_list->submit(body[SHISAN_ANIMAL_BODY_SELECTED]);
        draw_list->submit(title);
        return;
    }
    draw_list->submit(body[SHISAN_ANIMAL_BODY_UNSELECTED]);
}

/* The four tabs. */
ShisanAnimalMenuTab *ShisanAnimalMenuTab::array_create(ShisanAnimalMenu *menu)
{
    unsigned char i;
    ShisanAnimalMenuTab *tabs =
        new ("ShisanAnimalMenuTab.cpp(132)") ShisanAnimalMenuTab[SHISAN_TAB_COUNT];
    for (i = 0; i < SHISAN_TAB_COUNT; i++) {
        tabs[i].init(menu, i);
    }
    return tabs;
}

/* Bind the tab to `menu` as tab `index`, register its touch row and build its sprites: the
 * selected and unselected bodies and the title when the category has animals, else the
 * empty body. */
void ShisanAnimalMenuTab::init(ShisanAnimalMenu *menu, int index)
{
    /* The tabs' tiles, by category (ShisanAnimalTabBody). */
    static const char *s_body_files[SHISAN_TAB_COUNT][SHISAN_ANIMAL_BODY_FILES] = {
        /* SHISAN_TAB_CHICKENS */ {"animal_hen00.NCBR", "animal_hen01.NCBR", "animal_hen02.NCBR"},
        /* SHISAN_TAB_COWS */ {"animal_cow00.NCBR", "animal_cow01.NCBR", "animal_cow02.NCBR"},
        /* SHISAN_TAB_SHEEP */
        {"animal_sheep00.NCBR", "animal_sheep01.NCBR", "animal_sheep02.NCBR"},
        /* SHISAN_TAB_PETS */ {"animal_pet00.NCBR", "animal_pet01.NCBR", "animal_pet02.NCBR"},
    };
    /* Their palettes (ShisanAnimalTabPalette). */
    static const char *s_body_palettes[SHISAN_TAB_COUNT][SHISAN_ANIMAL_PALETTES] = {
        /* SHISAN_TAB_CHICKENS */ {"animal_hen_a.NCLR", "animal_hen_b.NCLR"},
        /* SHISAN_TAB_COWS */ {"animal_cow_a.NCLR", "animal_cow_b.NCLR"},
        /* SHISAN_TAB_SHEEP */ {"animal_sheep_a.NCLR", "animal_sheep_b.NCLR"},
        /* SHISAN_TAB_PETS */ {"animal_pet_a.NCLR", "animal_pet_b.NCLR"},
    };
    /* The category titles and their palette. */
    static const char *s_title_files[SHISAN_TAB_COUNT] = {
        /* SHISAN_TAB_CHICKENS */ "animal_title_hen.NCBR",
        /* SHISAN_TAB_COWS */ "animal_title_cow.NCBR",
        /* SHISAN_TAB_SHEEP */ "animal_title_sheep.NCBR",
        /* SHISAN_TAB_PETS */ "animal_title_pet.NCBR",
    };
    static const char *s_title_palette = "animal_title.NCLR";

    XbbTable *gfx_table;

    this->menu = menu;
    this->index = index;
    has_content = category_has_animals();
    gfx_table = this->menu->page_get()->gfx_table_get();
    TouchManager *touch = this->menu->touch_get();
    u8 y = tab_y(this->index);
    touch->row_add(this, 232, y, 20, 24, SHISAN_TOUCH_KEY_ANIMAL_TAB);
    if (!has_content) {
        int idx = this->index;
        NNSG2dBinaryFileHeader *tiles = static_cast<NNSG2dBinaryFileHeader *>(
            gfx_table->data_by_name(s_body_files[this->index][SHISAN_ANIMAL_BODY_EMPTY]));
        NNSG2dBinaryFileHeader *palette = static_cast<NNSG2dBinaryFileHeader *>(
            gfx_table->data_by_name(s_body_palettes[this->index][SHISAN_ANIMAL_PALETTE_EMPTY]));
        body[1] =
            sprite_create_screen_named(tiles, palette, 248, (short)(tab_y(idx) + 16),
                                       s_body_files[idx][SHISAN_ANIMAL_BODY_EMPTY],
                                       s_body_palettes[idx][SHISAN_ANIMAL_PALETTE_EMPTY], 0, 0);
        body[1]->set_depth(8);
    } else {
        int i;
        for (i = 0; i < ARRAY_COUNT(body); i++) {
            int idx = this->index;
            NNSG2dBinaryFileHeader *tiles = static_cast<NNSG2dBinaryFileHeader *>(
                gfx_table->data_by_name(s_body_files[this->index][i]));
            NNSG2dBinaryFileHeader *palette =
                static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(
                    s_body_palettes[this->index][SHISAN_ANIMAL_PALETTE_FILLED]));
            body[i] = sprite_create_screen_named(
                tiles, palette, 248, (short)(tab_y(idx) + 16), s_body_files[idx][i],
                s_body_palettes[idx][SHISAN_ANIMAL_PALETTE_FILLED], 0, 0);
            body[i]->set_depth(8);
        }
        const char *palette_name = s_title_palette;
        NNSG2dBinaryFileHeader *tiles = static_cast<NNSG2dBinaryFileHeader *>(
            gfx_table->data_by_name(s_title_files[this->index]));
        NNSG2dBinaryFileHeader *palette =
            static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(palette_name));
        title = sprite_create_screen_named(tiles, palette, 128, 40, s_title_files[this->index],
                                           palette_name, 0, 0);
        title->set_depth(7);
    }
}

/* Whether the tab's category has animals. On an animal screen (SHISAN_MODE_CHICKENS to
 * SHISAN_MODE_SHEEP) only the mode's own tab has; in the book a category has when the player has
 * one of its animal types. */
bool ShisanAnimalMenuTab::category_has_animals()
{
    ShisanMain *screen;
    bool result;
    GameState *game_state;

    screen = menu->page_get()->screen_get();
    game_state = GameState::instance();
    result = false;
    if (screen->mode_get() != SHISAN_MODE_BOOK) {
        switch (screen->mode_get()) {
        case SHISAN_MODE_CHICKENS:
            if (index == SHISAN_TAB_CHICKENS) {
                result = true;
            }
            break;
        case SHISAN_MODE_COWS:
            if (index == SHISAN_TAB_COWS) {
                result = true;
            }
            break;
        case SHISAN_MODE_SHEEP:
            if (index == SHISAN_TAB_SHEEP) {
                result = true;
            }
            break;
        }
        return result;
    }
    switch (index) {
    case SHISAN_TAB_CHICKENS:
        if (game_state->has_animal(ANIMAL_CHICK) || game_state->has_animal(ANIMAL_CHICKEN)) {
            result = true;
        }
        break;
    case SHISAN_TAB_COWS:
        if (game_state->has_animal(ANIMAL_CALF) || game_state->has_animal(ANIMAL_COW) ||
            game_state->has_animal(ANIMAL_COW_PREGNANT)) {
            result = true;
        }
        break;
    case SHISAN_TAB_SHEEP:
        if (game_state->has_animal(ANIMAL_LAMB) || game_state->has_animal(ANIMAL_SHEEP) ||
            game_state->has_animal(ANIMAL_SHEEP_NAKED) ||
            game_state->has_animal(ANIMAL_SHEEP_PREGNANT)) {
            result = true;
        }
        break;
    case SHISAN_TAB_PETS:
        if (game_state->has_animal(ANIMAL_DOG) || game_state->has_animal(ANIMAL_HORSE)) {
            result = true;
        }
        break;
    }
    return result;
}

/* Whether the tab's category has animals. */
bool ShisanAnimalMenuTab::has_content_get()
{
    return has_content;
}

/* Select or deselect the tab. */
void ShisanAnimalMenuTab::selected_set(int selected)
{
    this->selected = selected;
}
