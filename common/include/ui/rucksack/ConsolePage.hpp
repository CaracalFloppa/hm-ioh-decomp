/* ConsolePage.hpp: one page of item cells in an item console's trunk. */
#ifndef IOH_CONSOLEPAGE_HPP
#define IOH_CONSOLEPAGE_HPP

#include "common/types.h"

struct ConsoleBase;
struct ConsoleTrunk;
struct ItemCell;

/* ConsolePage: one page of item cells in a trunk (ConsoleTrunk); BoxPage (storage), BoxPageRuck
 * (rucksack) and the equipment page EquipPage derive from it and fill the cell array. */
struct ConsolePage {
    ConsolePage();
    virtual ~ConsolePage();
    virtual bool update();              /* each cell's update() */
    virtual void render();              /* each cell's render() */
    virtual void tool_choose(int slot); /* none */

    void init(ConsoleTrunk *trunk, int index);
    ItemCell *find_cell_by_item_id(int item, u8 *cursor);
    ItemCell *first_empty_cell();
    void cells_activate();
    void cells_deactivate();
    void cells_enabled_set(int enabled);
    ConsoleTrunk *trunk_get();
    ConsoleBase *console_get();
    u8 index_get();
    u8 count_get();
    ItemCell *cell_get(int index);
    void cell_set(ItemCell *cell, int index);
    void cells_alloc(int count); /* the subclasses fill it */
    void cells_commit();         /* each cell's stack_write() */

    u8 index; /* the page number in the trunk */
    u8 count; /* cells */
    ConsoleTrunk *trunk;
    ItemCell **cells;
};

IOH_CHECK_OFFSET(ConsolePage, index, 0x04);
IOH_CHECK_OFFSET(ConsolePage, count, 0x05);
IOH_CHECK_OFFSET(ConsolePage, trunk, 0x08);
IOH_CHECK_OFFSET(ConsolePage, cells, 0x0C);
IOH_CHECK_SIZE(ConsolePage, 0x10);

#endif
