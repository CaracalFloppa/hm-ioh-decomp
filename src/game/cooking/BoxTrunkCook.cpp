/* BoxTrunkCook.cpp: the cook console's trunk: the rucksack pages, the equipment page and the
 * storage pages a recipe's ingredients come from, the backdrop in the refrigerator's material and
 * the page-number digits.
 *
 * The class is in game/cooking/BoxTrunkCook.hpp. */
#include "game/cooking/BoxTrunkCook.hpp"

#include "common/game_stat_ids.hpp"
#include "common/heap.h"
#include "common/language.hpp"

#include "game/cooking/BoxCook.hpp"
#include "game/game_state/game_state.hpp"
#include "game/items/item_containers.hpp"

#include "system/filesystem/xbb_file.hpp"
#include "system/render/widget_list.hpp"
#include "system/sprite/cell.hpp"
#include "system/sprite/cell_files.hpp"
#include "system/sprite/sprite.hpp"

#include "ui/rucksack/BoxPage.hpp"
#include "ui/rucksack/BoxPageRuck.hpp"
#include "ui/rucksack/console_sprites.hpp"
#include "ui/rucksack/ConsoleArrow.hpp"
#include "ui/rucksack/ConsolePage.hpp"

// --------------------
// DATA
// --------------------

/* The refrigerator title's files, by language (only the first is loaded). */
static const char *const s_titles[LANGUAGE_COUNT] = {
    /* LANGUAGE_ENGLISH */ "rom/pics/console/bin/title_reizouko_Eng.NCBR",
    /* LANGUAGE_FRENCH */ "rom/pics/console/bin/title_reizouko_Fre.NCBR",
    /* LANGUAGE_GERMAN */ "rom/pics/console/bin/title_reizouko_Ger.NCBR",
    /* LANGUAGE_ITALIAN */ "rom/pics/console/bin/title_reizouko_Ita.NCBR",
    /* LANGUAGE_SPANISH */ "rom/pics/console/bin/title_reizouko_Spa.NCBR",
};

// --------------------
// FUNCTIONS
// --------------------

/* Constructor. The pages' sprites, the backdrop in the refrigerator's material, the title, then the
 * pages: the rucksack pages, the equipment page, the storage pages. */
BoxTrunkCook::BoxTrunkCook(ConsoleBase *console) : ConsoleTrunk(console, CONSOLE_TRUNK_UPPER)
{
    XbbTable *gfx_table;
    GameState *game_state;
    unsigned int ruck_page_count;
    unsigned int material;
    unsigned int count;
    unsigned int i;
    unsigned int j;

    owner = console;
    page_sprites[0] = equip_rucksack_sprite_create(2, 128, 64);
    page_sprites[1] = console_equip_title_sprite_create(2, 64, 16);
    gfx_table = static_cast<BoxBase *>(console_get())->gfx_table_get();
    material = GameState::instance()->stat_get(STAT_REFRIGERATOR_MATERIAL);
    backdrop = cell_create_data_animated(
        gfx_table->data_by_name(backdrop_file(material, CELL_FILE_TILES)),
        gfx_table->data_by_name(backdrop_file(material, CELL_FILE_PALETTE)),
        gfx_table->data_by_name(backdrop_file(material, CELL_FILE_CELLS)),
        gfx_table->data_by_name(backdrop_file(material, CELL_FILE_ANIMS)),
        backdrop_file(material, CELL_FILE_TILES), backdrop_file(material, CELL_FILE_PALETTE),
        backdrop_file(material, CELL_FILE_CELLS), backdrop_file(material, CELL_FILE_ANIMS), 128,
        96);
    backdrop->set_depth(3);

    title = sprite_create_screen(s_titles[LANGUAGE_ENGLISH],
                                 "rom/pics/console/bin/under_title00.NCLR", 64, 16, 0);
    title->set_depth(4);

    game_state = GameState::instance();
    ruck_page_count = game_state->stat_get(STAT_RUCKSACK_PAGES);
    count = storage_page_count(game_state->refrigerator_upgrade_level());
    page_array_create((ruck_page_count + count + 1) & 0xff);
    ruck_pages = BoxPageRuck::array_create(this, ruck_page_count & 0xff);
    for (i = 0; i < ruck_page_count; i++)
        page_append(&ruck_pages[i]);
    page_get(0)->cells_activate();

    equip_page = new ("BoxTrunkCook.cpp(112)") EquipPage(this);
    page_append(equip_page);

    storage_pages = BoxPage::array_create(this, count & 0xff);
    for (j = 0; j < count; j++)
        page_append(&storage_pages[j]);
    arrows_create(5, 48);
    digits_create();
}

