/* storage_cell.hpp: the cell of the storage screens. */
#ifndef IOH_STORAGE_CELL_HPP
#define IOH_STORAGE_CELL_HPP

#include "common/types.h"

#include "ui/rucksack/item_cell.hpp"

/* The cell of the storage screens: StorageCell, an abstract base. Subclasses
 * BoxItem, BoxItemRuck and BoxItemEquip (each in its own header). */
struct StorageCell : ItemCell {
    StorageCell();
    virtual ~StorageCell();
    virtual void tap();              /* move the held item onto the other trunk */
    virtual void drop_refused();     /* say that the item cannot go here */
    virtual void held_move_across(); /* A: move the held item across */
};

IOH_CHECK_SIZE(StorageCell, 0x48);

#endif
