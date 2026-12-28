/* BoxItemCook.hpp: the cook screen's ingredient slots. */
#ifndef IOH_BOX_ITEM_COOK_HPP
#define IOH_BOX_ITEM_COOK_HPP

#include "common/types.h"

#include "ui/rucksack/item_cell.hpp"

struct CookCell;
struct CookIngredient;
struct CookPane;

/* The slots' x (BoxItemCook::slot_x): the first one's, and the step to the next. */
#define BOX_ITEM_COOK_FIRST_X 58
#define BOX_ITEM_COOK_SPACING 34

/* A pot slot's state (BoxItemCook::state). */
enum CookSlotState {
    COOK_SLOT_RECIPE, /* shows the recipe's item */
    COOK_SLOT_HELD,   /* holds a page cell */
    COOK_SLOT_EMPTY,
};

/* BoxItemCook: an ingredient slot of the cook screen's recipe pane, an ItemCell. The pane builds
 * six (array_create); a slot shows the item of the recipe, a page cell put in it or nothing
 * (CookSlotState), and draws its circle in that state's color. */
struct BoxItemCook : ItemCell {
    BoxItemCook();
    virtual ~BoxItemCook();
    virtual void press();
    virtual void outside();      /* none */
    virtual void not_touching(); /* none */
    virtual Cell *circle_create();
    virtual u8 slot_x();
    virtual u8 slot_y();
    CookIngredient *ingredient_get(CookIngredient *out);
    void init(CookPane *pane, u8 index);
    void adopt(BoxItemCook *other);
    void clear();
    bool remove();
    void recipe_item_set(int item_id);
    void recipe_cell_swap(CookCell *cell);
    void held_cell_swap(CookCell *cell);
    void cell_set(CookCell *cell);
    u8 state_get();

    static BoxItemCook *array_create(CookPane *pane);

    u8 state; /* a CookSlotState */
    CookPane *pane;
    CookCell *cell; /* the page cell shown */
};

IOH_CHECK_OFFSET(BoxItemCook, state, 0x48);
IOH_CHECK_OFFSET(BoxItemCook, pane, 0x4C);
IOH_CHECK_OFFSET(BoxItemCook, cell, 0x50);
IOH_CHECK_SIZE(BoxItemCook, 0x54);

#endif
