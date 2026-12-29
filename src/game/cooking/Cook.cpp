/* Cook.cpp: the cooking screen: the recipe list (the assets book's cooking list), the ingredient
 * console (BoxCook) and the make-count window (CookWindow), driven by a step member pointer and a
 * text box step member pointer.
 *
 * The class is in game/cooking/Cook.hpp. */
#include "system/filesystem/File.hpp"
#include "game/cooking/Cook.hpp"

#include <nitro/mi/memory.h>

#include "common/heap.h"
#include "common/item_ids.hpp"
#include "common/language.hpp"
#include "common/message_ids.hpp"
#include "common/object_manager.hpp"

#include "game/cooking/BoxCook.hpp"
#include "game/cooking/CookUtil.hpp"
#include "game/cooking/CookWindow.hpp"
#include "game/cooking/SubRecipe.hpp"
#include "game/field/Game.hpp"
#include "game/field/scene_request.hpp"
#include "game/items/ItemDataBase.hpp"

#include "system/filesystem/xbb_file.hpp"
#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/brightness_fade.hpp"
#include "system/sprite/cell_files.hpp"
#include "system/sprite/sprite.hpp"
#include "system/text/Font.hpp"
#include "system/text/FontManager.hpp"
#include "system/text/MessageManager.hpp"
#include "system/text/MsgTalk.hpp"

#include "ui/assets_book/ShisanMain.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* Constructor: the fonts, the pictures, the text box, the recipe panel and the recipe list, the
 * title's background and the title. */
Cook::Cook(FieldScene *owner)
{
    this->owner = owner;
    window = 0;
    console = 0;
    title_background = 0;
    pot = 0;
    list_scroll = 0;
    fade_step = COOK_FADE_NONE;
    fonts = new ("Cook.cpp(76)") FontManager;
    {
        const char *names[LANGUAGE_COUNT] = {
            /* LANGUAGE_ENGLISH */ "rom/console/Cook01_Eng.bin",
            /* LANGUAGE_FRENCH */ "rom/console/Cook01_Fre.bin",
            /* LANGUAGE_GERMAN */ "rom/console/Cook01_Ger.bin",
            /* LANGUAGE_ITALIAN */ "rom/console/Cook01_Ita.bin",
            /* LANGUAGE_SPANISH */ "rom/console/Cook01_Spa.bin",
        };
        File file;

        file.open(names[LANGUAGE_ENGLISH]);
        gfx = new ("Cook.cpp(97)") u8[file.length()];
        file.read(file.length(), gfx);
        gfx_table = new ("Cook.cpp(100)") XbbTable(gfx);
    }
    text_box = new ("Cook.cpp(104)") MsgTalk;
    text_box->set_depth(37);
    recipe_panel = new (g_object_manager.pool[POOL_SUB_RECIPE]) SubRecipe;
    recipe_list = new (g_object_manager.pool[POOL_SHISAN_MAIN])
        ShisanMain(this->owner, SHISAN_MODE_COOK, fonts, 0);
    recipe_list->panel_set(recipe_panel);
    title_background_create();
    title_create(fonts);
    step = &Cook::step_list;
}

Cook::~Cook()
{
    delete window;
    if (pot != 0) {
        delete[] pot;
    }
    if (title_background != 0) {
        CellSprite::destroy(title_background);
        delete[] files[0];
        delete[] files[1];
    }
    if (recipe_list != 0) {
        delete recipe_list;
        owner->player_toolbar_rebuild();
    }
    delete console;
    text_box->finish();
    delete text_box;
    delete fonts;
    delete gfx_table;
    delete[] gfx;
    delete recipe_panel;
}

/* Run the step. */
bool Cook::update()
{
    (this->*step)();
    return true;
}

/* Wait on the recipe list: a recipe chosen shows its name and asks how to make it, or says the
 * base ingredients are missing; leaving the list ends the scene. */
