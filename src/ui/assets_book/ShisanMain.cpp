/* ShisanMain.cpp: the assets book (shisan): the object that holds the current assets book page,
 * builds the page for a page request behind a fade, and owns the page menu and the screen fonts.
 *
 * The class is in ui/assets_book/ShisanMain.hpp.
 */
#include "ui/assets_book/ShisanMain.hpp"

#include "common/game_stat_ids.hpp"
#include "common/heap.h"
#include "common/types.h"

#include "game/development/SubExtension.hpp"
#include "game/field/Game.hpp"
#include "game/field/scene_request.hpp"
#include "game/game_state/game_state.hpp"
#include "game/player/PlayerUser.hpp"

#include "system/input/TouchManager.hpp"
#include "system/sprite/brightness_fade.hpp"
#include "system/sprite/cell.hpp"
#include "system/sprite/sprite_types.hpp"
#include "system/text/FontManager.hpp"

#include "ui/assets_book/ShisanAnimal.hpp"
#include "ui/assets_book/ShisanBasePart.hpp"
#include "ui/assets_book/ShisanBuild.hpp"
#include "ui/assets_book/ShisanBuildCard.hpp"
#include "ui/assets_book/ShisanCook.hpp"
#include "ui/assets_book/ShisanFish.hpp"
#include "ui/assets_book/ShisanInhabitant.hpp"
#include "ui/assets_book/ShisanMenu.hpp"
#include "ui/assets_book/ShisanMineral.hpp"
#include "ui/assets_book/ShisanShisanIcon.hpp"
#include "ui/assets_book/ShisanSyukkaLabel.hpp"
#include "ui/assets_book/ShisanSyushi.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* No page yet; SHISAN_MODE_BOOK makes the page menu, and every mode requests its
 * first page. Missing fonts are made here. */
ShisanMain::ShisanMain(FieldScene *owner, ShisanMode mode, FontManager *fonts, s32 cook_page_arg)
{
    this->mode = mode;
    this->owner = owner;
    row_index = 0xff;
    page_kind = -1;
    page = 0;
    fade = SHISAN_FADE_IDLE;
    if (fonts == 0) {
        owns_fonts = 1;
        this->fonts = new ("ShisanMain.cpp(58)") FontManager;
    } else {
        owns_fonts = 0;
        this->fonts = fonts;
    }
    if (this->mode == SHISAN_MODE_BOOK) {
        menu = new ("ShisanMain.cpp(67)") ShisanMenu(this);
    } else {
        menu = 0;
    }
    switch (this->mode) {
    case SHISAN_MODE_BOOK:
        request = SHISAN_REQUEST_NONE;
        next_page_kind = SHISAN_PAGE_SHISAN;
        page_arg = 0;
        break;
    case SHISAN_MODE_CHICKENS:
        request = SHISAN_REQUEST_RELEASED;
        next_page_kind = SHISAN_PAGE_ANIMAL;
        page_arg = SHISAN_ANIMAL_ARG_CHICKENS;
        break;
    case SHISAN_MODE_COWS:
        request = SHISAN_REQUEST_RELEASED;
        next_page_kind = SHISAN_PAGE_ANIMAL;
        page_arg = SHISAN_ANIMAL_ARG_COWS;
        break;
    case SHISAN_MODE_SHEEP:
        request = SHISAN_REQUEST_RELEASED;
        next_page_kind = SHISAN_PAGE_ANIMAL;
        page_arg = SHISAN_ANIMAL_ARG_SHEEP;
        break;
    case SHISAN_MODE_COOK:
        request = SHISAN_REQUEST_RELEASED;
        next_page_kind = SHISAN_PAGE_COOK;
        page_arg = cook_page_arg;
        break;
    }
    page_build();
}

ShisanMain::~ShisanMain()
{
    delete page;
    delete menu;
    if (owns_fonts) {
        delete fonts;
    }
}

