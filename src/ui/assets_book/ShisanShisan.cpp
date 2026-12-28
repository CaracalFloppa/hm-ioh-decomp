/* ShisanShisan.cpp: the asset list (shisan) page of the assets book: the background, the 18 icons
 * and the assets panel, and which pages its icons show and open.
 *
 * The class is in ui/assets_book/ShisanShisan.hpp.
 */
#include "ui/assets_book/ShisanShisan.hpp"

#include "common/heap.h"
#include "common/language.hpp"
#include "common/object_manager.hpp"
#include "common/sound_labels.hpp"

#include "game/game_state/game_state.hpp"

#include "system/sound/sound.hpp"

#include "ui/assets_book/shisan_shisan_background.hpp"
#include "ui/assets_book/ShisanMain.hpp"
#include "ui/assets_book/ShisanShisanIcon.hpp"

// --------------------
// DATA
// --------------------

/* The page's graphics file (a .bin of sprite files), by language (only the first is loaded). */
static const char *const s_gfx_paths[LANGUAGE_COUNT] = {
    /* LANGUAGE_ENGLISH */ "rom/console/ShisanShisan_Eng.bin",
    /* LANGUAGE_FRENCH */ "rom/console/ShisanShisan_Fre.bin",
    /* LANGUAGE_GERMAN */ "rom/console/ShisanShisan_Ger.bin",
    /* LANGUAGE_ITALIAN */ "rom/console/ShisanShisan_Ita.bin",
    /* LANGUAGE_SPANISH */ "rom/console/ShisanShisan_Spa.bin",
};

// --------------------
// FUNCTIONS
// --------------------

/* The background, the 18 icons, the return button and the assets panel. */
ShisanShisan::ShisanShisan(ShisanMain *screen, s32 page_arg)
    : ShisanBasePart(screen, page_arg, s_gfx_paths[LANGUAGE_ENGLISH])
{
    background = new ("ShisanShisan.cpp(43)") ShisanShisanBackground(this);
    icons = ShisanShisanIcon::array_create(this);
    return_button_create(1);
    panel = new (g_object_manager.pool[POOL_SUB_SHISAN_MAIN]) SubShisanMain;
}

ShisanShisan::~ShisanShisan()
{
    delete panel;
    delete[] icons;
    delete background;
}

/* The background and the 18 icons. */
void ShisanShisan::draw()
{
    int i;
    background->draw();
    for (i = 0; i < SHISAN_ICON_COUNT; i++) {
        icons[i].render();
    }
}

/* Leave the assets book. */
void ShisanShisan::back()
{
    screen_get()->back();
}

/* Page icon `index` was released: SEQ_DECIDE, then request its page (page, argument) from the
 * screen; the dog and the horse both open the pets tab. Only icons with a page get here
 * (ShisanShisanIcon::press), so the stock icons' cases never run. */
void ShisanShisan::page_open(int index)
{
    sound_play(SEQ_DECIDE, SOUND_VOICE_SE);
    switch (index) {
    case SHISAN_ICON_SHIPPED:
        screen_get()->request_page(SHISAN_PAGE_SHIPPED, 0);
        return;
    case SHISAN_ICON_COWS:
        screen_get()->request_page(SHISAN_PAGE_ANIMAL, SHISAN_ANIMAL_ARG_COWS);
        return;
    case SHISAN_ICON_SHEEP:
        screen_get()->request_page(SHISAN_PAGE_ANIMAL, SHISAN_ANIMAL_ARG_SHEEP);
        return;
    case SHISAN_ICON_CHICKENS:
        screen_get()->request_page(SHISAN_PAGE_ANIMAL, SHISAN_ANIMAL_ARG_CHICKENS);
        return;
    case SHISAN_ICON_DOG:
    case SHISAN_ICON_HORSE:
        screen_get()->request_page(SHISAN_PAGE_ANIMAL, SHISAN_ANIMAL_ARG_PETS);
        return;
    case SHISAN_ICON_MINERAL:
        screen_get()->request_page(SHISAN_PAGE_MINERAL, 0);
        return;
    case SHISAN_ICON_FISH:
        screen_get()->request_page(SHISAN_PAGE_FISH, 0);
        return;
    case SHISAN_ICON_INHABITANT:
        screen_get()->request_page(SHISAN_PAGE_INHABITANT, 0);
        return;
    case SHISAN_ICON_BALANCE_SHEET:
        screen_get()->request_page(SHISAN_PAGE_BALANCE_SHEET, 0);
        return;
    case SHISAN_ICON_BUILD:
        screen_get()->request_page(SHISAN_PAGE_BUILD, 0);
        return;
    case SHISAN_ICON_COOK:
        screen_get()->request_page(SHISAN_PAGE_COOK, 0);
        return;
    case SHISAN_ICON_FODDER:
        return;
    case SHISAN_ICON_BIRD_FEED:
        return;
    case SHISAN_ICON_PET_FOOD:
        return;
    }
}

