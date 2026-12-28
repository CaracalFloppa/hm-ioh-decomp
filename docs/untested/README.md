# Untested details

The project has tests that play the game in an emulator and check what happens. They don't see everything. These pages say where they are
blind: for each source, the functions in which a small mistake would go unnoticed, and the functions that no test enters at all. When you
change one of them, try your change in the game.

The programs that run the tests aren't in this repository ([why](../../evidence/README.md#the-programs)), but you can help without them:
play one of the cases in the list below, and tell us what you saw and how you got there.

## Worth a test first

A reviewer (an AI session) read 60 unnoticed changes, taken at random, and found eleven that a player could notice or that would reach a
save. With a mistake in the function on the left, you would see what the right column says.

| Function | What would be wrong |
|---|---|
| `AppearData::condition_eval` | whether Brook comes to the island no longer depends on whether Robin is there |
| `AnimalRecord::set_outdoor_time` | an animal that was outdoors for 1 to 3 hours in rain, drizzle or snow gets a different friendship |
| `Player::ground_push_out` | next to an obstacle whose left neighbor is blocked too, the farmer is pushed the wrong way |
| `Map3d::target_under_screen_point` | a tap on an object of the map misses it, or hits in the wrong place |
| `Map3d::objects_load` | on a map with several things to tap, part of the first one's area is wrong |
| `InhabitantManager::touch_select` | a tap on an inhabitant during a scene without a text box starts a talk, which replaces the scene |
| `FieldScene::cmd_animation` | in the bigger houses one part of the Refrigerator isn't animated, or the game crashes |
| `SubSheep::SubSheep` | the shearing game outdoors has the night's colors from 16:00 to 17:59, not the evening's |
| `ShisanInhabitantLabel::icon_build` | the Harvest Goddess has no portrait in the assets book's list |
| `ShisanCookList::ShisanCookList` | the list of recipes, opened at its end, has an arrow down with nothing below |
| `ShisanAnimalMenuTab::init` | the place to tap for the tabs of the animals' page is a pixel taller |

That was read from the code, not played.

## How to read a page

A program made one small change at a time in the compiled code (a *mutant*) and played every test that runs the changed place. A
change that no test noticed is in the table of its source, beside its function:

| In the table | The change |
|---|---|
| a condition reversed | the code does in one case what it should do in the other |
| a number one higher, one lower, that becomes 0 | a number in an instruction: a limit, a size, a place in a struct |
| a large constant, or a number that is named (the number 2,116), one higher, one lower, that becomes 0 | the same with a number too large for an instruction, often a factor that stands for a division |
| a value not stored | a field keeps what it had |
| the call to a function left out, a call left out | what that function does isn't done |

"(3 places)" means that the same change went unnoticed at three places of the function.

A *session* is one of the tests: it plays a piece of the game. "No session enters" names functions that never ran. Most are destructors: some belong to objects that
live as long as the game, and of the others the game calls only one of the two or three versions the compiler makes. So a page can
list a destructor in its table and also name it here. Where somebody has
looked at a change, a sentence says what it does. In a few of those, `+0x44` is the place in the function, in bytes from its start.

A small change that isn't noticed isn't a bug. Many make no difference in the game: a value that is written again right after, or memory
that is a byte larger. It only says that no test would tell you.

## What isn't listed

A function that isn't on these pages isn't therefore a tested one:

- **Only a sample is tried.** For most files 60 mutants are drawn out of those the sessions reach, for 29 files up to
  150, and all of them where there are fewer. They are taken in turn from five kinds of change (a condition, a number in
  an instruction, a constant, a store, a call), and within a kind from one function after the other, so that a long
  function doesn't take them all.
- **A file's score is higher than the share for the whole file.** Many tests were written to notice the changes of the sample. So 600
  others were drawn at random, for which no test had been written. The sessions noticed 485 of them (80.8%, 95% range 75.6 to 85.1),
  against 84.9% in the samples. Another 6 are explained, and 109 weren't noticed. 60 of those were read: 41 can make no
  difference in the game, 6 change only memory or timing, 2 are unclear, and 11 are the ones above.
