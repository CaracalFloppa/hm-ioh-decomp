# game/cooking

Cooking: the recipe logic (CookUtil) and the cooking screen (Cook*, BoxCook*, BoxItemCook*, SubRecipe)

Notes: docs/systems/cooking.md.

Files ([how to read the list](../../README.md#original-files)):

- [`BoxCook.cpp`](BoxCook.cpp) — Cooking console: pick ingredients from the rucksack or storage
- [`BoxCookButton.cpp`](BoxCookButton.cpp) — Cooking console: the cook and leave buttons
- [`BoxCookChange.cpp`](BoxCookChange.cpp) — Cooking console: the two buttons that show the rucksack or the refrigerator pages
- [`BoxItemCook.cpp`](BoxItemCook.cpp) — Cooking console: the ingredient slots
- [`BoxItemCookEquip.cpp`](BoxItemCookEquip.cpp) — Cooking console: the equipment pane's cells
- [`BoxItemCookFridge.cpp`](BoxItemCookFridge.cpp) — Cooking console: the refrigerator pane's cells
- [`BoxItemCookRuck.cpp`](BoxItemCookRuck.cpp) — Cooking console: the rucksack pane's cells
- [`BoxTrunkCook.cpp`](BoxTrunkCook.cpp) — Cooking console: its trunk (rucksack, equipment and refrigerator pages)
- [`Cook.cpp`](Cook.cpp) — Cooking screen: recipe list, ingredients and the make-count window
- [`cook_cell.cpp`](cook_cell.cpp) \* — The cook console's page cell, the base of the rucksack, equipment and refrigerator pages' cells: tapped, it goes to the slot of its item (or the first free one) and gets a check sprite
- [`cook_pane.cpp`](cook_pane.cpp) \* — The cook console's recipe pane: the pot, the recipe line and the six ingredient slots
- [`cook_restores.cpp`](cook_restores.cpp) \* — The Stamina and Fullness a dish restores, each a sum over its topping records
- [`CookArrow.cpp`](CookArrow.cpp) — Cooking screen: the make-count arrows
- [`CookButton.cpp`](CookButton.cpp) — Cooking screen: the make and cancel buttons
- [`CookUtil.cpp`](CookUtil.cpp) — Cooking data helpers (recipes from cookstuff.bin)
- [`CookWindow.cpp`](CookWindow.cpp) — Cooking screen: the make-count window
- [`SubRecipe.cpp`](SubRecipe.cpp) — Upper screen: the recipe page

\* our name for it: the original file's is unknown.
