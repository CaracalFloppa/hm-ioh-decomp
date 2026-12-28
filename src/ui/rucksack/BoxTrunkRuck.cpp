/* BoxTrunkRuck.cpp: the rucksack trunk: the rucksack pages, optionally followed by an equipment
 * page, and the page-number digits.
 *
 * The class is in ui/rucksack/BoxTrunkRuck.hpp. */
#include "ui/rucksack/BoxTrunkRuck.hpp"

#include "common/game_stat_ids.hpp"
#include "common/heap.h"
#include "common/types.h"

#include "game/game_state/game_state.hpp"

#include "system/render/widget_list.hpp"
#include "system/sprite/cell.hpp"
#include "system/sprite/sprite.hpp"
#include "system/sprite/sprite_types.hpp"

#include "ui/rucksack/BoxPageRuck.hpp"
#include "ui/rucksack/console_sprites.hpp"
#include "ui/rucksack/ConsoleBase.hpp"
#include "ui/rucksack/ConsolePage.hpp"
#include "ui/rucksack/ConsoleTrunk.hpp"
#include "ui/rucksack/equip_page.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* Constructor; `with_equip` adds the equipment page. */
BoxTrunkRuck::BoxTrunkRuck(ConsoleBase *console, int with_equip)
    : ConsoleTrunk(console, CONSOLE_TRUNK_UPPER)
{
    unsigned char count;
    int i;

    title = 0;
    equip_page = 0;
    page_sprite = equip_rucksack_sprite_create(2, 128, 64);

    count = (unsigned char)GameState::instance()->stat_get(STAT_RUCKSACK_PAGES);
    if (count < 2) {
        page_digits[0] = 0;
    } else {
        page_digits_create();
    }

    page_array_create(count);
    ruck_pages = BoxPageRuck::array_create(this, count);

    for (i = 0; i < count; i++) {
        page_append(&ruck_pages[i]);
    }

    page_get(0)->cells_activate();
    if (with_equip != 0)
        equip_add();
    arrows_create(5, 48);
}

BoxTrunkRuck::~BoxTrunkRuck()
{
    if (page_digits[0] != 0) {
        for (int i = 0; i < ARRAY_COUNT(page_digits); i++)
            Cell::release(page_digits[i], 0);
    }
    if (equip_page != 0) {
        CellSprite::destroy(title);
        delete equip_page;
    }
    delete[] ruck_pages;
    CellSprite::destroy(page_sprite);
}

/* Add the equipment page after the rucksack pages. */
void BoxTrunkRuck::equip_add()
{
    title = console_equip_title_sprite_create(2, 64, 16);
    page_array_resize(1);
    equip_page = new ("BoxTrunkRuck.cpp(111)") EquipPage(this);
    page_append(equip_page);
}

/* Show the page's number in the digits. */
void BoxTrunkRuck::page_digits_show(u8 value)
{
    int i;

    if (page_digits[0] == 0) {
        return;
    }
    page_digits[0]->sequence_set(value);
    for (i = 0; i < ARRAY_COUNT(page_digits); i++) {
        WidgetList::instance()->add(page_digits[i]);
    }
}

/* Create the digits: the page, the slash and the page count. */
void BoxTrunkRuck::page_digits_create()
{
    for (u8 i = 0; i < ARRAY_COUNT(page_digits); i++)
        page_digits[i] = console_page_digit_sprite(5, (short)digit_x(i), 0);
    page_digits[RUCK_DIGIT_SLASH]->sequence_set(PAGE_DIGIT_SEQ_SLASH);
    page_digits[RUCK_DIGIT_PAGES]->sequence_set(
        (unsigned short)GameState::instance()->stat_get(STAT_RUCKSACK_PAGES));
}

/* The rucksack pages' sprite. */
CellSprite *BoxTrunkRuck::page_sprite_get()
{
    return page_sprite;
}

/* The equipment page's title. */
CellSprite *BoxTrunkRuck::title_get()
{
    return title;
}

/* The x of digit `index`. */
int BoxTrunkRuck::digit_x(int index)
{
    int x = 132;
    switch (index) {
    case RUCK_DIGIT_PAGE:
        break;
    case RUCK_DIGIT_SLASH:
        x += 12;
        break;
    case RUCK_DIGIT_PAGES:
        x += 24;
        break;
    }
    return x;
}
