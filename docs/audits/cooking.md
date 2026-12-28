# Boundary audit: cooking

The checklist of the known bug classes for the files of [cooking](../systems/cooking.md). Each row is a site whose shape matches a class; its verdict is the reviewer's: `safe:` and why the value stays in range, or `bug:` and what goes wrong (the function at fault has a `BUG:` comment). A `safe:` verdict names its kind: `guarded` (the code checks), `data` (retail's data never reaches it) or `callers` (retail's callers never pass it); each `data` / `callers` one is an invariant in the system page's "For modders" section.

Classes: unsigned-sub (an unsigned subtraction compared, divided or used as an index), calendar-wrap (a date or time moved with no wrap), small-counter (an 8 / 16-bit counter with no cap), table-index (a table indexed by an unchecked value), divide (by a value that may be zero), count-index (a pointer table indexed by a value never compared with the count kept beside it), zero-wrap (an unsigned count taken down and then tested for 0: from 0 it wraps to its maximum).

## `src/game/cooking/BoxCook.cpp`

No sites.

## `src/game/cooking/BoxCookButton.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `BoxCookButton::init` | table-index | `name = file_names[this->index][i]` | file_names[this -> index]: index unchecked | safe: callers: index is init's argument, and its one caller, BoxCookButton::array_create, passes 0..BOX_COOK_BUTTON_COUNT - 1 (cook, leave): the table's 2 rows |
| `BoxCookButton::init` | table-index | `cell = cell_create_data_animated( files[CELL_TILE_FILE_TILES], this->console->choice_palette_get(), files[CELL_TILE_FILE_CELLS], files[CELL_TILE_FILE_ANIMS], fi` | file_names[button]: button (from a field) unchecked | safe: callers: index is init's argument, and its one caller, BoxCookButton::array_create, passes 0..BOX_COOK_BUTTON_COUNT - 1 (cook, leave): the table's 2 rows |

## `src/game/cooking/BoxCookChange.cpp`

No sites.

## `src/game/cooking/BoxItemCook.cpp`

No sites.

## `src/game/cooking/BoxItemCookEquip.cpp`

No sites.

## `src/game/cooking/BoxItemCookFridge.cpp`

No sites.

## `src/game/cooking/BoxItemCookRuck.cpp`

No sites.

## `src/game/cooking/BoxTrunkCook.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `BoxTrunkCook::page_sprite_get` | table-index | `return page_sprites[index]` | page_sprites[index]: index unchecked | safe: callers: its two callers pass 0 (BoxPageRuck, the cooking page's equipment sprite) and 1 (the equipment page's title), the 2 sprites |
| `BoxTrunkCook::backdrop_file` | table-index | `return s_backdrop_files[material][file]` | s_backdrop_files[material]: material unchecked; s_backdrop_files[file]: file unchecked | safe: callers: its one caller, the constructor, passes STAT_REFRIGERATOR_MATERIAL, whose writers set only MATERIAL_LUMBER .. MATERIAL_MYTHIC_STONE (0..3: the storage reset and the daily refresh of an ordered refrigerator), the table's MATERIAL_COUNT rows; file is a CellFileKind constant |

## `src/game/cooking/Cook.cpp`

No sites.

## `src/game/cooking/CookArrow.cpp`

No sites.

## `src/game/cooking/CookButton.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `CookButton::init` | table-index | `name = file_names[this->index][i]` | file_names[this -> index]: index unchecked | safe: callers: index is init's argument, and its one caller, CookButton::array_create, passes 0..COOK_BUTTONS - 1: the table's 2 rows |
| `CookButton::init` | table-index | `cell = cell_create_data_animated( files[CELL_TILE_FILE_TILES], this->window->choice_palette_get(12), files[CELL_TILE_FILE_CELLS], files[CELL_TILE_FILE_ANIMS], f` | file_names[button]: button (from a field) unchecked | safe: callers: index is init's argument, and its one caller, CookButton::array_create, passes 0..COOK_BUTTONS - 1: the table's 2 rows |

## `src/game/cooking/CookUtil.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `CookIngredient::dish_make` | divide | `s_dish.freshness = sum_freshness / ingredient_count` | by ingredient_count | safe: data: ingredient_count >= 1: the pot always holds the recipe's own ingredients first. Its two callers: CookWindow on the console's pot (CookPane fills the first slots with the recipe's items, BoxItemCook::remove refuses those, so slot 0 holds one) and on pot_items_build's pot (the recipe's items, each found by find_best in the same containers cook_base_ingredients_available found it in before the screen went on). cook_recipe_slots_read reads cookstuff.bin's record recipe_index(dish), 0..194; each of those 195 records has its first slot set (the one record with none is 195, the Failed Dish's, which recipe_index never gives: it maps 0x123 to 0) |
| `CookIngredient::dish_make` | divide | `s_dish.quality = sum_quality / ingredient_count` | by ingredient_count | safe: data: ingredient_count >= 1: the pot always holds the recipe's own ingredients first. Its two callers: CookWindow on the console's pot (CookPane fills the first slots with the recipe's items, BoxItemCook::remove refuses those, so slot 0 holds one) and on pot_items_build's pot (the recipe's items, each found by find_best in the same containers cook_base_ingredients_available found it in before the screen went on). cook_recipe_slots_read reads cookstuff.bin's record recipe_index(dish), 0..194; each of those 195 records has its first slot set (the one record with none is 195, the Failed Dish's, which recipe_index never gives: it maps 0x123 to 0) |
| `CookIngredient::dish_make` | divide | `s_dish.size = sum_size / ingredient_count` | by ingredient_count | safe: data: ingredient_count >= 1: the pot always holds the recipe's own ingredients first. Its two callers: CookWindow on the console's pot (CookPane fills the first slots with the recipe's items, BoxItemCook::remove refuses those, so slot 0 holds one) and on pot_items_build's pot (the recipe's items, each found by find_best in the same containers cook_base_ingredients_available found it in before the screen went on). cook_recipe_slots_read reads cookstuff.bin's record recipe_index(dish), 0..194; each of those 195 records has its first slot set (the one record with none is 195, the Failed Dish's, which recipe_index never gives: it maps 0x123 to 0) |
| `CookIngredient::dish_preview_build` | divide | `dish->freshness = sum_freshness / count` | by count | safe: data: count >= 1, as dish_make's n: BoxCook::choose passes the console's pot, whose first slots are the recipe's own items (CookPane's constructor; BoxItemCook::remove refuses them), and every record recipe_index reaches has a first ingredient (see dish_make) |
| `CookIngredient::dish_preview_build` | divide | `dish->quality = sum_quality / count` | by count | safe: data: count >= 1, as dish_make's n: BoxCook::choose passes the console's pot, whose first slots are the recipe's own items (CookPane's constructor; BoxItemCook::remove refuses them), and every record recipe_index reaches has a first ingredient (see dish_make) |
| `CookIngredient::dish_preview_build` | divide | `dish->size = sum_size / count` | by count | safe: data: count >= 1, as dish_make's n: BoxCook::choose passes the console's pot, whose first slots are the recipe's own items (CookPane's constructor; BoxItemCook::remove refuses them), and every record recipe_index reaches has a first ingredient (see dish_make) |

## `src/game/cooking/CookWindow.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `CookWindow::count_step` | zero-wrap | `case COOK_ARROW_DOWN: count--` | count is u16: taken down from 0 it wraps to 65535 and the test for 0 misses it | bug: a pot stack of 0 makes max_count 0 and DOWN takes count from 0 to 65535, the wrap the test for 0 misses (the function's BUG comment; docs/bugs.md) |

## `src/game/cooking/SubRecipe.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `SubRecipe::show_recipe` | table-index | `items[used] = item` | items[used]: used counted up in a loop that only the data ends | safe: data: used counts the recipe's own slots (cookstuff.bin, at most 6) and then the journal's ingredients (CookIngredient::recipe_journal_record: the cooked pot's items that are not among the slots, from a pot of 6 that held every slot), so the two together stay within items' 6 (COOK_POT_ITEMS); a cookstuff.bin record or a save whose slots and journal come to more writes past items and kinds (from code reading) |

## `src/game/cooking/cook_cell.cpp`

No sites.

## `src/game/cooking/cook_pane.cpp`

No sites.

## `src/game/cooking/cook_restores.cpp`

No sites.

