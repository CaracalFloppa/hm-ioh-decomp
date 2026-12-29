# Animals

The player keeps up to 26 animals: 12 in the coop, 12 in the barn, a dog and a horse. They grow, give milk, wool and
eggs, fall ill, breed and die of old age. Almost all of it happens at night, while the player sleeps.

Each animal is an `AnimalRecord` in the saved game. On the field, each animal on the player's map also has an actor
(`AnimalActor`, or `DogActor` for the dog), which shows the record and takes the player's touches and tools. Buying,
selling, births, deaths and contests are scripts, which reach the records through the `ANIMAL_*` commands
([script-commands.md](script-commands.md)).

## Getting animals

- **Chickens, cows and sheep** are sold at Mirabelle's. Chickens need the finished coop, cows the barn, sheep the barn
  and two of the seven visiting ranchers. Later a chick comes from an egg in an incubator, a calf or a lamb from a
  Miracle Potion ([below](#growing-up-and-breeding)).
- **The horse** is brought by Chen and Charlie once Chen has 5,000 friendship with you, when you walk out of your house
  on a morning without rain or drizzle.
- **The dog** is waiting in the Forest on a day with rain, drizzle or snow, once Mirabelle has 5,000 friendship with you
  and you own a grown chicken, or a cow or sheep of any age. Come from W.Town.

Hours, weather and prices are in [What opens what](what-opens-what.md#farm-and-animals).

## Friendship and stress

Friendship runs from 0 to 1,000 points; a heart is 100. The record keeps ten times that number (`friendship_x10`, 0..10,000), so
that an hour in the sun can be worth a fifth of a point. Stress runs from 0 to 100. From 50 the animal is stressed. The
dog and the horse are never stressed or sick.

| What happens | Friendship | Stress |
|---|---|---|
| A night, fed | +1 | |
| A night, not fed | -5 | +20 |
| A second night in a row without attention, and each one after | -2 | +5 |
| A night outdoors before a typhoon or a blizzard (charged the night after) | -10 | +30 |
| An hour outdoors, sunny or clear | +0.2 | -2 |
| An hour outdoors, cloudy | +0.1 | -1 |
| An hour outdoors in rain, drizzle or snow | -2 for the fourth hour, -1 for each after it | +1 |
| Talked to (cows, sheep and their young), once a day | +1 | |
| Picked up and put down, or ridden, once a day | +1 | |
| Brushed, once a day | +3 | -5 |
| Milked, when milk is ready | +1 | |
| Sheared, when wool is ready | +3 | |
| Hit with a tool | -10 | +10 |
| Bitten by the wild dog | -2 | +10 |
| Entered in a contest and not brought to it | -20 | +50 |

Attention is talking, picking up, riding, milking, shearing, brushing or playing a petting game. A charged brush, milker
or clipper adds 1 more point for each Yellow Wonderful on it.

## Illness, old age and death

Each night a stressed animal may fall ill. The chance rises with its stress, but drops at the very top:

| Stress | 50-59 | 60-69 | 70-79 | 80-89 | 90-99 | 100 |
|---|---|---|---|---|---|---|
| Chance | 10% | 20% | 40% | 60% | 80% | 10% |

A sick animal's stress is set to 100 and stays there until it is given Animal Medicine, which makes it healthy with no
stress. Every full night it stays sick, it may die:

| Nights sick | 1 | 2 | 3 | 4 | 5 or more |
|---|---|---|---|---|---|
| Chick, chicken | 5% | 10% | 25% | 50% | 80% |
| Lamb, sheep | 0% | 5% | 20% | 40% | 65% |
| Calf, cow | 0% | 5% | 10% | 30% | 50% |

An adult may also die of old age. The age counts from the day it came to the ranch, not from its birth:

| Chance each night | 5% | 24% | 84.8% |
|---|---|---|---|
| Chicken, from day | 361 | 421 | 481 |
| Sheep, from day | 481 | 541 | 601 |
| Cow, from day | 601 | 661 | 721 |

A year has 120 days. The dog and the horse do not die.

## Growing up and breeding

- **Growing.** Only fed nights count: 8 for a chick, 16 for a lamb, 18 for a calf.
- **Hatching.** An egg in an incubator hatches on the third morning. The chick starts with 2.5 friendship points for
  each point of the egg's quality. Chicks of one morning all take the points of the first incubator's egg
  ([bug](../bugs.md#bugs-in-the-scripts)).
- **Breeding.** The Miracle Potion makes a grown cow or sheep pregnant if it is healthy, a birthing pen is free and the
  barn has room. A sheared sheep refuses it. That night the animal moves to its pen. It gives birth after 21 nights
  (cow) or 16 (sheep); nights it is sick do not count. The young one starts with half its mother's friendship.

## Milk, wool and eggs

A grown cow has milk every morning. A sheep has wool until it is sheared; the wool is back after the third night. A hen
lays one egg each night unless she is sick. A missed meal or stress does not stop any of this.

An egg lies where the hen stood. **It is gone the next night if nobody picks it up.**

| Property | How it is made (0..200) |
|---|---|
| Quality | healthy: 30 to 50 at random, plus a quarter of the friendship points; stressed: 10 to 30, plus an eighth |
| Size | 100 less the stress; after a contest win 200 less the stress; after a second place 180, a third place 150, less 1.2 times the stress |
| Freshness | 200 |

The best place the animal ever took is the one that counts. The result of a petting, milking or shearing game adds to
quality and size ([minigames.md](minigames.md)). Each night an animal that is neither sick nor pregnant gets a 15%
chance to ask for petting the next day. A cow has a 15% chance to offer the milking game instead, a sheep 60% for the
shearing game.

## Feeding

The coop and the barn have 12 feeders each, the Stable two bins. A feeder is a game stat, full or empty
(`STAT_COOP_FEEDER_0`, `STAT_BARN_FEEDER_0`, `STAT_PET_FEEDER_0`). When a map is entered, `animals_food_assign` deals
the full ones out to the hungry animals in random order, so with too few full feeders chance decides who goes without.

- **Cows and sheep on the Ranch** eat grass. Each is dealt one patch, fully grown patches only, and eats it when it
  walks up to it by day, at night, or when a map is entered after it has been outdoors for four hours. The patch is cut
  back to its first stage, not removed.
- **Chicks and chickens outdoors** count as fed after four hours. They eat no grass.
- **The dog and the horse** eat from the Stable's bins wherever they are.
- **A pregnant animal** eats from its own pen.

## The night

The sleep script runs `ANIMAL_DAY_CHANGE` once, after the date has changed, and only once when a collapse after midnight
moves the date by two nights ([bug](../bugs.md#bugs-in-the-scripts)). It throws away the eggs, updates each animal
(`AnimalRecord::night_update`), sends the wild dog away and counts the incubators' nights. An animal entered in a
contest is skipped. For the others the order is:

1. Eat.
2. Go home: an animal that is neither on the Ranch nor in a ranch building returns to the Ranch.
3. Count the day: fed, without attention, sick, pregnant, growing wool.
4. Grow up, become pregnant, regrow the wool.
5. Change friendship, then stress.
6. Roll for illness, death from illness and old age.
7. Give birth, lay an egg, make the milk or wool ready, choose the next day's game.
8. Clear the day's marks.
9. If a typhoon or a blizzard is coming, mark an animal that is outdoors. The next night charges it.

Because the mark is set the night before, an animal must be indoors **before** the storm day. Births and deaths are only
listed here (`GameState::animal_event_groups`); the morning's events show them.

## On the field

`AnimalManager::setup` runs when a map is entered. It places the animals, deals the food and creates the actors, the
eggs, the wild dog and the small creatures.

**The bell** calls animals to the player. How far it reaches depends on friendship: 3 steps of 4.5 units up to 200
points, then one more step past 200, 400, 600 and 800. A healthy animal always comes, a stressed one half the time, a
sick one never. **Chicks, chickens and pregnant animals never answer it.**
An animal that comes gives up after a while: 5 to 10 seconds up to 200 friendship points, then 11 to 15, 16 to 20, 21 to 25, and 26
to 30 past 800.
Where its way is blocked it turns to the free direction nearest to the player.

**Doors.** Cows, sheep and the horse walk where the player pushes them, and go through the door of their own building. A
calf or a lamb stops at the door, and a pregnant animal does not move. Chicks, chickens and the dog are carried, which
takes an empty toolbar slot. At most four animals can be pushed at the same time.
One that was just hit cannot be pushed until it is over it. Before a wall a cow or a sheep stops at 1.3 units, the horse
at 3.35.

**The wild dog** may come to the Ranch at 20:00: one chance in four, on a sunny, clear or cloudy day, and only if a
healthy farm animal is outdoors. It bites healthy animals until its patience runs out or 0:00 comes. Its patience starts
at 100. A tool hit takes 25, the player's dog 20, each bite of its own 5. The player's dog hunts it by itself while
both are on the map. The bell calls it off until it has reached you.

**Small creatures** come out by season, hour and weather, on some maps only. Day is 6:00 to 18:00. Each of a map's 2 to
6 places is used half the time (80% for red dragonflies).

| Season | Dry day | Dry night | Rainy day |
|---|---|---|---|
| Spring | butterflies | | frogs |
| Summer | cicadas | fireflies | frogs |
| Fall | dragonflies, red ones from 15:30 | | frogs |

While the player has no dog, one stands in the forest. One time in four it stands near the middle of the map instead of
at one of its three places ([../bugs.md](../bugs.md#animals)).

## Edges

- The counters stop at a limit: 19 fed nights, 2 nights without attention, 21 nights pregnant or growing wool, 5 nights
  sick.
- The dog's stress byte holds the mine floor it is on. A pregnant animal's outdoor hour holds its pen (0xFF: none).
- An animal in a building that was enlarged moves to the new room. One standing on the Ranch where a building was just
  enlarged moves to the site's lower edge.
- A chicken carried out of the coop while the wild dog is there can be bitten in your arms ([bug](../bugs.md#animals)).
- A dog hit by a tool loses friendship but gains no stress.
- When more than 26 patches of grass are ripe, a patch past the 26th replaces one already chosen, one time in four.

## For modders

The [boundary audit](../audits/animals.md) lists each unchecked access.

**Records**

- A record's type is 0..10; the actors also take the small creatures and the wild dog, up to 17. `animal_add`,
  `ANIMAL_GROUP_SET_TYPE` and a loaded save are not checked. The assets book has icons for 0..10 only.
- A record's `serial` stays its index in `GameState::animals`, below 26.
- The mark and counter commands do not check their index: a mark is below 14, a counter below 8. Past that they write
  the next field, or the next record. A new counter needs a row in `animal_counter_limits`.
- An animal that is not pregnant keeps a real hour in `outdoor_time`. 0xFF is charged as an hour outdoors.
- Test `IS_BIRTHING_PEN_TAKEN` before a script makes an animal pregnant. There are four pens, and the search for a free
  one does not stop at the fourth. The command takes only the four pens' stats.

**Buildings and places**

- Building stages stay in range, because they index tables of rooms: barn and coop 0..2, house 0..3, maker shed and
  greenhouse 0..1.
- A table of spawn places is no longer than its deck (`BARN_PLACES`, `COOP_PLACES`, `STABLE_PLACES`).
- A map's `spawn_count` of small creatures is at most 10.

**Actors**

- A facing is 0..7, a pose 0..8. `ActorMove::set_facing` turns a script's 7, or any higher number, into 0
  ([bug](../bugs.md#animals)). `SCRIPT_CMD_ACTOR_SET_POSE`, `FieldActor::set_facing` and `AnimalPose::request` check
  nothing.
- An actor has four behaviors. A fifth needs a higher `BEHAVIOR_SLOTS`.
- Scripts can have 16 actors. No command checks for a 17th: `ACTOR_CREATE` already turns actor -1 before it gives the
  -1 back, so count them yourself.
- `ACTOR_GET_SERIAL` works only on an actor made from an animal. On one from `ACTOR_CREATE` it crashes.
- A milking or shearing game lasts at least 10 frames, because the upper screen divides the time by 10.

## The code

Start with `AnimalRecord::night_update`, then `AnimalManager::setup`.

| File | What |
|---|---|
| `src/game/animals/animal_record.cpp` | `AnimalRecord`: the record, the night, eating, products |
| `src/game/animals/animal_manager.cpp` | `AnimalManager`: the animals of a map, the tools' reach, the wild dog's visit, the small creatures |
| `src/game/animals/animal_actor.cpp`, `animal_behavior.cpp` | `AnimalActor` and its behaviors: idle, hit, follow, approach |
| `src/game/animals/dog_actor.cpp`, `wild_dog_actor.cpp` | the player's dog and the wild dog, both on `dog_actor_base.cpp` |
| `src/game/animals/egg_record.cpp`, `Egg.cpp` | a laid egg, and the object that shows it |
| `src/game/script/field_scene_commands.cpp` | `FieldScene::cmd_animals`: the scripts' commands |

The animal page of the assets book is in [assets-book.md](assets-book.md), the minigames in
[minigames.md](minigames.md).
