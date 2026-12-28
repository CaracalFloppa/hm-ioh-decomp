# Island development

You begin on an empty island. Gannon builds roads, bridges and your own buildings when you pay him; the town's houses
and shops grow by themselves, when enough people have come or you have done enough there; and people come because there
are houses and roads. All of it is checked in the [night](game-state-and-saves.md), and you see the result in the
morning.

## What you order

An order at [Gannon's shop](shops.md) is written into the game's [stats](game-state-and-saves.md), and the night carries
it out (`game_stats_daily_refresh`).

| Order | Stat | Values |
|---|---|---|
| any | `STAT_CONSTRUCTION_PENDING` | 1 ordered; 2 done in the night; 0 after Gannon's visit in the morning |
| the coop, barn, greenhouse | `STAT_COOP_ORDER`, `STAT_BARN_ORDER`, `STAT_GREENHOUSE_ORDER` | 1 ordered, 2 built |
| a road or a bridge | `STAT_ROAD_..._STAGE`, `STAT_BRIDGE_..._STAGE` | 1 ordered, 2 built |
| your house | `STAT_HOUSE_SIZE` | goes up by one |

While Gannon's work is waiting to be shown, no animal is born and none dies.

## How the town grows

Most shops come with their owners: the scene in which Chen, Gannon or Mirabelle arrives puts the building there. Later
the building can be remodeled. `BuildSchedule` decides that each night with the conditions in `build.xbb`
([build](../formats/build.md)): when all conditions of a building hold, it goes on to the next stage. The stages are 0
for not there, 1 for built and 2 for remodeled.

| Building | Built | Remodeled when |
|---|---|---|
| Church, Chen's store, Gannon's and Mirabelle's shops | by the scene of the arrival | see below |
| Taro's house | by the opening | you have shipped 2,000 items |
| Inn, Hotel, Diner, Café | when Sean, Vanessa, Luke, Madelynn come | see below |
| mansion | the night Regis is here | all seven miners have come, and Regis is here |
| Pierre's and Lanna's houses | the night they are here | - |
| Denny's house | by the scene of the arrival | - |

| Remodeling | Needs |
|---|---|
| Church | Nathan here, with 30,000 friendship points |
| Chen's store | 1,000,000 G spent there; a ticket you sell back still counts ([bug](../bugs.md#bugs-in-the-scripts)) |
| Gannon's shop | Eliza here since the day before |
| Mirabelle's shop | the Bell, Brush, Milker and Clipper bought there |
| Inn | 20 visitors who have come |
| Hotel | 30 visitors who have come |
| Diner | 25 visitors who have come, the Kitchen, and one visit to the Diner |
| Café | 20 visitors who have come, the Kitchen, and one visit to the Café |

Every remodeling also needs Gannon here. The Harvest Sprites count as visitors.

## Who comes

`AppearData` reads `appear.xbb` ([appear](../formats/appear.md)) in the same way. It has three lists for each
inhabitant: when they come, when they leave, when they come back. How people live on the island once they are there is
in [inhabitants](npcs.md).

## How the assets book counts it

The first page of the [assets book](assets-book.md) says "Development N%". The number is a sum of points
(`GameState::development_score`), and the diary shows it for each save:

| For | Points |
|---|---|
| everyone who has come | half a point, rounded up in the end |
| each of 8 roads and 3 bridges | 3 |
| Gannon | 3 |
| Pierre's and Lanna's houses | 1 each |
| the Church, Chen's, Taro's, Gannon's, Mirabelle's, the Diner and the Café, once remodeled | 1 each |
| the Inn, the Hotel and the mansion | 1 built, 2 remodeled |

The building page has a card for each of your seven buildings with a level of its own, added up from their sizes and
what you have put in (`ShisanBuildCard::building_level`).

## Edges

- An empty list of conditions always holds. A list that must never hold has one condition of type 17, which doesn't
  exist.
- Those who have left the island still count as having come.
- The average of the seven building levels is at least 1 as soon as anything has been built.
- The Gold Lumber storage alone gives the Supply Shed the same level as all of its storages
  ([bug](../bugs.md#assets-book)).

## For modders

The [boundary audit](../audits/development.md) lists each unchecked access.

- `build.xbb` has 15 buildings and `appear.xbb` 100 inhabitants, each with three lists. The loops, the tables and the
  stats all count on these numbers, and the readers don't check the size of the file. A list has at most 127 conditions.

## The code

Start with `BuildSchedule::update_stats`.

| File | What |
|---|---|
| `src/game/game_state/game_stats_daily_refresh.cpp` | the night: orders become buildings |
| `src/game/development/BuildSchedule.cpp`, `build_schedule_stats.cpp`, `build_schedule_conditions.cpp` | the town's buildings |
| `src/game/npcs/AppearData.cpp` | who comes |
| `src/game/development/Structure.cpp`, `StructureData.cpp` | the [forage](forage-and-field-objects.md) on the map |
| `src/game/development/SubExtension.cpp` | the upper screen of Gannon's orders |
| `src/ui/assets_book/ShisanBuild.cpp`, `ShisanBuildCard.cpp` | the building page |
