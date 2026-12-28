# ui/rucksack

The rucksack, the storage boxes and the suteki console (ConsoleBase / BoxBase / Ruck families), their cells, drags and sprites. "Suteki" is Japanese for "wonderful": the console where Charlie fits Wonderfuls to a tool.

Notes: docs/systems/items-and-rucksack.md.

Files ([how to read the list](../../README.md#original-files)):

- [`box_drag_cell.cpp`](box_drag_cell.cpp) \* — The drag cell of the box consoles, the item cell that follows the touch while an item is carried
- [`box_trunk_storage.cpp`](box_trunk_storage.cpp) \* — A storage box's trunk (the four boxes and the Quality Improver): BoxTrunkStorage, a ConsoleTrunk of BoxPages with the background, the box's picture, its title and the page counter
- [`BoxBase.cpp`](BoxBase.cpp) — Base class of the item-box screens (storage, cooking, the Wonderful console)
- [`BoxItem.cpp`](BoxItem.cpp) — Storage box: its item cells
- [`BoxItemEquip.cpp`](BoxItemEquip.cpp) — Storage screen: the equipment cells
- [`BoxItemRuck.cpp`](BoxItemRuck.cpp) — Storage screen: the rucksack cells
- [`BoxItemSuteki.cpp`](BoxItemSuteki.cpp) — The Wonderful console: the tool view's Wonderful slots
- [`BoxItemSutekiEquip.cpp`](BoxItemSutekiEquip.cpp) — The Wonderful console: the equipment cells
- [`BoxItemSutekiRuck.cpp`](BoxItemSutekiRuck.cpp) — The Wonderful console: the rucksack cells
- [`BoxPage.cpp`](BoxPage.cpp) — Storage screen: one page of twelve storage cells
- [`BoxPageRuck.cpp`](BoxPageRuck.cpp) — Rucksack screen: one page of twelve rucksack cells
- [`BoxSuteki.cpp`](BoxSuteki.cpp) — The Wonderful console: the rucksack trunk and the equipment trunk
- [`BoxSutekiWeapon.cpp`](BoxSutekiWeapon.cpp) — The Wonderful console: the tool's view
- [`BoxTool.cpp`](BoxTool.cpp) — The storage console: the four boxes and the Quality Improver
- [`BoxTrunkEquip.cpp`](BoxTrunkEquip.cpp) — The equipment trunk: one equipment page
- [`BoxTrunkRuck.cpp`](BoxTrunkRuck.cpp) — The rucksack trunk: the rucksack pages
- [`console_background.cpp`](console_background.cpp) \* — The background a console owns: a MenuWidget over the screen showing the console's background, where a press drops the held item cell
- [`console_return_button.cpp`](console_return_button.cpp) \* — The return button a console owns (ConsoleBase::return_button_create): a MenuWidget that shows a touch and, released inside, runs the console's back()
- [`console_sprites.cpp`](console_sprites.cpp) \* — The console's sprite and cell constructors: the background, the equipment and under-title headers, the rucksack pages' background with its title, the count digits, the page-skip arrow and the return button
- [`ConsoleArrow.cpp`](ConsoleArrow.cpp) — Item consoles: the page arrows
- [`ConsoleBase.cpp`](ConsoleBase.cpp) — Base class of the item consoles: background, return button
- [`ConsolePage.cpp`](ConsolePage.cpp) — Item consoles: one page of item cells
- [`ConsoleTrunk.cpp`](ConsoleTrunk.cpp) — Item consoles: the trunk of pages with its page-skip arrows
- [`drag_block.cpp`](drag_block.cpp) \* — The drag of a held item cell, the base of the drag cells' blocks
- [`equip_page.cpp`](equip_page.cpp) \* — The equipment page: the four equipment (toolbar) cells of the console's kind
- [`item_cell.cpp`](item_cell.cpp) \* — The item cell of the item boxes, the base of the rucksack, storage, equipment, Wonderful console and cook cells
- [`item_circle.cpp`](item_circle.cpp) \* — The circles behind the rucksack and equipment slots: the circle's animation for an item class, the rucksack circle's cell and its slots in the six-wide grid, the equipment circle's cell and its slots in the four-slot diamond
- [`ruck.cpp`](ruck.cpp) — Rucksack console: rucksack pages, equipment page, side buttons
- [`ruck_cell.cpp`](ruck_cell.cpp) \* — The cell of the rucksack screens, the base of RuckItem.cpp's and RuckItemEquip.cpp's cells and the drag cell
- [`ruck_drag_cell.cpp`](ruck_drag_cell.cpp) \* — The drag cell of the rucksack console, the item cell that follows the touch while an item is carried; dropped on a side button the item is eaten or thrown away
- [`RuckButton.cpp`](RuckButton.cpp) — Rucksack console: the two side buttons
- [`RuckItem.cpp`](RuckItem.cpp) — Rucksack screen: the item cells
- [`RuckItemEquip.cpp`](RuckItemEquip.cpp) — Rucksack screen: the equipment cells
- [`storage_cell.cpp`](storage_cell.cpp) \* — The cell of the storage screens, the base of BoxItem.cpp's, BoxItemRuck.cpp's and BoxItemEquip.cpp's cells
- [`suteki_background.cpp`](suteki_background.cpp) \* — SutekiBackground, the background of the Wonderful console's tool view: the title picture and the tool's background
- [`suteki_cell.cpp`](suteki_cell.cpp) \* — The cell of the Wonderful console's trunks, the base of BoxItemSutekiRuck.cpp's and BoxItemSutekiEquip.cpp's cells

\* our name for it: the original file's is unknown.
