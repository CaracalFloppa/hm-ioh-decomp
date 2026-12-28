# ui/assets_book

The assets book (Shisan*): the book and its pages (asset list, balance sheet, shipping, animals, buildings, cooking, fish, inhabitants, minerals), each with its panel on the upper screen (Sub*). The files keep the pages' Japanese names: shisan (assets: the book, and its first page), syushi (income and expenses: the balance sheet), syukka (shipping), zouchiku (extending a building: the buildings)

Notes: docs/systems/assets-book.md.

Files ([how to read the list](../../README.md#original-files)):

- [`shisan_animal_background.cpp`](shisan_animal_background.cpp) \* — ShisanAnimalBackground, the animals page's background: the console background, the page background and the bottom picture
- [`shisan_build_background.cpp`](shisan_build_background.cpp) \* — ShisanBuildBackground, the building page's background: the title picture and the two backgrounds
- [`shisan_cook_background.cpp`](shisan_cook_background.cpp) \* — ShisanCookBackground, the cooking page's background: the console background and the page background
- [`shisan_cursor.cpp`](shisan_cursor.cpp) \* — ShisanCursor, the assets book lists' cursor: the animated choice cell of each list kind
- [`shisan_fish_background.cpp`](shisan_fish_background.cpp) \* — ShisanFishBackground, the fish page's background: the page background, the fish drawing and the title picture
- [`shisan_inhabitant_background.cpp`](shisan_inhabitant_background.cpp) \* — ShisanInhabitantBackground, the inhabitant page's background: the page background, the title picture and the list's background
- [`shisan_list_base.cpp`](shisan_list_base.cpp) \* — ShisanListBase, the base of the assets book lists: the pair of scroll arrows above and below a list
- [`shisan_mineral_background.cpp`](shisan_mineral_background.cpp) \* — ShisanMineralBackground, the minerals page's background: the page background and the title picture
- [`shisan_mineral_list.cpp`](shisan_mineral_list.cpp) \* — ShisanMineralList, the mineral page's list: the minerals of rom/shisan/mineral.bin on a ring of four rows, three visible, scrolled one row per step
- [`shisan_return_button.cpp`](shisan_return_button.cpp) \* — The return button of the assets book's pages: shown pressed while touched, and a release on it sends the page back
- [`shisan_shisan_background.cpp`](shisan_shisan_background.cpp) \* — ShisanShisanBackground, the background of the assets book's asset list: the picture, then the ranch name, the word "Ranch" (s_ranch_words) and the page title (s_page_titles) across its top
- [`shisan_syukka_background.cpp`](shisan_syukka_background.cpp) \* — ShisanSyukkaBackground, the shipping page's background: the console background and the page background
- [`shisan_syukka_list.cpp`](shisan_syukka_list.cpp) \* — ShisanSyukkaList, the shipping page's list: the items of the selected category's rom/shisan/syukka*.bin on the menu's ring of four rows, three visible, scrolled one row per step
- [`shisan_syushi_background.cpp`](shisan_syushi_background.cpp) \* — ShisanSyushiBackground, the balance sheet's background: the title picture, the page background and the season picture
- [`shisan_syushi_list.cpp`](shisan_syushi_list.cpp) \* — ShisanSyushiList, the balance sheet's day list: the recorded days of the month, five shown on a ring of six, scrolled one day per step
- [`ShisanAnimal.cpp`](ShisanAnimal.cpp) — Assets book: the animal page
- [`ShisanAnimalLabel.cpp`](ShisanAnimalLabel.cpp) — Assets book, animal page: one row of the animal list
- [`ShisanAnimalList.cpp`](ShisanAnimalList.cpp) — Assets book, animal page: the animal list
- [`ShisanAnimalMenu.cpp`](ShisanAnimalMenu.cpp) — Assets book, animal page: the category tab menu
- [`ShisanAnimalMenuTab.cpp`](ShisanAnimalMenuTab.cpp) — Assets book, animal page: the four category tabs
- [`ShisanArrow.cpp`](ShisanArrow.cpp) — Assets book: the list scroll arrows
- [`ShisanBasePart.cpp`](ShisanBasePart.cpp) — Assets book: base class of its pages
- [`ShisanBuild.cpp`](ShisanBuild.cpp) — Assets book: the building (zouchiku) page
- [`ShisanBuildCard.cpp`](ShisanBuildCard.cpp) — Assets book, building page: the building cards
- [`ShisanCook.cpp`](ShisanCook.cpp) — Assets book: the cooking page
- [`ShisanCookLabel.cpp`](ShisanCookLabel.cpp) — Assets book, cooking page: one row of the recipe list
- [`ShisanCookList.cpp`](ShisanCookList.cpp) — Assets book, cooking page: the recipe list
- [`ShisanCookMenu.cpp`](ShisanCookMenu.cpp) — Assets book, cooking page: the tabs and list
- [`ShisanCookMenuTab.cpp`](ShisanCookMenuTab.cpp) — Assets book, cooking page: the six course tabs
- [`ShisanFish.cpp`](ShisanFish.cpp) — Assets book: the fish page
- [`ShisanFishLabel.cpp`](ShisanFishLabel.cpp) — Assets book, fish page: one row of the fish list
- [`ShisanFishList.cpp`](ShisanFishList.cpp) — Assets book, fish page: the fish list
- [`ShisanInhabitant.cpp`](ShisanInhabitant.cpp) — Assets book: the inhabitants page
- [`ShisanInhabitantLabel.cpp`](ShisanInhabitantLabel.cpp) — Assets book, inhabitants page: one row of the list
- [`ShisanInhabitantList.cpp`](ShisanInhabitantList.cpp) — Assets book, inhabitants page: the list
- [`ShisanMain.cpp`](ShisanMain.cpp) — The assets book (shisan): holds the current page
- [`ShisanMenu.cpp`](ShisanMenu.cpp) — Assets book: the page menu along the top
- [`ShisanMenuIcon.cpp`](ShisanMenuIcon.cpp) — Assets book: the nine page icons
- [`ShisanMineral.cpp`](ShisanMineral.cpp) — Assets book: the mineral page
- [`ShisanMineralLabel.cpp`](ShisanMineralLabel.cpp) — Assets book, mineral page: one row of the list
- [`ShisanShisan.cpp`](ShisanShisan.cpp) — Assets book: the asset list
- [`ShisanShisanIcon.cpp`](ShisanShisanIcon.cpp) — Assets book, asset list: its icons
- [`ShisanSyukka.cpp`](ShisanSyukka.cpp) — Assets book: the shipping page
- [`ShisanSyukkaLabel.cpp`](ShisanSyukkaLabel.cpp) — Assets book, shipping page: one row of the list
- [`ShisanSyukkaMenu.cpp`](ShisanSyukkaMenu.cpp) — Assets book, shipping page: the category tabs and list
- [`ShisanSyukkaMenuTab.cpp`](ShisanSyukkaMenuTab.cpp) — Assets book, shipping page: the six category tabs
- [`ShisanSyushi.cpp`](ShisanSyushi.cpp) — Assets book: the balance sheet
- [`ShisanSyushiLabel.cpp`](ShisanSyushiLabel.cpp) — Assets book, balance sheet: one day's row
- [`SubAnimal.cpp`](SubAnimal.cpp) — Upper screen: the assets book's animal panel
- [`SubBalance.cpp`](SubBalance.cpp) — Upper screen: the balance sheet
- [`SubFishing.cpp`](SubFishing.cpp) — Upper screen: the fish page
- [`SubInhabitant.cpp`](SubInhabitant.cpp) — Upper screen: the assets book's inhabitants panel
- [`SubMine.cpp`](SubMine.cpp) — Upper screen: the mineral page
- [`SubShisanMain.cpp`](SubShisanMain.cpp) — Upper screen: the assets book's asset list (island name, player, spouse, child)

\* our name for it: the original file's is unknown.