BoxTrunkCook::~BoxTrunkCook()
{
    int i;

    for (i = 0; i < ARRAY_COUNT(digits); i++)
        Cell::release(digits[i], 0);
    delete[] storage_pages;
    delete equip_page;
    delete[] ruck_pages;
    for (i = 0; i < ARRAY_COUNT(page_sprites); i++)
        CellSprite::destroy(page_sprites[i]);
    Cell::release(backdrop, 1);
    CellSprite::destroy(title);
}

/* The page number, then the trunk. */
bool BoxTrunkCook::update()
{
    page_number_update();
    ConsoleTrunk::update();
    return true;
}

/* Draw the page number, "page/pages": within the rucksack pages, or past them within the
 * refrigerator's. Nothing on the equipment page, nor on a rucksack of one page. */
void BoxTrunkCook::page_number_update()
{
    unsigned int ruck_page_count;
    WidgetList *list;
    unsigned int current;
    unsigned int storage_page_total;

    current = page_index_get();
    ruck_page_count = GameState::instance()->stat_get(STAT_RUCKSACK_PAGES);

    if (current == ruck_page_count)
        return;
    if (current == 0 && ruck_page_count == 1)
        return;
    list = WidgetList::instance();
    list->add(digits[TRUNK_DIGIT_SLASH]);

    if (current < ruck_page_count) {
        current = (int)(current + 1) % 10;
        digits[TRUNK_DIGIT_PAGE_ONES]->sequence_set((unsigned short)current);
        digit_x_set(digits[TRUNK_DIGIT_PAGE_ONES], digit_x(TRUNK_DIGIT_PAGE_ONES, ruck_page_count));
        list->add(digits[TRUNK_DIGIT_PAGE_ONES]);
        digits[TRUNK_DIGIT_PAGES_ONES]->sequence_set((unsigned short)ruck_page_count);
        digit_x_set(digits[TRUNK_DIGIT_PAGES_ONES],
                    digit_x(TRUNK_DIGIT_PAGES_ONES, ruck_page_count));
        list->add(digits[TRUNK_DIGIT_PAGES_ONES]);
    } else {
        storage_page_total = page_count_get() - ruck_page_count - 1;
        current -= ruck_page_count;
        if (current >= TRUNK_TWO_DIGITS)
            list->add(digits[TRUNK_DIGIT_PAGE_TENS]);
        digits[TRUNK_DIGIT_PAGE_ONES]->sequence_set((unsigned short)(current % 10));
        digit_x_set(digits[TRUNK_DIGIT_PAGE_ONES],
                    digit_x(TRUNK_DIGIT_PAGE_ONES, storage_page_total));
        list->add(digits[TRUNK_DIGIT_PAGE_ONES]);
        if (storage_page_total >= TRUNK_TWO_DIGITS)
            list->add(digits[TRUNK_DIGIT_PAGES_TENS]);
        digits[TRUNK_DIGIT_PAGES_ONES]->sequence_set((unsigned short)(storage_page_total % 10));
        digit_x_set(digits[TRUNK_DIGIT_PAGES_ONES],
                    digit_x(TRUNK_DIGIT_PAGES_ONES, storage_page_total));
        list->add(digits[TRUNK_DIGIT_PAGES_ONES]);
    }
}