- **What no session reaches is only named by its function.** A branch that never runs, in a function that does, is not
  listed.
- **25 of the 357 files have no list.** In 24 of them every change that was tried is noticed or explained; the other
  holds only data. 49 files have functions that no session enters and that are missing here.

## The numbers

A change passes a test in two ways. The sessions **notice** it, or it is **explained**: a reviewer (an AI session) or a rule showed that
it makes no difference (`evidence/mutant_marks.toml`). A file passes when both together make 80% of its sample. 349 of the files have a
score. 273 of them reach 80% by what the sessions notice alone. The other 76 pass only together with their explained changes, so
there the result rests partly on somebody's reasoning.

In the 357 files that count as understood ([the tiers](../NAMING_VOCABULARY.md)):

| Mutants | |
|---|---|
| that can be made of the files | 137,435 |
| that a session reaches | 127,573 |
| that no session reaches | 9,862 |
| drawn for the samples | 21,118 |
| of these: noticed | 17,929 |
| explained by a reviewer (an AI session) | 1,173 |
| explained by a rule | 179 |
| not noticed | 1,836 |
| without a result (the changed game crashes the emulator) | 1 |

[The evidence](../../evidence/README.md) explains the method. The pages name some changes more, which were tried outside the samples.

## The pages

| Page | Changes not noticed | Functions not entered |
|---|---|---|
| [3D models and drawing](models-3d.md) | 34 | 6 |
| [Animal minigames](minigames.md) | 189 | 50 |
| [Animals](animals.md) | 100 | 45 |
| [The assets book](assets-book.md) | 231 | 42 |
| [Calendar, clock and weather](calendar-weather.md) | 67 | 6 |
| [Cameras](cameras.md) | 14 | 1 |
| [Cooking](cooking.md) | 112 | 19 |
| [Crops and the ranch's fields](crops-and-fields.md) | 21 | 1 |
| [Debug support](debug.md) | 6 | - |
| [Displays and rendering](rendering.md) | 33 | 5 |
| [Effects](effects.md) | 43 | 8 |
| [The field and its objects](field.md) | 16 | 8 |
| [The field tools](field-tools.md) | 5 | 1 |
| [Files and archives](files-and-archives.md) | 31 | 19 |
| [Fishing](fishing.md) | 47 | 7 |
| [Forage, debris and the objects on the cells](forage-and-field-objects.md) | 20 | 3 |
| [Game state and saves](game-state-and-saves.md) | 11 | 5 |
| [The heap](heap.md) | 6 | - |
| [Inhabitants and schedules](npcs.md) | 48 | 8 |
| [Input](input.md) | 24 | - |
| [Island development](development.md) | 70 | 11 |
| [Items, the rucksack and storage](items-and-rucksack.md) | 274 | 47 |
| [Main loop and world scenes](main-loop-and-scenes.md) | 9 | 6 |
| [The map and its files](maps.md) | 12 | 1 |
| [Menus, screens and widgets](menus.md) | 161 | 31 |
| [Milestones](milestones.md) | 4 | - |
| [Mines](mines.md) | 15 | 3 |
| [Name and birthday entry](name-entry.md) | 78 | 16 |
| [Objects, pools and lists](object-pools.md) | 19 | 13 |
| [Player condition](player-condition.md) | 1 | - |
| [Random numbers and the triangle test](math.md) | - | - |
| [The save chip](save-device.md) | 2 | - |
| [Script commands](script-commands.md) | 19 | 6 |
| [Scripts and events](script-vm.md) | 29 | 14 |
| [Shops, shipping and money](shops.md) | 42 | 7 |
| [Sound](sound.md) | 12 | 1 |
| [Sprites and cells](sprites-and-cells.md) | 19 | 1 |
| [Text and fonts](text-and-fonts.md) | 60 | 7 |
| [Title, opening, language select and staff roll](title-and-opening.md) | 117 | 15 |
| [Tutorials](tutorials.md) | 11 | 1 |
