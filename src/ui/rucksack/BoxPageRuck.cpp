/* BoxPageRuck.cpp: the rucksack page: twelve rucksack cells of one rucksack page, of the kind the
 * console shows.
 *
 * The class is in ui/rucksack/BoxPageRuck.hpp.
 */
#include "ui/rucksack/BoxPageRuck.hpp"

#include "common/heap.h"

#include "game/cooking/BoxItemCookRuck.hpp"
#include "game/cooking/BoxTrunkCook.hpp"
#include "game/items/item_containers.hpp"
#include "game/items/item_stack.hpp"

#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/sprite.hpp"

#include "ui/rucksack/BoxItemRuck.hpp"
#include "ui/rucksack/BoxItemSutekiRuck.hpp"
#include "ui/rucksack/BoxSuteki.hpp"
#include "ui/rucksack/BoxTrunkRuck.hpp"
#include "ui/rucksack/console_kind.hpp"
#include "ui/rucksack/ConsoleBase.hpp"
#include "ui/rucksack/ConsoleTrunk.hpp"
#include "ui/rucksack/RuckItem.hpp"

// --------------------
// FUNCTIONS
// --------------------

BoxPageRuck::BoxPageRuck()
{
    page_sprite = 0;
}

BoxPageRuck::~BoxPageRuck()
{
    cells_commit();
    switch (trunk_get()->console_get()->kind_get()) {
    case CONSOLE_KIND_TOOL_BOX:
    case CONSOLE_KIND_REFRIGERATOR:
    case CONSOLE_KIND_CABINET:
    case CONSOLE_KIND_BEAUTY_BOX:
    case CONSOLE_KIND_QUALITY_IMPROVER:
        delete[] box_cells;
        break;
    case CONSOLE_KIND_SUTEKI:
        delete[] suteki_cells;
        break;
    case CONSOLE_KIND_RUCKSACK:
        delete[] ruck_cells;
        break;
    case CONSOLE_KIND_COOK:
        delete[] cook_cells;
        break;
    }
}

/* Outside the cook screen show this page's number in the trunk's digits, then
 * update the cells. */
bool BoxPageRuck::update()
{
    switch (trunk_get()->console_get()->kind_get()) {
    case CONSOLE_KIND_TOOL_BOX:
    case CONSOLE_KIND_REFRIGERATOR:
    case CONSOLE_KIND_CABINET:
    case CONSOLE_KIND_BEAUTY_BOX:
    case CONSOLE_KIND_QUALITY_IMPROVER:
    case CONSOLE_KIND_SUTEKI:
    case CONSOLE_KIND_RUCKSACK:
        static_cast<BoxTrunkRuck *>(trunk_get())->page_digits_show(index_get() + 1);
        break;
    case CONSOLE_KIND_COOK:
    default:
        break;
    }
    ConsolePage::update();
    return true;
}

/* Submit the sprite, then the cells. */
void BoxPageRuck::render()
{
    if (page_sprite != 0) {
        BillboardDrawList::instance()->submit(page_sprite);
    }
    ConsolePage::render();
}

/* `count` pages for `trunk`. */
BoxPageRuck *BoxPageRuck::array_create(ConsoleTrunk *trunk, unsigned int count)
{
    u8 i;
    BoxPageRuck *pages = new ("BoxPageRuck.cpp(136)") BoxPageRuck[count];

    for (i = 0; i < count; i++) {
        pages[i].build_cells(trunk, i);
    }
    return pages;
}

/* Make the page's twelve cells for the console kind. */
void BoxPageRuck::build_cells(ConsoleTrunk *trunk, int index)
{
    cells_alloc(ITEM_SLOTS_PER_PAGE);
    init(trunk, index);
    switch (trunk_get()->console_get()->kind_get()) {
    case CONSOLE_KIND_TOOL_BOX:
    case CONSOLE_KIND_REFRIGERATOR:
    case CONSOLE_KIND_CABINET:
    case CONSOLE_KIND_BEAUTY_BOX:
    case CONSOLE_KIND_QUALITY_IMPROVER: {
        BoxItemRuck *cells;
        int i;
        BoxItemRuck *cell;

        page_sprite = static_cast<BoxTrunkRuck *>(trunk_get())->page_sprite_get();
        cells = BoxItemRuck::array_create(this);
        for (i = 0, cell = cells; i < ITEM_SLOTS_PER_PAGE; i++, cell++) {
            cell_set(cell, i);
        }
        box_cells = cells;
        break;
    }
    case CONSOLE_KIND_SUTEKI: {
        BoxItemSutekiRuck *cells;
        int i;
        BoxItemSutekiRuck *cell;

        page_sprite = static_cast<BoxTrunkRuck *>(trunk_get())->page_sprite_get();
        cells = BoxItemSutekiRuck::array_create(this);
        for (i = 0, cell = cells; i < ITEM_SLOTS_PER_PAGE; i++, cell++) {
            cell_set(cell, i);
        }
        suteki_cells = cells;
        break;
    }
    case CONSOLE_KIND_RUCKSACK: {
        RuckItem *cells;
        int i;
        RuckItem *cell;

        page_sprite = static_cast<BoxTrunkRuck *>(trunk_get())->page_sprite_get();
        cells = RuckItem::array_create(this);
        for (i = 0, cell = cells; i < ITEM_SLOTS_PER_PAGE; i++, cell++) {
            cell_set(cell, i);
        }
        ruck_cells = cells;
        break;
    }
    case CONSOLE_KIND_COOK: {
        BoxItemCookRuck *cells;
        int i;
        BoxItemCookRuck *cell;

        page_sprite = static_cast<BoxTrunkCook *>(trunk_get())->page_sprite_get(0);
        cells = BoxItemCookRuck::array_create(this);
        for (i = 0, cell = cells; i < ITEM_SLOTS_PER_PAGE; i++, cell++) {
            cell_set(cell, i);
        }
        cook_cells = cells;
        break;
    }
    }
}

/* Tell the Wonderful console that the tool in slot `slot` of this page is chosen. */
void BoxPageRuck::tool_choose(int slot)
{
    ConsoleBase *console = trunk_get()->console_get();
    int index = index_get();

    static_cast<BoxSuteki *>(console)->tool_set(index, slot);
}

/* The stack of cell `index` from the rucksack. */
ItemStack *BoxPageRuck::stack_read(ItemStack *out, u8 index)
{
    *out = *container_stack_read(CONTAINER_RUCKSACK, index_get(), index);
    return out;
}

/* Write `stack` back as cell `index`. */
void BoxPageRuck::stack_write(ItemStack *stack, u8 index)
{
    container_stack_write(stack, CONTAINER_RUCKSACK, index_get(), index);
}
