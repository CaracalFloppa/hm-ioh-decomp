# game/shops

The shops: ShopMain, ShopMainMenu, the upper screen, buttons and rows

Notes: docs/systems/shops.md.

Files ([how to read the list](../../README.md#original-files)):

- [`shop_arrow_widget.cpp`](shop_arrow_widget.cpp) \* — The shop's arrow button ShopArrowWidget (game/shops/shop_arrow_widget.hpp)
- [`shop_button_widget.cpp`](shop_button_widget.cpp) \* — The shop's button ShopButtonWidget (game/shops/shop_button_widget.hpp)
- [`shop_enlarge_row.cpp`](shop_enlarge_row.cpp) \* — One row of the shop's enlarge list, ShopEnlargeRow (game/shops/shop_enlarge_row.hpp)
- [`shop_panel.cpp`](shop_panel.cpp) \* — The shop's upper screen ShopPanel: builds the detail panel or the extension panel, whichever the selected line wants, fading between them (game/shops/shop_panel.hpp)
- [`ShopMain.cpp`](ShopMain.cpp) — Shop screen: stock rows and pages, item info and preview
- [`ShopMainMenu.cpp`](ShopMainMenu.cpp) — Shop screen: one row of the item menu

\* our name for it: the original file's is unknown.
