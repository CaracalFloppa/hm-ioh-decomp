# The map

Each area and each room of the island is a map: the ground and the buildings as 3D models, invisible walls, and named
points where something can stand or happen. There are 59, from the Mountaintop to the five kinds of mine floor
(`MapId`). One is loaded at a time, as one `Map3d` object. What grows and lies on the ground is not part of it
([crops](crops-and-fields.md), [forage](forage-and-field-objects.md)).

## Which files

A map is a set of files with the same name in `rom/maps/`. An outdoor map has a set for each season; a room has one.
Until 6:00 the date still counts as the day before, so the first night of a season has the old season's look.

| File | Holds |
|---|---|
| `.atr` | the walls, as triangles ([atr](../formats/atr.md)) |
| `.lot` | the **locators**, the named points ([atr](../formats/atr.md)) |
| `.NSBMD`, `.NSBTA`, `.NSBCA`, `.NSBMA` | the ground: models and their animations ([nitro_3d](../formats/nitro_3d.md)) |
| `.idx` | how many variants each map object has ([map_bank](../formats/map_bank.md)) |
| `.bin`, `.ltr`, `.wna`, `.txa`, `.mta`, `.cha` | the map objects: models, touch areas, animations ([map_bank](../formats/map_bank.md)) |
| `.dr`, `.dra` | the doors and their animations ([map_bank](../formats/map_bank.md)) |

## Map objects

Houses, bridges, signs and feeders are **map objects**. Each has a number of variants, and `map_object_variant_get`
picks one from the state of the game: your house in its present size, a bridge that is broken, being built or done, or
nothing at all where a building has not been built. The choice is made when the map is loaded.

An object stands at the locator that has its name. Several locators of the same name give several copies, as with the
feeders in the barn; how many of them appear depends on what you have bought.

Outdoors the windows and lamps light up when the evening begins, also while you stand there. The house of somebody who
is away or has moved out stays dark; that is decided when the map is loaded. During a festival the objects of its
decoration are there too: a locator called `hen_...` answers to its plain name while the map has the Chicken Festival's
decoration (`FestivalDecoration`).

## Where you can walk

- **Walls** (`collision_triangles`) push a walker out.
- **Things** (`target_triangles`) stop a walker, who slides along their edge.

A walker is a circle with a radius of 2.05 units. A wall counts at the height the walker stands at: as the line it has
there, however it leans. It stops only who comes from its front; from behind one walks through it. Its lower edge doesn't
count, so a wall should begin a little under the ground.

Both are asked with each step of the player, the inhabitants and the animals (`move_resolve`). Water is a thing by its
name: `is_water_at`, which fills the Watering Can, looks for "water" and answers only on the ranch and in the
greenhouses; `is_fishing_water_at` looks for names with "fis". Where a bridge has been built, or the ship lies at the
Beach, the water below isn't fishing water.

## How the map starts events

Three ways lead from a map to an [event](script-vm.md). In each, the locator or the area carries the event's number.

| You | Function | Example |
|---|---|---|
| touch a thing, near enough: 85 pixels on the screen | `target_under_screen_point` | a sign, a shelf, the phone |
| step on an invisible area named `SCRIPT_...` | `script_event_under` | a door, the edge of a map |
| throw or put an item on a thing | `target_event_id_at_point` | a feeder, a maker, the shipping bin |

The areas `be00` and `be01` are the beds. They start nothing by themselves (`bed_zone_at`).

## Going to another map

Only a script changes the map:

1. `MAP_LEAVE` takes away the inhabitants, animals, weather and everything on the ground.
2. `MAP_CHANGE` says where to go. On its next update the old map deletes itself and makes the new one.
3. `MAP_ENTER` brings the inhabitants, animals, weather, the ground and its forage for the new map.

The doors of all maps have one numbering (`ScriptDoor`), which `DOOR_PLAY` and `DOOR_PLAY_BACK` take.

## Edges

- A touch on a sign, a shelf, a phone or the Quality Improver counts 22 pixels higher than the thing's own area.
- The barn, the coop and their silos never answer to a touch.
- No rain or snow falls on your wedding day.

## For modders

The [boundary audit](../audits/maps.md) lists each unchecked access.

- A map has at most 64 map objects in its `.idx`, and at most 128 with their copies. All their variants together are at
  most 255.
- An object that stands in several places has exactly one variant. With a second, every later object of the map takes
  the wrong model.
- The ground's model file has at most 32 models.
- A thing with `hen` or `stable` anywhere in its name never answers to a touch. "kitchen" has one of them in it.
- Don't use a festival's prefix (`cok_`, `hen_`, ...) inside another name. The name then loses its first four letters,
  even if the prefix stands further on, so `a_cok_b` becomes `k_b`.
- Without a `.lot` file a map has only its ground and its walls: no objects, no doors, no events.
- Every column of an object's animation files needs its own segment. See the [format page](../formats/map_bank.md).
- An outdoor map loads its own `.mta` (the material animations) in each season. In the game a map's four files are the
  same, so no test would notice if the wrong season's were loaded.

## The code

Start with the constructor of `Map3d` and `objects_load`, then `target_under_screen_point`.

| File | What |
|---|---|
| `src/game/field/map3d.cpp` | `Map3d` |
| `src/game/field/map3d_object_rules.cpp` | which variant a map object has, its first frame, its lights |
| `src/game/field/triangle_collision.cpp` | the walls' geometry, and the box of a field cell that pushes the player out |
| `src/game/field/summit_sky.cpp` | the sky of the Mountaintop |
| `src/game/script/field_scene_commands.cpp` | the commands (`FieldScene::cmd_map`) |
| `common/include/common/map_ids.hpp`, `map_object_ids.hpp` | the maps and their objects by name |
