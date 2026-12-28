# game/milestones

The milestone checks (pedometer, shipping, offerings, thrown items, collapses, Witch Princess gifts, collections, fish book)

Notes: docs/systems/milestones.md.

Files ([how to read the list](../../README.md#original-files)):

- [`collapse_milestone_check.cpp`](collapse_milestone_check.cpp) \* — The collapses: the next milestone's event when the count reaches it
- [`completion_checks.cpp`](completion_checks.cpp) \* — The collection-completion milestones: every shippable item shipped, every fish caught, every mine find found
- [`fish_book_milestone_check.cpp`](fish_book_milestone_check.cpp) \* — Each fish's catches: the next milestone's event when the count reaches it
- [`offering_milestone_check.cpp`](offering_milestone_check.cpp) \* — The offerings the Harvest Goddess liked: the next milestone's event when the count reaches it
- [`pedometer_milestone_check.cpp`](pedometer_milestone_check.cpp) \* — The steps walked: the next milestone's event when the count reaches it
- [`shipping_milestone_check.cpp`](shipping_milestone_check.cpp) \* — The number shipped of each item: the next milestone's event when the count reaches it
- [`thrown_item_milestone_check.cpp`](thrown_item_milestone_check.cpp) \* — The items thrown: the next milestone's event when the count reaches it
- [`witch_princess_gift_milestone_check.cpp`](witch_princess_gift_milestone_check.cpp) \* — The gifts to the Witch Princess: the next milestone's event when the count reaches it

\* our name for it: the original file's is unknown.
