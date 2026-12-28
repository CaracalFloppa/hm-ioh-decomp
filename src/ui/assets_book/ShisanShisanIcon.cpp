/* ShisanShisanIcon.cpp: the page icons of the asset list (shisan) page of the assets book: one icon
 * per ShisanIcon with its count; a page icon is pressed in while held and opens its page when
 * released.
 *
 * The class is in ui/assets_book/ShisanShisanIcon.hpp.
 */
#include "ui/assets_book/ShisanShisanIcon.hpp"

#include "common/game_stat_ids.hpp"
#include "common/heap.h"
#include "common/sound_labels.hpp"

#include "game/game_state/game_state.hpp"

#include "system/input/TouchManager.hpp"
#include "system/sound/sound.hpp"
#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/sprite.hpp"
#include "system/text/Font.hpp"
#include "system/text/FontManager.hpp"

#include "ui/assets_book/shisan_touch_keys.hpp"
#include "ui/assets_book/ShisanBasePart.hpp"
#include "ui/assets_book/ShisanBuild.hpp"
#include "ui/assets_book/ShisanShisan.hpp"

// --------------------
// DATA
// --------------------

/* The icons' x and y. */
static const u8 s_icon_x[SHISAN_ICON_COUNT] = {
    /* SHISAN_ICON_BALANCE_SHEET */ 8,
    /* SHISAN_ICON_COWS */ 8,
    /* SHISAN_ICON_SHEEP */ 72,
    /* SHISAN_ICON_CHICKENS */ 8,
    /* SHISAN_ICON_DOG */ 8,
    /* SHISAN_ICON_HORSE */ 32,
    /* SHISAN_ICON_SHIPPED */ 8,
    /* SHISAN_ICON_COOK */ 8,
    /* SHISAN_ICON_FISH */ 8,
    /* SHISAN_ICON_MINERAL */ 8,
    /* SHISAN_ICON_INHABITANT */ 136,
    /* SHISAN_ICON_FODDER */ 136,
    /* SHISAN_ICON_BIRD_FEED */ 136,
    /* SHISAN_ICON_PET_FOOD */ 136,
    /* SHISAN_ICON_BUILD */ 136,
    /* SHISAN_ICON_LUMBER */ 136,
    /* SHISAN_ICON_MATERIAL_STONE */ 136,
    /* SHISAN_ICON_GOLD_LUMBER */ 136,
};
static const u8 s_icon_y[SHISAN_ICON_COUNT] = {
    /* SHISAN_ICON_BALANCE_SHEET */ 48,
    /* SHISAN_ICON_COWS */ 88,
    /* SHISAN_ICON_SHEEP */ 88,
    /* SHISAN_ICON_CHICKENS */ 72,
    /* SHISAN_ICON_DOG */ 104,
    /* SHISAN_ICON_HORSE */ 104,
    /* SHISAN_ICON_SHIPPED */ 120,
    /* SHISAN_ICON_COOK */ 136,
    /* SHISAN_ICON_FISH */ 152,
    /* SHISAN_ICON_MINERAL */ 168,
    /* SHISAN_ICON_INHABITANT */ 48,
    /* SHISAN_ICON_FODDER */ 88,
    /* SHISAN_ICON_BIRD_FEED */ 72,
    /* SHISAN_ICON_PET_FOOD */ 104,
    /* SHISAN_ICON_BUILD */ 120,
    /* SHISAN_ICON_LUMBER */ 136,
    /* SHISAN_ICON_MATERIAL_STONE */ 152,
    /* SHISAN_ICON_GOLD_LUMBER */ 168,
};

// --------------------
// FUNCTIONS
// --------------------

ShisanShisanIcon::ShisanShisanIcon()
{
    shown = false;
    available = false;
    pressed = 0;
}

ShisanShisanIcon::~ShisanShisanIcon()
{
    if (shown) {
        CellSprite::destroy(sprite);
    }
}

/* A press on an available page's icon presses it in. An icon whose page has nothing to show yet
 * gives the cancel sound; a stock icon has no page and does nothing. */
