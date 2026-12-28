/* BoxCook.cpp: the cook console: pick ingredients from the rucksack or the storage pages into the
 * recipe pane and confirm the dish.
 *
 * The class is in game/cooking/BoxCook.hpp.
 */
#include "game/cooking/BoxCook.hpp"

#include <nitro/mi/memory.h>

#include "common/heap.h"
#include "common/item_ids.hpp"
#include "common/language.hpp"
#include "common/message_ids.hpp"
#include "common/sound_labels.hpp"

#include "game/cooking/BoxCookChange.hpp"
#include "game/cooking/BoxTrunkCook.hpp"
#include "game/cooking/Cook.hpp"
#include "game/cooking/cook_pane.hpp"
#include "game/cooking/CookUtil.hpp"
#include "game/cooking/SubRecipe.hpp"
#include "game/items/item_containers.hpp"

#include "system/filesystem/xbb_file.hpp"
#include "system/render/widget_list.hpp"
#include "system/sound/sound.hpp"
#include "system/sprite/cell_files.hpp"
#include "system/sprite/sprite.hpp"

#include "ui/rucksack/console_kind.hpp"
#include "ui/rucksack/item_cell.hpp"

// --------------------
// DATA
// --------------------

/* The console's .bin, by language (only the first is loaded). */
static const char *const s_paths[LANGUAGE_COUNT] = {
    /* LANGUAGE_ENGLISH */ "rom/console/Cook02_Eng.bin",
    /* LANGUAGE_FRENCH */ "rom/console/Cook02_Fre.bin",
    /* LANGUAGE_GERMAN */ "rom/console/Cook02_Ger.bin",
    /* LANGUAGE_ITALIAN */ "rom/console/Cook02_Ita.bin",
    /* LANGUAGE_SPANISH */ "rom/console/Cook02_Spa.bin",
};

// --------------------
// FUNCTIONS
// --------------------

/* A CONSOLE_KIND_COOK console without the return button, on the cooking screen's scene; the cook
 * trunk, the recipe pane, the sprites, the cook and change buttons (the rucksack one disabled,
 * as the rucksack pages show on_rucksack). */
BoxCook::BoxCook(Cook *cook) : BoxBase(cook->owner_get(), CONSOLE_KIND_COOK, 0)
{
    this->cook = cook;
    recipe_panel = cook->recipe_panel_get();
    state = BOX_COOK_IDLE;
    source = COOK_SOURCE_RUCKSACK;
    pot = 0;
    dish.reset();
    gfx_load(s_paths[LANGUAGE_ENGLISH]);
    trunk_set(new ("BoxCook.cpp(67)") BoxTrunkCook(this));
    pane = new ("BoxCook.cpp(68)") CookPane(this);
    sprites_create();
    buttons = BoxCookButton::array_create(this);
    change_buttons = BoxCookChange::array_create(this);
    change_buttons->disabled_set(1);
    recipe_panel->clear_item();
}

BoxCook::~BoxCook()
{
    CellSprite::destroy(check_sprite);
    Cell::release(change_icons, 1);
    delete[] change_buttons;
    delete[] buttons;
    delete[] choice_palette;
    delete pane;
}

/* The message, ConsoleBase's update (no keys), the cook buttons and the recipe pane, then queue the
 * change buttons' icons. */
bool BoxCook::update()
{
    message_run();
    ConsoleBase::update();
    for (int i = 0; i < BOX_COOK_BUTTON_COUNT; i++) {
        buttons[i].update();
    }
    pane->update();
    WidgetList::instance()->add(change_icons);
    return true;
}

void BoxCook::render()
{
    ConsoleBase::render();
    pane->draw();
}

/* While asking, the choice decides: yes confirms and closes the message box itself, no drops the
 * pot; the slots keep their cells. */
bool BoxCook::message_done()
{
    MsgTalk *box;

    if (state == BOX_COOK_IDLE) {
        return true;
    }
    box = text_box_get();
    switch (box->choice_cursor_get()) {
    case CHOICE_PICKED_YES:
        state = BOX_COOK_CONFIRMED;
        box->finish();
        ready_set(0);
        return false;
    case CHOICE_PICKED_NO:
        recipe_panel->clear_item();
        delete[] pot;
        pot = 0;
        state = BOX_COOK_IDLE;
        break;
    }
    return true;
}

/* A change button: show the pages of `source`, a CookSource. */
void BoxCook::source_select(int source)
{
    source_set(source);
    static_cast<BoxTrunkCook *>(trunk_get())->select_page(source);
}

