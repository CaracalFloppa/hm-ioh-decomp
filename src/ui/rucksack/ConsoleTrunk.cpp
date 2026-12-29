/* ConsoleTrunk.cpp: a console's trunk of item pages, with its two page-skip arrows.
 */
#include "ui/rucksack/ConsoleTrunk.hpp"

#include <nitro/mi/memory.h>

#include "common/heap.h"
#include "common/types.h"

#include "system/input/TouchManager.hpp"

#include "ui/rucksack/console_touch_keys.hpp"
#include "ui/rucksack/ConsoleArrow.hpp"
#include "ui/rucksack/ConsoleBase.hpp"
#include "ui/rucksack/ConsolePage.hpp"
#include "ui/rucksack/item_cell.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* Constructor (the owning console and `position`). */
ConsoleTrunk::ConsoleTrunk(ConsoleBase *console, ConsoleTrunkPosition position)
{
    this->console = console;
    this->position = position;
    page_index = 0;
    page_count = 0;
    pages_added = 0;
    arrows = 0;
}

ConsoleTrunk::~ConsoleTrunk()
{
    if (arrows != 0)
        delete[] arrows;
    delete[] pages;
}

/* Update the arrows and the shown page. */
bool ConsoleTrunk::update()
{
    int i;
    if (arrows != 0) {
        for (i = 0; i < CONSOLE_ARROW_COUNT; i++)
            arrows[i].update();
    }
    if (page_count != 0)
        page_get(page_index)->update();
    return true;
}

/* Draw the shown page. */
void ConsoleTrunk::render()
{
    if (page_count == 0)
        return;
    page_get(page_index)->render();
}

/* The next cell holding `item_id`, from the first cell of the first page when
 * `first` is set, else after the last find. */
ItemCell *ConsoleTrunk::find_cell_by_item_id(int item_id, int first)
{
    ItemCell *cell;
    if (first != 0) {
        find_cell = 0;
        find_page = 0;
    } else if (!find_advance(&find_page, &find_cell)) {
        return 0;
    }
    cell = page_get(find_page)->find_cell_by_item_id(item_id, &find_cell);
    if (cell != 0)
        return cell;
    while (find_advance(&find_page, &find_cell)) {
        cell = page_get(find_page)->find_cell_by_item_id(item_id, &find_cell);
        if (cell != 0)
            return cell;
    }
    return 0;
}

/* Step a (page, cell) cursor to the next cell; 0 (and the cursor on the last
 * cell) at the end of the trunk. */
bool ConsoleTrunk::find_advance(u8 *page_index, u8 *cell_index)
{
    if (*cell_index < page_get(*page_index)->count_get() - 1) {
        (*cell_index)++;
    } else if (*page_index < page_count - 1) {
        (*page_index)++;
        *cell_index = 0;
    } else {
        *page_index = page_count - 1;
        *cell_index = page_get(*page_index)->count_get() - 1;
        return false;
    }
    return true;
}

/* Add the page-skip arrows at depth `z`, row `y` (none for a one-page trunk). */
void ConsoleTrunk::arrows_create(int z, int y)
{
    if (page_count == 1)
        return;
    ConsoleArrowPlace place = {z, CONSOLE_TOUCH_KEY_ARROW, (u8)y};
    arrows_alloc(&place, console->touch_get());
}

/* The first empty cell of the trunk. */
ItemCell *ConsoleTrunk::first_empty_cell()
{
    u8 i;
    for (i = 0; i < page_count; i++) {
        ItemCell *cell = page_get(i)->first_empty_cell();
        if (cell != 0)
            return cell;
    }
    return 0;
}

/* Enable every page's cells or not. */
void ConsoleTrunk::cells_enabled_set(int enabled)
{
    u8 i;
    for (i = 0; i < page_count; i++)
        page_get(i)->cells_enabled_set(enabled);
}

/* Turn the page, 0 next and 1 previous, wrapping. */
void ConsoleTrunk::turn(int direction)
{
    u8 old = page_index;

    switch (direction) {
    case CONSOLE_ARROW_NEXT:
        if (old < page_count - 1)
            page_index = old + 1;
        else
            page_index = 0;
        break;
    case CONSOLE_ARROW_PREVIOUS:
        if (old != 0)
            page_index = old - 1;
        else
            page_index = page_count - 1;
        break;
    }
    page_get(page_index)->cells_activate();
    page_get(old)->cells_deactivate();
}

/* Show page `index`. */
void ConsoleTrunk::page_select(int index)
{
    u8 old = page_index;

    page_index = (s8)index;
    page_get((u8)index)->cells_activate();
    page_get(old)->cells_deactivate();
}

/* Resize the page array by `delta` entries (new ones cleared, dropped ones leave the
 * fill count). When a page other than the first is shown, that page's cells and the first page's
 * are deactivated and the first page becomes the current one. */
void ConsoleTrunk::page_array_resize(int delta)
{
    int count;
    ConsolePage **resized;
    if (page_index != 0) {
        page_get(page_index)->cells_deactivate();
        page_get(0)->cells_deactivate();
        page_index = 0;
    }
    count = page_count + delta;
    resized = new ("ConsoleTrunk.cpp(299)") ConsolePage *[count];
    if (delta >= 0) {
        MI_CpuCopy8(pages, resized, page_count << 2);
        MI_CpuFill8(resized + page_count, 0, delta << 2);
    } else {
        MI_CpuCopy8(pages, resized, (page_count + delta) << 2);
        pages_added = (u8)(pages_added + delta);
    }
    delete[] pages;
    pages = resized;
    page_count = (u8)count;
}

/* Append a page. */
void ConsoleTrunk::page_append(ConsolePage *added)
{
    pages[pages_added] = added;
    pages_added = pages_added + 1;
}

/* Allocate the page array for `count` pages. */
void ConsoleTrunk::page_array_create(int count)
{
    u8 value = (u8)count;

    page_count = (s8)count;
    pages = new ("ConsoleTrunk.cpp(342)") ConsolePage *[value];
}

/* Create the page-skip arrows (ConsoleArrow.cpp). */
void ConsoleTrunk::arrows_alloc(const ConsoleArrowPlace *place, TouchManager *touch)
{
    arrows = ConsoleArrow::array_create(this, place, touch);
}

/* The page count. */
u8 ConsoleTrunk::page_count_get()
{
    return page_count;
}

/* The place on the screen. */
u8 ConsoleTrunk::position_get()
{
    return position;
}

/* Page `index`. */
ConsolePage *ConsoleTrunk::page_get(int index)
{
    return pages[index];
}

/* The shown page's index. */
u8 ConsoleTrunk::page_index_get()
{
    return page_index;
}

/* Every item class is accepted. */
bool ConsoleTrunk::accepts(int item_class)
{
    return true;
}

/* The owning console. */
ConsoleBase *ConsoleTrunk::console_get()
{
    return console;
}