/* Change pages behind a fade (ShisanFade), then update the page menu and the page. */
bool ShisanMain::update()
{
    switch (fade) {
    case SHISAN_FADE_IDLE:
        break;
    case SHISAN_FADE_BUILD:
        if (brightness_fade_active(1))
            break;
        if (brightness_fade_active(0))
            break;
        page_build();
        menu->active_set(0);
        page->touch_get()->enabled_set(0);
        fade = SHISAN_FADE_IN;
        break;
    case SHISAN_FADE_IN:
        brightness_fade_start(BRIGHTNESS_FADE_FROM_BLACK, 4, 1);
        brightness_fade_start(BRIGHTNESS_FADE_FROM_BLACK, 4, 0);
        fade = SHISAN_FADE_WAIT;
        break;
    case SHISAN_FADE_WAIT:
        if (brightness_fade_active(1))
            break;
        if (brightness_fade_active(0))
            break;
        menu->active_set(1);
        page->touch_get()->enabled_set(1);
        fade = SHISAN_FADE_IDLE;
        break;
    }
    if (menu != 0)
        menu->update();
    page->update();
    return true;
}

/* Render the page menu, the page and the fonts. */
void ShisanMain::render()
{
    if (menu != 0) {
        menu->render();
    }
    page->draw();
    if (owns_fonts) {
        fonts->draw_all();
    }
}

/* Release the page's selection: touch on again and the list's cursor off its row; the cooking page
 * also clears the recipe panel. */
void ShisanMain::release_page()
{
    request = SHISAN_REQUEST_RELEASED;
    switch (mode) {
    case SHISAN_MODE_CHICKENS:
    case SHISAN_MODE_COWS:
    case SHISAN_MODE_SHEEP:
        row_index = 0xff;
        static_cast<ShisanAnimal *>(page)->release_selection();
        break;
    case SHISAN_MODE_COOK:
        static_cast<ShisanCook *>(page)->release_selection();
        break;
    }
}

/* An animal was chosen: `row` is its GameState::animals index. */
void ShisanMain::row_index_set(int row)
{
    row_index = row;
    request = SHISAN_REQUEST_ROW_CHOSEN;
}

/* A recipe was chosen: `value` is its item id. */
void ShisanMain::row_value_set(int value)
{
    row_value = value;
    request = SHISAN_REQUEST_ROW_CHOSEN;
}

/* Replace the page with page `next_page_kind`. */
void ShisanMain::page_build()
{
    if (page != 0) {
        delete page;
        fonts->deactivate_all();
        fonts->remove_inactive();
    }
    if (menu != 0)
        menu->page_select(next_page_kind);
    switch (next_page_kind) {
    case SHISAN_PAGE_SHISAN:
        page = new ("ShisanMain.cpp(298)") ShisanShisan(this, page_arg);
        break;
    case SHISAN_PAGE_COOK:
        page = new ("ShisanMain.cpp(302)") ShisanCook(this, page_arg);
        break;
    case SHISAN_PAGE_BALANCE_SHEET:
        page = new ("ShisanMain.cpp(306)") ShisanSyushi(this, page_arg);
        break;
    case SHISAN_PAGE_SHIPPED:
        page = new ("ShisanMain.cpp(310)") ShisanSyukka(this, page_arg);
        break;
    case SHISAN_PAGE_ANIMAL:
        page = new ("ShisanMain.cpp(314)") ShisanAnimal(this, page_arg);
        break;
    case SHISAN_PAGE_MINERAL:
        page = new ("ShisanMain.cpp(318)") ShisanMineral(this, page_arg);
        break;
    case SHISAN_PAGE_FISH:
        page = new ("ShisanMain.cpp(322)") ShisanFish(this, page_arg);
        break;
    case SHISAN_PAGE_INHABITANT:
        page = new ("ShisanMain.cpp(326)") ShisanInhabitant(this, page_arg);
        break;
    case SHISAN_PAGE_BUILD:
        page = new ("ShisanMain.cpp(330)") ShisanBuild(this, page_arg);
        break;
    }
    page_kind = next_page_kind;
}

/* The back button: input off, the field's menu bar closed and unlocked, then the scene change: to
 * the HUD in the open field, or back to the festival's or tutorial's title card when a scripted
 * field mode runs. */
void ShisanMain::back()
{
    int committed;
    int param;

    menu->active_set(0);
    page->touch_get()->enabled_set(0);
    owner->player->menu_close_and_unlock();
    if (owner->field_mode == FIELD_MODE_NONE) {
        SceneRequest::begin(SCENE_HUD, 1);
        return;
    }
    committed = SceneRequest::committed_page();
    param = SceneRequest::committed_title();
    SceneRequest::submit(SCENE_SUB_EVENT, committed, param, 1);
}