/* A cook button: gather the slots' ingredients and ask to cook the dish, or leave. */
void BoxCook::choose(int choice)
{
    switch (choice) {
    case BOX_COOK_BUTTON_COOK:
        pot = new ("BoxCook.cpp(201)") CookIngredient[COOK_POT_ITEMS];
        pane->ingredients_get(pot);
        CookIngredient::dish_preview_build(&dish, pot, recipe_get());
        recipe_panel->set_item_stack(&dish);
        state = BOX_COOK_ASKING;
        question_show(MSG_FIELD_COOK_CONFIRM, MSG_BANK_FIELD);
        return;
    case BOX_COOK_BUTTON_LEAVE:
        recipe_panel->clear_item();
        sound_play(SEQ_CANCEL, SOUND_VOICE_SE);
        state = BOX_COOK_LEFT;
        return;
    }
}

/* Keep a copy of the choice palette, then the change buttons' icons (their sequence is the source)
 * and the check sprite. */
void BoxCook::sprites_create()
{
    /* The choice palette in the cooking screen's .bin, kept as a copy for the cook buttons. */
    static const char *s_choice_palette = "cook01_choice.NCLR";

    /* The sprites' files in the console's .bin: the change buttons' icons, then the check
     * sprite. */
    static struct {
        CellFiles change_icons;
        TileFiles check;
    } s_sprite_files = {
        {"cook02_box_change.NCBR", "cook02_box_change.NCLR", "cook02_box_change.NCER",
         "cook02_box_change.NANR"},
        {"cook02_check.NCBR", "cook02_00.NCLR"},
    };
    XbbTable *cook_gfx_table = cook->gfx_table_get();
    int size = cook_gfx_table->size_by_name(s_choice_palette);

    choice_palette = new ("BoxCook.cpp(243)") u8[size];
    MI_CpuCopy8(cook_gfx_table->data_by_name(s_choice_palette), choice_palette, size);
    XbbTable *gfx_table = gfx_table_get();
    change_icons = cell_create_data_animated(
        gfx_table->data_by_name(s_sprite_files.change_icons.tiles),
        gfx_table->data_by_name(s_sprite_files.change_icons.palette),
        gfx_table->data_by_name(s_sprite_files.change_icons.cells),
        gfx_table->data_by_name(s_sprite_files.change_icons.anims),
        s_sprite_files.change_icons.tiles, s_sprite_files.change_icons.palette,
        s_sprite_files.change_icons.cells, s_sprite_files.change_icons.anims, 128, 96);
    change_icons->set_depth(5);
    change_icons->sequence_set(source);
    /* The tiles file is passed for the palette too. It doesn't show, as the sprite is never
     * drawn. */
    check_sprite =
        sprite_create_screen_named(gfx_table->data_by_name(s_sprite_files.check.tiles),
                                   gfx_table->data_by_name(s_sprite_files.check.tiles), 0, 0,
                                   s_sprite_files.check.tiles, s_sprite_files.check.palette, 0, 0);
}

/* Hand the ingredients to the cooking screen. */
CookIngredient *BoxCook::pot_take()
{
    CookIngredient *taken = pot;
    pot = 0;
    return taken;
}

/* Set the source and enable the other change button. */
void BoxCook::source_set(unsigned int source)
{
    bool on_rucksack = false;
    bool on_storage = false;

    this->source = source;
    switch (source) {
    case COOK_SOURCE_RUCKSACK:
        on_rucksack = true;
        break;
    case COOK_SOURCE_STORAGE:
        on_storage = true;
        break;
    }
    change_buttons[COOK_SOURCE_RUCKSACK].disabled_set(on_rucksack);
    change_buttons[COOK_SOURCE_STORAGE].disabled_set(on_storage);
    change_icons->sequence_set(source & 0xffff);
}

/* Back from the make-count window. */
bool BoxCook::resume()
{
    input_enabled_set(1);
    state = BOX_COOK_IDLE;
    return false;
}

bool BoxCook::dish_failed()
{
    return dish.item_id == ITEM_FAILED_DISH;
}

/* Show the held cell's stack in the recipe panel. */
void BoxCook::detail_show(ItemCell *cell)
{
    recipe_panel->set_item_stack(cell->item_stack());
}

/* Clear the recipe panel. */
void BoxCook::detail_clear()
{
    recipe_panel->clear_item();
}

u8 BoxCook::state_get()
{
    return state;
}

XbbTable *BoxCook::cook_gfx_table_get()
{
    return cook->gfx_table_get();
}

u8 *BoxCook::choice_palette_get()
{
    return choice_palette;
}

short BoxCook::recipe_get()
{
    return cook->recipe_get();
}

CookPane *BoxCook::pane_get()
{
    return pane;
}
