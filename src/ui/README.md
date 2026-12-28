# ui

The menu framework: MenuWidget, the upper-screen bases (SubScreenBase, SpriteScreen, SubBgScroll) and the shared item detail pane SubItemDetail with its base

Notes: docs/systems/menus.md.

Folders:

- [`assets_book/`](assets_book/) The assets book (Shisan*): the book and its pages (asset list, balance sheet, shipping, animals, buildings, cooking, fish, inhabitants, minerals), each with its panel on the upper screen (Sub*). The files keep the pages' Japanese names: shisan (assets: the book, and its first page), syushi (income and expenses: the balance sheet), syukka (shipping), zouchiku (extending a building: the buildings)
- [`diary/`](diary/) The diary, where games are saved and loaded, and its panel
- [`field/`](field/) The field's own screens: the HUD (MiniMap.cpp), the menu icon bar, the equipment icons, the tutorial panel and the festival title card
- [`name_entry/`](name_entry/) The name-entry keyboard and the birthday entry, with their shared upper screen SubNameBirth
- [`rucksack/`](rucksack/) The rucksack, the storage boxes and the suteki console (ConsoleBase / BoxBase / Ruck families), their cells, drags and sprites. "Suteki" is Japanese for "wonderful": the console where Charlie fits Wonderfuls to a tool.
- [`title/`](title/) The title sequence: logos, language select, opening, the title screen and its pages (incl. the Wi-Fi start page), and the credits (Staffroll)

Files ([how to read the list](../README.md#original-files)):

- [`item_detail_base.cpp`](item_detail_base.cpp) \* — An empty polymorphic base of the item detail panel (SubItemDetail)
- [`menu_widget.cpp`](menu_widget.cpp) \* — The touch widget every button and touch row derives from
- [`sprite_screen.cpp`](sprite_screen.cpp) \* — The upper screen's sprite base, the class the Sub* panels with sprites derive from
- [`sub_bg_scroll.cpp`](sub_bg_scroll.cpp) \* — SubBgScroll (ui/sub_bg_scroll.hpp), the sub screen's BG3 scroller, a base of the Sub* screens
- [`sub_screen_base.cpp`](sub_screen_base.cpp) \* — The upper screen's BG base, the class the Sub* panels derive from: it clears the BG screen buffers and draws right-aligned numbers
- [`SubItemDetail.cpp`](SubItemDetail.cpp) — Upper screen: the item, tool and shipped-item detail pane

\* our name for it: the original file's is unknown.
