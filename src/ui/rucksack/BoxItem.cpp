/* BoxItem.cpp: the storage box's cells, a StorageCell.
 *
 * The class is in ui/rucksack/BoxItem.hpp.
 */
#include "ui/rucksack/BoxItem.hpp"

#include <nnsys/g2d/g2d_CellAnimation.h>
#include <nnsys/g2d/load/g2d_NAN_load.h>
#include <nnsys/g2d/fmt/g2d_Common_data.h>

#include "common/heap.h"
#include "common/message_ids.hpp"
#include "common/types.h"

#include "game/items/item_stack.hpp"

#include "system/filesystem/xbb_table.hpp"
#include "system/sprite/cell.hpp"
#include "system/sprite/cell_files.hpp"

#include "ui/rucksack/box_trunk_storage.hpp"
#include "ui/rucksack/BoxBase.hpp"
#include "ui/rucksack/BoxPage.hpp"
#include "ui/rucksack/console_kind.hpp"
#include "ui/rucksack/ConsoleBase.hpp"
#include "ui/rucksack/ConsolePage.hpp"
#include "ui/rucksack/ConsoleTrunk.hpp"
#include "ui/rucksack/item_cell.hpp"

// --------------------
// CONSTANTS
// --------------------

/* The page's slots on screen: two rows of six, 40 pixels apart. */
#define BOX_ITEM_COLUMNS (ITEM_SLOTS_PER_PAGE / 2)
#define BOX_ITEM_LEFT 27      /* the first column's x */
#define BOX_ITEM_PITCH 40     /* from one column to the next */
#define BOX_ITEM_TOP_Y 117    /* the first row's y */
#define BOX_ITEM_BOTTOM_Y 157 /* the second row's y */

/* circle_anim_index: each console kind has two circle animations, one for an idle cell and one for
 * a stack held whole. */
#define CIRCLE_ANIMS_PER_KIND 2

// --------------------
// FUNCTIONS
// --------------------

BoxItem::BoxItem()
{
}

BoxItem::~BoxItem()
{
}

/* A tap moves one item out (ITEM_HOLD_ONE) or drops the held one (ITEM_HOLD_ALL).
 * MSG_FIELD_NO_ROOM_IN_RUCKSACK when the rucksack is full. */
void BoxItem::tap()
{
    switch (hold_state_get()) {
    case ITEM_HOLD_ONE: {
        ItemCell *cell = console_get()->trunk_get()->first_empty_cell();
        if (cell == 0) {
            static_cast<BoxTrunkStorage *>(page_get()->trunk_get())
                ->box_message_show(MSG_FIELD_NO_ROOM_IN_RUCKSACK);
        } else {
            cell->take_one(this);
        }
    } break;
    case ITEM_HOLD_ALL:
        console_get()->drop_held(0, 1);
        break;
    }
}

/* Move the cell's item to the rucksack: one of it when one is held, the whole stack when all is. */
void BoxItem::held_move_across()
{
    ItemCell *cell;
    if (enabled_get() == 0) {
        return;
    }
    cell = console_get()->trunk_get()->first_empty_cell();
    if (cell == 0) {
        static_cast<BoxTrunkStorage *>(page_get()->trunk_get())
            ->box_message_show(MSG_FIELD_NO_ROOM_IN_RUCKSACK);
        return;
    }
    switch (hold_state_get()) {
    case ITEM_HOLD_ONE:
        cell->take_one(this);
        break;
    case ITEM_HOLD_ALL:
        cell->take_all(this);
        break;
    }
    console_get()->drop_held(0, 1);
}

/* The page's twelve cells, bound to the box page `page`. */
BoxItem *BoxItem::array_create(BoxPage *page)
{
    u8 i;
    BoxItem *cells = new ("BoxItem.cpp(145)") BoxItem[ITEM_SLOTS_PER_PAGE];
    for (i = 0; i < ITEM_SLOTS_PER_PAGE; i++) {
        cells[i].bind_page(page, i);
    }
    return cells;
}

