# Script commands

A [script](script-vm.md) says what happens in a scene, and it says so with commands: walk there, show this line, give
this item. There are 506 of them. This page lists each one with what it takes and what it gives back. Read it beside a
script that `tools/script_dis.py` has written out for you; that tool uses the same names.

## How to read a row

The row of `NPC_WALK_X` says `(NpcId id, tenths x, NpcPace pace)`. A script pushes the three numbers in this order and
then calls the command. So Mark walks to x = 25 like this:

```
        push8   1                   ; NPC_MARK
        push16  250                 ; 25 units, in tenths
        push8   0                   ; NPC_PACE_NORMAL
        call    NPC_WALK_X
```

What stands behind `->` is the result. It lies on the stack afterward, and the script has to use it or `drop` it.

Commands that start something don't wait for its end. The script asks again and again whether it is over:

```
L_1:    push8   1
        call    NPC_WALK_RUNNING    ; -> bool walk_running
        jeq     L_2                 ; 0: Mark has arrived
        jmp     L_1
L_2:
```

"Waits" in a row means that the script goes on in the next frame, not at once. Without such a command, a loop like this
one would hang the game.

A **frame** is 1/30 of a second, on this page and everywhere else. Where a command's name says UPDATES, it means frames.

## The words for numbers

A script holds only numbers. The word before each argument says what the number is.