/* Whether page `page` has anything to show (the asset list, the balance sheet
 * and the inhabitants always do). */
bool ShisanMain::has_content(int page)
{
    bool result = false;

    switch (page) {
    case SHISAN_PAGE_COOK:
        result = has_cooking();
        break;
    case SHISAN_PAGE_FISH:
        result = has_fish();
        break;
    case SHISAN_PAGE_MINERAL:
        result = mining_lesson_given();
        break;
    case SHISAN_PAGE_ANIMAL:
        result = has_animals();
        break;
    case SHISAN_PAGE_SHIPPED:
        result = has_shipping();
        break;
    case SHISAN_PAGE_BUILD:
        result = has_buildings();
        break;
    case SHISAN_PAGE_SHISAN:
    case SHISAN_PAGE_BALANCE_SHEET:
    case SHISAN_PAGE_INHABITANT:
        result = true;
        break;
    }
    return result;
}

/* Whether the player has any animal. */
bool ShisanMain::has_animals()
{
    GameState *game = GameState::instance();

    if (game->has_animal(ANIMAL_CHICK) || game->has_animal(ANIMAL_CHICKEN) ||
        game->has_animal(ANIMAL_CALF) || game->has_animal(ANIMAL_COW) ||
        game->has_animal(ANIMAL_COW_PREGNANT) || game->has_animal(ANIMAL_LAMB) ||
        game->has_animal(ANIMAL_SHEEP) || game->has_animal(ANIMAL_SHEEP_NAKED) ||
        game->has_animal(ANIMAL_SHEEP_PREGNANT) || game->has_animal(ANIMAL_DOG) ||
        game->has_animal(ANIMAL_HORSE)) {
        return true;
    }
    return false;
}

bool ShisanMain::has_cooking()
{
    return GameState::instance()->stat_get(STAT_KITCHEN_OWNED) != 0;
}

bool ShisanMain::has_shipping()
{
    return GameState::instance()->shipping_total() != 0;
}

/* The ore page's test: STAT_MINING_LESSON_GIVEN, which the mining lesson (Script.bin 831,
 * EVENT_ABOUT_MINES) sets with STAT_ABOUT_MINES_SEEN at its end. */
bool ShisanMain::mining_lesson_given()
{
    return GameState::instance()->stat_get(STAT_MINING_LESSON_GIVEN) != 0;
}

bool ShisanMain::has_fish()
{
    return GameState::instance()->fish_species_caught() != 0;
}

bool ShisanMain::has_buildings()
{
    return ShisanBuild::level_average() != 0;
}

void ShisanMain::touch_enabled_set(bool enabled)
{
    page->touch_get()->enabled_set(enabled);
}

u8 ShisanMain::request_get()
{
    return request;
}

u8 ShisanMain::row_index_get()
{
    return row_index;
}

s16 ShisanMain::row_value_get()
{
    return row_value;
}

u8 ShisanMain::mode_get()
{
    return mode;
}

FontManager *ShisanMain::fonts_get()
{
    return fonts;
}

/* Request page `page` with `page_arg`: fade out, input off; update builds it
 * once the fade is done. */
void ShisanMain::request_page(int page, s32 page_arg)
{
    next_page_kind = page;
    this->page_arg = page_arg;
    brightness_fade_start(BRIGHTNESS_FADE_TO_BLACK, 4, 1);
    brightness_fade_start(BRIGHTNESS_FADE_TO_BLACK, 4, 0);
    fade = SHISAN_FADE_BUILD;
    menu->active_set(0);
    this->page->touch_get()->enabled_set(0);
}

void ShisanMain::request_set(u8 request)
{
    this->request = request;
}

/* The screen's page is the cooking page (SHISAN_MODE_COOK):
 * lend it the cooking screen's recipe panel. */
void ShisanMain::panel_set(SubRecipe *panel)
{
    static_cast<ShisanCook *>(page)->panel_set(panel);
}

/* The cooking page's menu position. */
int ShisanMain::page_arg_make()
{
    return static_cast<ShisanCook *>(page)->page_arg_make();
}
