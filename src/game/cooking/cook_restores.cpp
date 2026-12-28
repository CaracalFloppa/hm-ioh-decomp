/* cook_restores.cpp: the Stamina and Fullness a dish restores, each a sum over its topping records.
 *
 * The topping records (CookTopping) are cooktopping.bin's (CookUtil.cpp's cook_toppings_load). */
#include "game/cooking/cook_restores.hpp"

#include "common/heap.h"

#include "game/cooking/CookUtil.hpp"
#include "game/game_state/game_state.hpp"
#include "game/items/item_stack.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* The dish's two sums: the first topping record's values plus those of each ingredient
 * the recipe journal recorded for it (up to five). */
void cook_dish_restore_sums(short *out_stamina, short *out_fullness, int recipe)
{
    CookTopping *toppings;
    GameState *game_state;
    int topping_count;
    int i;

    toppings = cook_toppings_load(&topping_count, recipe);
    *out_stamina = toppings->stamina;
    *out_fullness = toppings->fullness;
    game_state = GameState::instance();
    /* The extras come from the recipe journal, not from the dish: a dish restores what its
     * recipe is written down as now, so writing a recipe down changes the dishes of it already
     * made. */
    for (i = 0; i < RECIPE_INGREDIENTS; i++) {
        int item = game_state->recipe_ingredient_get(recipe, i);
        CookTopping *topping;

        if (item == -1) {
            break;
        }
        topping = CookTopping::find(toppings, topping_count, item);
        *out_stamina += topping->stamina;
        *out_fullness += topping->fullness;
    }
    delete[] toppings;
}

/* The recorded sums (cook_dish_restore_sums) and the pot's: the first topping record's
 * values plus those of each pot ingredient that is not one of the recipe's own slots. */
void cook_restore_sums(short *recorded_stamina, short *recorded_fullness, short *pot_stamina,
                       short *pot_fullness, CookIngredient *pot, int recipe)
{
    int count;
    short slots[COOK_POT_ITEMS];
    CookTopping *toppings;
    int item;
    int i;
    CookIngredient *held;
    CookIngredient *ingredient;

    cook_dish_restore_sums(recorded_stamina, recorded_fullness, recipe);
    toppings = cook_toppings_load(&count, recipe);
    *pot_stamina = toppings->stamina;
    *pot_fullness = toppings->fullness;
    cook_recipe_slots_read(slots, recipe);
    /* `held` and `ingredient` walk the pot together. */
    for (i = 0, held = pot, ingredient = pot; i < COOK_POT_ITEMS; i++, held++, ingredient++) {
        if (held->container == -1) {
            break;
        }
        item = ingredient->stack()->item_id;
        if (!cook_recipe_slots_contain(item, slots)) {
            CookTopping *topping = CookTopping::find(toppings, count, item);
            *pot_stamina += topping->stamina;
            *pot_fullness += topping->fullness;
        }
    }
    delete[] toppings;
}
