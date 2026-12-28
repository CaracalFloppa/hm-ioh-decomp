# Untested: Shops, shipping and money

What the tests of [Shops, shipping and money](../systems/shops.md) don't notice, for each source. [README.md](README.md) says how to read it.

## `src/game/shops/ShopMainMenu.cpp`

| Function | What can change unnoticed |
|---|---|
| `ShopMainMenu::ShopMainMenu` | a large constant one higher |
| `ShopMainMenu::~ShopMainMenu` | the call to `ShopMainMenu::release` left out |
| `ShopMainMenu::release` | a number one higher |
| `ShopMainMenu::position_set` | a number one higher; a value not stored |
| `ShopMainMenu::look_set` | a value not stored |

No session enters the destructor of `ShopMainMenu`.

## `src/game/shops/ShopMain.cpp`

| Function | What can change unnoticed |
|---|---|
| `ShopMain::release_children` | a value not stored |
| `ShopMain::input_disable` | a number one higher |
| `ShopMain::button_choose` | a condition reversed |
| `ShopMain::row_choose` | a value not stored |
| `ShopMain::arrow_press` | the call to `ShopArrowWidget::visible_set` left out; a condition reversed |
| `ShopMain::rows_clear` | the call to `ShopMainMenu::enabled_set` left out; a number one higher |
| `ShopMain::quantity_display_update` | a large constant one lower |

No session enters the destructor of `ShopMain`.

## `src/game/shops/shop_enlarge_row.cpp`

| Function | What can change unnoticed |
|---|---|
| `ShopEnlargeRow::ShopEnlargeRow` | the call to `MenuWidget::MenuWidget` left out; a number that becomes 0 |
| `ShopEnlargeRow::~ShopEnlargeRow` | the call to `ShopEnlargeRow::release` left out |
| `ShopEnlargeRow::release` | a number one higher; a call left out |
| `ShopEnlargeRow::focus_set` | a number one higher |
| `ShopEnlargeRow::look_set` | the call to `Cell::set_position` left out |

No session enters the destructor of `ShopEnlargeRow`.

## `src/game/shops/shop_arrow_widget.cpp`

| Function | What can change unnoticed |
|---|---|
| `ShopArrowWidget::ShopArrowWidget` | the call to `MenuWidget::MenuWidget` left out (2 places); the call to `ShopArrowWidget::sequence_set` left out; a number that becomes 0; a value not stored |
| `ShopArrowWidget::release` | a number one higher; a value not stored (2 places) |

No session enters `ShopArrowWidget::render` or the destructor of `ShopArrowWidget`.

## `src/game/shops/shop_button_widget.cpp`

| Function | What can change unnoticed |
|---|---|
| `ShopButtonWidget::ShopButtonWidget` | the call to `MenuWidget::MenuWidget` left out (2 places); the call to `Cell::sequence_set` left out (2 places); a value not stored |
| `ShopButtonWidget::release` | a number one higher (2 places); a value not stored |
| `ShopButtonWidget::enabled_set` | a number one higher |

No session enters the destructor of `ShopButtonWidget`.

## `src/game/shops/shop_panel.cpp`

| Function | What can change unnoticed |
|---|---|
| `ShopPanel::ShopPanel` | a number that becomes 0 |
| `ShopPanel::show_empty` | a value not stored |
| `ShopPanel::stack_set` | the call to `ItemStack::reset` left out |

No session enters the destructor of `ShopPanel`.
