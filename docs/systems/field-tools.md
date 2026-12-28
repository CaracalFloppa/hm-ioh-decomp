# The field tools

Sickle, Hoe, Axe, Hammer and Watering Can work the cells in front of you. A short press works one cell. Hold the button
until the tool is raised, and the Wonderfuls that Charlie has fitted come into play: more cells, more power, more to
take home. `PlayerToolSwing` is one swing.

The Brush, Milker, Clipper and Bell are on the page about [animals](animals.md), the rod on [fishing](fishing.md).

## Wonderfuls

| Color | Does | Most on one tool | Short press |
|---|---|---|---|
| Red | one more cell ahead | 15 | no |
| Blue | one more row on each side | 15 | no |
| Yellow | power; more water; the Sickle cuts grain | 1 to 10, by the tool | no |
| Orange | the yield once more; the can holds 50 more | 3 to 9 | no, but the can keeps its size |
| Green | 1 stamina less | 3 | yes |
| Purple | 2 G for each use | 50 | yes |
| Indigo | 5 more slots | 10 | - |

A swing covers (red + 1) x (2 x blue + 1) cells. It spreads by one cell each frame.

## The tools

| Tool | On a cell |
|---|---|
| Hoe | tills it. Clears a seed and short grass. Not in Winter |
| Watering Can | waters it with 1 + yellow, and loses as much. With five Orange Wonderfuls it never runs dry |
| Sickle | cuts grass for fodder, weeds and vegetables for nothing. Grain only by a charged swing with a Yellow Wonderful; grain that isn't ripe is cut down for nothing |
| Axe | branches, lumber, stumps, fruit trees |
| Hammer | stones, rocks, mine rocks. Makes tilled ground hard again |

What each object gives and withstands is on [forage and field objects](forage-and-field-objects.md); a fruit tree has 12
hit points, hardness 3, and gives 2 to 6 lumber. In the [mine](mines.md) Hoe and Hammer work one cell, whatever is
fitted.

**Power** against hit points is 1, and 1 more for each Yellow Wonderful. From the fourth on there is more:

| Yellow | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 |
|---|---|---|---|---|---|---|---|---|
| Axe | 1 | 2 | 3 | 4 | 6 | 8 | 9 | 10 |
| Hammer | 1 | 2 | 3 | 4 | 5 | 8 | 9 | 10 |

Each object is hit once in a swing, even if the swing covers all its cells.

The Watering Can holds 50, and 50 more for each Orange Wonderful. You fill it by using it in front of water
on the ranch or in a greenhouse; the water elsewhere doesn't count.

## From the button to the harvest

1. The press raises the tool (`PlayerUser::front_action_start`). When it is up, the swing is charged.
2. The release strikes. About a third of a second later (with the Sickle a sixth) the stamina is paid
   ([player](player-condition.md)), and the cells are worked, one more ring each frame (`PlayerToolSwing::tick`).
3. The yield is gathered in four stacks, one for each kind. Then you hold it up, and it goes to the rucksack or a tool
   slot.

Every use gives one rancher point, whether it hits or not. A tool in its swing first looks for an animal in the way, and
hits it.

An ore, a gem or the Lithograph gives 20 rancher points the first time and 5 afterward.

## Edges

- A wide swing of the Sickle can gather five kinds; the fifth is lost ([bug](../bugs.md#player)).
- What doesn't fit into the rucksack is lost without a word if something else did ([bug](../bugs.md#player)).
- When two yields of a kind join, their grades are averaged one after the other, so the last cell counts most.
- On the rice paddy the Hoe works only charged and with a Yellow Wonderful.
- Away from the ranch the can still loses water.

## For modders

The [boundary audit](../audits/field-tools.md) lists each unchecked access.

- Only exactly five Orange Wonderfuls keep a Watering Can full. The game gives no more than five; with 6 or 7 it runs dry
  again.
- The highest stamina and fullness, with their bonuses, are above 0. With 0 you collapse at the next change.
- The direction you look is 0 to 7, `GameState::motion_set` below `MOTION_SET_COUNT`, an action at most `ACTION_RUN`.
- Today's weather is one of the 8. The stamina costs are looked up by it.

## The code

Start with `PlayerToolSwing::begin` and `tick`.

| File | What |
|---|---|
| `src/game/player/player_tool_swing.cpp` | the swing: cells, tools, yield |
| `src/game/player/PlayerUser.cpp` | the button |
| `src/game/player/player_base.cpp` | raising, charging, stamina, putting away |
| `src/game/field/ground.cpp` | what a tool does to a cell |
| `src/game/field/forage_manager.cpp` | the tools away from the ranch |