/* Two rows of six. */
u8 BoxItem::slot_x()
{
    u8 slot = index_get();
    return (slot % BOX_ITEM_COLUMNS) * BOX_ITEM_PITCH + BOX_ITEM_LEFT;
}

u8 BoxItem::slot_y()
{
    u8 slot = index_get();
    if (slot < BOX_ITEM_COLUMNS)
        return BOX_ITEM_TOP_Y;
    return BOX_ITEM_BOTTOM_Y;
}

/* The slot's circle cell at its place. */
Cell *BoxItem::circle_create()
{
    static CellFiles files = {"tbox_circle.NCBR", "tbox_circle.NCLR", "tbox_circle.NCER",
                              "tbox_circle.NANR"};

    XbbTable *gfx_table = static_cast<BoxBase *>(console_get())->gfx_table_get();
    const char *anims = files.anims;
    NNSG2dBinaryFileHeader *tiles =
        static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(files.tiles));
    NNSG2dBinaryFileHeader *palette =
        static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(files.palette));
    NNSG2dBinaryFileHeader *cells =
        static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(files.cells));
    NNSG2dBinaryFileHeader *anim =
        static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(anims));
    u8 x = slot_x();
    return cell_create_data_animated(tiles, palette, cells, anim, files.tiles, files.palette,
                                     files.cells, anims, x, slot_y());
}

/* Show the circle's animation for the console kind. */
void BoxItem::circle_refresh()
{
    Cell *circle = circle_get();
    bool all_held;
    u16 index;
    if (circle == 0) {
        return;
    }
    all_held = hold_state_get() == ITEM_HOLD_ALL;
    index = circle_anim_index(console_get()->kind_get() & 0xff, all_held);
    NNS_G2dInitCellAnimation(circle->cell_animation,
                             NNS_G2dGetAnimSequenceByIdx(circle->anim_bank, index),
                             circle->cell_bank);
}

/* The cell's stack from the box page. */
ItemStack *BoxItem::stack_read(ItemStack *stack)
{
    BoxPage *page = static_cast<BoxPage *>(page_get());
    u8 index = index_get();
    page->stack_read(stack, index);
    return stack;
}

/* Write the cell's stack back to the box page. */
void BoxItem::stack_write()
{
    BoxPage *page = static_cast<BoxPage *>(page_get());
    ItemStack *stack = item_stack();
    u8 index = index_get();
    page->stack_write(stack, index);
}

/* The page decides what the box accepts. */
bool BoxItem::accepts(u8 item_class)
{
    ConsoleTrunk *trunk = page_get()->trunk_get();
    return trunk->accepts(item_class);
}

ItemCellDepth BoxItem::depth()
{
    return BOX_ITEM_DEPTH;
}

/* The circle's animation for console kind `kind`: a pair for each kind, the second when `all_held`
 * is set. */
unsigned short BoxItem::circle_anim_index(int kind, int all_held)
{
    unsigned short value;

    value = 0;
    switch (kind) {
    case CONSOLE_KIND_REFRIGERATOR:
        value = CONSOLE_KIND_REFRIGERATOR * CIRCLE_ANIMS_PER_KIND;
        break;
    case CONSOLE_KIND_CABINET:
        value = CONSOLE_KIND_CABINET * CIRCLE_ANIMS_PER_KIND;
        break;
    case CONSOLE_KIND_BEAUTY_BOX:
        value = CONSOLE_KIND_BEAUTY_BOX * CIRCLE_ANIMS_PER_KIND;
        break;
    case CONSOLE_KIND_QUALITY_IMPROVER:
        value = CONSOLE_KIND_QUALITY_IMPROVER * CIRCLE_ANIMS_PER_KIND;
        break;
    }
    if (all_held)
        value = value + 1;
    return value;
}
