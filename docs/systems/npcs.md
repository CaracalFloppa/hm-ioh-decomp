# Inhabitants and schedules

A hundred people can come to the island. Residents have a house and stories; visitors come when something here interests
them, and leave when it doesn't. Each has a plan for the day, likes and dislikes, and a memory of how you treat them.
`InhabitantManager` looks after them, and `Inhabitant` is one who stands on the map before you.

| | Numbers | Friendship points |
|---|---|---|
| Residents (`is_resident`) | 1 to 30 | 0 to 65,535 |
| Visitors (`is_visitor`) | 31 to 100, with the Harvest Sprites and the couples' children | 0 to 255 |

`common/include/common/npc_ids.hpp` names them all. Numbers from 102 on are other models of the same people, such as one
who stands behind a counter. 0 is nobody and 101 the horse, so the tables by person have 102 rows.

## Coming and leaving

Every night the game goes through a table of conditions, `appear.xbb` ([appear](../formats/appear.md)): what you
shipped, cooked, caught and built, who else is here, how long you haven't talked. Whoever fulfills all of theirs comes,
leaves or returns (`InhabitantManager::presence_update_all`). A resident comes with a scene.

Some don't wait for the night. Shea, Wada, the Witch Princess and the Harvest Sprites come when you first walk into
their place, and the Harvest Goddess when you throw something into her pond.

