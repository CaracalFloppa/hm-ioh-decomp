# Player condition

You have stamina and fullness. Work costs stamina, time costs fullness, and when one of them is empty you collapse. Food
and sleep bring both back. Each goes up to 100, and with pendants up to 250. `Player` keeps the rules and `GameState`
the numbers.

## What costs stamina

| Action | Cost |
|---|---|
| a swing of a tool; brushing, milking, shearing | 3 |
| the Bell, sowing, filling the can, a throw of the rod | 2 |
| medicine, potions | 0 |

| Added to that | |
|---|---|
| from 22:00 | 1 |
| from midnight to 6:00 | 2 |
| outdoors, sunny or drizzle | 1 |
| outdoors, rain | 2 |
| outdoors, snow or storm | 3 |

Each green Wonderful takes 1 off the first table, never off the second (`Player::action_stamina_cost`).

If you stay up, you also lose 3 at midnight, 4 at 2:00, 5 at 4:00 and 10 at 6:00. Then you fall asleep where you stand.

## What costs fullness

Two hours after waking 1, then every two hours 2, 3, 4 and 5, and after that 5 every hour
(`Player::fullness_drain_update`). Eating starts this over: two hours of rest, then 1 again and so on. The clock stands
still indoors, so nothing is lost there.

## Eating

Food adds what is on the page about [items](items-and-rucksack.md). A whole stack counts at once. What is above the
limit is lost.

## Accessories

They work in a tool slot only, each slot once.

| Pendant | Red | Green | Blue |
|---|---|---|---|
| Goddess: most stamina | 30 | 90 | 150 |
| Kappa: most fullness | 30 | 90 | 150 |
| Witch: both | 15 | 45 | 90 |

| Earrings: 1 point every | Red | Green | Blue |
|---|---|---|---|
| Goddess: stamina | 30 minutes | 15 | 3 |
| Kappa: fullness | 120 minutes | 60 | 30 |
| Witch: both | 120 minutes | 60 | 30 |

Earrings work while the clock runs, and not when the gauge is at 0.

## Sleep

`Player::night_sleep_apply` gives you 50 stamina, and 7 more for each hour until you wake. On a morning without a scene
the night's script adds a bite of breakfast, 2 stamina and 2 fullness. Hungry people sleep longer:

| Fullness at bedtime | You wake at |
|---|---|
| 50 or more | 6:00 |
| 30 to 49 | 8:00 |
| 20 to 29 | 10:00 |
| below 20 | 12:00 |

The night itself is a script (`EVENT_SLEEP`): crops, animals, people, shops and weather go on by a day.

## Collapsing

With stamina or fullness at 0 you fall down, wherever you are, and wake at 6:00, however hungry you are, with 50 of what
ran out and 2 more of the other. On a morning without a scene the breakfast adds 2 to both. If it happens after
midnight, you sleep through the whole day that has begun, but your animals
don't live through it ([bug](../bugs.md#bugs-in-the-scripts)). The game counts it ([milestones](milestones.md)). Eating
something bad in the rucksack doesn't make you fall before you close it.

## Edges

- After a night without sleep you get no rest: you wake at 6:00 of the same day.
- A bonus above the limit of 250 is lost, so a second blue Goddess Pendant does nothing.

## For modders

The [boundary audit](../audits/player-condition.md) found nothing unchecked. What the gauges need is with the [field
tools](field-tools.md#for-modders).

## The code

Start with `Player::action_stamina_cost` and `Player::night_sleep_apply`.

| File | What |
|---|---|
| `src/game/player/player_base.cpp` | costs, eating, accessories, sleep |
| `src/game/player/player_collapse_handle.cpp` | the collapse |
| `src/game/game_state/game_state.cpp` | the gauges and their limits |
| `src/ui/field/MiniMap.cpp` | the bars on the upper screen |
