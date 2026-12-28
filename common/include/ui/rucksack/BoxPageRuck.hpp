/* BoxPageRuck.hpp: the rucksack page, a ConsolePage. */
#ifndef IOH_BOXPAGERUCK_HPP
#define IOH_BOXPAGERUCK_HPP

#include "common/types.h"

#include "ui/rucksack/ConsolePage.hpp"

struct BoxItemCookRuck;
struct BoxItemRuck;
struct BoxItemSutekiRuck;
struct CellSprite;
struct ConsoleTrunk;
struct RuckItem;
struct ItemStack;

/* BoxPageRuck: a ConsolePage. Twelve rucksack cells of one rucksack page, of the console's
 * kind: BoxItemRuck (storage), BoxItemSutekiRuck, RuckItem or BoxItemCookRuck (where the trunk
 * is BoxTrunkCook). Built in pools by BoxTrunkRuck and BoxTrunkCook. */
struct BoxPageRuck : ConsolePage {
    BoxPageRuck(); /* create (`new[]`) */
    virtual ~BoxPageRuck();
    virtual bool update();              /* the page number, then the cells */
    virtual void render();              /* the sprite, then the cells */
    virtual void tool_choose(int slot); /* the tool in `slot` is chosen (BoxSuteki::tool_set) */

    static BoxPageRuck *array_create(ConsoleTrunk *trunk, unsigned int count);
    void build_cells(ConsoleTrunk *trunk, int index);
    ItemStack *stack_read(ItemStack *out, u8 index);
    void stack_write(ItemStack *stack, u8 index);

    union {
        BoxItemRuck *box_cells;          /* storage consoles */
        BoxItemSutekiRuck *suteki_cells; /* CONSOLE_KIND_SUTEKI */
        RuckItem *ruck_cells;            /* CONSOLE_KIND_RUCKSACK */
        BoxItemCookRuck *cook_cells;     /* CONSOLE_KIND_COOK */
    };
    CellSprite *page_sprite; /* the trunk's sprite, drawn with the page */
};

IOH_CHECK_OFFSET(BoxPageRuck, box_cells, 0x10);
IOH_CHECK_OFFSET(BoxPageRuck, page_sprite, 0x14);
IOH_CHECK_SIZE(BoxPageRuck, 0x18);

#endif
