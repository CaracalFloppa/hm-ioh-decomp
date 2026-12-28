# Cooking

With a kitchen at home you turn food into dishes: choose a recipe you know, add what you like, and say how many. You can
eat a dish, ship it or give it away. `Cook` is the kitchen's screen.

## Learning recipes

There are 195 recipes. The kitchen brings two (Cooked Rice and Bread); Luke in the Diner and Madelynn in the Café find
others from an ingredient you hold out to them, one a day each, when their kitchen is remodeled. Three tries in ten fail
and use up the ingredient, but not the day: you can try again at once. The Harvest Goddess teaches the last 18 on the
mine's last floor. All of that is in [scripts](script-vm.md), and the code only remembers which you know
(`GameState::recipe_known_set`).

## Making a dish

| You choose | Ingredients |
|---|---|
| basic recipe | the recipe's own |
| best recipe | those, and the extra ones you wrote down |
| some alterations | the recipe's own, and what you add yourself |

- The pot holds six ingredients, each item once. The recipe's own can be exchanged for a better stack, not taken out.
- They come from the rucksack, the tool slots and, if they are food, from the Refrigerator. The Cabinet isn't searched.
- For the first two ways you say which stacks to use: the best, the largest, the freshest, or "random". Random isn't
  random: it takes the worst (`COOK_POT_RANDOM`).
- What you add yourself must be food or goods. Each recipe has a list of extras that go with it. Any other makes a
  Failed Dish.
- You can make as many at once as the smallest stack allows.

The dish's quality, size and freshness are the averages of the ingredients, rounded down
(`CookIngredient::dish_preview_build`). The dishes go to the rucksack, or to the tool slots when it is full. Cooking
gives 10 rancher points, however many dishes you make.

## The recipe journal

When you make a recipe with "some alterations" for the first time, it is written down with its extras, and you get 40
rancher points more; later the game asks. It also keeps the best dish you made of it (`GameState::recipe_best_set`).

The journal does more than remember. A dish restores the recipe's own stamina and fullness, plus those of the extras
**in the journal**, not of what was in the pot (`cook_dish_restore_sums`). So when you write down Salad with Turnip,
every Salad you have restores more, even those made before.

## What a dish restores

| | |
|---|---|
| Stamina | the sum for the recipe and its extras x (quality + freshness) / 200 |
| Fullness | the sum for the recipe and its extras x size / 100 |

An extra can take away too: a Toadstool costs a Salad 50 stamina. The Failed Dish has values of its own.

## The files

`rom/cooking/cookstuff.bin` has the ingredients of each recipe, and `rom/cooking/cooktopping.bin` what the recipe and
each extra restore ([cooking](../formats/cooking.md)).

## Edges

- The line "Compared to the basic recipe" really compares with the recipe you wrote down ([bug](../bugs.md#cooking)).
- With an ingredient whose stack is empty you can make dishes from nothing ([bug](../bugs.md#cooking)).
- You need a free place before you start, even if the dish would join a stack.

## For modders

The [boundary audit](../audits/cooking.md) lists each unchecked access.

**Recipes**

- A new dish needs its record and its case in `GameState::recipe_index`. A dish that isn't there counts as a Salad.
- The recipe journal has exactly 195 rows, one a dish (`RECIPE_JOURNAL_COUNT`). One more moves what follows in the save,
  so an older save loads shifted.
- Each recipe has at least one ingredient of its own, and each item once.
- A recipe's own ingredients and its extras are together six at most, or the upper screen writes past its lists.
- Each extra in the journal has its record in `cooktopping.bin`. Without it the game stops when it asks what the dish
  restores.

**Screens**

- The Refrigerator's material is 0 to 3.
- The page numbers are right for up to 9 rucksack pages and 19 of the Refrigerator.

## The code

Start with `Cook::step_list`, then `CookIngredient` and `cook_restores.cpp`. All files but one are in
`src/game/cooking/`.

| File | What |
|---|---|
| `Cook.cpp` | the screen's steps |
| `CookUtil.cpp` | the pot, the recipe files, making the dish |
| `cook_restores.cpp` | what a dish restores |
| `CookWindow.cpp`, `CookArrow.cpp`, `CookButton.cpp` | how many |
| `BoxCook.cpp`, `BoxTrunkCook.cpp`, `BoxItemCook.cpp` | choosing the ingredients |
| `SubRecipe.cpp` | the upper screen |
| `src/ui/assets_book/ShisanCook.cpp` | the list of recipes ([assets book](assets-book.md)) |