void Cook::step_list()
{
    int page;
    int title;

    switch (recipe_list->request_get()) {
    case SHISAN_REQUEST_RELEASED:
        return;
    case SHISAN_REQUEST_ROW_CHOSEN:
        step = &Cook::step_text;
        recipe = recipe_list->row_value_get();
        text_box->slot_set_from_string(0, (ItemDataBase::instance())->record(recipe)->name);
        if (!cook_base_ingredients_available(recipe)) {
            text_box->show_message_typed_fast(MSG_BANK_FIELD, MSG_FIELD_COOK_NO_INGREDIENTS);
            text_step = &Cook::text_list;
            return;
        }
        text_box->show_message_choices(MSG_BANK_FIELD, MSG_FIELD_COOK_PROMPT, MSG_MODE_TYPED,
                                       MSG_BANK_FIELD, MSG_FIELD_COOK_BEST, MSG_FIELD_COOK_BASIC,
                                       MSG_FIELD_COOK_ALTER, MSG_FIELD_COOK_QUIT);
        text_step = &Cook::text_make_choice;
        return;
    case SHISAN_REQUEST_CLOSE:
        if (owner->field_mode == FIELD_MODE_NONE) {
            SceneRequest::begin(SCENE_HUD, 1);
            return;
        }
        page = SceneRequest::committed_page();
        title = SceneRequest::committed_title();
        SceneRequest::submit(SCENE_SUB_EVENT, page, title, 1);
        return;
    }
}

/* Run the window of a recorded recipe; when it is done leave, when canceled go back to the
 * list. */
void Cook::step_window()
{
    window->update();
    switch (window->state_get()) {
    case COOK_WINDOW_COUNT:
    case COOK_WINDOW_FADE_OUT:
    case COOK_WINDOW_COOK:
    case COOK_WINDOW_WAIT:
    case COOK_WINDOW_MADE:
    case COOK_WINDOW_MESSAGES:
        break;
    case COOK_WINDOW_DONE:
        step = &Cook::step_exit;
        break;
    case COOK_WINDOW_CANCELLED:
        window_cancel();
        break;
    }
}

/* Run the window of the console's pot; when it is done leave, when canceled close it and the
 * console's confirmation, drop the title's text and wait on the console again. */
void Cook::step_console_window()
{
    window->update();
    switch (window->state_get()) {
    case COOK_WINDOW_COUNT:
    case COOK_WINDOW_FADE_OUT:
    case COOK_WINDOW_COOK:
    case COOK_WINDOW_WAIT:
    case COOK_WINDOW_MADE:
    case COOK_WINDOW_MESSAGES:
        break;
    case COOK_WINDOW_DONE:
        step = &Cook::step_exit;
        break;
    case COOK_WINDOW_CANCELLED:
        delete window;
        window = 0;
        console->resume();
        fonts->deactivate_all();
        fonts->remove_inactive();
        delete[] pot;
        pot = 0;
        step = &Cook::step_console;
        break;
    }
}

/* Wait on the console: confirmed, it opens the make-count window on its pot (for the Failed Dish
 * when an ingredient does not go with the recipe); left, it fades back to the list. */
void Cook::step_console()
{
    int dish;

    switch (console->state_get()) {
    case BOX_COOK_IDLE:
    case BOX_COOK_ASKING:
        break;
    case BOX_COOK_LEFT:
        brightness_fade_start(BRIGHTNESS_FADE_TO_BLACK, 4, 1);
        brightness_fade_start(BRIGHTNESS_FADE_TO_BLACK, 4, 0);
        step = &Cook::step_console_to_list;
        fade_step = COOK_FADE_BUILD;
        break;
    case BOX_COOK_CONFIRMED:
        pot = console->pot_take();
        if (console->dish_failed())
            dish = ITEM_FAILED_DISH;
        else
            dish = recipe;
        window = new ("Cook.cpp(346)")
            CookWindow(pot, dish, gfx_table, fonts, text_box, 1, recipe_panel);
        step = &Cook::step_console_window;
        break;
    }
}

/* Leave the cooking screen (back to the field, or the owner's scene). */
void Cook::step_exit()
{
    int page;
    int title;

    if (owner->field_mode == FIELD_MODE_NONE) {
        SceneRequest::begin(SCENE_HUD, 1);
        return;
    }
    page = SceneRequest::committed_page();
    title = SceneRequest::committed_title();
    SceneRequest::submit(SCENE_SUB_EVENT, page, title, 1);
}

/* From the console back to the recipe list: once the fades are idle drop the console
 * and rebuild the list at its scroll, fade in, then enable it. */
