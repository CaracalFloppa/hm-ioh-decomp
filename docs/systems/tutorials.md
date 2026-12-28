# Tutorials

The player gets nine lessons, eight from Taro and the one about mining from Noe, most of them in the first days or when
a new building is finished. Noe's help menu shows six help pictures on the upper screen. Both are scripts; the C++ code
only knows that a lesson is running and draws the pictures.

## The lessons

| Lesson | When | Event | Stat it sets |
|---|---|---|---|
| Crops | the morning of Spring 4, year 1 | `EVENT_ABOUT_CROPS` (827) | `STAT_CROP_LESSON_GIVEN` |
| Shipping | the morning of Spring 5 | `EVENT_ABOUT_SHIPPING` (834) | `STAT_SHIPPING_LESSON_GIVEN` |
| The hammer and the axe | the morning of Spring 6 | `EVENT_ABOUT_THE_HAMMER_AND_AXE` (830) | `STAT_TOOLS_LESSON_GIVEN` |
| Telephones | the morning of Spring 7 | `EVENT_ABOUT_TELEPHONES` (833) | `STAT_PHONE_LESSON_GIVEN` |
| Fishing | in `EVENT_A_NICE_CATCH` | `EVENT_ABOUT_FISHING` (828) | |
| Mining | at the mine's entrance, the first time | `EVENT_ABOUT_MINES` (831) | `STAT_ABOUT_MINES_SEEN`, `STAT_MINING_LESSON_GIVEN` |
| Cows and sheep | the barn is finished | `EVENT_ABOUT_ANIMAL_CARE` (826) | |
| Chickens | the coop is finished | `EVENT_ABOUT_CHICKEN_CARE` (829) | |
| Greenhouses | the greenhouse is finished | `EVENT_ABOUT_GREENHOUSES` (832) | `STAT_ABOUT_GREENHOUSES_SEEN` |

Every lesson but fishing gives the ranch 100 points (`STAT_RANCHER_POINTS`). The mining lesson also opens the mineral
page of the assets book ([assets-book.md](assets-book.md)).

## While a script has the field

A lesson that lets the player try something sets `field_mode` (`SET_FIELD_MODE`) to a code of its own (`FieldMode`,
`field_mode.hpp`). Festivals use the same variable with other codes, and `FIELD_MODE_NONE` means none. While any code is
set:

- the clock stands still;
- the field menu does not open the diary;
- the Teleport Stone only shows a message;
- an inhabitant takes no gifts, and talks instead;
- a charged brush, milker or clipper does not start its event;
- the rucksack, the assets book, the calendar and the cooking screen go back to the script when they close, not to the
  field.

Only the lessons' own codes stop the player from throwing an item away. A map change clears the code.

| Code | Set by |
|---|---|
| `FIELD_MODE_WALK_THIS_WAY` (138) | `EVENT_WALK_THIS_WAY` (839), the opening walk |
| `FIELD_MODE_LESSON_EQUIP_HOE` (139) | the crop lesson |
| `FIELD_MODE_LESSON_PLOW`, `_SOW`, `_WATER` (140 to 142) | `EVENT_TALK_TARO` (213) |
| `FIELD_MODE_LESSON_HAMMER_AND_AXE` (143) | the hammer and axe lesson |
| `FIELD_MODE_LESSON_SHIPPING` (144) | the shipping lesson |
| `FIELD_MODE_LESSON_FISHING` (145) | the fishing lesson |

## The help pictures

`EVENT_NOE_HELP` (182) asks for the scene of the chosen topic, and for `SCENE_HUD` when the player is done. Each scene
builds a `SubTutorial`, which copies one picture to the upper screen and then does nothing. The world stays on the lower
screen.

| `TutorialPage` | File in `rom/console/` |
|---|---|
| `TUTORIAL_BASIC_CONTROLS` | `SubTutorialKihon_Eng.bin` |
| `TUTORIAL_GROW_CROPS` | `SubTutorialIkusei_Eng.bin` |
| `TUTORIAL_SHIPPING` | `SubTutorialSyukka_Eng.bin` |
| `TUTORIAL_GETTING_MATERIALS` | `SubTutorialSizai_Eng.bin` |
| `TUTORIAL_ANIMAL_CARE` | `SubTutorialKatiku_Eng.bin` |
| `TUTORIAL_FISHING` | `SubTutorialFishing_Eng.bin` |

Each file is an [XBB archive](../formats/xbb.md) with three parts: `tutrial_<name>.kncl`, `.kncg` and `.knsc` (the
palette, the tiles and the screen).

## Edges

- The code lists a picture file for each of the five languages, but always reads the English one.
- `field_mode` is shared: a script that ends without setting it back to `FIELD_MODE_NONE` leaves the clock stopped
  until the map changes.

## For modders

The [boundary audit](../audits/tutorials.md) lists each unchecked access.

- A seventh picture needs a row in `sub_tutorial_files` and `sub_tutorial_names`, a `TutorialPage` and a scene in
  `SceneRequest`. The page number is not checked.
- A picture's path is shorter than 64 characters.
- The three parts must be in the file. A missing one is not noticed.

## The code

Start with `SubTutorial`'s constructor, then search for `field_mode`. `tools/script_dis.py 827` prints a lesson.

| File | What |
|---|---|
| `src/ui/field/SubTutorial.cpp` | `SubTutorial`: a help picture |
| `src/game/field/scene_request.cpp` | the scenes `SCENE_TUTORIAL_BASIC_CONTROLS` to `SCENE_TUTORIAL_FISHING` |
| `src/game/script/DSFarmScriptPlayer.cpp` | `field_mode` and its two commands |