/* Create the five digit cells (tens, ones, the slash, tens, ones). */
void BoxTrunkCook::digits_create()
{
    for (u8 i = 0; i < TRUNK_DIGIT_COUNT; i++)
        digits[i] = console_page_digit_sprite(5, (short)digit_x(i, TRUNK_TWO_DIGITS), 0);
    digits[TRUNK_DIGIT_PAGE_TENS]->sequence_set(1);
    digits[TRUNK_DIGIT_PAGE_ONES]->sequence_set(1);
    digits[TRUNK_DIGIT_SLASH]->sequence_set(TRUNK_DIGIT_SLASH_CELL);
    digits[TRUNK_DIGIT_PAGES_TENS]->sequence_set(1);
    digits[TRUNK_DIGIT_PAGES_ONES]->sequence_set(1);
}

/* Turn the page; crossing between the rucksack and the storage pages switches
 * the console's source. */
void BoxTrunkCook::turn(int direction)
{
    int ruck_page_count;
    int page = page_index_get();
    ruck_page_count = GameState::instance()->stat_get(STAT_RUCKSACK_PAGES);
    if ((page == ruck_page_count && direction == CONSOLE_ARROW_NEXT) ||
        (page == 0 && direction == CONSOLE_ARROW_PREVIOUS)) {
        static_cast<BoxCook *>(console_get())->source_set(COOK_SOURCE_STORAGE);
    } else if ((page == page_count_get() - 1 && direction == CONSOLE_ARROW_NEXT) ||
               (page == ruck_page_count + 1 && direction == CONSOLE_ARROW_PREVIOUS)) {
        static_cast<BoxCook *>(console_get())->source_set(COOK_SOURCE_RUCKSACK);
    }
    ConsoleTrunk::turn(direction);
}

/* Show the first page of a CookSource. */
void BoxTrunkCook::select_page(int source)
{
    switch (source) {
    case COOK_SOURCE_RUCKSACK:
        page_select(0);
        break;
    case COOK_SOURCE_STORAGE:
        page_select((GameState::instance()->stat_get(STAT_RUCKSACK_PAGES) + 1) & 0xff);
        break;
    }
}

CellSprite *BoxTrunkCook::page_sprite_get(int index)
{
    return page_sprites[index];
}

Cell *BoxTrunkCook::backdrop_get()
{
    return backdrop;
}

CellSprite *BoxTrunkCook::title_get()
{
    return title;
}

/* The backdrop's cell files by the refrigerator's material (STAT_REFRIGERATOR_MATERIAL). */
static const char *s_backdrop_files[MATERIAL_COUNT][CELL_FILE_KIND_COUNT] = {
    /* MATERIAL_LUMBER */
    {"cook02_box_wood.NCBR", "cook02_box_wood.NCLR", "cook02_box_wood.NCER",
     "cook02_box_wood.NANR"},
    /* MATERIAL_STONE */
    {"cook02_box_stone.NCBR", "cook02_box_stone.NCLR", "cook02_box_stone.NCER",
     "cook02_box_stone.NANR"},
    /* MATERIAL_GOLD */
    {"cook02_box_gold.NCBR", "cook02_box_gold.NCLR", "cook02_box_gold.NCER",
     "cook02_box_gold.NANR"},
    /* MATERIAL_MYTHIC_STONE */
    {"cook02_box_sage.NCBR", "cook02_box_sage.NCLR", "cook02_box_sage.NCER",
     "cook02_box_sage.NANR"},
};

/* Backdrop file `file` (a CellFileKind) of refrigerator material `material`. */
const char *BoxTrunkCook::backdrop_file(int material, CellFileKind file)
{
    return s_backdrop_files[material][file];
}

/* Put digit cell `cell` at x `x`. */
void BoxTrunkCook::digit_x_set(Cell *cell, int x)
{
    cell->x = x << FX32_SHIFT;
}

/* The x of page-count digit `index` (a TrunkCookDigit). With a one-digit count the digits stand
 * half a digit further left; the slash stays. */
int BoxTrunkCook::digit_x(int index, unsigned int count)
{
    int value = index * TRUNK_DIGIT_WIDTH + TRUNK_DIGITS_X;

    if (count < TRUNK_TWO_DIGITS && index != TRUNK_DIGIT_SLASH)
        value -= TRUNK_DIGIT_ONE_SHIFT;
    return value;
}