void ShisanShisanIcon::press()
{
    if (!press_gate()) {
        return;
    }
    if (available) {
        pressed = true;
        sound_play(SEQ_TOUCH, SOUND_VOICE_SE);
        sprite->rect.y = (u8)(y + 1);
        return;
    }
    if (page->icon_has_no_page(index)) {
        return;
    }
    sound_play(SEQ_CANCEL, SOUND_VOICE_SE);
}

/* The touch left the icon; let it back up. */
void ShisanShisanIcon::outside()
{
    if (!pressed) {
        return;
    }
    pressed = false;
    sprite->rect.y = y;
}

/* Released on the icon; open its page and let it back up. */
void ShisanShisanIcon::not_touching()
{
    if (!pressed) {
        return;
    }
    pressed = false;
    page->page_open(index);
    sprite->rect.y = y;
}

/* Render a shown icon. */
void ShisanShisanIcon::render()
{
    if (!shown) {
        return;
    }
    BillboardDrawList::instance()->submit(sprite);
}

/* The 18 icons of `page`. */
ShisanShisanIcon *ShisanShisanIcon::array_create(ShisanShisan *page)
{
    int i;
    ShisanShisanIcon *icons = new ("ShisanShisanIcon.cpp(135)") ShisanShisanIcon[SHISAN_ICON_COUNT];
    for (i = 0; i < SHISAN_ICON_COUNT; i++) {
        icons[i].init(page, i);
    }
    return icons;
}

/* The icons' tiles and palettes. */
static const char *s_icon_tiles[SHISAN_ICON_COUNT] = {
    /* SHISAN_ICON_BALANCE_SHEET */ "shisan_icon_money.NCBR",
    /* SHISAN_ICON_COWS */ "shisan_icon_cow.NCBR",
    /* SHISAN_ICON_SHEEP */ "shisan_icon_sheep.NCBR",
    /* SHISAN_ICON_CHICKENS */ "shisan_icon_hen.NCBR",
    /* SHISAN_ICON_DOG */ "shisan_icon_dog.NCBR",
    /* SHISAN_ICON_HORSE */ "shisan_icon_horse.NCBR",
    /* SHISAN_ICON_SHIPPED */ "shisan_icon_syukkabako.NCBR",
    /* SHISAN_ICON_COOK */ "shisan_icon_cooking.NCBR",
    /* SHISAN_ICON_FISH */ "shisan_icon_fishing.NCBR",
    /* SHISAN_ICON_MINERAL */ "shisan_icon_ore.NCBR",
    /* SHISAN_ICON_INHABITANT */ "shisan_icon_resident.NCBR",
    /* SHISAN_ICON_FODDER */ "shisan_icon_fodder.NCBR",
    /* SHISAN_ICON_BIRD_FEED */ "shisan_icon_henfood.NCBR",
    /* SHISAN_ICON_PET_FOOD */ "shisan_icon_petfood.NCBR",
    /* SHISAN_ICON_BUILD */ "shisan_icon_zouchiku.NCBR",
    /* SHISAN_ICON_LUMBER */ "shisan_icon_timber_material.NCBR",
    /* SHISAN_ICON_MATERIAL_STONE */ "shisan_icon_stone_material.NCBR",
    /* SHISAN_ICON_GOLD_LUMBER */ "shisan_icon_gold_material.NCBR",
};
static const char *s_icon_palettes[SHISAN_ICON_COUNT] = {
    /* SHISAN_ICON_BALANCE_SHEET */ "shisan_icon_money.NCLR",
    /* SHISAN_ICON_COWS */ "shisan_icon_cow.NCLR",
    /* SHISAN_ICON_SHEEP */ "shisan_icon_sheep.NCLR",
    /* SHISAN_ICON_CHICKENS */ "shisan_icon_hen.NCLR",
    /* SHISAN_ICON_DOG */ "shisan_icon_dog.NCLR",
    /* SHISAN_ICON_HORSE */ "shisan_icon_horse.NCLR",
    /* SHISAN_ICON_SHIPPED */ "shisan_icon_syukkabako.NCLR",
    /* SHISAN_ICON_COOK */ "shisan_icon_cooking.NCLR",
    /* SHISAN_ICON_FISH */ "shisan_icon_fishing.NCLR",
    /* SHISAN_ICON_MINERAL */ "shisan_icon_ore.NCLR",
    /* SHISAN_ICON_INHABITANT */ "shisan_icon_resident.NCLR",
    /* SHISAN_ICON_FODDER */ "shisan_icon_fodder.NCLR",
    /* SHISAN_ICON_BIRD_FEED */ "shisan_icon_henfood.NCLR",
    /* SHISAN_ICON_PET_FOOD */ "shisan_icon_petfood.NCLR",
    /* SHISAN_ICON_BUILD */ "shisan_icon_zouchiku.NCLR",
    /* SHISAN_ICON_LUMBER */ "shisan_icon_timber_material.NCLR",
    /* SHISAN_ICON_MATERIAL_STONE */ "shisan_icon_stone_material.NCLR",
    /* SHISAN_ICON_GOLD_LUMBER */ "shisan_icon_gold_material.NCLR",
};