| Word | Means |
|---|---|
| `NpcId`, `ItemId`, `Facing` and other names like these | an enum in `common/include`, which has a name for each number |
| `bool` | 0 is no, anything else yes |
| `tenths` | a place on the map in tenths of a unit. Many commands drop the last digit: 266 is 26, not 26.6 ([bugs](../bugs.md#script-commands)) |
| `frames` | a time, 30 a second |
| `points` | friendship, stress, stamina, fullness, or an item's quality, size and freshness |
| `G`, `count`, `days`, `hours`, `minutes`, `cm` | what they say |
| `line` | a line of the message bank beside it |
| `choice` | the answer you picked, 0 for the first |
| `date-day`, `date-year` | 0 is the 1st, 0 is the first year |
| `animal`, `actor-slot`, `item-slot`, `text-slot`, `prop`, `row` | a place in a list, from 0. An animal's number is its place among your 26 |
| `step` | how fast a fade goes |
| `opacity` | 0 to 31, clear to solid |
| `percent` | hundredths of a unit |
| `value` | whatever the script keeps there |
| `unused` | the command takes it and does nothing with it |
| `by-id`, `by-next_event`, `by-arg` | another argument decides: a stat has its own kind of value (`config/stat_types.json`), an event its own arguments (`config/events.json`) |
| `string`, `handle` | an address that another command gave. A script can't write one itself |

The tables below are made from `config/script_commands.json`, which the script tools read.

## The script itself

Starting other scripts, waiting, chance, and what a script keeps for the next one. In the code:
`DSFarmScriptPlayer::dispatch`.

| # | Command | Arguments -> result | What it does |
|---|---|---|---|
| 0x2 | `SET_CLOSE_FADE` | `(bool close_fade)` | whether the script's end fades the screens back to normal brightness (close_fade, on by default); waits |
| 0x3 | `WAIT_UPDATES` | `(frames count)` | wait n + 1 frames (-1: none); waits |
| 0x4 | `START_EVENT_0` | `(EventId id)` | start an event with no arguments (it replaces the running one); waits |
| 0x5 | `START_EVENT_1` | `(EventId next_event, by-next_event arg0)` | start an event with 1 argument; waits |
| 0x6 | `START_EVENT_2` | `(EventId next_event, by-next_event arg0, by-next_event arg1)` | start an event with 2 arguments; waits |
| 0x7 | `START_EVENT_3` | `(EventId next_event, by-next_event arg0, by-next_event arg1, by-next_event arg2)` | start an event with 3 arguments; waits |
| 0x8 | `START_EVENT_4` | `(EventId next_event, by-next_event arg0, by-next_event arg1, by-next_event arg2, by-next_event arg3)` | start an event with 4 arguments; waits |
| 0x9 | `START_EVENT_5` | `(EventId next_event, by-next_event arg0, by-next_event arg1, by-next_event arg2, by-next_event arg3, by-next_event arg4)` | start an event with 5 arguments; waits |
| 0xA | `START_EVENT_6` | `(EventId next_event, by-next_event arg0, by-next_event arg1, by-next_event arg2, by-next_event arg3, by-next_event arg4, by-next_event arg5)` | start an event with 6 arguments; waits |
| 0xB | `START_EVENT_7` | `(EventId next_event, by-next_event arg0, by-next_event arg1, by-next_event arg2, by-next_event arg3, by-next_event arg4, by-next_event arg5, by-next_event arg6)` | start an event with 7 arguments; waits |
| 0xC | `GET_FIELD_MODE` | `() -> FieldMode field_mode` | push the field's scripted mode (field_mode, -1: none) |
| 0xD | `SET_FIELD_MODE` | `(FieldMode field_mode)` | set the field's scripted mode |
| 0xE | `GET_SCRIPT_BYTE` | `() -> outcome script_byte` | push the script player's script_byte |
| 0xF | `SET_SCRIPT_BYTE` | `(outcome script_byte)` | set the script player's script_byte |
| 0x10 | `SET_SPOUSE_GIFT_SHOWN` | `(bool spouse_gift_shown)` | set spouse_gift_shown (the sleep event hands the night to the spouse's gift) |
| 0x11 | `GET_SPOUSE_GIFT_SHOWN` | `() -> bool spouse_gift_shown` | push spouse_gift_shown: whether the sleep event (Script.bin 886, its only reader) already handed this night to the spouse's Thanksgiving gift |
| 0x12 | `GET_FORCE_RECORD_WRITE` | `() -> bool force_record_write` | push force_record_write: whether cmd_inhabitant_record's setters also change someone who is not INHABITANT_PRESENT |
| 0x13 | `GET_EVENT_ARG` | `(argument arg) -> by-arg value` | push one of the running event's arguments (0..6) |
| 0x14 | `RANDOM` | `() -> value number` | push a random non-negative number |
| 0x15 | `RANDOM_RANGE` | `(value max, value min) -> value number` | push a random number in a range (rand_range), made non-negative |
| 0x16 | `SHUFFLE_VARS_4` | `(value value_4, value value_3, value value_2, value value_1)` | store the four operands in script variables 1..4 in a random order |
| 0x17 | `SHUFFLE_VARS_3` | `(value value_3, value value_2, value value_1)` | store the three operands in script variables 1..3 in a random order |
| 0x18 | `GET_SCRIPT_VAR` | `(variable var) -> value content` | push script variable 0..4 (0 is the running event's id) |
| 0x19 | `SET_SCRIPT_FLAG` | `(bool script_flag)` | set the script player's script_flag |
| 0x1A | `GET_SCRIPT_FLAG` | `() -> bool script_flag` | push the script player's script_flag |
| 0x1B | `FACING_OPPOSITE` | `(Facing facing) -> Facing opposite` | push the 8-way facing turned around |
| 0x1C | `SET_SKIP_INHABITANT_LOAD` | `(bool skip_inhabitant_load)` | entering a map (SCRIPT_CMD_MAP_ENTER) keeps the live inhabitants as they are |
| 0x1D | `SET_SKIP_INHABITANT_RELEASE` | `(bool skip_inhabitant_release)` | leaving a map (SCRIPT_CMD_MAP_LEAVE) keeps the live inhabitants |
| 0x1E | `SET_SKIP_ANIMAL_LOAD` | `(bool skip_animal_load)` | entering a map skips loading the animals |
| 0x1F | `SET_SKIP_ANIMAL_RELEASE` | `(bool skip_animal_release)` | leaving a map keeps the animals |
| 0x20 | `SET_SCRIPT_STRING` | `(string text)` | copy a string into the script player's string |
| 0x21 | `GET_SCRIPT_STRING` | `() -> string text` | push the script string's address |
| 0x22 | `SET_SCRIPT_STACK` | `(ItemId item, points quality, points size, points freshness)` | build the script's item stack (item, quality, size, freshness) |
| 0x23 | `GET_SCRIPT_STACK_ITEM` | `() -> ItemId item` | push the script's item stack's item |
| 0x24 | `GET_SCRIPT_STACK_QUALITY` | `() -> points quality` | push the script's item stack's quality |
| 0x25 | `GET_SCRIPT_STACK_SIZE` | `() -> points size` | push the script's item stack's size |
| 0x26 | `GET_SCRIPT_STACK_FRESHNESS` | `() -> points freshness` | push the script's item stack's freshness |
| 0x27 | `SAVE_RUCKSACK` | `()` | save the rucksack's stacks and empty it |
| 0x28 | `RESTORE_RUCKSACK` | `()` | put the saved rucksack stacks back |
| 0x29 | `SAVE_TOOLBAR` | `()` | save the toolbar's stacks and empty it |
| 0x2A | `RESTORE_TOOLBAR` | `()` | put the saved toolbar stacks back |

## People and effects

The people in the scene, and the small pictures above them. 0 is you. In the code: `FieldScene::cmd_npc_actor`.

| # | Command | Arguments -> result | What it does |
|---|---|---|---|
| 0x2B | `NPC_SPAWN` | `(NpcId id, tenths x, tenths z, Facing facing)` | spawn an inhabitant at (x, z) in tenths with a facing (festival and story scenes swap in the character's stand-in model) |
| 0x2C | `NPC_SET_Z_OFFSET` | `(NpcId npc, tenths depth)` | set an inhabitant actor's depth offset (tenths) |
| 0x2D | `NPC_SET_SHADOW_VISIBLE` | `(NpcId npc, bool visible)` | show or hide an inhabitant's shadow |
| 0x2E | `NPC_GET_X` | `(NpcId npc) -> tenths x` | push an inhabitant's x (tenths) |
| 0x2F | `NPC_GET_Z` | `(NpcId npc) -> tenths z` | push an inhabitant's z (tenths) |
| 0x30 | `NPC_SET_FACING` | `(NpcId npc, Facing facing)` | turn an inhabitant to a facing |
| 0x31 | `NPC_FACE_PLAYER` | `(NpcId npc)` | turn an inhabitant to the player |
| 0x32 | `NPC_FACE_NPC` | `(NpcId npc, NpcId target)` | turn an inhabitant to another inhabitant |
| 0x33 | `NPC_KEEP_FACING_PLAYER` | `(NpcId npc)` | keep an inhabitant turned toward the player |
| 0x34 | `NPC_KEEP_FACING` | `(NpcId npc, NpcId actor)` | keep an inhabitant turned toward an actor |
| 0x35 | `NPC_STOP_FACING` | `(NpcId npc)` | no longer keep an inhabitant turned |
| 0x36 | `NPC_PLACE` | `(NpcId npc, tenths x, tenths z)` | place an inhabitant at (x, z) in tenths |
| 0x37 | `NPC_GET_FACING` | `(NpcId npc) -> Facing facing` | push an inhabitant's facing |
| 0x38 | `NPC_SET_ANIMATION` | `(NpcId npc, NpcActionAnim animation)` | play an animation on an inhabitant |
| 0x39 | `NPC_ANIMATION_DONE` | `(NpcId npc) -> bool animation_done` | push whether an inhabitant's animation is over; waits |
| 0x3A | `NPC_WALK_X` | `(NpcId id, tenths x, NpcPace pace)` | walk an inhabitant along x to an x in tenths at a pace (the player: bound_walk_to_x) |
| 0x3B | `NPC_WALK_Z` | `(NpcId id, tenths z, NpcPace pace)` | walk an inhabitant along z to a z in tenths at a pace (the player: bound_walk_to_z) |
| 0x3C | `NPC_WALK_X_KEEP_FACING` | `(NpcId id, tenths x, NpcPace pace)` | as SCRIPT_CMD_NPC_WALK_X, without turning to face the way it walks |
| 0x3D | `NPC_WALK_Z_KEEP_FACING` | `(NpcId id, tenths z, NpcPace pace)` | as SCRIPT_CMD_NPC_WALK_Z, without turning to face the way it walks |
| 0x3E | `NPC_WALK_RUNNING` | `(NpcId id) -> bool walk_running` | push whether an inhabitant's (or the player's) walk is still under way; waits |
| 0x3F | `NPC_WALK_FINISH` | `(NpcId npc)` | finish an inhabitant's move |
| 0x40 | `NPC_WALK_STOP` | `(NpcId npc)` | reset an inhabitant's move |
| 0x41 | `NPC_DESPAWN` | `(NpcId id)` | despawn an inhabitant; waits |
| 0x42 | `NPC_DESPAWN_ALL` | `()` | despawn every inhabitant in use; waits |
| 0x43 | `NPC_SET_VISIBLE` | `(NpcId npc, bool visible)` | show or hide an inhabitant |
| 0x44 | `NPC_EFFECT_SPAWN` | `(NpcId npc, EffectId effect, bool endless) -> handle effect` | spawn an effect on an inhabitant; push its handle |
| 0x45 | `EFFECT_RELEASE` | `(handle effect)` | release an effect (its handle); waits |
| 0x46 | `EFFECT_ALIVE` | `(handle effect) -> bool is_alive` | push whether an effect is alive; waits |
| 0x47 | `EFFECT_SPAWN_XZ` | `(EffectId effect, tenths x, tenths z, bool endless) -> handle effect` | spawn an effect at (x, z) in tenths; push its handle |
| 0x48 | `EFFECT_SPAWN_XYZ` | `(EffectId effect, tenths x, tenths y, tenths z, bool endless) -> handle effect` | spawn an effect at (x, y, z) in tenths; push its handle |
| 0x49 | `EFFECT_RELEASE_2` | `(handle effect)` | the same as EFFECT_RELEASE; waits |
| 0x4A | `EFFECT_ALIVE_2` | `(handle effect) -> bool is_alive` | the same as EFFECT_ALIVE; waits |
| 0x4B | `EFFECT_SET_ALPHA` | `(handle effect, opacity alpha)` | set an effect's alpha |
| 0x4C | `NPC_GET_HANDLE` | `(NpcId id) -> handle handle` | push an inhabitant's actor handle (0: the player's) |

## Texts and choices

A line is asked for by its message bank and its number. The choice is read with `TEXT_GET_CHOICE`. In the code:
`FieldScene::cmd_text`.

| # | Command | Arguments -> result | What it does |
|---|---|---|---|
| 0x4D | `TEXT_STOP` | `()` | stop the text box; waits |
| 0x4E | `TEXT_SHOW_TYPED` | `(MessageBank bank, line message)` | show a message (bank, entry), typed (MSG_MODE_TYPED); waits |
| 0x4F | `TEXT_SHOW_TYPED_SLOW` | `(MessageBank bank, line message)` | show a message, typed slowly (MSG_MODE_TYPED_SLOW); waits |
| 0x50 | `TEXT_SHOW_TYPED_FAST` | `(MessageBank bank, line message)` | show a message, typed fast (MSG_MODE_TYPED_FAST); waits |
| 0x51 | `TEXT_SHOW_INSTANT` | `(MessageBank bank, line message)` | show a message, all at once (MSG_MODE_INSTANT); waits |
| 0x52 | `TEXT_CHOICES_2` | `(MessageBank bank, line choice_1, line choice_2)` | set two choices (a bank, then their entries); waits |
| 0x53 | `TEXT_CHOICES_3` | `(MessageBank bank, line choice_1, line choice_2, line choice_3)` | set three choices; waits |
| 0x54 | `TEXT_CHOICES_4` | `(MessageBank bank, line choice_1, line choice_2, line choice_3, line choice_4)` | set four choices; waits |
| 0x55 | `TEXT_CHOICES_5` | `(MessageBank bank, line choice_1, line choice_2, line choice_3, line choice_4, line choice_5)` | set five choices; waits |
| 0x56 | `TEXT_CHOICES_6` | `(MessageBank bank, line choice_1, line choice_2, line choice_3, line choice_4, line choice_5, line choice_6)` | set six choices; waits |
| 0x57 | `TEXT_SHOW_CHOICES_2` | `(MessageBank bank, line message, MessageBank choice_bank, line choice_1, line choice_2)` | show a message with two choices after it (mode 0); waits |
| 0x58 | `TEXT_SHOW_CHOICES_3` | `(MessageBank bank, line message, MessageBank choice_bank, line choice_1, line choice_2, line choice_3)` | show a message with three choices (mode 0); waits |
| 0x59 | `TEXT_SHOW_CHOICES_4` | `(MessageBank bank, line message, MessageBank choice_bank, line choice_1, line choice_2, line choice_3, line choice_4)` | show a message with four choices (mode 0); waits |
| 0x5A | `TEXT_SHOW_CHOICES_2_INSTANT` | `(MessageBank bank, line message, MessageBank choice_bank, line choice_1, line choice_2)` | show a message with two choices, all the text at once; waits |
| 0x5B | `TEXT_SHOW_CHOICES_3_INSTANT` | `(MessageBank bank, line message, MessageBank choice_bank, line choice_1, line choice_2, line choice_3)` | show a message with three choices, all the text at once; waits |
| 0x5C | `TEXT_SHOW_CHOICES_4_INSTANT` | `(MessageBank bank, line message, MessageBank choice_bank, line choice_1, line choice_2, line choice_3, line choice_4)` | show a message with four choices, all the text at once; waits |
| 0x5D | `TEXT_GET_CHOICE` | `() -> choice choice` | push the choice cursor |
| 0x5E | `TEXT_SHOW_WINDOW` | `()` | make the text window's frame sprite visible |
| 0x5F | `TEXT_SLOT_SET_STRING` | `(text-slot slot, string string)` | fill a text slot with a string |
| 0x60 | `TEXT_SLOT_SET_MESSAGE` | `(text-slot slot, MessageBank bank, line message)` | fill a text slot with a message (bank, entry) |
| 0x61 | `TEXT_SLOT_SET_NUMBER_FONT` | `(text-slot slot, value number)` | fill a text slot with a number in the number font |
| 0x62 | `TEXT_SLOT_SET_NUMBER` | `(text-slot slot, value number)` | fill a text slot with a number |
| 0x63 | `ITEM_GET_NAME` | `(ItemId item) -> string name` | push an item's name |
| 0x64 | `ITEM_GET_SHIP_VALUE` | `(ItemId item, points quality, points size, points freshness) -> G price` | push an item's shipping value for a quality, size and freshness |
| 0x65 | `ITEM_IS_SHIPPABLE` | `(ItemId item) -> bool is_shippable` | push whether an item can be shipped |
| 0x66 | `ITEM_IS_DISCARDABLE` | `(ItemId item) -> bool is_discardable` | push whether an item can be thrown away (the game's scripts use ITEM_IS_DISCARDABLE_2 instead) |
| 0x67 | `FISH_GET_NAME` | `(FishSpeciesId fish) -> string name` | push a fish's name |
| 0x68 | `FISH_PICK_BY_SIZE` | `(MapId map, ScriptFishSize size_class) -> string name` | push the name of a fish of a size class (0..2: its middle size is a Fish (S) / (M) / (L); -1: ITEM_CARP..ITEM_COELACANTH) that lives on a map (-1: any): not random but the day of the month modulo their number picks one; an empty text when there is none |

## Who speaks

The face and the name beside the text box, on the left or the right. In the code: `FieldScene::cmd_text_window`.

| # | Command | Arguments -> result | What it does |
|---|---|---|---|
| 0x69 | `TEXT_CHARACTER_PLACE_LEFT` | `(NpcId face, NpcId name, FaceExpression expression)` | place the character left of the text: a face, a name (NpcIds) and an expression |
| 0x6A | `TEXT_CHARACTER_PLACE_RIGHT` | `(NpcId face, NpcId name, FaceExpression expression)` | place the character right of the text: a face, a name and an expression |
| 0x6B | `TEXT_CHARACTER_NAME_LEFT` | `(NpcId name)` | set the left character's name (an inhabitant) |
| 0x6C | `TEXT_CHARACTER_NAME_RIGHT` | `(NpcId name)` | set the right character's name |
| 0x6D | `TEXT_SELECT_WINDOW_LEFT` | `(bool on)` | the window's side sprite on the left row's side (TextWindow::tail_side_set 0: 16 px left), none when off |
| 0x6E | `TEXT_SELECT_WINDOW_RIGHT` | `(bool on)` | the window's side sprite on the right row's side (tail_side_set 1: 16 px right, mirrored), none when off |
| 0x6F | `TEXT_CHARACTER_EXPRESSION_LEFT` | `(FaceExpression expression)` | set the left character's expression |
| 0x70 | `TEXT_CHARACTER_EXPRESSION_RIGHT` | `(FaceExpression expression)` | set the right character's expression |
| 0x71 | `TEXT_CHARACTER_FACE_LEFT` | `(NpcId face, FaceExpression expression)` | show a face on the left (an inhabitant, an expression) |
| 0x72 | `TEXT_CHARACTER_FACE_RIGHT` | `(NpcId face, FaceExpression expression)` | show a face on the right |

## Music and sounds

In the code: `FieldScene::cmd_sound`.

| # | Command | Arguments -> result | What it does |
|---|---|---|---|
| 0x73 | `MUSIC_PLAY` | `(SoundLabel sequence)` | load and play a sequence |
| 0x74 | `MUSIC_STOP` | `(frames fade) -> SoundLabel stopped` | push the sequence that plays, then stop it, fading over a number of frames |
| 0x75 | `SOUND_PLAY` | `(SoundLabel sound)` | play a sound effect or a stream |
| 0x76 | `SOUND_NOP` | `()` | does nothing |
| 0x77 | `MUSIC_GET_ID` | `() -> SoundLabel music` | push the field's music id |
| 0x78 | `MUSIC_GET_CURRENT` | `() -> SoundLabel music` | push the sequence playing |

## Fades

How the speed works is on the page about [rendering](rendering.md#the-fades). In the code: `FieldScene::cmd_ui_fade`.

| # | Command | Arguments -> result | What it does |
|---|---|---|---|
| 0x79 | `FADE_BRIGHTNESS` | `(BrightnessFadeMode mode, step speed, FadeScreen screen)` | start a brightness fade (mode, step, screen: 0 the sub screen); skipped when the screen is already at the mode's level (black, white or, for a fade from them, normal), and for the sub screen while the petting minigame runs (ANIMAL_MINIGAME_PETTING) |
| 0x7A | `FADE_BRIGHTNESS_RUNNING` | `(FadeScreen screen) -> bool running` | push whether a screen's brightness fade is running; waits |
| 0x7B | `FADE_COLOR` | `(ScriptFadeColor color, step speed)` | start a color fade over the field (ScriptFadeColor; speed) |
| 0x7C | `FADE_COLOR_RANGE` | `(ScriptFadeColor color, step speed, opacity from, opacity to)` | a color fade between two alpha levels |
| 0x7D | `FADE_COLOR_RUNNING` | `() -> bool running` | push whether the color fade is still running; waits |

## What an item is

In the code: `FieldScene::cmd_item_query`.

| # | Command | Arguments -> result | What it does |
|---|---|---|---|
| 0x7E | `ITEM_IS_DISCARDABLE_2` | `(ItemId item) -> bool is_discardable` | push whether an item can be thrown away (as SCRIPT_CMD_ITEM_IS_DISCARDABLE) |
| 0x7F | `ITEM_IS_EDIBLE` | `(ItemId item, unused unused) -> bool is_edible` | push whether an item can be eaten (drops an operand first) |
| 0x80 | `ITEM_IS_DISH` | `(ItemId item, unused unused) -> bool is_dish` | push whether an item is a dish (drops an operand first) |
| 0x81 | `ITEM_IS_ORE` | `(ItemId item) -> bool is_ore` | push whether an item is an ore or a gem (ITEM_JUNK_ORE..the jewels before ITEM_THE_SPRING_SUN) |
| 0x82 | `ITEM_GET_STAMINA` | `(ItemId item, points quality, points freshness) -> points stamina` | push an item's stamina effect for a quality and freshness |
| 0x83 | `ITEM_GET_FULLNESS` | `(ItemId item, points size) -> points fullness` | push an item's fullness effect for a size |
| 0x84 | `RECIPE_LEARN` | `(ItemId dish)` | mark a recipe known |
| 0x85 | `RECIPE_KNOWN` | `(ItemId dish) -> bool known` | push whether a recipe is known |
| 0x86 | `RECIPE_KNOWN_COUNT` | `() -> count count` | push the number of recipes known |
| 0x87 | `NPC_ITEM_REACTION` | `(NpcId inhabitant, ItemId item) -> GiftReaction reaction` | push an inhabitant's reaction mode to an item |
| 0x88 | `ITEM_PLACE` | `(ItemId item, tenths x, tenths z) -> handle object` | place an item at (x, z) in tenths among the script's items; push it |
| 0x89 | `ITEM_PLACE_XYZ` | `(ItemId item, tenths x, tenths y, tenths z) -> handle object` | hold an item at (x, y, z) in tenths among the script's items; push it |
| 0x8A | `ITEM_REMOVE` | `(handle object)` | remove one of the script's items |
| 0x8B | `ITEM_REMOVE_ALL` | `()` | clear the script's items |
| 0x8C | `ITEM_IS_SWEET` | `(ItemId item) -> bool is_sweet` | push whether an item is a dessert (ITEM_YAM_PUDDING..ITEM_CHOCOLATE_FONDUE, popcorn, chocolate) |
| 0x8D | `ITEM_GET_DISH_CATEGORY` | `(ItemId item) -> ScriptDishCategory category` | push a dish's category 0..5 (salads, soups, appetizers, mains, desserts, staples), or -1 |
| 0x8E | `ITEM_GET_EFFECT_SUM` | `(ItemId item, points quality, points size, points freshness) -> points stamina_and_fullness` | push an item's stamina plus fullness effect |
| 0x8F | `WONDERFUL_BY_RANCHER_POINTS` | `() -> ItemId item` | push the Wonderful the rancher points' last two digits pick (ITEM_BLUE_WONDERFUL..ITEM_INDIGO_WONDERFUL, -1) |
| 0x90 | `ITEM_GET_SELL_PRICE` | `(ItemId item) -> G price` | push an item's sell price |

## Rucksack, tool slots and boxes

A quality, size or freshness of -1 means any, where a command looks for a stack. In the code:
`FieldScene::cmd_item_stack`.

| # | Command | Arguments -> result | What it does |
|---|---|---|---|
| 0x91 | `STACK_STORE` | `(ContainerKind container, item-slot index, ItemId item, points quality, points size, points freshness, count count)` | store a new stack (item, quality, size, freshness, count) in a container at an index |
| 0x92 | `STACK_FIND` | `(ContainerKind container, ItemId item, points quality, points size, points freshness) -> item-slot index` | push the index of the first stack of an item in a container, or -1 |
| 0x93 | `STACK_CLEAR` | `(ContainerKind container, item-slot index)` | clear the stack at a container's index |
| 0x94 | `STACK_ADD` | `(ContainerKind container, ItemId item, points quality, points size, points freshness, count wonderful_slots, count count) -> bool stored` | store a new stack where it fits (container, item, quality, size, freshness, Wonderful slots, count); push whether all of it did |
| 0x95 | `STACK_HAS_ROOM` | `(ContainerKind container, ItemId item, points quality, points size, points freshness, count limit) -> bool has_room` | push whether a container has room for a number of an item |
| 0x96 | `STACK_ROOM` | `(ContainerKind container, ItemId item, points quality, points size, points freshness) -> count room` | push a container's room for an item |
| 0x97 | `STACK_FREE_SLOTS` | `(ContainerKind container) -> count free_slots` | push a container's free slots |
| 0x98 | `STACK_COUNT_ITEM` | `(ContainerKind container, ItemId item, points quality, points size, points freshness) -> count count` | push how many of an item a container holds |
| 0x99 | `STACK_TAKE` | `(ContainerKind container, ItemId item, points quality, points size, points freshness, count count) -> count left` | take a number of an item out of a container; push what is left to take |
| 0x9A | `STACK_GET_ITEM` | `(ContainerKind container, item-slot index) -> ItemId item` | push the item of the stack at a container's index |
| 0x9B | `STACK_GET_COUNT` | `(ContainerKind container, item-slot index) -> count count` | push the count of the stack at a container's index |
| 0x9C | `STACK_GET_QUALITY` | `(ContainerKind container, item-slot index) -> points quality` | push the quality of the stack at a container's index |
| 0x9D | `STACK_GET_SIZE` | `(ContainerKind container, item-slot index) -> points size` | push the size of the stack at a container's index |
| 0x9E | `STACK_GET_FRESHNESS` | `(ContainerKind container, item-slot index) -> points freshness` | push the freshness of the stack at a container's index |
| 0x9F | `STACK_HAS_WONDERFUL` | `(ContainerKind container, item-slot index) -> bool has_wonderful` | push whether the stack at a container's index has a Wonderful counted |
| 0xA0 | `STACK_GET_WONDERFUL` | `(ContainerKind container, item-slot index, ScriptWonderful which) -> count count` | push one Wonderful counter (0..6: red, blue, yellow, orange, indigo, green, purple) of the stack at a container's index |

## Money and shipping

In the code: `FieldScene::cmd_money_shipping`.

| # | Command | Arguments -> result | What it does |
|---|---|---|---|
| 0xA1 | `MONEY_GET` | `() -> G money` | push the money |
| 0xA2 | `MONEY_ADD_LEDGER` | `(G delta)` | add to the money, booked in the day's ledger as income or expense (clamped to 1,000,000,000) |
| 0xA3 | `MONEY_ADD` | `(G delta)` | add to the money (clamped) |
| 0xA4 | `MONEY_SET` | `(G amount)` | set the money (clamped) |
| 0xA5 | `SHIPPING_ADD_INCOME` | `(G income)` | add to the pending shipping income |
| 0xA6 | `SHIPPING_ADD_ITEM` | `(ItemId item, count count)` | add to an item's shipping record |
| 0xA7 | `SHIPPING_BEST_BELOW` | `(ItemId item, points quality, points size, points freshness) -> bool is_better` | push whether an item's three shipped quality bytes sum below the given three |
| 0xA8 | `SHIPPING_BEST_SET` | `(ItemId item, points quality, points size, points freshness)` | set an item's three shipped quality bytes |

## Maps and doors

How a script changes the map, step by step, is on the page about [maps](maps.md). In the code: `FieldScene::cmd_map`.

| # | Command | Arguments -> result | What it does |
|---|---|---|---|
| 0xA9 | `MAP_BUILD` | `(MapId map)` | build a map's models |
| 0xAA | `MAP_CHANGE` | `(MapId map)` | change to a map; leave the scripted field mode; waits |
| 0xAB | `MAP_IS_NOT` | `(MapId map) -> bool elsewhere` | push whether the map is not the given one; waits |
| 0xAC | `MAP_LEAVE` | `(MapId unused)` | leave the map: release its animals, effects, inhabitants, ground, objects and models (drops an operand); waits |
| 0xAD | `MAP_ENTER` | `(MapId map)` | enter the map: the weather, the inhabitants, the ground, the map objects and the animals; waits |
| 0xAE | `MAP_FULL_RELOAD` | `()` | mark a full reload: SCRIPT_CMD_MAP_ENTER rebuilds what SCRIPT_CMD_MAP_LEAVE released; waits |
| 0xAF | `MAP_GET` | `() -> MapId map` | push the live map |
| 0xB0 | `MAP_GET_PREVIOUS` | `() -> MapId map` | push the map the player came from |
| 0xB1 | `DOOR_PLAY` | `(ScriptDoor door)` | play a door's animation; waits |
| 0xB2 | `DOOR_PLAY_BACK` | `(ScriptDoor door)` | play a door's animation backwards; waits |
| 0xB3 | `DOOR_PLAYING` | `(ScriptDoor unused) -> bool playing` | push whether a door animation plays (drops an operand); waits |
| 0xB4 | `DOOR_IS_OPEN` | `(ScriptDoor door) -> bool is_open` | push whether the door to a map is open now; waits |
| 0xB5 | `HOUSE_ROOM_MAP` | `() -> MapId map` | push the house's room map for its size (MAP_MY01_ROOM..MAP_MY04_ROOM); pushes nothing if the size is none of the four |
| 0xB6 | `MAP_SET_FESTIVAL_DECORATION` | `(EventId event)` | set the festival whose decorations the map shows; waits |
| 0xB7 | `NEW_GAME_GROUND_INIT` | `()` | reset the ranch's ground and place its debris once on a new game (no save slot yet); waits |

## Date, clock and weather

A day counts from 0 and a year too: Spring 1 of Year 1 is day 0 of year 0. In the code: `FieldScene::cmd_calendar`.

| # | Command | Arguments -> result | What it does |
|---|---|---|---|
| 0xB8 | `WEATHER_TODAY` | `() -> Weather weather` | push today's weather |
| 0xB9 | `WEATHER_TOMORROW` | `() -> Weather weather` | push tomorrow's weather |
| 0xBA | `WEATHER_YESTERDAY` | `() -> Weather weather` | push yesterday's weather |
| 0xBB | `DATE_GET_YEAR` | `() -> date-year year` | push the year (0: Year 1) |
| 0xBC | `DATE_GET_SEASON` | `() -> Season season` | push the season |
| 0xBD | `DATE_GET_DAY` | `() -> date-day day` | push the day (0..29) |
| 0xBE | `CLOCK_GET_HOUR` | `() -> hours hour` | push the hour |
| 0xBF | `CLOCK_GET_MINUTE` | `() -> minutes minute` | push the minute |
| 0xC0 | `DATE_GET_WEEKDAY` | `() -> Weekday weekday` | push the weekday |
| 0xC1 | `DATE_SET` | `(date-year year, Season season, date-day day, hours hour, minutes minute)` | set the date and the time (year, season, day, hour, minute; the weekday follows) |
| 0xC2 | `CLOCK_ADVANCE_TO` | `(hours hour, minutes minute)` | advance the clock to a time of day (through midnight) |
| 0xC3 | `CLOCK_ADVANCE_BY` | `(hours hours, minutes minutes)` | advance the clock by hours and minutes |
| 0xC4 | `CLOCK_PAUSE` | `(bool game_clock_paused)` | pause or resume the clock |
| 0xC5 | `FESTIVAL_GATHERING_ACTIVE` | `() -> bool active` | push festival_gathering_active: with STAT_FESTIVAL_ACTIVE set, whether today's festival is one other than the two Thanksgivings, the Pumpkin Festival and Starry Night |
| 0xC6 | `FESTIVAL_ANY_ACTIVE` | `() -> bool active` | push festival_any_active: with STAT_FESTIVAL_ACTIVE set, whether any festival is on today |
| 0xC7 | `IS_FESTIVAL_DATE` | `() -> bool is_festival_date` | push is_festival_date: whether today is one of the 22 festival days (STAT_FESTIVAL_ACTIVE not read) |
| 0xC8 | `WEATHER_EFFECT_START` | `()` | start the falling rain or snow outside; waits |

## You

Your farmer: where they stand, what they do and hold, stamina and fullness, the names. In the code:
`FieldScene::cmd_player_action`.

| # | Command | Arguments -> result | What it does |
|---|---|---|---|
| 0xC9 | `PLAYER_SPAWN` | `()` | create the player |
| 0xCA | `PLAYER_RELEASE` | `()` | release the player; waits |
| 0xCB | `PLAYER_GET_HANDLE` | `() -> handle player` | push the player's handle |
| 0xCC | `PLAYER_EXISTS` | `() -> bool exists` | push whether the player exists |
| 0xCD | `PLAYER_PLACE` | `(tenths x, tenths z)` | place the player at (x, z) in tenths |
| 0xCE | `PLAYER_GET_X` | `() -> tenths x` | push the player's x (tenths) |
| 0xCF | `PLAYER_GET_Z` | `() -> tenths z` | push the player's z (tenths) |
| 0xD0 | `PLAYER_SET_FACING` | `(Facing facing)` | turn the player to a script facing 0..7; waits |
| 0xD1 | `PLAYER_FACE_NPC` | `(NpcId npc)` | turn the player toward an inhabitant |
| 0xD2 | `PLAYER_ACTION` | `(PlayerAction action)` | queue a player action; waits |
| 0xD3 | `PLAYER_ACTION_RUNNING` | `() -> bool running` | push whether an action of the player's is still in progress; waits |
| 0xD4 | `STAMINA_GET` | `() -> points stamina` | push the stamina |
| 0xD5 | `STAMINA_ADD` | `(points amount)` | add an amount to the stamina, then set the stamina gauge again |
| 0xD6 | `FULLNESS_GET` | `() -> points fullness` | push the fullness |
| 0xD7 | `FULLNESS_ADD` | `(points amount)` | add an amount to the fullness, then set the fullness gauge again |
| 0xD8 | `PLAYER_INPUT_ENABLE` | `()` | let the player's input through; waits |
| 0xD9 | `PLAYER_INPUT_DISABLE` | `()` | stop the player's input; waits |
| 0xDA | `PLAYER_COLLAPSE_CLEAR` | `()` | clear the player's collapse |
| 0xDB | `PLAYER_SLEEP_CLEAR` | `()` | clear the player's sleep_started |
| 0xDC | `PLAYER_HOLDING` | `(unused unused) -> bool holding` | push whether the player holds an item (drops an operand); waits |
| 0xDD | `TOOL_GET_SELECTED` | `() -> ToolbarSlot slot` | push the selected toolbar slot (-1: none) |
| 0xDE | `TOOL_SET_SELECTED` | `(ToolbarSlot slot)` | select a toolbar slot (-1: none) |
| 0xDF | `HELD_GET_ITEM` | `(unused unused) -> ItemId item` | push the held item (drops an operand); waits |
| 0xE0 | `HELD_GET_QUALITY` | `(unused unused) -> points quality` | push the held item's quality (drops an operand); waits |
| 0xE1 | `HELD_GET_SIZE` | `(unused unused) -> points size` | push the held item's size (drops an operand); waits |
| 0xE2 | `HELD_GET_FRESHNESS` | `(unused unused) -> points freshness` | push the held item's freshness (drops an operand); waits |
| 0xE3 | `HELD_GET_COUNT` | `(unused unused) -> count count` | push the held stack's count (drops an operand); waits |
| 0xE4 | `HELD_PUT_AWAY` | `()` | put away what the player holds and deselect the tool; waits |
| 0xE6 | `PLAYER_ON_HORSEBACK` | `() -> bool on_horseback` | push whether the player rides the horse; waits |
| 0xE7 | `PLAYER_GET_GENDER` | `() -> NpcId gender` | push the player's gender (1 a boy, 2 a girl) |
| 0xE8 | `PLAYER_SET_NAME` | `(string name)` | set the player's name |
| 0xE9 | `PLAYER_GET_NAME` | `() -> string name` | push the player's name |
| 0xEA | `PLAYER_SET_NICKNAME` | `(string name)` | set the player's nickname |
| 0xEB | `RANCH_SET_NAME` | `(string name)` | set the ranch's name |
| 0xEC | `ISLAND_SET_NAME` | `(string name)` | set the island's name |
| 0xED | `CHILD_GET_MODEL` | `() -> NpcId model` | push the child's model (0xD a boy, 0xE a girl) |
| 0xEE | `CHILD_SET_NAME` | `(string name)` | set the child's name |
| 0xEF | `MODEL_NAME` | `(NpcId npc) -> string name` | push a model's name (npc_name_format) |
| 0xF0 | `TOOLBAR_HIDE` | `()` | hide the toolbar and stop the player's input |
| 0xF1 | `TOOLBAR_SHOW` | `()` | show the toolbar and let the player's input through |
| 0xF2 | `HELD_SHOW_ITEM` | `(ItemId item)` | the player holds up an item (what it held is stashed) |
| 0xF3 | `HELD_RESTORE` | `()` | give back the stashed held item |
| 0xF4 | `PLAYER_MOTION_LOADING` | `() -> bool loading` | push whether the player's motion is still loading (its cells not built); waits |
| 0xF5 | `TOOL_USE_UP` | `(count count)` | take a number from the selected tool's stack (empty: put it away) |
| 0xF6 | `TOOLBAR_REFRESH` | `()` | rebuild the toolbar's slots and reapply the accessories' effects; waits |
| 0xF7 | `PLAYER_EFFECT_SPAWN` | `(EffectId effect, units height, bool endless) -> handle effect` | spawn an effect at the player at a height in whole units, not tenths; push its handle |
| 0xF8 | `PLAYER_EFFECT_RELEASE` | `(handle effect)` | release an effect; waits |
| 0xF9 | `PLAYER_EFFECT_ALIVE` | `(handle effect) -> bool is_alive` | push whether an effect is alive |
| 0xFA | `HELD_SET` | `(ItemId item, points quality, points size, points freshness, count count)` | put a stack in the player's hand (item, quality, size, freshness, count) |
| 0xFB | `HELD_EFFECT_SET_STACK` | `(ItemId item, points quality, points size, points freshness, count count)` | set the held item effect's stack (item, quality, size, freshness, count) |
| 0xFC | `PLAYER_THROW_TO` | `(tenths x, tenths z) -> ToolbarSlot slot` | throw the held item toward (x, z) in tenths; push the selected toolbar slot; waits |
| 0xFD | `TOOLBAR_STORE_HELD` | `(ToolbarSlot slot)` | put the held item in a toolbar slot (ACTION_TAKE_OUT); waits |
| 0xFE | `TOOLBAR_STORE_HELD_RAISE` | `(ToolbarSlot slot)` | raise the held item and put it in a toolbar slot, equipped; waits |
| 0xFF | `PLAYER_ANIMAL_SERIAL` | `() -> animal animal` | push the serial of the player's animal |
| 0x100 | `PLAYER_HORSE_DISMOUNT_NOW` | `()` | take the player off the horse at once |
| 0x101 | `HELD_DOG_CLEAR` | `()` | let go of the held dog; waits |

## Fishing

Most of these are for `EVENT_FISHING` alone ([fishing](fishing.md)). In the code: `FieldScene::cmd_fishing`.

| # | Command | Arguments -> result | What it does |
|---|---|---|---|
| 0x102 | `FISH_ARM_BITE` | `()` | arm the bite timer: the bite delay, then a give-up time 120..600 / (12 * time_scale) polls later |
| 0x103 | `FISH_SET_MOTION` | `()` | set the player's motion for the current action |
| 0x104 | `FISH_WATER_AHEAD` | `() -> bool is_water` | push whether there is water to fish in where the float lands (0: no map) |
| 0x105 | `FISH_FLOAT_X` | `() -> tenths x` | push the x of the point where the float lands (tenths) |
| 0x106 | `FISH_FLOAT_Z` | `() -> tenths z` | push the z of the point where the float lands (tenths) |
| 0x107 | `FISH_ROD_BUTTON` | `() -> bool pressed` | push whether a toolbar button holding the fishing rod was pressed or touched |
| 0x108 | `FISH_ROLL_CATCH` | `(frames waited) -> bool hooked` | roll for the catch after so many frames since the bite (weather bias + 60 %): the fish on the line; waits |
| 0x109 | `FISH_BITE_DUE` | `() -> bool bites` | push whether a fish bites: 30 % once the bite delay is due, else the timer is re-armed with a new delay; waits |
| 0x10A | `FISH_GIVE_UP_DUE` | `() -> bool give_up` | push whether the give-up time is reached; waits |
| 0x10B | `PLAYER_UP_ALL_NIGHT` | `() -> bool is_up_all_night` | push whether the player has been up all night |
| 0x10C | `FISH_IS_KING` | `() -> bool is_king` | push whether the catch is a King fish |
| 0x10D | `FISH_IS_FISH` | `() -> bool is_fish` | push whether the catch is a fish (not a King, not junk) |
| 0x10E | `FISH_NEVER_CAUGHT` | `(FishSpeciesId fish) -> bool never_caught` | push whether a fish was never caught |
| 0x10F | `FISH_IS_NEW_RECORD` | `(FishSpeciesId fish, points size) -> bool is_record` | push whether a size beats a fish's best size |
| 0x110 | `FISH_SET_BEST_SIZE` | `(FishSpeciesId fish, points size)` | set a fish's best size |
| 0x111 | `RUCKSACK_HAS_FREE_SLOT` | `() -> bool has_free_slot` | push whether the rucksack has a free slot |
| 0x112 | `FISH_CATCH_TO_RUCKSACK` | `() -> bool stored` | with room in the rucksack, put the catch in the player's hand; push whether there is |
| 0x113 | `FISH_CATCH_TO_TOOLBAR` | `() -> bool stored` | put the catch in the toolbar; push the result |
| 0x114 | `FISH_GET_INDEX` | `() -> FishSpeciesId fish` | push the fish on the line |
| 0x115 | `FISH_GET_LENGTH` | `() -> cm length` | push its length |
| 0x116 | `FISH_BOOK_ADD` | `()` | count the catch in the fish book |
| 0x117 | `FISH_STAMINA_COST` | `()` | the stamina cost of the reel-in (ACTION_FISHING_REEL_IN_CATCH, a light action) |
| 0x118 | `PLAYER_NIGHT_STAMINA_DRAIN` | `()` | update the player's stamina drain checkpoint |
| 0x119 | `PLAYER_FULLNESS_DRAIN` | `()` | update the player's fullness drain (the clock caught up) |
| 0x11A | `PLAYER_TOSS_IN_FRONT` | `()` | the next toss drops in front of the player |

## The camera

[Cameras](cameras.md) tells how each of them moves the picture. In the code: `FieldScene::cmd_camera`.

| # | Command | Arguments -> result | What it does |
|---|---|---|---|
| 0x11B | `CAMERA_CREATE` | `()` | a new SceneCamera in its pool slot becomes the view |
| 0x11C | `CAMERA_SET_TARGET` | `(handle object)` | make the camera follow an actor (its handle) |
| 0x11D | `CAMERA_CLEAR_TARGET` | `()` | stop following |
| 0x11E | `CAMERA_PLACE` | `(tenths x, tenths z)` | place the camera at (x, z) in tenths |
| 0x11F | `CAMERA_MOVE_TO` | `(tenths x, tenths z, percent speed)` | move the camera to (x, z) in tenths, speed / 100 units a frame |
| 0x120 | `CAMERA_MOVING` | `() -> bool moving` | push whether the camera is moving; waits |
| 0x121 | `CAMERA_SHAKE` | `(tenths amplitude, percent speed, frames count)` | shake the camera so far (tenths), so fast, for so many frames |
| 0x122 | `CAMERA_SHAKING` | `() -> bool shaking` | push whether the camera shakes; waits |
| 0x123 | `CAMERA_STOP_SHAKE` | `()` | end the shake and any move, looking at the shake's center |

## The night

What the two steps of the night do is on [scripts and events](script-vm.md#the-night). In the code:
`FieldScene::cmd_night`.

| # | Command | Arguments -> result | What it does |
|---|---|---|---|
| 0x124 | `NIGHT_GROUND_WEATHER` | `()` | the night's first step: the forage tables age a day, Ground is made where the map has none (else its tables are released), the day's watering pass, and Player::night_sleep_apply (it advances the date only when it is still the day of the last sleep: the collapse, script 886, runs this and SCRIPT_CMD_NIGHT_NEW_DAY after the game's own day change, so after a collapse past midnight the day that has begun is slept through) |
| 0x125 | `NIGHT_NEW_DAY` | `()` | the night's second step: the season ledgers (on a season's first day), the daily stats, relationships, forage, the ground's growth pass; Ground's pool released, the shop unlocks from the building schedule |
| 0x126 | `NPC_RELOAD_ALL` | `()` | reload every inhabitant's schedule |
| 0x127 | `NPC_RELOAD` | `(NpcId npc)` | reload one inhabitant's schedule |

## What the game knows about people

Friendship, talks, gifts, marriage ([inhabitants](npcs.md)). In the code: `FieldScene::cmd_inhabitant_record`.

| # | Command | Arguments -> result | What it does |
|---|---|---|---|
| 0x128 | `INHABITANT_GET_FRIENDSHIP` | `(NpcId npc) -> points friendship` | push an inhabitant's friendship points |
| 0x129 | `INHABITANT_ADD_FRIENDSHIP` | `(NpcId id, points amount)` | add to an inhabitant's friendship points (an inhabitant not present only with force_record_write) |
| 0x12A | `INHABITANT_SET_FRIENDSHIP` | `(NpcId id, points friendship)` | set an inhabitant's friendship points |
| 0x12B | `INHABITANT_COUNT_ARRIVED` | `() -> count count` | push how many inhabitants in use have come to the island |
| 0x12C | `RESIDENTS_AND_FAMILY_COME` | `() -> bool all_come` | push whether every resident, the other main character and the child have come |
| 0x12D | `RESIDENTS_ALL_COME` | `() -> bool all_come` | push whether every resident has come |
| 0x12E | `VISITORS_ALL_COME` | `() -> bool all_come` | push whether every visitor has come |
| 0x12F | `INHABITANT_GET_NEGLECT` | `(NpcId npc) -> days days` | push an inhabitant's neglect count |
| 0x130 | `INHABITANT_GET_DAYS_SINCE_CONTACT` | `(NpcId npc) -> days days` | push the days since the player last talked to an inhabitant |
| 0x131 | `INHABITANT_MET` | `(NpcId npc) -> bool met` | push whether the player has met an inhabitant |
| 0x132 | `INHABITANT_SET_MET` | `(NpcId id)` | mark an inhabitant met |
| 0x133 | `INHABITANT_GET_DAYS_ON_ISLAND` | `(NpcId npc) -> days days` | push an inhabitant's days on the island |
| 0x134 | `INHABITANT_SET_TALKED` | `(NpcId id)` | mark an inhabitant talked to today and here, met, contact today |
| 0x135 | `INHABITANT_TALKED_TODAY` | `(NpcId npc) -> bool talked` | push whether the player talked to an inhabitant today |
| 0x136 | `INHABITANT_TALKED_HERE` | `(NpcId npc) -> bool talked` | push whether the player talked to an inhabitant here |
| 0x137 | `INHABITANT_GIFT_TODAY` | `(NpcId npc) -> bool given` | push whether an inhabitant got a gift today |
| 0x138 | `INHABITANT_SET_GIFT_TODAY` | `(NpcId id)` | mark an inhabitant's gift today |
| 0x139 | `INHABITANT_CLEAR_GIFT_TODAY` | `(NpcId id)` | clear an inhabitant's gift today |
| 0x13A | `INHABITANT_GET_STATE` | `(NpcId npc) -> InhabitantState state` | push an inhabitant's presence state (InhabitantState) |
| 0x13B | `INHABITANT_SET_STATE` | `(NpcId npc, InhabitantState state)` | set an inhabitant's presence state |
| 0x13C | `INHABITANT_ENGAGEMENT_STATE` | `(NpcId inhabitant) -> CoupleState state` | push an inhabitant's engagement state |
| 0x13D | `INHABITANT_MARRIAGE_STATE` | `(NpcId inhabitant) -> CoupleState state` | push an inhabitant's marriage state |
| 0x13E | `NPC_IS_LIVE` | `(NpcId npc) -> bool is_here` | push whether an inhabitant is in the scene |
| 0x13F | `NPC_SCHEDULED_MAP` | `(NpcId npc) -> MapId map` | push the map an inhabitant's schedule puts it on now |
| 0x140 | `NPC_BEGIN_TALKING` | `(NpcId npc)` | a live inhabitant starts talking |
| 0x141 | `NPC_RECORD_TALK` | `(NpcId npc)` | count a talk with a live inhabitant |
| 0x142 | `NPC_BEGIN_GIFT_TALK` | `(NpcId npc)` | a live inhabitant starts a gift talk (ended by NPC_MARK_GIFT) |
| 0x143 | `NPC_MARK_GIFT` | `(NpcId npc, bool gift)` | mark a live inhabitant's gift (given or not) |
| 0x144 | `PREGNANCY_DAYS` | `() -> days days` | push the days the wife has been expecting (STAT_DAYS_EXPECTING) |
| 0x145 | `CHILD_GROWTH_DAYS` | `() -> days days` | push the child's growth days |
| 0x146 | `INHABITANT_BIRTHDAY_TODAY` | `(NpcId id) -> bool is_birthday` | push whether today is an inhabitant's birthday (NPC_PLAYER: the player's; NPC_NONE: no) |
| 0x147 | `PLAYER_HOLDS_BLUE_FEATHER` | `(NpcId npc) -> bool holds_it` | push whether the player holds the Blue Feather (drops an operand) |
| 0x148 | `NPC_MESSAGE_BANK` | `(NpcId npc) -> MessageBank bank` | push the message bank of a person's lines (-1: none) |

## Animals

The `ACTOR_` commands move animals that only the script sees. The `ANIMAL_` commands change your own
([animals](animals.md)). In the code: `FieldScene::cmd_animals`.

| # | Command | Arguments -> result | What it does |
|---|---|---|---|
| 0x149 | `ACTOR_CREATE` | `(AnimalType type, tenths x, tenths z, Facing facing) -> actor-slot slot` | place an animal (AnimalType, x, z in tenths, facing) among the script's animal actors; once released it idles by itself; push its slot |
| 0x14A | `ACTOR_RELEASE` | `(actor-slot slot)` | release an actor slot |
| 0x14B | `ACTOR_CREATE_STILL` | `(AnimalType type, tenths x, tenths z, Facing facing) -> actor-slot slot` | place an animal (AnimalType, x, z in tenths, facing) that only does what the script says; push its slot |
| 0x14C | `ACTOR_GET_X` | `(actor-slot slot) -> tenths x` | push an actor's x (tenths) |
| 0x14D | `ACTOR_GET_Z` | `(actor-slot slot) -> tenths z` | push an actor's z (tenths) |
| 0x14E | `ACTOR_SET_FACING` | `(actor-slot slot, Facing facing)` | set an actor's facing |
| 0x14F | `ACTOR_FACE` | `(NpcId npc, actor-slot slot)` | turn an actor to the player (NPC_PLAYER) or to an inhabitant |
| 0x150 | `ACTOR_SET_TYPE` | `(actor-slot slot, AnimalType type)` | set an actor's AnimalType |
| 0x151 | `ACTOR_SET_POSITION` | `(actor-slot slot, tenths x, tenths z)` | move an actor to (x, z) in tenths |
| 0x152 | `ACTOR_NOP_PUSH_0` | `(unused unused) -> unused zero` | drop an operand and push 0; the game's scripts don't use it |
| 0x153 | `ACTOR_SET_POSE` | `(actor-slot slot, AnimalPoseId pose)` | set an actor's pose 0..8 |
| 0x154 | `ACTOR_WALK_X` | `(actor-slot slot, tenths x, ScriptActorSpeed speed)` | walk an actor to an x in tenths at a speed (0: 0.15, 1: 0.5, else 0.1); waits |
| 0x155 | `ACTOR_WALK_Z` | `(actor-slot slot, tenths z, ScriptActorSpeed speed)` | walk an actor to a z in tenths at a speed; waits |
| 0x156 | `ACTOR_STEP_PENDING` | `(actor-slot slot) -> bool step_pending` | push whether an actor's step is pending; waits |
| 0x157 | `ACTOR_DESPAWN` | `(actor-slot slot)` | despawn an actor (its slot) |
| 0x158 | `ACTOR_ICON_SHOW` | `(actor-slot slot, EffectId icon, bool endless)` | show an icon over an actor (slot, icon, endless) |
| 0x159 | `ACTOR_ICON_CLEAR` | `(actor-slot slot)` | take away the icon over an actor |
| 0x15A | `ACTOR_ICON_SHOWING` | `(actor-slot slot) -> bool showing` | push whether an actor's icon still shows; waits |
| 0x15B | `ACTOR_PUSH_0` | `() -> unused zero` | push 0; the game's scripts don't use it |
| 0x15C | `ACTOR_GET_SERIAL` | `(actor-slot slot) -> animal animal` | push the index of an actor's animal record |
| 0x15D | `NPC_ANIMAL_GIFT_REACTION` | `(NpcId inhabitant, ItemId item) -> GiftReaction reaction` | push an inhabitant's gift reaction to an animal (ITEM_DOG, ITEM_CHICK, ITEM_CHICKEN) |
| 0x15E | `ANIMAL_SEND_TO_FESTIVAL` | `(animal animal)` | mark an animal at a festival and move it to the festival's map |
| 0x15F | `ANIMAL_FIND_AT_FESTIVAL` | `() -> animal animal` | push the first animal at a festival (-1: none) |
| 0x160 | `ANIMAL_CLEAR_FESTIVAL` | `()` | clear the festival mark on every animal |
| 0x161 | `ANIMAL_ADD` | `(string name, AnimalType type, points friendship) -> animal animal` | add an animal (name, type, friendship points); push its index |
| 0x162 | `ANIMAL_FREE` | `(animal animal)` | free an animal record |
| 0x163 | `ANIMAL_GET_NAME` | `(animal animal) -> string name` | push an animal's name |
| 0x164 | `ANIMAL_RAISE_AWARD` | `(animal animal)` | raise an animal's award level |
| 0x165 | `ANIMAL_AWARDS_RECORD` | `()` | count an animal award in the records |
| 0x166 | `ANIMAL_GET_AWARD` | `(animal animal) -> level award` | push an animal's award level |
| 0x167 | `ANIMAL_GET_CLASS_TITLE` | `(animal animal) -> line title` | push an animal's class title (-1 without an award) |
| 0x168 | `ANIMAL_GET_TYPE` | `(animal animal) -> AnimalType type` | push an animal's type |
| 0x169 | `ANIMAL_FIND_DOG` | `() -> animal animal` | push the dog's record (-1: none) |
| 0x16A | `ANIMAL_FIND_HORSE` | `() -> animal animal` | push the horse's record (-1: none) |
| 0x16B | `ANIMAL_PRODUCT_QUALITY` | `(animal animal) -> points quality` | push an animal's product quality |
| 0x16C | `ANIMAL_PRODUCT_SIZE` | `(animal animal) -> points size` | push an animal's product size |
| 0x16D | `ANIMAL_PRODUCT_FRESHNESS` | `(animal animal) -> points freshness` | push an animal's product freshness |
| 0x16E | `ANIMAL_ADD_FRIENDSHIP` | `(animal animal, points amount)` | add friendship points to an animal (a gain of 1..9 counts a petting in the records) |
| 0x16F | `ANIMAL_GET_FRIENDSHIP` | `(animal animal) -> points friendship` | push an animal's friendship points |
| 0x170 | `ANIMAL_ADD_STRESS` | `(animal animal, points amount)` | add stress to an animal (its record, the amount) |
| 0x171 | `ANIMAL_GET_STRESS` | `(animal animal) -> points stress` | push an animal's stress (0 for the dog) |
| 0x172 | `ANIMAL_SET_CONDITION` | `(animal animal, AnimalCondition condition)` | set an animal's condition |
| 0x173 | `ANIMAL_RESET_STATUS` | `(animal animal)` | reset an animal's status |
| 0x174 | `ANIMAL_GET_CONDITION` | `(animal animal) -> AnimalCondition condition` | push an animal's condition |
| 0x175 | `ANIMAL_IS_SICK` | `(animal animal) -> bool is_sick` | push whether an animal is sick |
| 0x176 | `ANIMAL_SET_MARK` | `(animal animal, AnimalMark mark)` | set an AnimalMark on an animal (setting ANIMAL_MARK_BRUSHED counts in the records) |
| 0x177 | `ANIMAL_CLEAR_MARK` | `(animal animal, AnimalMark mark)` | clear an AnimalMark (clearing ANIMAL_MARK_PRODUCT_READY counts in the records) |
| 0x178 | `ANIMAL_GET_MARK` | `(animal animal, AnimalMark mark) -> bool marked` | push an AnimalMark |
| 0x179 | `ANIMAL_COUNTER_INCREMENT` | `(animal animal, AnimalCounter counter)` | increment one of an animal's counters |
| 0x17A | `ANIMAL_GET_COUNTER` | `(animal animal, AnimalCounter counter) -> count count` | push one of an animal's counters |
| 0x17B | `ANIMAL_SET_COUNTER` | `(animal animal, AnimalCounter counter, count value)` | set one of an animal's counters |
| 0x17C | `ANIMAL_SET_MAP` | `(animal animal, MapId map)` | move an animal to a map (no longer held) |
| 0x17D | `ANIMAL_GET_MAP` | `(animal animal) -> MapId map` | push an animal's map (0 for record -1) |
| 0x17E | `ANIMAL_SET_POSITION` | `(animal animal, tenths x, tenths z)` | set an animal's position (x, z in tenths) |
| 0x17F | `ANIMAL_TYPE_PRESENT` | `(AnimalType type) -> bool present` | push whether an animal of a type is kept |
| 0x180 | `ANIMAL_COUNT_TYPE` | `(AnimalType type) -> count count` | push how many animals of a type are kept |
| 0x181 | `ANIMAL_COUNT_PREGNANT` | `() -> count count` | push how many animals are pregnant |
| 0x182 | `IS_BIRTHING_PEN_TAKEN` | `(GameStatId stat) -> bool is_taken` | push whether the birthing pen of a game stat is used |
| 0x183 | `ANIMAL_RESPAWN_MAP` | `(GameStatId building_stat, MapId map)` | mark every animal on a map to be placed again, then do what ANIMAL_LEAVE_BUILDING_SITE does with the stat of a building. The game's one script that calls it gives no stat, and nothing moves |
| 0x184 | `ANIMAL_LEAVE_BUILDING_SITE` | `(GameStatId building_stat)` | move the Ranch's animals standing on the site of the building the game stat names (the building work just done) to the site's bottom edge |
| 0x185 | `ACTOR_COUNT` | `() -> count count` | push how many actor slots hold an actor |
| 0x186 | `ANIMAL_DAY_CHANGE` | `()` | the animals' day change: the world tick, the wild dog disarmed, the incubators' nights; the pose flags clear |
| 0x187 | `ANIMAL_GROUP_ANY` | `(ScriptAnimalGroup group) -> bool any` | push whether a morning group (0 the illness deaths, 1 old age, 2 the births) holds any record |
| 0x188 | `ANIMAL_GROUP_SLOT_USED` | `(ScriptAnimalGroup group, group-slot slot) -> bool used` | push whether a group's slot holds a record |
| 0x189 | `ANIMAL_GROUP_SET_TYPE` | `(ScriptAnimalGroup group, group-slot slot, AnimalType type)` | set the type of a group slot's record |
| 0x18A | `ANIMAL_GROUP_GET_TYPE` | `(ScriptAnimalGroup group, group-slot slot) -> AnimalType type` | push the type of a group slot's record |
| 0x18B | `ANIMAL_GROUP_GET_NAME` | `(ScriptAnimalGroup group, group-slot slot) -> string name` | push the name of a group slot's record |
| 0x18C | `ANIMAL_GROUP_GET_FRIENDSHIP` | `(ScriptAnimalGroup group, group-slot slot) -> points friendship` | push the friendship points of a group slot's animal |
| 0x18D | `ANIMAL_GROUP_FREE` | `(ScriptAnimalGroup group)` | free a group's records |
| 0x18E | `ANIMAL_BIRTHS_DONE` | `()` | the births (group 2): clear the mothers' ANIMAL_MARK_PREGNANT and counter 3; a pregnant cow becomes a large cow, any other a large sheep |
| 0x18F | `INCUBATOR_EGG_DUE` | `() -> bool ready` | push whether an incubator's egg is due (3 nights or more) |
| 0x190 | `ANIMAL_GROUPS_CLEAR` | `()` | clear the three morning groups |
| 0x191 | `MINIGAME_EXIT_PROGRESS` | `() -> points score` | push the minigame's progress at its end |
| 0x192 | `ANIMAL_TOOL_SWEEP` | `() -> bool charged` | push whether the last Milker or Clipper was charged and reached every animal before the player |
| 0x193 | `ANIMAL_MINIGAME_CLEAR` | `()` | no minigame is active any more |

## Stats, waiting events and the family

In the code: `FieldScene::cmd_game_stat`.

| # | Command | Arguments -> result | What it does |
|---|---|---|---|
| 0x194 | `STAT_SET` | `(GameStatId id, by-id value)` | set a game stat |
| 0x195 | `STAT_GET` | `(GameStatId id) -> by-id value` | push a game stat |
| 0x196 | `STAT_ADD` | `(GameStatId id, by-id amount)` | add to a game stat (a negative amount subtracts, floored at 0) |
| 0x197 | `MORNING_EVENT_ADD` | `(EventId id)` | add an event to the morning events, which the sleep event's script takes one by one (no duplicates) |
| 0x198 | `MORNING_EVENT_POP` | `() -> EventId event` | push and remove the first morning event |
| 0x199 | `MORNING_EVENT_PEEK` | `() -> EventId event` | push the first morning event |
| 0x19A | `MORNING_EVENTS_EMPTY` | `() -> bool empty` | push whether no morning event is left |
| 0x19B | `PENDING_EVENT_ADD` | `(EventId id, by-id event_arg_1, by-id event_arg_2)` | add a pending event with two arguments, which the field starts once no script runs (no duplicates) |
| 0x19C | `WEDDING` | `(NpcId partner)` | the wedding: married, the spouse and their HEART_MARRIED flag, the wedding date, STAT_FIANCE cleared, STAT_CHILD_IS_GIRL drawn, STAT_RANCHER_POINTS + 500 |
| 0x19D | `PREGNANCY` | `(NpcId npc)` | the pregnancy: expecting, its days from 0, STAT_RANCHER_POINTS + 100 |
| 0x19E | `CHILD_BIRTH` | `(NpcId npc)` | the child's birth: its birthday and record, STAT_RANCHER_POINTS + 1000 |
| 0x19F | `ANNIVERSARY_SEEN` | `(NpcId npc)` | the anniversary event seen, STAT_RANCHER_POINTS + 100 |
| 0x1A0 | `PLAYER_BIRTHDAY_SEEN` | `()` | the player's birthday event seen (and the spouse's on a shared birthday), + 100 |
| 0x1A1 | `SPOUSE_BIRTHDAY_SEEN` | `()` | the spouse's birthday event seen, + 100 |
| 0x1A2 | `CHILD_BIRTHDAY_SEEN` | `()` | the child's birthday event seen, + 100 |
| 0x1A3 | `CHILD_CRAWLING_SEEN` | `()` | the child's crawling event seen, + 100 |
| 0x1A4 | `CHILD_WALK_SEEN` | `()` | the child's walking event seen, + 100 |
| 0x1A5 | `INHABITANT_ARRIVE` | `(NpcId id)` | an inhabitant comes to the island: present, days without contact and neglect 0, days on the island 1 |
| 0x1A6 | `INHABITANT_LEAVE` | `(NpcId id)` | an inhabitant leaves the island for 30 nights |
| 0x1A7 | `INHABITANT_RETURN` | `(NpcId id)` | an inhabitant comes back: present again, its contact and neglect reset |
| 0x1A8 | `ENGAGEMENT_DUE` | `() -> bool due` | push whether the engagement's days reached their maximum; the game's scripts don't use it |
| 0x1A9 | `ANNIVERSARY_TODAY` | `() -> bool is_anniversary` | push whether today is the wedding anniversary |
| 0x1AA | `INHABITANT_PRESENCE_UPDATE` | `()` | refresh every inhabitant's presence |
| 0x1AB | `INHABITANT_RELOAD_ALL` | `()` | reload every inhabitant and the buildings' shop stats |
| 0x1AC | `SHIPPING_MILESTONE` | `(ItemId item)` | check the shipping milestones (a rank starts its event at once); waits |
| 0x1AD | `THROWN_ITEM_MILESTONE` | `()` | check the thrown-item milestone; waits; the game's scripts don't use it |
| 0x1AE | `FESTIVAL_POINTS_ADD` | `(points points)` | add to the records' festival points |

## Opening a screen

In the code: `FieldScene::cmd_scene_request`.

| # | Command | Arguments -> result | What it does |
|---|---|---|---|
| 0x1AF | `SCENE_REQUEST_BEGIN` | `(SceneId scene)` | begin a scene request (a screen over the field); waits |
| 0x1B0 | `SCENE_REQUEST_SUBMIT` | `(SubEventPage page, EventId title)` | submit a sub-event scene request (screen, argument); waits |
| 0x1B1 | `SCENE_REQUEST_PENDING` | `() -> bool pending` | push whether the requested screen is not ready yet; waits |
| 0x1B2 | `SCENE_REQUEST_COMMIT` | `()` | keep the SubEvent card's page and title as the committed ones |

## Inside a screen

What a script asks the assets book, the name entry, the [shops](shops.md) and the credits. In the code:
`FieldScene::cmd_screens`.

| # | Command | Arguments -> result | What it does |
|---|---|---|---|
| 0x1B3 | `ASSETS_BOOK_ROW` | `() -> row row` | the assets book (ShisanMain): push the row index |
| 0x1B4 | `ASSETS_BOOK_REQUEST` | `() -> ShisanRequest request` | push the assets book's request; waits |
| 0x1B5 | `ASSETS_BOOK_RELEASE_PAGE` | `()` | release the assets book's page; waits |
| 0x1B6 | `NAME_ENTRY_DONE` | `() -> bool is_done` | the name input (InputScreen): push whether it is done; waits |
| 0x1B7 | `NAME_ENTRY_TEXT` | `() -> string name` | push the text typed |
| 0x1B8 | `NAME_ENTRY_RESTART` | `()` | restart the name input: free the text, back to entry |
| 0x1B9 | `BIRTHDAY_ENTRY_DONE` | `() -> bool is_done` | the birthday input (InputBirthday): push whether it is done; waits |
| 0x1BA | `BIRTHDAY_ENTRY_SEASON` | `() -> Season season` | push the season chosen |
| 0x1BB | `BIRTHDAY_ENTRY_DAY` | `() -> date-day day` | push the day chosen |
| 0x1BC | `BIRTHDAY_ENTRY_RESTART` | `()` | take the date again: clear done, enable the input |
| 0x1BD | `SUTEKI_BOX_STATE` | `() -> BoxSutekiState state` | push the state of the screen for accessories and Wonderfuls at Charlie's (BoxSuteki); waits |
| 0x1BE | `HAMMER_HAS_YELLOW` | `() -> bool found` | push whether a Hammer in the toolbar or the rucksack has a Yellow Wonderful counted |
| 0x1BF | `STAFFROLL_DONE` | `() -> bool is_done` | the staff roll: push whether it is done; waits |
| 0x1C1 | `SHOP_SET_QUANTITY_VISIBLE` | `(bool visible)` | the shop (ShopMain): show or hide the quantity window's texts |
| 0x1C2 | `SHOP_SET_ENLARGE_VISIBLE` | `(bool visible)` | show or hide the enlargement rows |
| 0x1C3 | `SHOP_SET_BACKGROUND_DIM` | `(bool dim)` | dim the screen behind the enlargement rows, or stop |
| 0x1C4 | `SHOP_SET_FIRST_ROW` | `(row row)` | scroll the list to a first row |
| 0x1C5 | `SHOP_SET_ROWS_VISIBLE` | `(bool visible)` | show or hide the list's rows |
| 0x1C6 | `SHOP_GET_FIRST_ROW` | `() -> row row` | push the first row shown |
| 0x1C7 | `SHOP_READY` | `() -> bool is_ready` | push whether the shop is ready; waits |
| 0x1C8 | `SHOP_QUANTITY_DIALOG` | `(ShopStockIndex stock_index, ItemId item, count limit)` | open the quantity dialog (stock line, item, limit) |
| 0x1C9 | `SHOP_MONEY_DISPLAY` | `()` | redraw the shop's money display |
| 0x1CB | `SHOP_SELECTION_CANCEL` | `()` | drop the selected row, empty the upper screen's panel, go to the panel mode |
| 0x1CC | `SHOP_QUANTITY_BUTTONS_RELEASE` | `()` | show the quantity dialog's Buy, Cancel and arrow buttons unpressed |
| 0x1CD | `SHOP_ENLARGE_SELECTION_CANCEL` | `()` | drop the selected enlargement row |
| 0x1CE | `SHOP_SET_MODE` | `(ShopMainMode mode)` | set the shop's mode |
| 0x1CF | `SHOP_SET_LIST_RESULT` | `(ShopMainResult result)` | set the list's button result |
| 0x1D0 | `SHOP_SET_QUANTITY_RESULT` | `(ShopMainResult result)` | set the quantity dialog's result |
| 0x1D1 | `SHOP_SET_ENLARGE_RESULT` | `(ShopMainResult result)` | set the enlargement rows' result |
| 0x1D2 | `SHOP_GET_LIST_RESULT` | `() -> ShopMainResult result` | push the list's button result; waits |
| 0x1D3 | `SHOP_GET_QUANTITY_RESULT` | `() -> ShopMainResult result` | push the quantity dialog's result; waits |
| 0x1D4 | `SHOP_GET_ENLARGE_RESULT` | `() -> ShopMainResult result` | push the enlargement rows' result; waits |
| 0x1D5 | `SHOP_BUILD_ROWS` | `()` | build the list's rows |
| 0x1D6 | `SHOP_BUILD_ENLARGE_PAGE` | `(ShopStockIndex stock_index)` | build the page of enlargement rows for a stock line |
| 0x1D7 | `SHOP_SELECTED_STOCK_INDEX` | `() -> ShopStockIndex stock_index` | push the selected row's stock line |
| 0x1D8 | `SHOP_SELECTED_NAME` | `() -> string name` | push the selected row's name |
| 0x1D9 | `SHOP_ENLARGE_INDEX` | `() -> ShopEnlargeEntry entry` | push the enlargement row's index |
| 0x1DA | `SHOP_SELECTED_ITEM` | `() -> ItemId item` | push the selected row's item |
| 0x1DB | `SHOP_SELECTED_QUALITY` | `() -> points quality` | push the selected row's quality |
| 0x1DC | `SHOP_SELECTED_SIZE` | `() -> points size` | push the selected row's size |
| 0x1DD | `SHOP_SELECTED_FRESHNESS` | `() -> points freshness` | push the selected row's freshness |
| 0x1DE | `SHOP_SELECTED_WONDERFUL` | `() -> count slots` | push the selected row's Wonderful slots |
| 0x1DF | `SHOP_SELECTED_VALUE` | `(ShopRowColumn column) -> cost value` | push one of the selected row's values (column 0..2) |
| 0x1E0 | `SHOP_STOCK_PRICE` | `(ShopStockIndex stock_index) -> G price` | push a stock row's price |
| 0x1E1 | `SHOP_STOCK_CATEGORY` | `(ShopStockIndex stock_index) -> ShopStockCategory category` | push a stock row's category |
| 0x1E2 | `SHOP_GET_QUANTITY` | `() -> count count` | push the quantity |
| 0x1E3 | `SHOP_GET_TOTAL` | `() -> G price` | push the total price |
| 0x1E4 | `SHOP_ENLARGE_MATERIAL_COUNT` | `() -> count count` | push how much material the enlargement row takes |
| 0x1E5 | `SHOP_ENLARGE_VALUE` | `(ShopEnlargeColumn column) -> cost value` | push one of the enlargement row's values (column 0..4) |
| 0x1E6 | `SHOP_SHOW_MATERIAL_ORDER` | `(StorageMaterial material, StorageUpgrade level)` | show a storage piece's Change Material line in the upper screen's panel (material, level) |
| 0x1E7 | `SHOP_GET_MODE` | `() -> ShopMainMode mode` | push the shop's mode; waits |

## Props

A big rock, a shrine's sacred object, a fishing rod: at most four at a time. In the code: `FieldScene::cmd_properties`.

| # | Command | Arguments -> result | What it does |
|---|---|---|---|
| 0x1E8 | `PROP_ADD` | `(PropertyKind kind, tenths x, tenths y, tenths z) -> prop prop` | add a prop (kind, x, y, z in tenths); push its index |
| 0x1E9 | `PROP_REMOVE` | `(prop prop)` | remove a prop (the index PROP_ADD pushed) |
| 0x1EA | `PROP_SET_POSITION` | `(prop prop, tenths x, tenths y, tenths z)` | move a prop to (x, y, z) in tenths |
| 0x1EB | `PROP_SET_VISIBLE` | `(prop prop, bool visible)` | show or hide a prop |
| 0x1EC | `PROP_MOVE_X` | `(prop prop, tenths x, PropertySpeed speed)` | send a prop toward an x in tenths, its z kept (speed mode) |
| 0x1ED | `PROP_MOVE_Z` | `(prop prop, tenths z, PropertySpeed speed)` | send a prop toward a z in tenths, its x kept (speed mode) |
| 0x1EE | `PROP_MOVE_XZ` | `(prop prop, tenths x, tenths z, PropertySpeed speed)` | send a prop toward (x, z) in tenths (speed mode) |
| 0x1EF | `PROP_MOVING` | `(prop prop) -> bool moving` | push whether a prop is still moving; waits |
| 0x1FA | `MINE_ENTRY_X` | `() -> tenths x` | push the mine floor's entry cell x (tenths) |
| 0x1FB | `MINE_ENTRY_Z` | `() -> tenths z` | push the mine floor's entry cell z (tenths) |

## Things of the map that move

In the code: `FieldScene::cmd_animation`.

| # | Command | Arguments -> result | What it does |
|---|---|---|---|
| 0x1F0 | `BED_ZONE_AT_PLAYER` | `() -> zone zone` | push the bed zone under the player (Map3d::bed_zone_at: 1 be01, 0 be00, -1 none; 0 with no map) |
| 0x1F1 | `MAP_OBJECT_ANIM_PLAY` | `(ScriptMapObjectAnim building, bool play)` | play a building's animation (ScriptMapObjectAnim, play: 1 plays it once from the start and holds the end, 0 stops it where it is) |
| 0x1F2 | `MAP_OBJECT_ANIM_STOP` | `(ScriptMapObjectAnim building)` | stop a building's animation |

## A list of places and a ranking

The Snow Festival uses them to put everyone who helped into a row. In the code: `FieldScene::cmd_ranking`.

| # | Command | Arguments -> result | What it does |
|---|---|---|---|
| 0x1F3 | `LIST_ADD` | `(tenths x, tenths z, Facing facing)` | append a place to the list: x, z and a facing |
| 0x1F4 | `RANKING_INSERT` | `(NpcId npc, points points)` | insert a character with a priority into the ranking, highest first |
| 0x1F5 | `RANKING_COUNT` | `() -> count count` | push the ranking's count |
| 0x1F6 | `RANKING_GET_NPC` | `(rank rank) -> NpcId npc` | push the character at a ranking position |
| 0x1F7 | `LIST_GET_WORD` | `(row row) -> tenths x` | push the x of a place in the list |
| 0x1F8 | `LIST_GET_VALUE` | `(row row) -> tenths z` | push the z of a place in the list |
| 0x1F9 | `LIST_GET_TAG` | `(row row) -> Facing facing` | push the facing of a place in the list |

## Leaving the field

In the code: `FieldScene::cmd_exit`.

| # | Command | Arguments -> result | What it does |
|---|---|---|---|
| 0x1FC | `EXIT_TO_WIFI_GAME` | `()` | leave the field for the Wi-Fi game scene; ends the script |
| 0x1FD | `EXIT_TO_MINIGAME` | `()` | leave the field for the minigame stages (MinigameScene); ends the script |
| 0x1FE | `EXIT_TO_TITLE` | `()` | leave the field for the title screen; ends the script |

## Edges

- The commands don't check the number of an animal, a mark, a counter or a table row. The game's own scripts always give
  a good one ([how that was checked](../audits/script-commands.md#where-the-scripts-numbers-come-from)).
- `FISH_PICK_BY_SIZE` doesn't roll. The day of the month picks the fish, so you hear the same name all day.
- At the Snow Festival Elliot stands in Pierre's place ([bug](../bugs.md#festivals)).

## For modders

The [boundary audit](../audits/script-commands.md) lists each unchecked access. Past these ranges a command reads or
writes something else in memory, or in the save.

| Number | Range |
|---|---|
| animal | 0 to 25, one that is in use. `ANIMAL_FIND_DOG`, `ANIMAL_FIND_HORSE` and `ANIMAL_FIND_AT_FESTIVAL` give -1 when there is none: test for it |
| mark, counter of an animal | 0 to 10, 0 to 7 |
| condition of an animal | 0 to 2. The assets book stops the game at any other |
| pose of an animal | 0 to 8 |
| group of the morning's animals | 0 to 2 |
| facing | 0 to 7 |
| weather of the forecast | 0 to 7 |
| partner in `WEDDING` | 1 to 12 |
| column in `SHOP_SELECTED_VALUE`, in `SHOP_ENLARGE_VALUE` | 0 to 2, 0 to 4 |
| building in `MAP_OBJECT_ANIM_PLAY` | 0 to 16 |
| building in `MAP_OBJECT_ANIM_STOP` | 0 to 10 ([bug](../bugs.md#script-commands)) |
| `LIST_ADD`, `RANKING_INSERT` | 20 of each in one script |
| place in the list or the ranking | one that the script has added |

- **Festivals.** Don't free an animal that is entered in a festival. The festival's scripts look for it without a test.
- **The Snow Festival** has a place for 13 helpers. If your mod lets the player's own character come to the island and
  help too, add a fourteenth.
- **Time.** `time_scale` is never 0. Fishing divides by it.
- `TOOL_USE_UP` takes at most the selected toolbar stack's count: it subtracts the count it is given from the stack's
  u16 count and resets the stack only at exactly 0, so a larger take leaves 65536 minus the difference. Retail's
  scripts take 1, or the stack's own count (`STACK_GET_COUNT`) when the held stack is sold.

## The code

Start with `FieldScene::dispatch`, which offers a command to one group after the other.

| File | What |
|---|---|
| `src/game/script/field_scene_commands.cpp` | the 23 groups, one function each |
| `src/game/script/DSFarmScriptPlayer.cpp` | the commands of the script itself, and what a script keeps |
| `common/include/game/script/script_commands.hpp` | the numbers of the commands (`ScriptCommand`) |
| `config/script_commands.json` | the tables of this page |
