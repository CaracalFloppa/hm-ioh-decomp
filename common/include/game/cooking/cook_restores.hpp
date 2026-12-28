/* cook_restores.hpp: the Stamina and Fullness a dish restores. */
#ifndef IOH_COOK_RESTORES_HPP
#define IOH_COOK_RESTORES_HPP

struct CookIngredient;
void cook_dish_restore_sums(short *out_stamina, short *out_fullness, int recipe);
void cook_restore_sums(short *recorded_stamina, short *recorded_fullness, short *pot_stamina,
                       short *pot_fullness, CookIngredient *pot, int recipe);

#endif
