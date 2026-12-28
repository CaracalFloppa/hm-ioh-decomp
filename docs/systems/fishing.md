# Fishing

You throw the line into the water, wait for the "!", and press the Fishing Rod's button again before the fish is gone.
There are 45 kinds of fish, six kings of the waters, and seven kinds of junk. A script (`EVENT_FISHING`) runs all of it
and calls a few commands that roll the dice.

## From the throw to the catch

1. The game looks whether there is water in front of you. The area decides which: the ranch, the Goddess Pond, West Town,
   East Town and the Meadow, the Jungle, or the ocean. On the mountain nothing bites.
2. You wait. Each time a wait is over, a fish bites 30% of the time, and otherwise a new wait begins.

   | Time | One wait |
   |---|---|
   | 6:00 to 11:59 | 0.7 seconds |
   | 12:00 to 17:59 | 1.7 seconds |
   | 18:00 to 21:59 | 1 second |
   | 22:00 to 5:59 | 1.2 seconds |

3. After the "!" you have 0.3 to 1.7 seconds. If you miss it, the line stays in the water, and the next wait begins.
4. If you pull in time, you have the fish with a chance of 70% on a sunny or clear day, 60% on a cloudy day or in a
   typhoon or blizzard, and 50% in rain, drizzle and snow (`fish_catch_weather_bias`).

Each throw costs stamina like a light [tool](player-condition.md), once, when it is over. The Time Quickening Ring makes
the waits twice as long, the Time Slowing Ring half as long.

## Which fish

`FieldScene::cmd_fishing` rolls a number from 1 to 6 and gives it to `fish_catch_roll`. Of all fish that live in this
water in this season and whose rarity isn't above the number, one is taken, each equally likely. The table is
`rom/fish/FishDataBaseU.bin` ([FishDataBase](../formats/FishDataBase.md)).

The kings all have the highest rarity, and most want something more:

| King | Bites |
|---|---|
| Huchen | (no more than its water and season) |
| Angler Fish | on a sunny or clear day |
| Spa Catfish | in rain or drizzle |
| Squid | from 21:00 to 4:00 |
| Coelacanth | from 6:00 to 11:59 |
| Carp | when you have caught the other five |

You let a king go again: it counts in the book, and you can't keep it.

## What the fish is worth

The length is anything between the kind's smallest and largest. Up to 50 cm the fish is a Fish (S), up to 100 cm a Fish
(M), above that a Fish (L). Its size grade follows the length within its class, and its freshness is 200. The quality
comes from how quickly you pulled:

| Frames after the "!" | Quality |
|---|---|
| up to 35 | 181 to 200 |
| 36 to 47 | 161 to 180 |
| 48 to 59 | 141 to 160 |
| 60 to 71 | 121 to 140 |
| 72 and more | 100 to 120 |

The time you have is never more than 50 frames, so the last two need the Time Quickening Ring.

## The fish book

The [assets book](assets-book.md) shows for each kind how many you caught and the largest. At 100, 200, 400, 600, 800
and 1,000 of a kind the Harvest Goddess congratulates you ([milestones](milestones.md)). On the upper screen the largest
size is golden when it is the largest that this fish can have.

## Edges

- The rod's button before the "!" ends the throw. It costs the same.
- The throw also ends by itself when your stamina or fullness is used up, or when you have been up all night.
- A catch counts in the book even if you have no room for it.
- The tool slots stay on the screen while you fish. Every other event hides them.

## For modders

The [boundary audit](../audits/fishing.md) lists each unchecked access.

- The functions of `FishDataBase` take a fish below 58 (`FISH_SPECIES_COUNT`) and don't check it.
- A 59th fish in the file never bites, and the save has no place for it (`FISH_BOOK_COUNT`).
- `GameState::time_scale` is above 0. The waits are divided by it.
- `FishDataBase::reload` loses 1,392 bytes of memory with each call ([bug](../bugs.md#fishing)).

## The code

Start with `fish_catch_roll`, then `FieldScene::cmd_fishing`.

| File | What |
|---|---|
| `src/game/fishing/fish_catch.cpp` | the wait and the catch |
| `src/game/fishing/FishDataBase.cpp` | the table of fish |
| `src/game/script/field_scene_commands.cpp` | the script's commands |
| `src/game/milestones/fish_book_milestone_check.cpp` | the fish book's ranks |
| `src/ui/assets_book/ShisanFish.cpp`, `ShisanFishList.cpp`, `ShisanFishLabel.cpp`, `SubFishing.cpp` | the fish book |
