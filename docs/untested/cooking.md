# Untested: Cooking

What the tests of [Cooking](../systems/cooking.md) don't notice, for each source. [README.md](README.md) says how to read it.

## `src/game/cooking/BoxCookChange.cpp`

| Function | What can change unnoticed |
|---|---|
| `BoxCookChange::init` | a number one higher; a number one lower; a number that becomes 0 |

No session enters the destructor of `BoxCookChange`.

## `src/game/cooking/BoxItemCookEquip.cpp`

No session enters the destructor of `BoxItemCookEquip`.

## `src/game/cooking/CookUtil.cpp`

| Function | What can change unnoticed |
|---|---|
| `CookIngredient::dish_make` | a number one lower |
| `cook_recorded_ingredients_available` | a number one lower; a condition reversed |
| `cook_base_ingredients_available` | a condition reversed (2 places); a number that becomes 0 |
| `CookIngredient::pot_max_make_count` | a number one lower |
| `CookIngredient::pot_items_build` | a number one lower |
| `cook_recipe_slots_read` | the call to `File::close` left out |
| `cook_toppings_load` | the call to `File::close` left out; a large constant one higher |
| `CookIngredient::find_best` | a number one higher; a number one lower |
| `cook_ingredient_available` | a number one higher; a condition reversed |

## `src/game/cooking/BoxCook.cpp`

| Function | What can change unnoticed |
|---|---|
| `BoxCook::BoxCook` | a value not stored (2 places) |
| `BoxCook::message_done` | the call to `ConsoleBase::ready_set` left out; a number that becomes 0 |
| `BoxCook::choose` | a condition reversed |
| `BoxCook::dish_failed` | a condition reversed |

No session enters the destructor of `BoxCook`.

## `src/game/cooking/BoxCookButton.cpp`

| Function | What can change unnoticed |
|---|---|
| `BoxCookButton::BoxCookButton` | the call to `MenuWidget::MenuWidget` left out |
| `BoxCookButton::~BoxCookButton` | a value not stored; a number one higher (3 places); a number one lower; a condition reversed |
| `BoxCookButton::init` | the call to `Cell::sequence_set` left out; a number one lower |
| `BoxCookButton::button_x` | a number one lower |

No session enters the destructor of `BoxCookButton`.

## `src/game/cooking/CookArrow.cpp`

| Function | What can change unnoticed |
|---|---|
| `CookArrow::CookArrow` | the call to `MenuWidget::MenuWidget` left out; a number one higher; a value not stored |
| `CookArrow::array_create` | a number one lower |
| `CookArrow::init` | a number one higher |

No session enters the destructor of `CookArrow`.

## `src/game/cooking/CookButton.cpp`

| Function | What can change unnoticed |
|---|---|
| `CookButton::CookButton` | the call to `MenuWidget::MenuWidget` left out |
| `CookButton::~CookButton` | a number one higher |
| `CookButton::init` | the call to `Cell::sequence_set` left out |
| `CookButton::button_x` | a number one lower |

No session enters the destructor of `CookButton`.

## `src/game/cooking/cook_pane.cpp`

| Function | What can change unnoticed |
|---|---|
| `CookPane::ingredients_get` | a number one higher |
| `CookPane::has_recipe_item` | a condition reversed |
| `CookPane::recipe_cell_swap` | a number one higher |
| `CookPane::held_cell_swap` | a number one lower |

No session enters the destructor of `CookPane`.

## `src/game/cooking/BoxTrunkCook.cpp`

| Function | What can change unnoticed |
|---|---|
| `BoxTrunkCook::BoxTrunkCook` | a value not stored |
| `BoxTrunkCook::page_number_update` | a large constant one higher (2 places) |
| `BoxTrunkCook::digits_create` | a number one higher; the call to `Cell::sequence_set` left out |

No session enters the destructor of `BoxTrunkCook`.

## `src/game/cooking/BoxItemCook.cpp`

| Function | What can change unnoticed |
|---|---|
| `BoxItemCook::BoxItemCook` | a value not stored |
| `BoxItemCook::init` | a number one higher |
| `BoxItemCook::remove` | a condition reversed |
| `BoxItemCook::circle_create` | a number one higher |

No session enters the destructor of `BoxItemCook`.

## `src/game/cooking/SubRecipe.cpp`

| Function | What can change unnoticed |
|---|---|
| `SubRecipe::SubRecipe` | a number that becomes 0 |
| `SubRecipe::~SubRecipe` | a value not stored (6 places); the call to `GX_HBlankIntr` left out; a number one higher; the call to `SubItemDetail::~SubItemDetail` left out; the call to `SubScreenBase::~SubScreenBase` left out |
| `SubRecipe::show_recipe` | the call to `DC_FlushRange` left out (2 places) |

No session enters `SubRecipe::vblank`, `SubRecipe::update` or the destructor of `SubRecipe`.

## `src/game/cooking/cook_cell.cpp`

| Function | What can change unnoticed |
|---|---|
| `CookCell::CookCell` | a value not stored |
| `CookCell::~CookCell` | a value not stored |
| `CookCell::press` | a number one lower; the call to `sound_play` left out (3 places); a call left out; a number one higher (2 places); a number that becomes 0 |

No session enters the destructor of `CookCell`.

## `src/game/cooking/Cook.cpp`

| Function | What can change unnoticed |
|---|---|
| `Cook::Cook` | a number one lower; a value not stored |
| `Cook::update` | a number one higher |
| `Cook::step_window` | a number one higher |
| `Cook::step_exit` | a number one lower; a number that becomes 0 |
| `Cook::step_console_to_list` | a number one lower; the call to `ShisanMain::touch_enabled_set` left out; a value not stored (2 places) |
| `Cook::step_list_to_console` | a value not stored |
| `Cook::text_make_choice` | a value not stored (3 places); the call to `brightness_fade_start` left out; a number one higher |
| `Cook::text_pot_choice` | a condition reversed; a value not stored |
| `Cook::window_cancel` | a number one higher; a value not stored |
| `Cook::step_console_window` | a number one higher |

No session enters `Cook::text_list`, `Cook::text_missing` or the destructor of `Cook`.

## `src/game/cooking/CookWindow.cpp`

| Function | What can change unnoticed |
|---|---|
| `CookWindow::CookWindow` | the call to `MI_CpuCopy8` left out |
| `CookWindow::state_update` | a number one lower |
| `CookWindow::offer_overwrite` | a value not stored (2 places) |

No session enters `CookWindow::overwrite_choice`, `CookWindow::steps_end` or the destructor of `CookWindow`.

## `src/game/cooking/BoxItemCookFridge.cpp`

| Function | What can change unnoticed |
|---|---|
| `BoxItemCookFridge::BoxItemCookFridge` | the call to `CookCell::CookCell` left out |
| `BoxItemCookFridge::slot_x` | a large constant one higher; a number one lower; a large constant one lower |
| `BoxItemCookFridge::ingredient_get` | a value not stored |
| `BoxItemCookFridge::slot_y` | a number one higher; a number one lower |

## `src/game/cooking/BoxItemCookRuck.cpp`

| Function | What can change unnoticed |
|---|---|
| `BoxItemCookRuck::array_create` | a number that becomes 0 |
