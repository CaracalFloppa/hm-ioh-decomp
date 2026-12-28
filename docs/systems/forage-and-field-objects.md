# Forage, debris and materials

Every morning there is something new to pick up on the island: grasses, flowers, mushrooms, and between them weeds,
stones and branches. On your ranch only the second kind grows, and it is in the way of your crops. After a storm there
is more of it. Building materials that you put down as fences are the same kind of object.

On the ranch such an object lies on a cell of the ground, `GroundObject`. On the rest of the island it has a place of
its own, `Structure`. Both are filled from the same tables, `rom/drop/` ([dropData](../formats/dropData.md)), which say
how many of each kind come in which season and weather.

## On the island

| | |
|---|---|
| Where | Mountaintop, Mountain, Forest, West Town, East Town, Beach and Jungle. Nothing grows in the Meadow or on the rice paddy |
| When | each night, added to what still lies there |
| How many | until a kind has reached its most for the season and area, or there is no room: two things lie at least 6 units apart |
| Season's first day | everything old disappears |
| Quality | 170 to 200, rolled when it appears |
| Size | 100, and 10 more for each night it lies, up to 200 |
| Freshness | 200 until you pick it |

Weeds, stones, branches and stumps have no grades. You pick things up with an empty hand, standing close; stumps need
the Axe. The Sickle destroys what it cuts here, flowers too. You can walk through all of it, but you can't jump onto a
stone, a branch or a stump.

The seaweed on the Beach isn't forage. It belongs to a [script](script-vm.md).

## On the ranch

`Ground::debris_place` drops weeds, stones and branches on random free cells each night, in Winter no weeds, and at a
new game once a lot. New big stones and rocks come only with a typhoon or a blizzard, a new stump only with a blizzard
or where a tree was felled. Crops, tilled and watered cells aren't safe: a big stone or a rock takes four cells, and
what stood there is gone.

On the first day of Winter all weeds go.

From Spring to Fall each night untills some empty cells: their tilled soil turns back to plain ground. Now and then a
piece of lumber breaks (stone and gold lumber hold).

**A typhoon** untills and breaks more, a blizzard only breaks more. Either can fell a fruit tree and leave a stump.

The storm's damage counts for the Wi-Fi ranking King of Tragedy: 20 for the night, 3 for each new object, 2 for each
untilled cell.

## What you can break

| Object | Tool | Hit points | Hardness | Gives |
|---|---|---|---|---|
| Weeds | Sickle | 1 | 0 | nothing |
| Stone | Hammer | 1 | 0 | 1 material stone |
| Branch | Axe | 1 | 0 | 1 lumber |
| Lumber, broken lumber | Axe | 1 | 0 | nothing |
| Material stone | Hammer | 1 | 0 | nothing |
| Gold lumber | Hammer | 7 | 3 | nothing |
| Stump | Axe | 6 | 1 | 6 lumber |
| Big stone, 2 x 2 | Hammer | 3 | 1 | 2 material stones |
| Rock, 2 x 2 | Hammer | 6 | 2 | 3 material stones |
| Big rock, 2 x 2 | none | 127 | 127 | |

A swing takes its power minus the hardness off the hit points. How strong a swing is, is on [field
tools](field-tools.md).

Weeds, stones, branches and the pieces you put down can also be picked up by hand. A stone, a branch or a piece of
material thrown onto a free cell stays there (`Ground::place_material_item`).

## Edges

- Two things can lie on top of each other after you have picked something up, and nothing grows near the middle of West
  Town ([bugs](../bugs.md#development)).
- A big stone near the stylus keeps you from picking up the flower beside it ([bug](../bugs.md#field)). The game's own
  tables never put one on the island.
- In Winter stones and stumps are drawn with snow. In the hours before 6:00 the ranch still looks like the day before.

## For modders

The [boundary audit](../audits/forage-and-field-objects.md) lists each unchecked access.

- A saved forage record has the type -1 or one below `FORAGE_TYPE_COUNT`.
- The three other cells of a 2 x 2 object keep the way to its first cell (`GroundCellRock::origin`). A wrong one hits
  another cell.
- Only what can be broken, or a fruit tree, may be asked for its hit points, hardness and yield.
- All cell objects read the cells through one pointer (`GroundObject::set_context`). If you change it, set it back
  before they are drawn.

## The code

Start with `Ground::debris_place`, then `GameState::forage_tables_new_day`.

| File | What |
|---|---|
| `src/game/field/ground.cpp` | the ranch: placing, breaking, picking up |
| `src/game/field/ground_object.cpp` | an object on a cell |
| `src/game/field/crop_data.cpp` | hit points, hardness, yield, pictures |
| `src/game/field/map_forage_tables.cpp` | the island's tables, each night |
| `src/game/field/forage_manager.cpp` | picking up and tools on the island |
| `src/game/development/StructureData.cpp`, `Structure.cpp` | the drop tables, the areas, one object |
