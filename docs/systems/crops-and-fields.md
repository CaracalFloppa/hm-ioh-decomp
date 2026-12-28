# Crops and fields

Till, sow, water, wait. A crop needs days, sun and water to reach its next stage, and it dies of too much of either. The
best quality comes from giving it exactly what it needs and no more. Fruit trees, mushrooms, grass and grain follow the
same rules with a few of their own.

Each crop stands on a cell of the ground, a `GroundCell` ([the field](field.md)), and all its numbers come from
`rom/crop/cropData.bin` ([cropData](../formats/cropData.md)).

## Where and when

| Ground | Size |
|---|---|
| Ranch | 53 x 17 cells |
| Greenhouse | 16 x 17 |
| Rice paddy | 15 x 11, for rice and nothing else |
| Mushroom logs | 6 |

| Crop | Sown in | Needs |
|---|---|---|
| Vegetables | their season | tilled ground |
| Fruit trees | Spring to Fall | one tilled cell and the 8 around it, not shared with another tree |
| Grass, wheat, rice | Spring to Fall | tilled ground, or the paddy |
| Soybeans, buckwheat | Summer and Fall | tilled ground |
| Mushrooms | always | a log |

A bag of seeds fills the free tilled cells of the 3 x 3 around you. The bag is used up even if nothing could be sown.

## A night

For each cell, in this order:

1. The ground dries. What the crop has drunk stays counted. In Winter an empty cell is no longer tilled.
2. The crop gets the day's sun and water from the [weather](calendar-weather.md): sunny 3 sun, clear 1 sun, drizzle 1
   water, rain and snow 2, typhoon and blizzard 3. In the greenhouse it gets 1 sun, and no water but yours.
3. It gets a day older.
4. On a season's first day, what doesn't belong to the new season withers. On the 1st of Winter the living crops are
   cleared away at once, all but fruit trees and mushrooms (wheat: see below), and grass is cut back to its first stage.
5. With too much sun or water it withers. So does a ripe crop that is left standing as many days as its last stage
   allows.
6. With enough days, sun and water it goes to the next stage, and all three count from 0 again.

Your watering counts at once, each time: 1 water for the can, and 1 more for each Yellow Wonderful.

When you enter the ranch or the greenhouse, crops of another season than its own wither at once. In Winter and
without a Sun they are gone, all but fruit trees and wheat; grass stays in Winter, cut back. (Mushrooms stand only on
the ranch's logs, and no season clears those.) Without a Sun the wheat goes, too, on the next season's first day; new wheat
is spared once and goes a season later.

In Winter only mushrooms grow. In the greenhouse a Sun decides the season (`STAT_GREENHOUSE_SEASON`); without one
nothing grows there.

A withered seed is gone. An older crop stays as a dead plant until you clear it.

## Quality

Each stage adds to the quality when it is passed (`crop_stage_quality_gain`):

| | Points of a stage |
|---|---|
| Sun | (100 - 50 x how far above the least) / number of stages, rounded up |
| Water | the same |

"How far" runs from 0 at the least the stage needs to 1 at the most it bears. With exactly the least in every stage a
crop reaches 200. Soybeans stop at 150, green or ripe: their quality is set when the edamame are there, after three of
the four gains. The harvest's size is 100 + 100 / (days until the ripe crop withers), so it is largest, 200, on the last
day. A fallen fruit's is always 200. Freshness is 200.

## Fruit trees

- Chen sells tree seeds from Year 2 on, banana, orange and grape only once a certain visitor has come
  ([which](what-opens-what.md#fruit-trees)).
- A grown tree has fruit in its season: peach, banana and orange in Summer, apple and grape in Fall. It buds in the season
  before: peach, banana and orange in Spring, apple and grape in Summer. A tree that isn't budding when its season begins
  has no fruit that year.
- Fruit falls again as soon as the tree has had enough days, sun and water since the last time: 2 days for peach and
  apple, 3 for banana, orange and grape. One fruit falls, from orange and grape two. It falls on one of five cells
  beside and below the tree, and is lost when something stands there.
- The night after the season the tree loses 34 quality. It gets the same 34 back by the time of its next fruit, so an
  old tree is no worse than a new one.
- Too much sun or water kills a young tree but not a grown one.
- Anything else in the ring of 8 cells is cleared each night.

## Mushrooms, grass, grain

- A log gives 50 Shiitake, 30 Toadstools or 20 Matsutake, then it is empty. Too much sun or water costs one of these.
- Grass is cut for fodder and grows again. In Winter it stays short.
- Wheat sown in Fall is spared once at the change of seasons.
- Soybeans can be picked green, as edamame, or ripe.

## Harvesting

You pick vegetables by hand (`Ground::item_take`), and cut grass and grain with the Sickle ([field
tools](field-tools.md)). Some vegetables grow again from an earlier stage (`crop_type_regrows`), and their counters
start from 0.

## Edges

- Soybeans picked green, and mushrooms left on their log for all their days, can divide by 0; the size is then 200
  ([bug](../bugs.md#field)).
- A log whose last mushroom is lost to too much sun or water does not end: it gives all its mushrooms again
  ([bug](../bugs.md#field)).
- A young tree that dies leaves no stump, although the code means it to ([bug](../bugs.md#field)).
- On a morning of rain or drizzle, tilled ground already looks watered. The crops get that day's water in the next
  night.
- With a certain order of moves something other than seeds is sown. It can become Golden Lumber or a rock of the mine
  ([bug](../bugs.md#player)), and the Hammer gets the wrong things out of such a rock or freezes the game
  ([bug](../bugs.md#field)).

## For modders

The [boundary audit](../audits/crops-and-fields.md) lists each unchecked access.

- In `cropData.bin` the most sun a stage bears is above the least it needs, or both are 0xFF. The same goes for water.
- The game's crops have 3 to 7 stages. A cell keeps the stage in three bits, so 8 is the most (7 for a fruit tree, whose
  fallen fruit takes the next number), and a saved cell never has one beyond its last.
- `STAT_GREENHOUSE_SEASON` is 0 to 4, where 4 means no Sun.
- No number is free for another crop: 0 to 27 are taken, and 28 on are the weeds, stones and rocks (`CropType`).
- `Ground::plant` doesn't check the number of the mushroom log.
- A swing reaches fewer than 561 cells.

## The code

Start with `Ground::cell_growth_update`, then `crop_stage_can_grow`.

| File | What |
|---|---|
| `src/game/field/ground.cpp` | tilling, sowing, harvesting, the night |
| `src/game/field/crop_data.cpp` | the stages, quality, pictures |
| `src/game/calendar/weather.cpp` | sun and water of the day |
| `src/game/player/player_tool_swing.cpp` | the tools' work on the cells |