What each person waits for is in [What opens what](what-opens-what.md#residents).

## The day

Each person, except the Harvest Goddess and Noe, has a list of plans in `schedule.xbb`
([schedule](../formats/schedule.md)). In the morning the first plan that fits is taken
(`ScheduleLoader::schedule_select`). It asks for:

- the day: a weekday, a festival, not come yet, away, or any,
- the weather: fair, wet, storm, or any,
- the marriage: single, with you, with the other, or any,
- more, such as whether the Inn is enlarged.

A plan is a list of steps: from this time on, at this place, looking this way, and doing one of these:

| Step | They |
|---|---|
| wander | stand for a time the plan gives, then walk about, up to 20 units (four squares of the ranch) from their place, indoors 10 |
| stand | stay; two seconds after they turned to you they turn back |
| walk a round | follow one of 15 routes in `action_pattern.xbb` ([action_pattern](../formats/action_pattern.md)) |

People are placed when you enter a map. While you stay, nobody comes or goes, whatever their plan says.

They walk in four directions only. Somebody who wanders turns away when you stand in the way; somebody on a round waits
until you move. Walls aren't looked at on a round.

## Talking and gifts

A touch on somebody starts their talk script (`EVENT_TALK_BASE` + number), or with something in your hand their gift
script (`EVENT_GIFT_BASE` + number). At a festival it is always the talk. You don't have to stand near.

| Residents think a gift is | Points |
|---|---|
| special | 800 |
| loved | 500 |
| really liked | 300 |
| liked | 100 |
| disliked | -500 |
| hated | -800 |
| a horror | -5,000 |

Visitors know only good (3) and bad (-5). One gift a day counts. On a resident's birthday a gift they like or better
counts three times. The table with all likes is in the code (`item_reaction_get`). A Wonderful or a money ticket isn't
taken as a gift: they just talk. A resident you have neglected takes nothing. The game counts this: a night after a day
without a word or a gift from you adds 1, a night after a day with either takes 1 off, and from 5 on they refuse. Vaughn
refuses only when he is married, to you or to Sabrina.

- Mark and Chelsea like everything the same: 100 points. On their birthday anything counts as loved, three times 800:
  2,400.
- Popuri, Dr. Trent and Cliff have no birthday bonus.
- On Thanksgiving, cookies from a boy (Spring 14) or chocolate from a girl (Winter 14) give those you can marry 800, or
  1,000 while you are single or when it is your spouse. Chen, Charlie, Gannon, Nathan and Regis (from a girl) and
  Felicia, Eliza, Alisa and Mirabelle (from a boy) always give 1,000. Chocolate Cake and Chocolate Cookies count, too.
- Luke and Madelynn cook with what you hold out ([cooking](cooking.md)), Noe answers questions, and the Harvest
  Goddess takes only what you throw into her pond.

## Points

| What | Residents | Visitors |
|---|---|---|
| you talked that day (added at night) | 100 | 1 |
| you neither talked nor gave anything (30% of nights) | -100 | -1 |
| you throw something on the ground or into the water outdoors, but not on the Ranch or at the rice paddy: all who live there or visit, near or not | -200 | -3 |
| you throw something on the floor where they live | -500 | |

Vaughn never loses friendship at night, and your [spouse](romance-and-family.md) has a rule of their own. A Friendship
Pendant multiplies all changes, losses too. While someone is engaged, their friendship stands still.

## Edges

- At midnight the game loses track of people whose step runs over it. Doors and heart events then look in the wrong
  place ([bug](../bugs.md#inhabitants)).
- If several people stand under the stylus, you talk to the one in front.
- A held Chick or Chicken starts the gift script, which looks the bird up past the end of the likes. What lies there
  decides: a Chick gives 800 friendship points with Elliot, a Chicken takes 5,000 with Natalie, and many say nothing. You keep the
  bird.
- Dr. Trent's round has a point off his path, and he jumps there.
- A plan in your house always names the smallest house. The place is right all the same.

## For modders

The [boundary audit](../audits/npcs.md) lists each unchecked access.

**Plans**

- Each list ends with a plan that always fits (day 10, weather 3, marriage 3, no conditions) or with two plans of which
  one always fits. Without that the game takes whatever lies in memory ([bug](../bugs.md#inhabitants)).
- Only numbers that `has_schedule` allows have a plan, all below 102.
- The counts in `schedule.xbb` are trusted.
- A save remembers which plan each person had, by its place in the list, and the next load takes that one. Don't shorten
  a list: an older save can name a plan that is gone, and nothing checks it.
- A script that asks where somebody is (`SCRIPT_CMD_NPC_SCHEDULED_MAP`) gets `MAP_MY01_ROOM` for your house of any size.

**Coming and leaving**

- Julia's and Natalie's return in `appear.xbb` is "never": a scene brings them back. If you give one of them another
  condition, she still waits while she is away for the birth (`InhabitantManager::appear_process`). In the retail game
  that wait changes nothing for these two, and no test sees it.

**Rounds**

- A round has 1 to 127 steps. Each walk goes straight down, right, up or left (0, 2, 4, 6), and its end lies ahead on
  that line. Otherwise the person jumps there.
- The pace is -1, 0 or 1, in scripts too. With any other the person never arrives, and a script waits forever.

**Models**

- `SCRIPT_CMD_NPC_SET_ANIMATION` takes 0 to 23, and only for the player's models. Others can stop, walk and sleep,
  unless the event uses their special model.
- `SCRIPT_CMD_NPC_RELOAD` and `SCRIPT_CMD_NPC_SPAWN` take 0 to 155.
- `SCRIPT_CMD_MAP_ENTER` takes only the map that the script has just loaded.
- `SCRIPT_CMD_NPC_WALK_X` and `_Z` turn the person to the way they walk; the `_KEEP_FACING` forms leave the facing
  alone.
- The child's stage is 0 to 2.

**Gifts**

- The table goes from Turnip to pet food, and from person 1 to number 102. A tool or a seed is looked up outside it.

## The code

Start with `InhabitantManager::touch_update`, then `ScheduleLoader::schedule_select`. All files are in `src/game/npcs/`.

| File | What |
|---|---|
| `InhabitantManager.cpp` | who is here, touch, friendship at night |
| `AppearData.cpp` | the conditions for coming and leaving |
| `schedule.cpp`, `ActionPattern.cpp` | plans and rounds |
| `Inhabitant.cpp` | a person on the map |
| `npc_schedule_follower.cpp`, `npc_action_pattern_walker.cpp`, `npc_goto.cpp` | wandering, rounds, walks in scenes |
| `gift_reaction.cpp` | likes and dislikes |
| `npc_model.cpp`, `inhabitant_of_model.cpp` | models and names |
