/* equip_page.hpp: the equipment page, a ConsolePage. */
#ifndef IOH_EQUIP_PAGE_HPP
#define IOH_EQUIP_PAGE_HPP

#include "common/types.h"

#include "ui/rucksack/ConsolePage.hpp"

struct BoxItemCookEquip;
struct BoxItemEquip;
struct BoxItemSutekiEquip;
struct CellSprite;
struct ConsoleTrunk;
struct RuckItemEquip;
struct ItemStack;

/* EquipPage::selected_slot while no tool slot is selected. */
#define EQUIP_SLOT_NONE 0xff

/* EquipPage: a ConsolePage. The four equipment (toolbar) cells of the console's kind:
 * BoxItemEquip (storage), BoxItemSutekiEquip, RuckItemEquip or BoxItemCookEquip, and the trunk's
 * title sprite. The page keeps the selected tool slot while it lives. Built alone by
 * BoxTrunkRuck, BoxTrunkEquip and BoxTrunkCook. */
struct EquipPage : ConsolePage {
    static u8 game_selected_slot_get(); /* the game state's selected tool slot */
    static void game_selected_slot_set(u8 slot);

    EquipPage(ConsoleTrunk *trunk);
    virtual ~EquipPage();
    virtual void render();              /* the title, then the cells */
    virtual void tool_choose(int slot); /* the tool in `slot` is chosen (BoxSuteki::tool_set) */

    ItemStack *stack_read(ItemStack *stack, u8 index); /* cell `index`'s stack */
    void stack_write(ItemStack *stack, u8 index);      /* cell `index`'s stack back */
    void commit();                                     /* cells_commit() */
    void slot_select(u8 slot);                         /* or EQUIP_SLOT_NONE */

    /* the selected tool slot, or EQUIP_SLOT_NONE; given back when the page closes */
    u8 selected_slot;
    union {
        BoxItemEquip *box_cells;          /* storage consoles */
        BoxItemSutekiEquip *suteki_cells; /* CONSOLE_KIND_SUTEKI */
        RuckItemEquip *ruck_cells;        /* CONSOLE_KIND_RUCKSACK */
        BoxItemCookEquip *cook_cells;     /* CONSOLE_KIND_COOK */
    };
    CellSprite *title; /* the trunk's title sprite, by kind */
};

IOH_CHECK_OFFSET(EquipPage, selected_slot, 0x10);
IOH_CHECK_OFFSET(EquipPage, box_cells, 0x14);
IOH_CHECK_OFFSET(EquipPage, title, 0x18);
IOH_CHECK_SIZE(EquipPage, 0x1C);

#endif