/* Icon `index` of `page`: shown as ShisanShisan::icon_shown says, with its sprite, its
 * count and its touch row. */
void ShisanShisanIcon::init(ShisanShisan *page, int index)
{
    XbbTable *gfx_table;

    this->page = page;
    this->index = index;
    if (!(shown = this->page->icon_shown(index))) {
        return;
    }
    gfx_table = this->page->gfx_table_get();
    y = s_icon_y[this->index] + 8;
    sprite = sprite_create_screen_named(
        gfx_table->data_by_name(s_icon_tiles[this->index]),
        gfx_table->data_by_name(s_icon_palettes[this->index]), (s_icon_x[this->index] + 8) & 0xff,
        y, s_icon_tiles[this->index], s_icon_palettes[this->index], 0, 0);
    sprite->set_depth(1);
    number_draw();
    available = this->page->icon_page_available(this->index);
    this->page->touch_get()->row_add(this, s_icon_x[this->index], s_icon_y[this->index], 16, 16,
                                     SHISAN_TOUCH_KEY_BUTTON);
}

/* The figure to the right of the icon: the money, an animal count, a page's entries, the buildings'
 * average or a stock; the dog and the horse have none. */
void ShisanShisanIcon::number_draw()
{
    GameState *game_state;
    FontManager *fonts;
    int index;

    page->screen_get();
    fonts = page->fonts_get();
    index = this->index;
    game_state = GameState::instance();
    switch (index) {
    case SHISAN_ICON_BALANCE_SHEET:
        fonts->add_number(game_state->money, (s_icon_x[SHISAN_ICON_BALANCE_SHEET] + 96) & 0xff,
                          s_icon_y[SHISAN_ICON_BALANCE_SHEET], 1, 1, FONT_MENU_YELLOW);
        break;
    case SHISAN_ICON_COWS:
        fonts->add_number(game_state->animal_category_count(ANIMAL_CALF),
                          (s_icon_x[SHISAN_ICON_COWS] + 32) & 0xff, s_icon_y[SHISAN_ICON_COWS], 1,
                          1, FONT_MENU_YELLOW);
        break;
    case SHISAN_ICON_SHEEP:
        fonts->add_number(game_state->animal_category_count(ANIMAL_LAMB),
                          (s_icon_x[SHISAN_ICON_SHEEP] + 32) & 0xff, s_icon_y[SHISAN_ICON_SHEEP], 1,
                          1, FONT_MENU_YELLOW);
        break;
    case SHISAN_ICON_CHICKENS:
        fonts->add_number(game_state->animal_category_count(ANIMAL_CHICK),
                          (s_icon_x[SHISAN_ICON_CHICKENS] + 32) & 0xff,
                          s_icon_y[SHISAN_ICON_CHICKENS], 1, 1, FONT_MENU_YELLOW);
        break;
    case SHISAN_ICON_SHIPPED:
        fonts->add_number(game_state->shipping_kinds(), (s_icon_x[SHISAN_ICON_SHIPPED] + 40) & 0xff,
                          s_icon_y[SHISAN_ICON_SHIPPED], 1, 1, FONT_MENU_YELLOW);
        break;
    case SHISAN_ICON_COOK:
        fonts->add_number(game_state->recipes_known_count(),
                          (s_icon_x[SHISAN_ICON_COOK] + 40) & 0xff, s_icon_y[SHISAN_ICON_COOK], 1,
                          1, FONT_MENU_YELLOW);
        break;
    case SHISAN_ICON_FISH:
        fonts->add_number(game_state->fish_species_caught(),
                          (s_icon_x[SHISAN_ICON_FISH] + 40) & 0xff, s_icon_y[SHISAN_ICON_FISH], 1,
                          1, FONT_MENU_YELLOW);
        break;
    case SHISAN_ICON_MINERAL:
        fonts->add_number(game_state->minerals_dug_kinds(),
                          (s_icon_x[SHISAN_ICON_MINERAL] + 40) & 0xff,
                          s_icon_y[SHISAN_ICON_MINERAL], 1, 1, FONT_MENU_YELLOW);
        break;
    case SHISAN_ICON_INHABITANT:
        fonts->add_number(game_state->inhabitants_come_count(),
                          (s_icon_x[SHISAN_ICON_INHABITANT] + 56) & 0xff,
                          s_icon_y[SHISAN_ICON_INHABITANT], 1, 1, FONT_MENU_YELLOW);
        break;
    case SHISAN_ICON_FODDER:
        fonts->add_number(game_state->stat_get(STAT_FODDER_STORED),
                          (s_icon_x[SHISAN_ICON_FODDER] + 56) & 0xff, s_icon_y[SHISAN_ICON_FODDER],
                          1, 1, FONT_MENU_YELLOW);
        break;
    case SHISAN_ICON_BIRD_FEED:
        fonts->add_number(game_state->stat_get(STAT_BIRD_FEED_STORED),
                          (s_icon_x[SHISAN_ICON_BIRD_FEED] + 56) & 0xff,
                          s_icon_y[SHISAN_ICON_BIRD_FEED], 1, 1, FONT_MENU_YELLOW);
        break;
    case SHISAN_ICON_PET_FOOD:
        fonts->add_number(game_state->stat_get(STAT_PET_FOOD_STORED),
                          (s_icon_x[SHISAN_ICON_PET_FOOD] + 56) & 0xff,
                          s_icon_y[SHISAN_ICON_PET_FOOD], 1, 1, FONT_MENU_YELLOW);
        break;
    case SHISAN_ICON_BUILD:
        fonts->add_number(ShisanBuild::level_average(), (s_icon_x[SHISAN_ICON_BUILD] + 56) & 0xff,
                          s_icon_y[SHISAN_ICON_BUILD], 1, 1, FONT_MENU_YELLOW);
        break;
    case SHISAN_ICON_LUMBER:
        fonts->add_number(game_state->stat_get(STAT_LUMBER_STORED),
                          (s_icon_x[SHISAN_ICON_LUMBER] + 56) & 0xff, s_icon_y[SHISAN_ICON_LUMBER],
                          1, 1, FONT_MENU_YELLOW);
        break;
    case SHISAN_ICON_MATERIAL_STONE:
        fonts->add_number(game_state->stat_get(STAT_MATERIAL_STONE_STORED),
                          (s_icon_x[SHISAN_ICON_MATERIAL_STONE] + 56) & 0xff,
                          s_icon_y[SHISAN_ICON_MATERIAL_STONE], 1, 1, FONT_MENU_YELLOW);
        break;
    case SHISAN_ICON_GOLD_LUMBER:
        fonts->add_number(game_state->stat_get(STAT_GOLD_LUMBER_STORED),
                          (s_icon_x[SHISAN_ICON_GOLD_LUMBER] + 56) & 0xff,
                          s_icon_y[SHISAN_ICON_GOLD_LUMBER], 1, 1, FONT_MENU_YELLOW);
        break;
    }
}
