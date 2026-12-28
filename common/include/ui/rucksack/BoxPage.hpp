/* BoxPage.hpp: the storage page, a ConsolePage. */
#ifndef IOH_BOXPAGE_HPP
#define IOH_BOXPAGE_HPP

#include "common/types.h"

#include "ui/rucksack/ConsolePage.hpp"

struct BoxItem;
struct BoxItemCookFridge;
struct Cell;
struct CellSprite;
struct ConsoleTrunk;
struct ItemStack;

/* BoxPage: a ConsolePage. Twelve cells of one storage box page: BoxItem cells for the storage
 * consoles, refrigerator cells for the cook console, where the trunk is BoxTrunkCook and the
 * page also draws its background and title. Built in pools by BoxTrunkCook and the tool storage
 * trunk (BoxTrunkStorage, ui/rucksack/box_trunk_storage.hpp). */
struct BoxPage : ConsolePage {
    BoxPage(); /* create (`new[]`) */
    virtual ~BoxPage();
    virtual bool update(); /* the background, then the cells */
    virtual void render(); /* the title, then the cells */

    static BoxPage *array_create(ConsoleTrunk *trunk, unsigned int count);
    void build_cells(ConsoleTrunk *trunk, int index);
    ItemStack *stack_read(ItemStack *out, u8 slot);
    void stack_write(ItemStack *stack, u8 slot);
    int container_get(); /* the ContainerKind the console shows; -1 without storage cells */

    union {
        BoxItem *box_cells;                    /* storage consoles */
        BoxItemCookFridge *refrigerator_cells; /* CONSOLE_KIND_COOK */
    };
    Cell *background;  /* CONSOLE_KIND_COOK only, else null */
    CellSprite *title; /* the same */
};

IOH_CHECK_OFFSET(BoxPage, box_cells, 0x10);
IOH_CHECK_OFFSET(BoxPage, background, 0x14);
IOH_CHECK_OFFSET(BoxPage, title, 0x18);
IOH_CHECK_SIZE(BoxPage, 0x1C);

#endif
