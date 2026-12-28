/* BoxPage.cpp: the storage page: twelve storage cells of one storage box page, or twelve
 * refrigerator cells on the cook screen.
 *
 * The class is in ui/rucksack/BoxPage.hpp.
 */
#include "ui/rucksack/BoxPage.hpp"

#include "common/heap.h"

#include "game/cooking/BoxItemCookFridge.hpp"
#include "game/cooking/BoxTrunkCook.hpp"
#include "game/items/item_containers.hpp"
#include "game/items/item_stack.hpp"

#include "system/render/widget_list.hpp"
#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/sprite.hpp"

#include "ui/rucksack/BoxItem.hpp"
#include "ui/rucksack/console_kind.hpp"
#include "ui/rucksack/ConsoleBase.hpp"
#include "ui/rucksack/ConsoleTrunk.hpp"

// --------------------
// FUNCTIONS
// --------------------

BoxPage::BoxPage()
{
    background = 0;
    title = 0;
}

/* Commit the cells and free them. */
BoxPage::~BoxPage()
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
    case CONSOLE_KIND_RUCKSACK:
        break;
    case CONSOLE_KIND_COOK:
        delete[] refrigerator_cells;
        break;
    default:
        break;
    }
}

/* Queue the background, then the cells. */
bool BoxPage::update()
{
    if (background != 0) {
        WidgetList::instance()->add(background);
    }
    ConsolePage::update();
    return true;
}

/* Submit the title, then the cells. */
void BoxPage::render()
{
    if (title != 0) {
        BillboardDrawList::instance()->submit(title);
    }
    ConsolePage::render();
}

/* `count` pages for `trunk`. */
BoxPage *BoxPage::array_create(ConsoleTrunk *trunk, unsigned int count)
{
    u8 i;
    BoxPage *pages = new ("BoxPage.cpp(104)") BoxPage[count];

    for (i = 0; i < count; i++) {
        pages[i].build_cells(trunk, i);
    }
    return pages;
}

/* Make the page's twelve cells. */
void BoxPage::build_cells(ConsoleTrunk *trunk, int index)
{
    cells_alloc(ITEM_SLOTS_PER_PAGE);
    init(trunk, index);
    switch (trunk_get()->console_get()->kind_get()) {
    case CONSOLE_KIND_TOOL_BOX:
    case CONSOLE_KIND_REFRIGERATOR:
    case CONSOLE_KIND_CABINET:
    case CONSOLE_KIND_BEAUTY_BOX:
    case CONSOLE_KIND_QUALITY_IMPROVER: {
        BoxItem *cells;
        int i;
        BoxItem *cell;

        cells = BoxItem::array_create(this);
        cell = cells;
        for (i = 0; i < ITEM_SLOTS_PER_PAGE; i++) {
            cell_set(cell, i);
            cell++;
        }
        box_cells = cells;
        break;
    }
    case CONSOLE_KIND_SUTEKI:
        break;
    case CONSOLE_KIND_RUCKSACK:
        break;
    case CONSOLE_KIND_COOK: {
        BoxItemCookFridge *cells;
        int i;
        BoxItemCookFridge *cell;

        background = static_cast<BoxTrunkCook *>(trunk_get())->backdrop_get();
        cells = BoxItemCookFridge::array_create(this);
        cell = cells;
        for (i = 0; i < ITEM_SLOTS_PER_PAGE; i++) {
            cell_set(cell, i);
            cell++;
        }
        refrigerator_cells = cells;
        title = static_cast<BoxTrunkCook *>(trunk_get())->title_get();
        break;
    }
    default:
        break;
    }
}

/* The container (ContainerKind) the page's console shows; -1 for the consoles without storage
 * cells. */
inline int BoxPage::container_get()
{
    int container = -1;

    switch (trunk_get()->console_get()->kind_get()) {
    case CONSOLE_KIND_TOOL_BOX:
        container = CONTAINER_TOOL_BOX;
        break;
    case CONSOLE_KIND_REFRIGERATOR:
    case CONSOLE_KIND_COOK:
        container = CONTAINER_REFRIGERATOR;
        break;
    case CONSOLE_KIND_CABINET:
        container = CONTAINER_CABINET;
        break;
    case CONSOLE_KIND_BEAUTY_BOX:
        container = CONTAINER_BEAUTY_BOX;
        break;
    case CONSOLE_KIND_QUALITY_IMPROVER:
        container = CONTAINER_QUALITY_IMPROVER;
        break;
    }
    return container;
}

/* The stack of cell `slot` from the container of the console's kind. */
ItemStack *BoxPage::stack_read(ItemStack *out, u8 slot)
{
    int container = container_get();

    *out = *container_stack_read(container, index_get(), slot);
    return out;
}

/* Write `stack` back as cell `slot`. */
void BoxPage::stack_write(ItemStack *stack, u8 slot)
{
    int container = container_get();

    container_stack_write(stack, container, index_get(), slot);
}
