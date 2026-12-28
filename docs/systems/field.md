# The field

The field is the part of the game the player walks around in: the island, the ranch, the insides of the buildings and
the mines. The menus opened from it belong to it too. One object, `FieldScene`, builds it, runs it every frame and draws
it.

This page covers the frame, the player's controls, the light and the music. The things on the field have pages of their
own: [maps](maps.md), [crops and fields](crops-and-fields.md), [field tools](field-tools.md), [forage and field
objects](forage-and-field-objects.md), [inhabitants](npcs.md), [animals](animals.md).

## Controls

The stylus moves the player and touches things. The buttons use the toolbar.

| Input | What it does |
|---|---|
| X or Up, A or Right, B or Down, Y or Left | use the toolbar slot in that place: the press starts, the release finishes. An item that isn't in your hand yet is only taken into it; the next press uses or eats it |
| Hold the stylus | after 5 frames walk toward it; run if it is 74 pixels or more from the middle of the screen |
| Hold L or R | run toward the last point touched, with no stylus |
| Press L or R while a tool is raised | put it down again |
| SELECT | show or hide the marks on the cells a tool would work |

Nothing here works while a text box, the field menu, a minigame or another screen is open. The touch that closes a text
box does nothing else.

**What a touch finds.** A press looks for these in order and takes the first: an animal, the item or animal in the
player's hands, the horse, a toolbar slot, an animal to pick up, a forage object or an egg, an item on the ground, a
named thing on the map such as a sign, a feeder or the kitchen (within 85 pixels). If there is none, the player turns to
the stylus. A toolbar slot and an animal's talk or minigame act at the press, the rest at the release, if the stylus is
still on the same thing. Inhabitants are tested separately (`InhabitantManager::touch_update`).

**Doors** are not touched. Stepping on one starts its event (`Player::script_event_under_update`).

**Speed**, in units a frame:

| | On foot | With the Turbo Shoes in the toolbar | On the horse |
|---|---|---|---|
| Run | 1.3 | 1.95 | 1.95 |
| Walk | 0.6 | 0.9 | 0.9 |
| Walk, with an animal in the way | 0.3 | 0.45 | 0.9 |

The shoes make no difference on the horse, and an animal in the way doesn't slow it. An inhabitant in front stops the
player, but the steps still count for the Pedometer.

## The frame

`FieldScene::update` does this, in order:

1. Run the scene request, if a screen is to be opened or closed ([main loop and scenes](main-loop-and-scenes.md)).
2. Check the milestones, then hand the next waiting event to the script player if it is idle.
3. Run the script, unless the text box is open ([scripts](script-vm.md)).
4. Change the music, if the clock is running.
5. Update the world: inhabitants, animals, camera, map, ground, player, objects. This step is left out while a full
   screen such as the rucksack is open; the help pictures and an event's upper screen keep the world.
6. Update the screens and the text box.
7. Move the clock.

**The clock stands still** indoors and in the mines, while the field menu or a screen opened from it is open, during a
lesson or a festival, and while a script runs. Fishing is the exception: `is_clock_paused` lets the clock run while
the player is seen fishing.

`exit_to` leaves the field for another world scene. The field first releases its objects, waits for the script to end,
and then goes.

## Light

Outdoors, the light changes with the time of day, and turns gradually into the next one during the hour before it.
Cloud, rain, drizzle and snow give a grayer morning, day and evening; the night is the same. A typhoon or a blizzard has
the light of a clear day. Indoors the light does not change.

## Music

