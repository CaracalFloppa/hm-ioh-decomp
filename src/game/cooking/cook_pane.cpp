/* cook_pane.cpp: the cook console's recipe pane: the pot, the recipe line and the six ingredient
 * slots.
 *
 * The class is in game/cooking/cook_pane.hpp.
 */
#include "game/cooking/cook_pane.hpp"

#include "common/heap.h"

#include "game/cooking/BoxCook.hpp"
#include "game/cooking/BoxItemCook.hpp"
#include "game/cooking/cook_cell.hpp"
#include "game/cooking/CookUtil.hpp"

#include "system/filesystem/xbb_file.hpp"
#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/sprite.hpp"

#include "ui/rucksack/item_cell.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* Constructor: the recipe line and the pot, then the six slots with the
 * recipe's ingredients. */
CookPane::CookPane(BoxCook *console)
{
    XbbTable *gfx_table;
    short items[COOK_POT_ITEMS];
    int i;

    this->console = console;
    gfx_table = console->gfx_table_get();
    sprites[0] = sprite_create_screen_named_sized(
        gfx_table->data_by_name("cook02_line.NCBR"), gfx_table->data_by_name("cook02_01.NCLR"), 128,
        128, 256, 64, "cook02_line.NCBR", "cook02_01.NCLR", 0, 0);
    sprites[0]->set_depth(2);
    sprites[1] = sprite_create_screen_named(gfx_table->data_by_name("cook02_01.NCBR"),
                                            gfx_table->data_by_name("cook02_01.NCLR"), 32, 128,
                                            "cook02_01.NCBR", "cook02_01.NCLR", 0, 0);
    sprites[1]->set_depth(3);
    cook_recipe_slots_read(items, this->console->recipe_get());
    slots = BoxItemCook::array_create(this);
    for (i = 0; i < ARRAY_COUNT(items); i++) {
        slots[i].recipe_item_set(items[i]);
    }
}

CookPane::~CookPane()
{
    int i;

    delete[] slots;
    for (i = 0; i < ARRAY_COUNT(sprites); i++) {
        CellSprite::destroy(sprites[i]);
    }
}

/* Each slot's update. */
bool CookPane::update()
{
    int i;

    for (i = 0; i < COOK_POT_ITEMS; i++)
        slots[i].update();
    return true;
}

/* Queue the recipe line and the pot, then draw the slots. */
void CookPane::draw()
{
    BillboardDrawList *list = BillboardDrawList::instance();
    for (int i = 0; i < ARRAY_COUNT(sprites); i++)
        list->submit(sprites[i]);
    for (int j = 0; j < COOK_POT_ITEMS; j++)
        slots[j].render();
}

/* The six slots' ingredients into `out`. */
CookIngredient *CookPane::ingredients_get(CookIngredient *out)
{
    int i;
    CookIngredient *ingredient = out;

    for (i = 0; i < COOK_POT_ITEMS; i++) {
        slots[i].ingredient_get(ingredient);
        ingredient++;
    }
    return out;
}

/* Close the gap of the first empty slot: each later slot moves up one. */
void CookPane::compact()
{
    int i;

    for (i = 0; i < COOK_POT_ITEMS - 1; i++) {
        if (slots[i].state_get() == COOK_SLOT_EMPTY)
            break;
    }
    if (i >= COOK_POT_ITEMS - 1)
        return;
    for (; i < COOK_POT_ITEMS - 1; i++) {
        if ((&slots[i] + 1)->state_get() == COOK_SLOT_EMPTY) {
            slots[i].clear();
            return;
        }
        slots[i].adopt(&slots[i] + 1);
    }
    slots[COOK_POT_ITEMS - 1].clear();
}

/* A slot shows the recipe's `item_id` (COOK_SLOT_RECIPE). */
bool CookPane::has_recipe_item(int item_id)
{
    int i;

    for (i = 0; i < COOK_POT_ITEMS; i++) {
        if (slots[i].state_get() == COOK_SLOT_RECIPE && slots[i].item_id_get() == item_id)
            return true;
    }
    return false;
}

/* Put `cell` in the slot showing its item for the recipe. */
void CookPane::recipe_cell_swap(CookCell *cell)
{
    int item_id = cell->item_id_get();
    int i;

    for (i = 0; i < COOK_POT_ITEMS; i++) {
        if (slots[i].state_get() == COOK_SLOT_RECIPE && slots[i].item_id_get() == item_id) {
            slots[i].recipe_cell_swap(cell);
            return;
        }
    }
}

/* A slot holds a cell of `item_id` (COOK_SLOT_HELD). */
bool CookPane::has_held_item(int item_id)
{
    int i;

    for (i = 0; i < COOK_POT_ITEMS; i++) {
        if (slots[i].state_get() == COOK_SLOT_HELD && slots[i].item_id_get() == item_id)
            return true;
    }
    return false;
}

/* Put `cell` in the slot holding a cell of its item. */
void CookPane::held_cell_swap(CookCell *cell)
{
    int item_id = cell->item_id_get();
    int i;

    for (i = 0; i < COOK_POT_ITEMS; i++) {
        if (slots[i].state_get() == COOK_SLOT_HELD && slots[i].item_id_get() == item_id) {
            slots[i].held_cell_swap(cell);
            return;
        }
    }
}

/* The last slot is empty. */
bool CookPane::has_room()
{
    return slots[COOK_POT_ITEMS - 1].state_get() == COOK_SLOT_EMPTY;
}

/* Put `cell` in the first empty slot. */
void CookPane::cell_put(CookCell *cell)
{
    int i;

    for (i = 0; i < COOK_POT_ITEMS; i++) {
        if (slots[i].state_get() == COOK_SLOT_EMPTY) {
            slots[i].cell_set(cell);
            return;
        }
    }
}

BoxCook *CookPane::console_get()
{
    return console;
}
