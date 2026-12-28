# Game state and saves

Everything the game remembers about your ranch is one object, `GameState`: you, your things, the animals, the people,
every field and the date. Saving copies it to the cartridge, and loading copies it back. What isn't in it starts anew
when you load.

## What it holds

| Part | What |
|---|---|
| Time | date, clock, the weather of the next days |
| You | name, birthday, place, money, stamina and fullness, steps |
| Things | the rucksack, four tool slots, five boxes, the item in your hand ([items](items-and-rucksack.md)) |
| Land | each cell of the ranch, the rice paddies, the island and the mine floor ([crops and fields](crops-and-fields.md)) |
| Animals | 26 animals, 12 eggs, the wild dog ([animals](animals.md)) |
| People | 102 records: here or not, friendship, last talk ([inhabitants](npcs.md)) |
| Records | what you shipped, caught, dug and cooked; the money of each day ([assets book](assets-book.md)) |
| Scripts | the events that wait ([scripts](script-vm.md)) |
| Stats | 788 numbered values for everything else |

## Stats

Scripts and code share the stats: how far a building is, whether a scene was seen, how often you collapsed.
`common/include/common/game_stat_ids.hpp` names them. The number of a stat tells how large it can be:

| Stats | Size |
|---|---|
| 0x000 to 0x1FE | yes or no |
| 0x1FF to 0x2FA | 0 to 255 |
| 0x2FB to 0x30B | 0 to 65,535 |
| 0x30C to 0x313 | 32 bits |

`GameState::stat_set` cuts a larger value off. `stat_add_clamped` stops at the stat's highest value
(`game_stat_max_get`).

## Rancher points and your title

Nearly everything you do gives rancher points: 1 for each use of a tool and for each item shipped, 5 for a purchase or
for caring for an animal, 10 for cooking, 500 for a heart event, 100 for a festival, 1,000 for winning one, 2,000 for a
child. They give you one of 53 titles, from Novice Rancher to Ranch Universe at 100,000,000 points
(`rancher_title_points`).

- From 100,000 points on, and until 4,000,000, a word stands before the title. Its group is the one of the five visitor
  groups of which most are on the island, and last season's income picks one of its seven words.
- From 500,000 on, a level from 1 to 99 follows.
- Each night adds the number of the year, and as many again for every Lithograph and every Bottle you own.
- The last two digits of the points choose the color when you are given a Wonderful: at festivals, on your anniversary,
  and on the mine's last floor.

| Last two digits | 0-19 | 20-39 | 40-54 | 55-70 | 71-82 | 83-90 | 91-99 |
|---|---|---|---|---|---|---|---|
| Color | blue | green | red | yellow | orange | purple | indigo |

On a winter morning when the points end in 5, Chen has a Wonderful for sale. Its color goes by the date, not by this
table.

## The diary

The diary (`DiaryScreen`) is the screen where you save and load. It shows two saves with name, ranch and date, and above
the one you touch its family, animals and money. It reads only a short record at the front of the save
(`SaveSlotRecord`) and refuses one that can't be true, such as a 31st day.

- **New game.** Everything is set up once at the start (`GameState::init_once`). You choose a place in the diary, but
  nothing is written before you save.
- **Continue.** The save replaces the whole state.
- **Saving on the field.** The diary asks only about the place you play from.

How the chip is written and what happens when that goes wrong is on [the save chip](save-device.md).

## What a load doesn't bring back

- People stand where their schedule has them, and animals somewhere on their map.
- On a mine floor the things you haven't dug up yet are dealt out again ([mines](mines.md)).
- The random numbers go on as they were.

## Edges

- The day of the money ends at 6:00, not at midnight.
- Each save loses a little memory until the DS restarts ([bug](../bugs.md#diary)).

## For modders

The [boundary audit](../audits/game-state-and-saves.md) lists each unchecked access. `GameState` checks almost nothing,
and after each table comes the next one, so a wrong number damages the save.

| Number | Range |
|---|---|
| day, season | 0 to 29, 0 to 3 |
| save | 0 or 1; set it with `save_slot_set` before the diary opens on the field |
| tool slot | 0 to 3; `toolbar_slot_selected` is 0xFF when nothing is in your hand |
| rucksack pages (`STAT_RUCKSACK_PAGES`) | 1 to 3 |
| upgrades of a box | `BUILD_NONE` or `BUILD_DONE` |
| inhabitant | below 102. Commands for people also take a model 102 to 155 |
| animal in an event group | slot 0 to 3, animal 0 to 25 or -1 |
| shipped item | 0x2A to 0x164 |
| fish | 0 to 57 |
| dug mineral | an item from `rom/shisan/mineral.bin` |
| extra ingredient of a recipe | 0 to 4 |

- **Reading a save.** Some values mean something only by another one: the plant, tree and rock of a cell share their
  bits, and a free animal keeps its old values. `config/save_when.tsv` says which value decides.
- **Things in the hand.** `SCRIPT_CMD_HELD_SHOW_ITEM` puts an item into the hand that lies in no slot. You may let the
  player eat it, not give or throw it: those take one from the selected slot. The game itself gets this wrong once, when
  picking something up is cancelled ([bug](../bugs.md#player)).
- **Slots found by a script.** `SCRIPT_CMD_STACK_FIND` gives -1 when all are full. Ask before you store there.
- **Shipping.** The bin doesn't check what is thrown into it. An item outside the range writes beside the
  records: a king fish or a coin past them, a seed bag or a tool in front, into the recipes
  ([bug](../bugs.md#game-state)). If your mod lets the player carry one, keep it from the bin.
- **Counting.** `stat_add_clamped` only counts up: a negative amount sets the stat to its highest value.
  Subtract with `stat_sub_clamped`. Never set a
  stat above its highest value; adding to it then has no limit.
- **Titles.** The step from level to level (`rancher_title_level_steps`) is above 0.
- **The Goddess Festival.** Its scenes `EVENT_LETS_GO_TO_THE_H_G_FESTIVAL_REMINDER` and
  `EVENT_LETS_GO_TO_THE_H_G_FESTIVAL_MISSED` need a date (`STAT_GODDESS_FESTIVAL_DATE` 1 to 10) or a spouse. Without
  either their partner is number 255, which doesn't exist.

## The code

Start with `common/include/game/game_state/game_state.hpp`, where each part is described.

| File | What |
|---|---|
| `src/game/game_state/game_state.cpp` | new game, names, stats, people, records, titles |
| `src/game/game_state/game_state_item_storage.cpp` | rucksack, tool slots, boxes |
| `src/game/game_state/game_state_record_banks.cpp` | the cells of the land |
| `src/game/game_state/game_stat_limits.cpp`, `game_stat_bank_get.cpp` | size, highest and first value of a stat |
| `src/game/game_state/game_stats_daily_refresh.cpp` | what each night changes |
| `src/ui/diary/Diary.cpp`, `DiaryLabel.cpp`, `SubDiary.cpp` | the diary |