The weather, the hour, the place and the season choose the music. The table is on the page about
[sound](sound.md#the-music-on-the-field) (`FieldScene::music_id_get`).

The field follows this only while the clock runs. At other times the script chooses.

## Object pools

Everything on the field is an object in one of the 58 pools of `g_object_manager`, each with a fixed size and count
([object pools](object-pools.md)). These hold the world:

| Pool | Count | Holds |
|---|---|---|
| `POOL_MAP3D` | 2 | the map, `Map3d` |
| `POOL_GROUND` | 1 | the ground, `Ground` |
| `POOL_PLAYER_USER` | 1 | the player, `PlayerUser` |
| `POOL_SCENE_CAMERA` | 1 | the camera, `SceneCamera` |
| `POOL_ITEM` | 24 | items held, thrown or placed, `Item` |
| `POOL_EFFECT_WEATHER` | 1 | rain, snow and storms, `EffectWeather` |
| `POOL_GROUND_OBJECT` | 907 | what stands on the cells, `GroundObject`: the Ranch's 901 cells and its six mushroom logs |
| `POOL_STRUCTURE` | 140 | forage, `Structure` |
| `POOL_EGG` | 12 | eggs, `Egg` |
| `POOL_INHABITANT` | 20 | inhabitants, `Inhabitant` |
| `POOL_ANIMAL_ACTOR` | 37 | animals of every kind |
| `POOL_PROPERTIES` | 1 | props a script places, `Properties` |
| `POOL_EFFECT` | 128 | effects, `Effect` |
| `POOL_MSG` | 256 | pieces of text, `Msg` |

The others hold the scene request, the summit's sky, the grid that shows a tool's reach, and one object each for the
screens and the Wi-Fi scene.

Objects with a place on the field derive from `FieldObject`: `Player`, `Item`, `Egg`, `Structure`, `GroundObject` and
`FieldActor`, the base of inhabitants and animals. A `FieldObject` is touched within 16 pixels of its point on the
screen, and reaches 5 units unless it says otherwise.

## The ground

The Ranch, the greenhouse, the rice paddy, the mushroom logs and the mines are grids of cells. A cell is a 12-byte
`GroundCell`:

| Field | What |
|---|---|
| `type` | what stands there: a crop, a tree, a stone (`crop_data.hpp`), or -1 |
| `attr` | tilled, watered, planted, blocked, withered, beside a tree, holding fallen fruit, unworkable (`GroundCellAttr`) |
| `quality`, `final_quality` | the crop's quality so far, and its produce's |
| a word | depends on `type`: a crop's growth, a tree's or a stone's hit points, a mine cell's find |
| `object` | the `GroundObject` that shows it |

The cells are part of the saved game; `Ground` works on those of the current map. How crops grow is in [crops and
fields](crops-and-fields.md), what tools do in [field tools](field-tools.md).

## Edges

- A map entered before 6:00 is built for the day before. In the first night of a season it still shows the old season.
- `PlayerMotion::set_motion` loads a new animation. It answers -1 while the last one is still loading, -2 for an id that
  is too high and -3 for the one already loaded.
- `MotionCellSet` deletes its cell array twice: `release` empties the list but keeps the pointer, and the next
  `create`, or the destructor, deletes it again. The heap refuses the second delete ([the heap](heap.md)), so nothing
  happens in the retail game.

## For modders

The [boundary audit](../audits/field.md) lists each unchecked access.

**Maps**

- A map's objects have at most 200 touch triangles and 128 script triangles. A model counts once for each place it
  stands in, and a festival's version of a map can hold more. The fullest in the game is the Meadow at the Harvest
  Festival, with 103.
- A map has at most 128 models, counting copies, and 64 doors.
- A map id is below `MAP_COUNT`, and a season is 0..3, also when a script sets the date.
- A name in a `.lot` file ends with a 0.
- `Map3d::anim_play` and `anim_stop` take a slot below 4.
- Don't leave the field from the Mountaintop. A script that uses `EXIT_TO_TITLE`, `EXIT_TO_MINIGAME` or
  `EXIT_TO_WIFI_GAME` there crashes the game, and so does any other call of `exit_to`. The field releases the map and its
  sky first, but keeps the pointer `map3d`, and `day_light_update` still fades the sky through it (`SummitSky::set_blend`).
  Take the player to another map first, and leave from there. The original game never leaves from the Mountaintop.

**The player and items**

- `PlayerMotion::set_motion` does not check for a negative id. All motions share a table of 61 cells, the sum of
  `player_motion_cell_counts`; change both together.
- `MotionCellSet::create` and `cell_sequence_set` take a cell below the set's count.
- Allocate nothing between a `MotionCellSet`'s `release` and its next `create`. Memory that lands on the old
  array's address would be freed by the second delete.
- `Item::load_picture` takes picture 0 or 1.

## The code

Start with `FieldScene::update`, then `PlayerUser::input_handler`.

| File | What |
|---|---|
| `src/game/field/Game.cpp` | `FieldScene`: the pools, the frame, the light, the music |
| `src/game/player/PlayerUser.cpp` | `PlayerUser`: the controls |
| `src/game/player/player_base.cpp` | `Player`: movement, the queue of actions, tools |
| `src/game/player/PlayerMotion.cpp`, `motion.cpp` | the player's animations |
| `src/game/field/map3d.cpp` | `Map3d`: the map |
| `src/game/field/ground.cpp` | `Ground`: the cells |
| `src/game/field/field_object.cpp` | `FieldObject` |
