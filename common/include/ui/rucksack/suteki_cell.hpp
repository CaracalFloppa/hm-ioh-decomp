/* suteki_cell.hpp: the cell of the Wonderful console's trunks. */
#ifndef IOH_SUTEKI_CELL_HPP
#define IOH_SUTEKI_CELL_HPP

#include "common/types.h"

#include "ui/rucksack/item_cell.hpp"

struct BoxSutekiWeapon;

/* The cell of the Wonderful console's trunks: SutekiCell, an abstract base. The tool's view uses
 * its two static members, to use up a Wonderful it fits and give back one it takes off. Subclasses
 * BoxItemSutekiRuck and BoxItemSutekiEquip (each in its own header). */
struct SutekiCell : ItemCell {
    SutekiCell();
    virtual ~SutekiCell();
    virtual void press();                                 /* choose a tool, or fit a Wonderful */
    virtual void outside();                               /* none */
    virtual void not_touching();                          /* none */
    virtual void bind_page(ConsolePage *page, int index); /* and the weapon */

    void fit_request(); /* ask to fit this Wonderful to the tool */
    static void count_consume(ItemCell *cell);
    static void return_one(ItemCell *cell, int item, u8 *grade);

    BoxSutekiWeapon *weapon; /* the tool's view, or null (bind_page) */
};

IOH_CHECK_SIZE(SutekiCell, 0x4C);

#endif