/* Whether icon `index` has no page (the stock icons): a press on it makes no
 * sound. */
bool ShisanShisan::icon_has_no_page(int index)
{
    bool no_page;

    no_page = true;
    switch (index) {
    case SHISAN_ICON_BALANCE_SHEET:
    case SHISAN_ICON_COWS:
    case SHISAN_ICON_SHEEP:
    case SHISAN_ICON_CHICKENS:
    case SHISAN_ICON_DOG:
    case SHISAN_ICON_HORSE:
    case SHISAN_ICON_SHIPPED:
    case SHISAN_ICON_COOK:
    case SHISAN_ICON_FISH:
    case SHISAN_ICON_MINERAL:
    case SHISAN_ICON_INHABITANT:
    case SHISAN_ICON_BUILD:
        no_page = false;
        break;
    case SHISAN_ICON_FODDER:
    case SHISAN_ICON_BIRD_FEED:
    case SHISAN_ICON_PET_FOOD:
    case SHISAN_ICON_LUMBER:
    case SHISAN_ICON_MATERIAL_STONE:
    case SHISAN_ICON_GOLD_LUMBER:
        break;
    }
    return no_page;
}

/* Whether page `index` can be opened: the animal pages when the player has
 * their animals, the other pages when the screen has content for them. */
bool ShisanShisan::icon_page_available(int index)
{
    bool result;
    GameState *game_state;

    if (icon_has_no_page(index)) {
        return false;
    }
    game_state = GameState::instance();
    result = false;
    switch (index) {
    case SHISAN_ICON_COWS:
        if (game_state->has_animal(ANIMAL_CALF) || game_state->has_animal(ANIMAL_COW) ||
            game_state->has_animal(ANIMAL_COW_PREGNANT)) {
            result = true;
        }
        break;
    case SHISAN_ICON_SHEEP:
        if (game_state->has_animal(ANIMAL_LAMB) || game_state->has_animal(ANIMAL_SHEEP) ||
            game_state->has_animal(ANIMAL_SHEEP_NAKED) ||
            game_state->has_animal(ANIMAL_SHEEP_PREGNANT)) {
            result = true;
        }
        break;
    case SHISAN_ICON_CHICKENS:
        if (game_state->has_animal(ANIMAL_CHICK) || game_state->has_animal(ANIMAL_CHICKEN)) {
            result = true;
        }
        break;
    case SHISAN_ICON_DOG:
        result = game_state->has_animal(ANIMAL_DOG);
        break;
    case SHISAN_ICON_HORSE:
        result = game_state->has_animal(ANIMAL_HORSE);
        break;
    case SHISAN_ICON_SHIPPED:
        result = screen_get()->has_content(SHISAN_PAGE_SHIPPED);
        break;
    case SHISAN_ICON_MINERAL:
        result = screen_get()->has_content(SHISAN_PAGE_MINERAL);
        break;
    case SHISAN_ICON_FISH:
        result = screen_get()->has_content(SHISAN_PAGE_FISH);
        break;
    case SHISAN_ICON_BUILD:
        result = screen_get()->has_content(SHISAN_PAGE_BUILD);
        break;
    case SHISAN_ICON_COOK:
        result = screen_get()->has_content(SHISAN_PAGE_COOK);
        break;
    case SHISAN_ICON_BALANCE_SHEET:
    case SHISAN_ICON_INHABITANT:
        result = true;
        break;
    }
    return result;
}

/* Whether icon `index` is shown: the dog's and the horse's only when the player
 * has one, the others always. */
bool ShisanShisan::icon_shown(int index)
{
    GameState *game_state = GameState::instance();
    bool result = false;

    switch (index) {
    case SHISAN_ICON_DOG:
        result = game_state->has_animal(ANIMAL_DOG);
        break;
    case SHISAN_ICON_HORSE:
        result = game_state->has_animal(ANIMAL_HORSE);
        break;
    case SHISAN_ICON_BALANCE_SHEET:
    case SHISAN_ICON_COWS:
    case SHISAN_ICON_SHEEP:
    case SHISAN_ICON_CHICKENS:
    case SHISAN_ICON_SHIPPED:
    case SHISAN_ICON_COOK:
    case SHISAN_ICON_FISH:
    case SHISAN_ICON_MINERAL:
    case SHISAN_ICON_INHABITANT:
    case SHISAN_ICON_FODDER:
    case SHISAN_ICON_BIRD_FEED:
    case SHISAN_ICON_PET_FOOD:
    case SHISAN_ICON_BUILD:
    case SHISAN_ICON_LUMBER:
    case SHISAN_ICON_MATERIAL_STONE:
    case SHISAN_ICON_GOLD_LUMBER:
        result = true;
        break;
    }
    return result;
}
