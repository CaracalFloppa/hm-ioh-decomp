/* CookUtil.hpp: the cooking helpers and the pot's ingredient record. */
#ifndef IOH_COOKUTIL_HPP
#define IOH_COOKUTIL_HPP

#include "common/types.h"

struct ItemStack;

#define COOK_POT_ITEMS 6 /* a pot's ingredients; a recipe's slots in cookstuff.bin */

/* A dish's record in rom/cooking/cookstuff.bin (cook_recipe_slots_read), at its recipe_index: the
 * dish's item, then its recipe slots (items, -1 ends them). */
struct CookStuffRecord {
    u16 item;
    s16 slots[COOK_POT_ITEMS];
};
IOH_CHECK_SIZE(CookStuffRecord, 0xE);

/* Cook::make_choice, the make choice (MSG_FIELD_COOK_BEST, _BASIC, _ALTER, _QUIT in that order):
 * the best recipe (the base ingredients, then the journal's), the basic one (the base ingredients
 * only), the console, or quit. */
enum CookMakeChoice {
    COOK_MAKE_BEST,
    COOK_MAKE_BASIC,
    COOK_MAKE_ALTER,
    COOK_MAKE_QUIT,
};

/* Cook::pot_choice, how the pot's ingredients are picked (MSG_FIELD_COOK_HIGH_QUALITY, _BIG,
 * _FRESH, _RANDOM, _ALTER_QUIT in that order; CookIngredient::is_better's `pot_choice`). */
enum CookPotChoice {
    COOK_POT_HIGH_QUALITY,
    COOK_POT_BIG,
    COOK_POT_FRESH,
    COOK_POT_RANDOM, /* the lowest total: the leftovers */
    COOK_POT_QUIT,
};

/* One ingredient of the pot: where it is held and its item. A pot is COOK_POT_ITEMS of them; the
 * first without a container ends it. */
struct CookIngredient {
    CookIngredient(); /* no ingredient */
    void hold_at(int container, int page, int slot);
    ItemStack *stack(); /* the held item's stack */
    void stack_clear(); /* the stack is used up */
    void find_best(int item, int pot_choice);

    static void recipe_best_set(ItemStack *dish);
    /* `recipe` is the dish's ItemId. */
    static ItemStack *dish_make(CookIngredient *pot, int recipe, unsigned int count);
    static ItemStack *dish_preview_build(ItemStack *dish, CookIngredient *pot, int recipe);
    static int pot_max_make_count(CookIngredient *pot);
    static void recipe_journal_record(CookIngredient *pot, int recipe);
    static void pot_items_build(CookIngredient *pot, int recipe, int choice, int pot_choice);
    /* whether stack `other` beats `best` under `pot_choice` (find_best) */
    static bool is_better(ItemStack *best, ItemStack *other, int pot_choice);

    s8 container; /* -1: none */
    u8 page;      /* page and slot in the container (container_stack_read) */
    u8 slot;
    s16 item; /* -1: none */
};
IOH_CHECK_OFFSET(CookIngredient, page, 0x01);
IOH_CHECK_OFFSET(CookIngredient, item, 0x04);
IOH_CHECK_SIZE(CookIngredient, 0x06);

/* One topping record of cooktopping.bin (cook_toppings_load reads a dish's): an ingredient and
 * the two values it adds to the dish's Stamina and Fullness, not to the item record's
 * (ItemDataBase::stamina_scaled / fullness_scaled take cook_dish_restore_sums's sums for a
 * cooked dish). The first record is the dish's base. */
struct CookTopping {
    /* `item`'s record among a dish's `count` (from the second on) */
    static CookTopping *find(CookTopping *records, unsigned int count, int item);

    s16 item;
    s16 stamina;  /* the dish's base Stamina, or this topping's addition */
    s16 fullness; /* the same for Fullness */
};
IOH_CHECK_SIZE(CookTopping, 0x06);
IOH_CHECK_OFFSET(CookTopping, item, 0x00);
IOH_CHECK_OFFSET(CookTopping, stamina, 0x02);
IOH_CHECK_OFFSET(CookTopping, fullness, 0x04);

bool cook_base_ingredients_available(int recipe);
bool cook_recipe_slots_contain(int item, short *slots);
short *cook_recipe_slots_read(short *out, int recipe);
bool cook_recorded_ingredients_available(int recipe);
CookTopping *cook_toppings_load(int *count, int recipe);

bool cook_ingredient_available(int id);

#endif
