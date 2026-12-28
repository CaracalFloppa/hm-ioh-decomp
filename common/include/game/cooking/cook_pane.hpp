/* cook_pane.hpp: the cook console's recipe pane. */
#ifndef IOH_COOK_PANE_HPP
#define IOH_COOK_PANE_HPP

#include "common/types.h"

struct BoxCook;
struct BoxItemCook;
struct CellSprite;
struct CookCell;
struct CookIngredient;

/* CookPane: the recipe pane of the cook console. It draws the recipe line and the pot and holds
 * the six ingredient slots (BoxItemCook), filled from the recipe; a page cell tapped goes to the
 * slot of its item, else to the first empty slot. */
struct CookPane {
    CookPane(BoxCook *console);
    virtual ~CookPane();
    bool update();
    void draw();
    CookIngredient *ingredients_get(CookIngredient *out); /* six */
    void compact();
    bool has_recipe_item(int item_id);
    void recipe_cell_swap(CookCell *cell);
    bool has_held_item(int item_id);
    void held_cell_swap(CookCell *cell);
    bool has_room();
    void cell_put(CookCell *cell);
    BoxCook *console_get();

    BoxItemCook *slots;     /* six */
    BoxCook *console;       /* ctor arg */
    CellSprite *sprites[2]; /* the recipe line, the pot */
};

IOH_CHECK_OFFSET(CookPane, slots, 0x04);
IOH_CHECK_OFFSET(CookPane, console, 0x08);
IOH_CHECK_OFFSET(CookPane, sprites, 0x0C);
IOH_CHECK_SIZE(CookPane, 0x14);

#endif
