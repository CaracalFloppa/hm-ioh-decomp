# The mine

The mine has 255 floors. On each you dig with the Hoe for the stairs, break rocks with the Hammer for ore and gems, and
now and then fall through a pitfall. A floor is made anew each time you arrive, and whenever you
have left the mine you start again at the top.

## A floor

A floor is a grid of cells like [your ranch](crops-and-fields.md): 13 x 9, or 20 x 14 on every 25th floor.
`Ground::mine_floor_build` fills it with what the floor's number allows:

| Where | What | File |
|---|---|---|
| hidden in the dirt | the stairs, pitfalls, coins, Black Grass, the Lithograph | `mine_bury.bin` |
| on top | rocks | `mine_rock.bin` |
| in a rock | 20 kinds of ore and gems, or nothing | `mine_break.bin` |

The files ([mine](../formats/mine.md)) give a smallest number and a spread for each thing and each group of floors. The
floors 25, 50, 75 and so on are groups of their own. Everything is dealt out in turns, one of each kind to a random free
cell, until all are placed or no cell is left.

Last comes the way in. You arrive on a random cell, its rock is taken away, and the ladder up appears beside it.

## Going down

| Way | Goes | Costs |
|---|---|---|
| the stairs: the first stairs cell you dig up | one floor down, if you say yes | one minute |
| a pitfall, dug up or not | 1 to 5 floors down, never below 255 | one minute, and stamina: 12 x floors x floors / 5 |
| the ladder | out of the mine | - |

The [clock](calendar-weather.md) stands still on a floor. When the minute that a way down costs makes it 6:00, the day
is over and you wake up at home. The ways are the events `EVENT_MINE_STAIRS`, `EVENT_MINE_PITFALL` and
`EVENT_MINE_LADDER`.

## What you find

One blow of any Hammer breaks a rock, and it gives its ore. The ore's quality is half the floor's number plus 100, less
0 to 50, and at most 200; its size is 100 to 200. Its freshness is always 200.

A thing you dig up is one, except for the coins:

| Coin | Bronze Coin | Silver Coin | Gold Coin |
|---|---|---|---|
| 1 to 10 | 5 to 20 | 15 to 30 | 100 to 500 |

The [assets book](assets-book.md) counts the rocks you broke, your falls, the holes you dug and the deepest floor.

## Edges

- The gems are dealt out only as long as the eight metals (Junk Ore to Mythic Stone) are. When the last metal has its
  rocks, the gems that are left are forgotten. So floor 150 never has more Diamonds than it has Junk Ore: 2 to 5, where
  its table says 10 to 15.
- The cell you arrive on keeps what is hidden in it. You may stand on a pitfall; it opens when you come back to it.
- The ladder sometimes lands under your feet or at the other side of the room ([bug](../bugs.md#field)), and it may
  cover anything but the stairs and the Lithograph.
- On floor 255 the Harvest Goddess gives a Wonderful and a recipe in turn, once a day. With full bags the Wonderful is
  lost ([bug](../bugs.md#bugs-in-the-scripts)).
- Floors whose number isn't a multiple of 25 all look alike: of the three small floor maps only `MAP_MINEE_ROOM` is
  ever used, besides the entrance.

## For modders

The [boundary audit](../audits/mines.md) lists each unchecked access.

- The tables of floors end at 255, and so does the count of floors (`STAT_MINE_FLOOR`).
- `rom/shisan/mineral.bin`, the list of the assets book's minerals, holds only the items from `ITEM_JUNK_ORE` to the one
  before `ITEM_THE_SPRING_SUN`, and `ITEM_LITHOGRAPH`. Any other reads outside the table of icons.

## The code

Start with `Ground::mine_floor_build`.

| File | What |
|---|---|
| `src/game/field/ground.cpp` | making a floor, digging, breaking a rock |
| `src/game/mines/mine_tables.cpp` | the tables and rolls, which item is in a rock, the events |
| `src/ui/assets_book/ShisanMineral.cpp`, `SubMine.cpp` | the assets book's page |
