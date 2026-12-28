/* ruck_cell.hpp: the cell of the rucksack screens. */
#ifndef IOH_RUCK_CELL_HPP
#define IOH_RUCK_CELL_HPP

#include "common/types.h"

#include "ui/rucksack/item_cell.hpp"

/* The cell of the rucksack screens: RuckCell, an abstract base, with the side buttons' discard and
 * eat of a cell. Subclasses RuckItem, RuckItemEquip and the console's drag cell RuckDragCell. */
struct RuckCell : ItemCell {
    RuckCell();
    virtual ~RuckCell();
    virtual void drop_refused();     /* say that the item cannot go here */
    virtual void held_move_across(); /* none */

    static bool discard(ItemCell *cell); /* dropped on the discard button */
    static bool eat(ItemCell *cell);     /* dropped on the eat button */
};

IOH_CHECK_SIZE(RuckCell, 0x48);

#endif
