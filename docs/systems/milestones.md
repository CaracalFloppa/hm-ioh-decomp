# Milestones

Some things the game counts for years: your steps, the items you shipped, the times you collapsed. At certain numbers
the Harvest Goddess or the Witch Princess has something to say about it.

## The ranks

| You | Count | Ranks at | Event |
|---|---|---|---|
| walk with the Pedometer | `GameState::pedometer_steps` | 10,000, then ten times more each, to 1,000,000,000 | `EVENT_PEDOMETER_MILESTONE` |
| throw things into the Goddess Pond that she likes | `STAT_OFFERINGS_LIKED` | 10, 100, 200, 400, 600, 800, 1,000 | `EVENT_OFFERING_MILESTONE` |
| throw things on the ground, or into a river or the sea | `STAT_ITEMS_THROWN` | the same | `EVENT_THROWN_ITEM_MILESTONE` |
| give the Witch Princess presents she likes | `STAT_WITCH_PRINCESS_GIFTS` | the same | `EVENT_WITCH_PRINCESS_GIFT_MILESTONE` |
| collapse | `STAT_COLLAPSES` | 50, 100, 150 and so on to 350 | `EVENT_COLLAPSE_MILESTONE` |
| poison the stew of the Harvest Festival | `STAT_POISONING_COUNT` | 5, 10, 15 and so on to 35 | `EVENT_POISONING_MILESTONE` |
| ship one item | `GameState::shipping_count_get` | 1,000, 2,000, 4,000, 6,000, 8,000, 10,000 | `EVENT_SHIPPING_MILESTONE` |
| catch one kind of fish | `GameState::fish_catches_get` | 100, 200, 400, 600, 800, 1,000 | `EVENT_FISH_BOOK_MILESTONE` |

The mine has its own: at floors 50, 100, 150 and 200, each the first time, and at floor 255 once a day, the scripts of
the [mine](mines.md) start `EVENT_MINE_GODDESS_MILESTONE`.

Beside each count stands a rank. A check compares the count with the number for the next rank; when it is reached, the
event is queued and the rank goes up by one.

## Everything there is

| You have | Event |
|---|---|
| shipped every item that can be shipped | `EVENT_ALL_SHIPPED` |
| caught every fish, king and piece of junk | `EVENT_ALL_FISH` |
| found every mineral and the Lithograph | `EVENT_ALL_MINE_FINDS` |

Each comes once.

## When they are checked

`FieldScene::event_pump` runs in every frame on the field: steps, offerings, the fish, the minerals, thrown items,
presents to the Witch Princess. The others are checked where they happen: a collapse while you collapse, a fish when it
is caught, a shipment by the bin's script, the poisoned stew by the festival's script.

The events wait in a row of 15 (`GameState::pending_event_add`), and the first starts when no script is running. The
shipping event and the poisoning event don't wait in the row: the script that counts starts them at once.

## Edges

- An event can wait only once. If its next rank is reached while it waits, the rank goes up without a scene, and that
  scene never comes. The same happens when the row is full.
- A check climbs one rank. A count that has passed two numbers needs two checks.
- When a collapse brings a milestone, the milestone's event comes first and then goes on to the usual collapse scene.

## For modders

- The highest rank is the length of the table of numbers: 6 for the steps, 7 for the other stats
  (`game_stat_limits.cpp`). Shipping and fish have 6 (`SHIPPING_RANKS`, `FISH_BOOK_RANKS`). If you raise one, make its
  table longer, or the check reads past the end.

## The code

Start with `FieldScene::event_pump` in `src/game/field/Game.cpp`, then `offering_milestone_check`.

| File | What |
|---|---|
| `src/game/milestones/*_milestone_check.cpp` | one check each |
| `src/game/milestones/completion_checks.cpp` | the three checks for everything |
| `src/game/game_state/game_stat_limits.cpp` | the highest value of each stat |
