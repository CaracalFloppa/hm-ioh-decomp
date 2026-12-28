/* ConsolePage.cpp: one page of item cells in an item console's trunk, the base of BoxPage,
 * BoxPageRuck and the equipment page.
 *
 * The class is in ui/rucksack/ConsolePage.hpp.
 */
#include "ui/rucksack/ConsolePage.hpp"

#include "common/heap.h"

#include "game/items/item_containers.hpp"

#include "ui/rucksack/ConsoleTrunk.hpp"
#include "ui/rucksack/item_cell.hpp"

// --------------------
// FUNCTIONS
// --------------------

ConsolePage::ConsolePage()
{
    cells = 0;
    count = 0;
}

ConsolePage::~ConsolePage()
{
    delete[] cells;
}

/* Update every cell. */
bool ConsolePage::update()
{
    int i;
    if (count != 0) {
        for (i = 0; i < count; i++)
            cell_get(i)->update();
    }
    return true;
}

/* Draw every cell. */
void ConsolePage::render()
{
    int i;
    if (count == 0)
        return;
    for (i = 0; i < count; i++)
        cell_get(i)->render();
}

/* Bind the page to its trunk as page `index`. */
void ConsolePage::init(ConsoleTrunk *trunk, int index)
{
    this->trunk = trunk;
    this->index = index;
}

/* The next cell from *cursor holding `item`; the cursor stops on it (or on the
 * last cell, with 0). */
ItemCell *ConsolePage::find_cell_by_item_id(int item, u8 *cursor)
{
    while (*cursor < count) {
        if (cell_get(*cursor)->item_id_get() == item)
            return cell_get(*cursor);
        (*cursor)++;
    }
    (*cursor)--;
    return 0;
}

/* The first empty cell, or 0. */
ItemCell *ConsolePage::first_empty_cell()
{
    int i;
    for (i = 0; i < count; i++) {
        if ((cell_get(i)->item_stack())->is_empty())
            return cell_get(i);
    }
    return 0;
}

/* Activate every cell. */
void ConsolePage::cells_activate()
{
    int i;

    for (i = 0; i < count; i++)
        cell_get(i)->activate();
}

/* Release every cell's objects. */
void ConsolePage::cells_deactivate()
{
    int i;

    for (i = 0; i < count; i++)
        cell_get(i)->deactivate();
}

/* Enable every cell (taps taken) or not. */
void ConsolePage::cells_enabled_set(int enabled)
{
    int i;
    for (i = 0; i < count; i++)
        cell_get(i)->enabled_set(enabled);
}

/* The trunk. */
ConsoleTrunk *ConsolePage::trunk_get()
{
    return trunk;
}

/* The trunk's console. */
ConsoleBase *ConsolePage::console_get()
{
    return trunk->console_get();
}

/* The page number. */
u8 ConsolePage::index_get()
{
    return index;
}

/* The number of cells. */
u8 ConsolePage::count_get()
{
    return count;
}

/* Cell `index`. */
ItemCell *ConsolePage::cell_get(int index)
{
    return cells[index];
}

/* Set cell `index`. */
void ConsolePage::cell_set(ItemCell *cell, int index)
{
    cells[index] = cell;
}

/* The cell array (the subclasses fill it). */
void ConsolePage::cells_alloc(int count)
{
    cells = new ("ConsolePage.cpp(208)") ItemCell *[count];
    this->count = count;
}

/* Nothing. */
void ConsolePage::tool_choose(int slot)
{
}

/* Commit every cell's stack (the pages' destructors, and Ruck::contents_changed through
 * BoxTrunkEquip). */
void ConsolePage::cells_commit()
{
    int i;
    for (i = 0; i < count; i++)
        cells[i]->stack_write();
}
