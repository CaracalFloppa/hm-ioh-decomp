/* BoxItemCook.cpp: the cook screen's six ingredient slots.
 *
 * The class is in game/cooking/BoxItemCook.hpp.
 */
#include "game/cooking/BoxItemCook.hpp"

#include <nnsys/g2d/fmt/g2d_Common_data.h>

#include "common/heap.h"
#include "common/sound_labels.hpp"

#include "game/cooking/BoxCook.hpp"
#include "game/cooking/cook_cell.hpp"
#include "game/cooking/cook_pane.hpp"
#include "game/cooking/CookUtil.hpp"
#include "game/items/item_containers.hpp"

#include "system/filesystem/xbb_file.hpp"
#include "system/sound/sound.hpp"
#include "system/sprite/cell.hpp"

#include "ui/rucksack/console_touch_keys.hpp"
#include "ui/rucksack/ConsoleTrunk.hpp"
#include "ui/rucksack/item_cell.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* Constructor; the slot starts empty. */
BoxItemCook::BoxItemCook()
{
    visible_set(1);
    cell = 0;
    state = COOK_SLOT_EMPTY;
}

BoxItemCook::~BoxItemCook()
{
}

/* A press shows the recipe's item in the panel, takes a held cell out, or, on an empty slot,
 * clears the panel. */
void BoxItemCook::press()
{
    ConsoleBase *console;

    if (!press_gate()) {
        return;
    }
    switch (state) {
    case COOK_SLOT_RECIPE:
        sound_play(SEQ_TOUCH, SOUND_VOICE_SE);
        console = console_get();
        console->detail_show(cell);
        break;
    case COOK_SLOT_HELD:
        remove();
        break;
    case COOK_SLOT_EMPTY:
        console = console_get();
        console->detail_clear();
        break;
    }
}

void BoxItemCook::outside()
{
}

void BoxItemCook::not_touching()
{
}

/* Where the slot's ingredient is (the cell's place), none when empty. */
CookIngredient *BoxItemCook::ingredient_get(CookIngredient *out)
{
    if (cell == 0) {
        out->container = -1;
        return out;
    }
    return cell->ingredient_get(out);
}

/* The six ingredient slots of `pane`. */
BoxItemCook *BoxItemCook::array_create(CookPane *pane)
{
    u8 i;
    BoxItemCook *slots = new ("BoxItemCook.cpp(128)") BoxItemCook[COOK_POT_ITEMS];

    for (i = 0; i < COOK_POT_ITEMS; i++) {
        slots[i].init(pane, i);
    }
    return slots;
}

void BoxItemCook::init(CookPane *pane, u8 index)
{
    this->pane = pane;
    index_set(index);
    console_set(this->pane->console_get());
    circle_set(circle_create());
    touch_row_create(CONSOLE_TOUCH_KEY_FRONT);
}

/* Take over another slot's cell. */
void BoxItemCook::adopt(BoxItemCook *other)
{
    cell = other->cell;
    cell->attach(this);
    state = COOK_SLOT_HELD;
    slot_stack()->item_id = other->item_id_get();
    slot_stack()->count = 1;
    icon_build();
    circle_get()->sequence_set(state);
}

/* Empty the slot. */
void BoxItemCook::clear()
{
    cell = 0;
    state = COOK_SLOT_EMPTY;
    slot_stack()->reset();
    icon_build();
    circle_get()->sequence_set(state);
}

/* Give the cell back and close the gap; 0 when it held the recipe's item. */
bool BoxItemCook::remove()
{
    if (state == COOK_SLOT_RECIPE) {
        return false;
    }
    sound_play(SEQ_CANCEL, SOUND_VOICE_SE);
    cell->detach();
    cell = 0;
    state = COOK_SLOT_EMPTY;
    circle_get()->sequence_set(state);
    slot_stack()->reset();
    icon_build();
    pane->compact();
    return true;
}

/* Show the recipe's `item_id` (or nothing, -1) and attach the trunk cell
 * holding it. */
void BoxItemCook::recipe_item_set(int item_id)
{
    if (item_id != -1) {
        state = COOK_SLOT_RECIPE;
        slot_stack()->item_id = item_id;
        slot_stack()->count = 1;
        icon_build();
        cell = static_cast<CookCell *>(
            pane->console_get()->trunk_get()->find_cell_by_item_id(item_id, 1));
        cell->attach(this);
    } else {
        state = COOK_SLOT_EMPTY;
        slot_stack()->reset();
    }
    circle_get()->sequence_set(state);
}

/* Show `cell` instead of the recipe item's cell. */
void BoxItemCook::recipe_cell_swap(CookCell *cell)
{
    this->cell->detach();
    this->cell = cell;
    cell->attach(this);
}

/* Show `cell` instead of the held cell. */
void BoxItemCook::held_cell_swap(CookCell *cell)
{
    this->cell->detach();
    this->cell = cell;
    cell->attach(this);
}

/* Put `cell` in the slot. */
void BoxItemCook::cell_set(CookCell *cell)
{
    ItemStack *stack;

    this->cell = cell;
    state = COOK_SLOT_HELD;
    stack = slot_stack();
    stack->item_id = this->cell->item_id_get();
    slot_stack()->count = 1;
    icon_build();
    circle_get()->sequence_set(state);
    this->cell->attach(this);
}

/* The slot's circle cell at its place. */
Cell *BoxItemCook::circle_create()
{
    XbbTable *gfx_table = static_cast<BoxBase *>(console_get())->gfx_table_get();
    NNSG2dBinaryFileHeader *chr =
        static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name("cook02_00.NCBR"));
    NNSG2dBinaryFileHeader *pltt =
        static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name("cook02_00.NCLR"));
    NNSG2dBinaryFileHeader *cells =
        static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name("cook02_00.NCER"));
    NNSG2dBinaryFileHeader *anims =
        static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name("cook02_00.NANR"));
    u8 x = slot_x();
    Cell *circle =
        cell_create_data_animated(chr, pltt, cells, anims, "cook02_00.NCBR", "cook02_00.NCLR",
                                  "cook02_00.NCER", "cook02_00.NANR", x, slot_y());
    circle->set_depth(5);
    circle->sequence_set(0);
    return circle;
}

/* The slots stand in a row. */
u8 BoxItemCook::slot_x()
{
    return (index_get() * BOX_ITEM_COOK_SPACING + BOX_ITEM_COOK_FIRST_X) & 0xff;
}

u8 BoxItemCook::slot_y()
{
    return 0x80;
}

u8 BoxItemCook::state_get()
{
    return state;
}
