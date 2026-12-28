# Scripts and events

Nearly everything that is told in this game is a script: talks, scenes, festivals, what a shopkeeper asks, what the
shipping bin does, even the night. The scripts are one file, `rom/script/Script.bin`. The field runs one at a time, a
small stack machine reads it, and about 500 commands let it move people, show text, give items and change the game
state.

## Events

A script is started by its number, an `EventId` (`common/include/common/event_ids.hpp`), and gets up to seven arguments.
Only one runs. When a script starts another event, that one takes its place.

| You or the game | Event |
|---|---|
| enter a map | `EVENT_MAP_ENTRY` |
| touch a sign, a feeder, a machine, or put something into it | the event that the map gives that thing ([maps](maps.md)) |
| step on a door | the door's event |
| touch somebody, or hold something out | `EVENT_TALK_BASE` or `EVENT_GIFT_BASE` + the person ([inhabitants](npcs.md)) |
| start a new game | `EVENT_WALK_THIS_WAY` |
| go to bed, or are still up at 6:00 | `EVENT_SLEEP` |
| collapse | `EVENT_COLLAPSE`, which goes on to `EVENT_SLEEP` |
| throw the rod | `EVENT_FISHING` |
| charge a brush, use a medicine or a potion | `EVENT_BRUSH_CHARGED`, `EVENT_ANIMAL_MEDICINE`, `EVENT_MIRACLE_POTION` |
| take the stairs in the mine, or fall | `EVENT_MINE_STAIRS`, `EVENT_MINE_LADDER`, `EVENT_MINE_PITFALL` |
| reach a [milestone](milestones.md) | the milestone's event, when no other runs; `EVENT_SHIPPING_MILESTONE` at once, in place of the shipping bin's |

Two lists make events wait, both saved with the game:

- `GameState::pending_events`: up to 15, each only once. The next starts as soon as no script runs.
- `GameState::morning_events`: up to 50 arrivals, departures and visits. The scripts read it in the morning.

## The machine

`ScriptVm` has a stack of 100 numbers and 100 variables. An instruction is one byte and, for some, a number: push,
store, calculate, compare, jump, choose from a table, end, and call a command. `tools/script_dis.py` explains the
format.

A command takes its arguments from the stack and may leave a result there. `FieldScene::dispatch` offers it to 23
groups, one for each subject, and what they don't know goes to `DSFarmScriptPlayer::dispatch`. All are listed in [script
commands](script-commands.md). In the code their names begin with `SCRIPT_CMD_`; some pages leave that out.

A number in a script is a bare number: nothing in the game's file says that a 4 is a facing or a person. Four files here
do, and the script tools read them:

- [script commands](script-commands.md) and `config/script_commands.json` for what a command takes and gives;
- `config/stat_types.json` for the value of each stat;
- `args` in `config/events.json` for what an event is started with;
- the enums of the headers, for the names.

The machine is nearly the same as in *Harvest Moon: Friends of Mineral Town* for the Game Boy Advance.

## How a script runs

Every frame, 30 times a second, the field lets the script go on until it has to wait: for a text, a choice, a
fade, a walk or a time. While it runs you can't move, and the clock stands still, except while you fish ([the
field](field.md)). It ends with its last instruction, with a command that ends it, or with an error such as a division
by 0.

A script waits in frames. A wait of 30 is a second, and takes one frame more than it says.

## The night

`EVENT_SLEEP` makes the new day in two commands:

1. `SCRIPT_CMD_NIGHT_GROUND_WEATHER`: forage grows, the ground dries, crops get sun and water, you sleep, and the date
   changes.
2. `SCRIPT_CMD_NIGHT_NEW_DAY`: a new season's ledger, the daily stats and rolls, freshness, friendship, new forage and
   debris, the crops' growth, and what Gannon has finished.

Then it decides whether today is a [festival](festivals.md), and who comes to visit.

## What scripts remember

