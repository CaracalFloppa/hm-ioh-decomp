# game/items

The item database, item records and their containers, the Item object on the field

Notes: docs/systems/items-and-rucksack.md.

Files ([how to read the list](../../README.md#original-files)):

- [`container_slots.cpp`](container_slots.cpp) \* — Searching a container's stacks, comparing two, and how fast storage lets items age
- [`Item.cpp`](Item.cpp) — An item shown in the field: carried, thrown, placed
- [`item_containers.cpp`](item_containers.cpp) \* — The items in the toolbar, the rucksack and the house's storage: finding, counting, taking and storing them, and what a day does to them
- [`item_helpers.cpp`](item_helpers.cpp) \* — The hearts of a heart row, the indoor test, the toolbar's icons and the item grades
- [`ItemDataBase.cpp`](ItemDataBase.cpp) — Item catalog: the records from ItemDataBaseU.bin

\* our name for it: the original file's is unknown.
