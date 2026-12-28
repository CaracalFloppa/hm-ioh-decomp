/* equip_page.cpp: the equipment page: the four equipment (toolbar) cells of the console's kind.
 *
 * The class is in ui/rucksack/equip_page.hpp.
 */
#include "ui/rucksack/equip_page.hpp"

#include "game/cooking/BoxItemCookEquip.hpp"
#include "game/cooking/BoxTrunkCook.hpp"
#include "game/game_state/game_state.hpp"
#include "game/items/item_containers.hpp"
#include "game/items/item_stack.hpp"

#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/sprite.hpp"

#include "ui/rucksack/BoxItemEquip.hpp"
#include "ui/rucksack/BoxItemSutekiEquip.hpp"
#include "ui/rucksack/BoxSuteki.hpp"
#include "ui/rucksack/BoxTrunkEquip.hpp"
#include "ui/rucksack/BoxTrunkRuck.hpp"
#include "ui/rucksack/console_kind.hpp"
#include "ui/rucksack/ConsoleBase.hpp"
#include "ui/rucksack/ConsoleTrunk.hpp"
#include "ui/rucksack/item_cell.hpp"
#include "ui/rucksack/RuckItemEquip.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* The game state's selected tool slot. */
u8 EquipPage::game_selected_slot_get()
{
    return GameState::instance()->toolbar_slot_selected();
}

/* Select tool slot `slot` in the game state. */
void EquipPage::game_selected_slot_set(u8 slot)
{
    GameState::instance()->toolbar_slot_selected_set(slot);
}

/* Constructor: the four cells of the console's kind, the trunk's title, and the
 * selected slot marked. */
EquipPage::EquipPage(ConsoleTrunk *trunk)
{
    cells_alloc(TOOLBAR_SLOT_COUNT);
    init(trunk, 0);
    selected_slot = game_selected_slot_get();

    switch (trunk_get()->console_get()->kind_get()) {
    case CONSOLE_KIND_TOOL_BOX:
    case CONSOLE_KIND_REFRIGERATOR:
    case CONSOLE_KIND_CABINET:
    case CONSOLE_KIND_BEAUTY_BOX:
    case CONSOLE_KIND_QUALITY_IMPROVER: {
        title = static_cast<BoxTrunkRuck *>(trunk)->title_get();
        BoxItemEquip *cells = BoxItemEquip::array_create(this);
        int i = 0;
        BoxItemEquip *cell = cells;
        for (; i < TOOLBAR_SLOT_COUNT; i++) {
            cell_set(cell, i);
            cell++;
        }
        if (selected_slot != EQUIP_SLOT_NONE) {
            cells[selected_slot].selected_set(1);
        }
        box_cells = cells;
        break;
    }
    case CONSOLE_KIND_SUTEKI: {
        switch (static_cast<BoxSuteki *>(trunk->console_get())->state_get()) {
        case BOX_SUTEKI_CHOOSE_TOOL:
            title = static_cast<BoxTrunkEquip *>(trunk)->title_get();
            break;
        case BOX_SUTEKI_FITTING:
            title = static_cast<BoxTrunkRuck *>(trunk)->title_get();
            break;
        }
        BoxItemSutekiEquip *cells = BoxItemSutekiEquip::array_create(this);
        int i = 0;
        BoxItemSutekiEquip *cell = cells;
        for (; i < TOOLBAR_SLOT_COUNT; i++) {
            cell_set(cell, i);
            cell++;
        }
        if (selected_slot != EQUIP_SLOT_NONE) {
            cells[selected_slot].selected_set(1);
        }
        suteki_cells = cells;
        break;
    }
    case CONSOLE_KIND_RUCKSACK: {
        title = static_cast<BoxTrunkEquip *>(trunk)->title_get();
        RuckItemEquip *cells = RuckItemEquip::array_create(this);
        int i = 0;
        RuckItemEquip *cell = cells;
        for (; i < TOOLBAR_SLOT_COUNT; i++) {
            cell_set(cell, i);
            cell++;
        }
        if (selected_slot != EQUIP_SLOT_NONE) {
            cells[selected_slot].selected_set(1);
        }
        ruck_cells = cells;
        break;
    }
    case CONSOLE_KIND_COOK: {
        title = static_cast<BoxTrunkCook *>(trunk)->page_sprite_get(1);
        BoxItemCookEquip *cells = BoxItemCookEquip::array_create(this);
        int i = 0;
        BoxItemCookEquip *cell = cells;
        for (; i < TOOLBAR_SLOT_COUNT; i++) {
            cell_set(cell, i);
            cell++;
        }
        if (selected_slot != EQUIP_SLOT_NONE) {
            cells[selected_slot].selected_set(1);
        }
        cook_cells = cells;
        break;
    }
    }
}

/* Give the selected slot back, commit the cells and free them. */
EquipPage::~EquipPage()
{
    game_selected_slot_set(selected_slot);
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

/* Submit the title, then the cells. */
void EquipPage::render()
{
    BillboardDrawList::instance()->submit(title);
    ConsolePage::render();
}

/* Tell the Wonderful console that the tool in slot `slot` is chosen. */
void EquipPage::tool_choose(int slot)
{
    static_cast<BoxSuteki *>(trunk_get()->console_get())->tool_set(TOOL_PAGE_TOOLBAR, slot);
}

/* Cell `index`'s stack from the toolbar into `stack`. */
ItemStack *EquipPage::stack_read(ItemStack *stack, u8 index)
{
    *stack = *container_stack_read(CONTAINER_TOOLBAR, 0, index);
    return stack;
}

/* Write cell `index`'s stack back. */
void EquipPage::stack_write(ItemStack *stack, u8 index)
{
    container_stack_write(stack, CONTAINER_TOOLBAR, 0, index);
}

/* Commit the page's cells (BoxTrunkEquip::cells_commit). */
void EquipPage::commit()
{
    cells_commit();
}

/* The cells' on_select: cell `slot` is selected, or EQUIP_SLOT_NONE. */
void EquipPage::slot_select(u8 slot)
{
    selected_slot = slot;
}