A script's variables are gone when it ends. What lasts is in the [game state](game-state-and-saves.md): mostly stats,
which `SCRIPT_CMD_STAT_SET`, `SCRIPT_CMD_STAT_GET` and `SCRIPT_CMD_STAT_ADD` change by number, and each person's record.

## Props

A script can place up to four pictures in the scene and move them (`Properties`): a big rock, a shrine's sacred object
and a fishing rod. The kinds are the three files in `rom/properties/`.

## Working with scripts

`tools/script_dis.py` writes a script as text with the names of commands, events and items, and turns the text back into
the same bytes. With `--check` it proves that for the whole file, and that each argument it shows is the one the command
takes.
`tools/script_numbers.py --chunk 827` lists the numbers in a script and what each one means.

## The list of all events

`config/events.json` has an entry for each of the 890 numbers, in their order (one of them holds no
script). Look there when you want to know what sets a scene off, or what else a change to a stat touches. It was read
from the scripts, the maps and the code, and it holds none of the game's text.

| Field | What it says |
|---|---|
| `id`, `name`, `group`, `description` | the number, the `EventId`, the kind (a door, a talk, a heart event ...), and a line about it where its name isn't enough |
| `inhabitant` | whom it is about |
| `title`, `messages` | the title and the lines it shows, each as message bank and number |
| `triggers` | what starts it: things on a map (`map_targets`), other events (`events`), the game's code (`code`) |
| `conditions` | what is tested before it starts, each with its `kind` (season, hearts, weather ...); `via` is the event that tests it |
| `starts`, `scenes` | the events it starts, the screens it opens |
| `stats_read`, `stats_set`, `inhabitant_friendship` | the stats it reads and changes, and the friendship it gives or takes |
| `empty`, `unreached` | it does nothing; nothing that was found starts it |

An empty field means that nothing was found. A line whose number is worked out while the script runs isn't in the list.

## Edges

- A command that no group knows is skipped, and its arguments stay on the stack.
- When a choice from a table has neither a case nor a default for its value, it is made again and again, each time with
  the next value on the stack ([bug](../bugs.md#script-commands)).
- A fifth prop takes the place of the first, which is never freed ([bug](../bugs.md#script-commands)).
- Things that a script puts down on the field are remembered up to 50. A 51st is placed, but no script can take it away.

## For modders

The [boundary audit](../audits/script-vm.md) lists each unchecked access, and [the one of the
commands](../audits/script-commands.md) theirs. `tools/script_dis.py` refuses to assemble a file that breaks the first
three rules.

**The file**

- A script is at most 19,448 bytes long, with its header, and the size after `RIFF` counts all of it. The game's longest
  has 19,220. What is longer is cut off without a word.
- A new script goes behind the last one, as number 890. A number without a script reads garbage.
- Each of its parts is a multiple of 4 bytes long.
- A script that chooses from a table has a `JUMP` part with that table, or it reads the last script's. The cases of each
  table are sorted.
- A choice has a default, unless every value has a case.
- A jump leads to the start of an instruction, and every way ends with `end`.

**Numbers**

- Variables are 0 to 99. The stack holds 100; what is pushed after that is lost.
- `SCRIPT_CMD_GET_EVENT_ARG` takes 0 to 6, `SCRIPT_CMD_GET_SCRIPT_VAR` 0 to 4.
- `SCRIPT_CMD_SET_SCRIPT_STRING` takes at most 32 letters.
- A prop's kind is 0 to 2. Its number is the one that `SCRIPT_CMD_PROP_ADD` gave.

## The code

Start with `ScriptVm::step`, then `DSFarmScriptPlayer::tick`. All files but one are in `src/game/script/`.

| File | What |
|---|---|
| `script_vm.cpp` | the machine |
| `DSFarmScriptPlayer.cpp` | starting events, waiting, the first commands |
| `field_scene_commands.cpp` | all other commands, in 23 groups |
| `Properties.cpp`, `script_item_list.cpp` | props, things put down |
| `src/game/field/Game.cpp` | `FieldScene`, which is the script player |