void Cook::step_console_to_list()
{
    ShisanMain *list;

    switch (fade_step) {
    case COOK_FADE_BUILD:
        if (brightness_fade_active(1))
            return;
        if (brightness_fade_active(0))
            return;
        delete console;
        console = 0;
        list = new (g_object_manager.pool[POOL_SHISAN_MAIN])
            ShisanMain(owner, SHISAN_MODE_COOK, fonts, list_scroll);
        recipe_list = list;
        list->panel_set(recipe_panel);
        recipe_list->touch_enabled_set(0);
        title_background_create();
        title_create(fonts);
        fade_step = COOK_FADE_IN;
        return;
    case COOK_FADE_IN:
        brightness_fade_start(BRIGHTNESS_FADE_FROM_BLACK, 4, 1);
        brightness_fade_start(BRIGHTNESS_FADE_FROM_BLACK, 4, 0);
        fade_step = COOK_FADE_WAIT_IN;
        return;
    case COOK_FADE_WAIT_IN:
        if (brightness_fade_active(1))
            return;
        if (brightness_fade_active(0))
            return;
        recipe_list->touch_enabled_set(1);
        step = &Cook::step_list;
        text_step = &Cook::text_list;
        return;
    }
}

/* From the recipe list to the ingredient console: once the fades are idle keep the list's scroll,
 * drop the list, the title's background and text and build the console (inactive), fade in, then
 * activate it. */
void Cook::step_list_to_console()
{
    switch (fade_step) {
    case COOK_FADE_BUILD:
        if (brightness_fade_active(1))
            return;
        if (brightness_fade_active(0))
            return;
        list_scroll = recipe_list->page_arg_make();
        delete recipe_list;
        recipe_list = 0;
        CellSprite::destroy(title_background);
        title_background = 0;
        delete[] files[0];
        files[0] = 0;
        delete[] files[1];
        files[1] = 0;
        fonts->deactivate_all();
        fonts->remove_inactive();
        console = new (g_object_manager.pool[POOL_BOX_COOK]) BoxCook(this);
        console->input_enabled_set(0);
        fade_step = COOK_FADE_IN;
        return;
    case COOK_FADE_IN:
        brightness_fade_start(BRIGHTNESS_FADE_FROM_BLACK, 4, 1);
        brightness_fade_start(BRIGHTNESS_FADE_FROM_BLACK, 4, 0);
        fade_step = COOK_FADE_WAIT_IN;
        return;
    case COOK_FADE_WAIT_IN:
        if (brightness_fade_active(1))
            return;
        if (brightness_fade_active(0))
            return;
        console->input_enabled_set(1);
        fade_step = COOK_FADE_NONE;
        step = &Cook::step_console;
        return;
    }
}

/* Draw the title's text and its background. */
void Cook::render()
{
    fonts->draw_all();
    if (title_background != 0)
        BillboardDrawList::instance()->submit(title_background);
}

/* Run the text box; when its message is finished, run the text step and close
 * the box if the step is done with it. */
void Cook::text_update()
{
    if (text_box->is_finished()) {
        if (text_step != 0 && (this->*text_step)() != 0) {
            text_box->finish();
        }
    }
    text_box->update();
}

/* Release the list's page and wait on the list again. */
bool Cook::text_list()
{
    recipe_list->release_page();
    step = &Cook::step_list;
    return true;
}

/* The make choice (CookMakeChoice): the best or the basic recipe asks how to pick the
 * ingredients, or says the recorded ones are missing; another way fades to the console; quit
 * goes back to the list. False while the text box goes on. */
