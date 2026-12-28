# Items, the rucksack and the boxes

There are 398 kinds of items. What you own lies in stacks of up to 99: in the rucksack, in the four tool slots, in your
hand, or in the boxes at home. A stack (`ItemStack`) knows its item, how many there are, and how good they are: quality,
size and freshness, each 0 to 200. On a tool the same bytes hold its Wonderfuls and its water.

The item's name, price, and what it does when eaten come from one table, `ItemDataBase`
([ItemDataBase](../formats/ItemDataBase.md)).

## What a stack is worth

| | Rule |
|---|---|
| Shipping | the item's value x (quality + size + freshness) / 100, at least 1 G |
| Stamina when eaten | the item's stamina x (quality + freshness) / 200 |
| Fullness when eaten | the item's fullness x size / 100 |

For a dish, stamina and fullness come from its ingredients ([cooking](cooking.md)).

## When stacks join

- **Picked up.** Tools and animals never join, except that Fishing Rods share a stack. Crops, food and materials join a
  stack only if all three grades are the same. Everything else, such as seeds, joins any stack of its kind.
- **By hand.** Put one stack on another of the same item, and each grade becomes the average, rounded up.
- A new item goes to the rucksack, and into a tool slot when the rucksack is full.

## Where things lie

| Place | Room | Takes |
|---|---|---|
| Tool slots | 4 | everything |
| Rucksack | 1 to 3 pages of 12 | everything |
| Tool Box | 3, 6, 9 or 12 pages | tools, seeds, medicine |
| Refrigerator | the same | food |
| Cabinet | the same | the rest: grain, flowers, wool, minerals, materials, feed |
| Beauty Box | the same | accessories |
| Quality Improver | 3 pages | food and goods |

In the code each place is a `ContainerKind`, and `item_containers.cpp` reads, writes, counts, finds and takes for all of
them.

## Freshness

Every night a stack loses freshness: its item's class (0 for ore to 7 for a salad), plus 1 in Spring and Fall or 2 in
Summer. The Refrigerator and the Cabinet divide the loss by a number that goes by what they are made of, 3 for lumber, 5
for stone and 7 for gold lumber, and round it down; in one made of Mythic Stone nothing is lost. An item of class 0,
such as ore, never loses any. An item at 0 stays, and you can still ship and eat it. In the Quality Improver nothing is
lost: each night quality, size and freshness each have an even chance to rise by 1, up to 200.

## The rucksack and box screens

All these screens work alike:

| You | Happens |
|---|---|
| touch a stack | you hold one of it (a single item whole) |
| press L, R, X or Y | one or the whole stack |
| touch another place | what you hold goes there or joins; only a whole stack changes places with another item |
| touch the same stack again | in the rucksack: one more goes to the next free place, a whole stack to the tool slots. In a box screen: it goes to the other side, but a whole stack leaves the box only with A |
| press A | in a box screen: it goes to the other side. In the rucksack: from a tool slot into the rucksack |
| press B | you let go |
| drag a stack | it changes places with the other, even with the same item |

In the rucksack there are buttons to eat and to throw away. A whole stack is eaten at once. Only the Fishing Rod can't
be thrown away.

A screen works on a copy of the page (`ItemCell`) and writes it back when the page closes. The page with the tool slots
is written after each move, since an accessory acts at once.

## Tools and Wonderfuls

A tool from a shop has a number of slots for Wonderfuls, rolled each night: 1 to 3 in the first year, one more each
year, up to 10. The price rises with them ([shops](shops.md)). Charlie fits the stones (`BoxSutekiWeapon`); what each
color does is on [field tools](field-tools.md).

## Edges

- With a certain order of moves in a box you can keep an item in your hand whose stack is empty, and so copy it
  ([bug](../bugs.md#player)). Seeds sent into the emptied tool slot, or goods bought into it, lend it their count: up to 99
  copies from two. If you use up an empty stack on the field, the game freezes.
- Counts from 100 on would be drawn wrong, and from 200 on freeze the game. No stack in the game gets there.
- When freshness is lost on the night to a new season, the new season counts.
- Two stacks of nothing put together make grades of 0. Such a stack comes only from a [bug](../bugs.md#player).
- If you save and load between handing in a dish at the Cooking Festival and the judging, the game stops
  ([bug](../bugs.md#script-commands)).

## For modders

The [boundary audit](../audits/items-and-rucksack.md) lists each unchecked access.

**Items**

- A new `ItemId` needs its record in `ItemDataBaseU.bin`, in order. Nothing checks the number.
- It also needs two segments at the end of `rom/pics/item/item.bin`, the picture and its palette, and a message with its
  number in subfile 91. Without the message the game writes "No Message".
- An empty place has item -1. Never ask for the name, value or stamina of -1: a script looks first whether you hold
  something.
- `item_grade_weighted_average` takes two counts of 0 or more, and not two zeros.
- What can't be shipped has the value -1, not another number below 0.

**Stacks**

- A stack has at least 1 and at most 99. An empty one is `ItemStack::reset`, not a count of 0: taking from 0 gives
  65,535.
- A script that gives something back into the selected slot has to look what lies there and stop at 99. The game's own
  feeders do neither.
- `SCRIPT_CMD_GET_SCRIPT_STACK_ITEM` gives -1 after a load or a minigame, because the script's own stack is lost with
  the field.

**Containers**

- A container is 1 to 7, the material of a box 0 to 3.
- A position from which you go on searching lies inside the container, or the search never ends.

## The code

Start with `common/include/game/items/item_stack.hpp`, then `item_containers.cpp`.

| File | What |
|---|---|
| `src/game/items/ItemDataBase.cpp` | the table of items |
| `src/game/items/item_containers.cpp` | all places, freshness |
| `src/game/items/Item.cpp` | an item in your hand or in flight |
| `src/game/game_state/game_state_item_storage.cpp` | the stacks in the game state |
| `src/ui/rucksack/ruck.cpp` | the rucksack |
| `src/ui/rucksack/BoxBase.cpp`, `BoxTool.cpp`, `box_trunk_storage.cpp` | the boxes |
| `src/ui/rucksack/BoxSuteki.cpp`, `BoxSutekiWeapon.cpp` | accessories and Wonderfuls at Charlie's |
| `src/ui/rucksack/item_cell.cpp` | one place on a screen |
| `src/ui/SubItemDetail.cpp` | the upper screen |