bool Cook::text_make_choice()
{
    switch (text_box->choice_cursor_get()) {
    case COOK_MAKE_BEST:
        text_box->finish();
        if (!cook_recorded_ingredients_available(recipe)) {
            text_box->show_message_typed_fast(MSG_BANK_FIELD, MSG_FIELD_COOK_SHORT_OF_INGREDIENTS);
            step = &Cook::step_text;
            text_step = &Cook::text_missing;
        } else {
            make_choice = COOK_MAKE_BEST;
            text_box->set_choices(MSG_BANK_FIELD, MSG_FIELD_COOK_HIGH_QUALITY, MSG_FIELD_COOK_BIG,
                                  MSG_FIELD_COOK_FRESH, MSG_FIELD_COOK_RANDOM,
                                  MSG_FIELD_COOK_ALTER_QUIT, -1);
            step = &Cook::step_text;
            text_step = &Cook::text_pot_choice;
        }
        return false;
    case COOK_MAKE_BASIC:
        make_choice = COOK_MAKE_BASIC;
        text_box->finish();
        text_box->set_choices(MSG_BANK_FIELD, MSG_FIELD_COOK_HIGH_QUALITY, MSG_FIELD_COOK_BIG,
                              MSG_FIELD_COOK_FRESH, MSG_FIELD_COOK_RANDOM,
                              MSG_FIELD_COOK_ALTER_QUIT, -1);
        step = &Cook::step_text;
        text_step = &Cook::text_pot_choice;
        return false;
    case COOK_MAKE_ALTER:
        make_choice = COOK_MAKE_ALTER;
        brightness_fade_start(BRIGHTNESS_FADE_TO_BLACK, 4, 1);
        brightness_fade_start(BRIGHTNESS_FADE_TO_BLACK, 4, 0);
        fade_step = COOK_FADE_BUILD;
        step = &Cook::step_list_to_console;
        break;
    case COOK_MAKE_QUIT:
        recipe_list->release_page();
        step = &Cook::step_list;
        text_step = &Cook::text_list;
        break;
    }
    return true;
}

/* Release the list's page and wait on the list again. */
bool Cook::text_missing()
{
    recipe_list->release_page();
    step = &Cook::step_list;
    text_step = &Cook::text_list;
    return true;
}

/* The pot choice (CookPotChoice): fill the pot the chosen way and open the make-count window (it
 * is not the console's: no comparison), or go back to the list. */
bool Cook::text_pot_choice()
{
    switch (pot_choice = text_box->choice_cursor_get()) {
    case COOK_POT_HIGH_QUALITY:
    case COOK_POT_BIG:
    case COOK_POT_FRESH:
    case COOK_POT_RANDOM:
        pot = new ("Cook.cpp(648)") CookIngredient[COOK_POT_ITEMS];
        CookIngredient::pot_items_build(pot, recipe, make_choice, pot_choice);
        /* from_console is 0: the best and basic paths never write a recipe down; only the console
         * (COOK_MAKE_ALTER) can. */
        window = new ("Cook.cpp(654)")
            CookWindow(pot, recipe, gfx_table, fonts, text_box, 0, recipe_panel);
        step = &Cook::step_window;
        break;
    case COOK_POT_QUIT:
        recipe_list->release_page();
        step = &Cook::step_list;
        text_step = &Cook::text_list;
        break;
    }
    return true;
}

/* Close the window, release the list's page and wait on the list again. */
void Cook::window_cancel()
{
    delete window;
    window = 0;
    recipe_list->release_page();
    step = &Cook::step_list;
    text_step = &Cook::text_list;
    delete[] pot;
    pot = 0;
}

/* Run the text box. */
void Cook::step_text()
{
    text_update();
}

/* The title's background: heap copies of its two files from the screen's pictures. */
void Cook::title_background_create()
{
    static TileFiles file_names = {"cook01_01.NCBR", "cook01_choice.NCLR"};
    int size;

    size = gfx_table->size_by_name(file_names.tiles);
    files[0] = new ("Cook.cpp(714)") u8[size];
    MI_CpuCopy8(gfx_table->data_by_name(file_names.tiles), files[0], size);
    size = gfx_table->size_by_name(file_names.palette);
    files[1] = new ("Cook.cpp(718)") u8[size];
    MI_CpuCopy8(gfx_table->data_by_name(file_names.palette), files[1], size);
    title_background = sprite_create_screen_named_sized(files[0], files[1], 128, 16, 256, 32,
                                                        file_names.tiles, file_names.palette, 0, 0);
    title_background->set_depth(32);
}

XbbTable *Cook::gfx_table_get()
{
    return gfx_table;
}

s16 Cook::recipe_get()
{
    return recipe;
}

FieldScene *Cook::owner_get()
{
    return owner;
}

SubRecipe *Cook::recipe_panel_get()
{
    return recipe_panel;
}

/* Add the screen title to the fonts. */
void Cook::title_create(FontManager *fonts)
{
    char title[25];

    MessageManager::instance()->copy_text(MSG_BANK_LABELS, MSG_LABEL_SELECT_DISH, title,
                                          sizeof(title));
    fonts->add_text(title, 32, 2, 33, 1, FONT_WINDOW);
}
