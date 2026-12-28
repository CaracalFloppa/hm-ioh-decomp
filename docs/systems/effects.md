# Effects

A tool's swing, a stone that breaks, water that splashes, the heart over an animal, the shadow under your feet: each is
an **effect**, a short animation at a place in the world. `EffectManager` makes them, and each is an `Effect` object
that goes when its animation is over. Rain and snow are made in another way ([calendar and
weather](calendar-weather.md)), and so are the effects of the [minigames](minigames.md).

## Which effects there are

`EffectId` names 111. Their pictures are in `rom/effect/`.

| Effects | Pictures |
|---|---|
| `EFFECT_MENTALICON_00` to `_26`: the icons over people and animals, the shadows | one file with a sequence for each, always loaded |
| `EFFECT_WATER_EDGE`, `EFFECT_SPRAY`, `EFFECT_SUNAKEMURI` | three files, loaded as long as the player is there |
| all others: tools, breaking things, glitter | four files each, loaded when the effect starts |

The effects of the tools take their colors from the picture of the tool (`tool_palette_name`).

## An effect's life

`EffectManager::spawn` makes an effect at a point. It can wait a number of frames before it shows, and it can be
**endless**; otherwise it lasts for its animation. After that it isn't drawn any more, and one frame later it is gone.

Whoever made an effect may keep a pointer to it. `EffectManager::is_alive` tells whether the effect behind the pointer
is still there, even when it has long been deleted.

An effect stays at the point of the screen where it began, so it moves along with the camera. To keep it at a point of
the world, call `position_set`; the scripts' effects do. Leaving a map ends every effect except the owned ones
(`set_owned`): the shadows and the mark that shows where an item will land.

## The icons over people and animals

Each inhabitant and animal has at most one. A new one replaces the old one (`FieldActor::effect_spawn`).

| Icon | Over an animal means |
|---|---|
| `EFFECT_MENTALICON_01` | it liked the petting |
| `_06`, `_07` | the chicken is stressed; the chicken is sick |
| `_08` | it is asleep |
| `_24`, `_25`, `_26` | you can pet, milk or shear it in a minigame |

The shadow is an effect too: `EFFECT_MENTALICON_1F` is the small one, `_20` the large one of grown people. Children,
babies and the Harvest Sprites have the small one.

## In the scripts

| Command | Does |
|---|---|
| `NPC_EFFECT_SPAWN` | over an inhabitant |
| `EFFECT_SPAWN_XZ`, `EFFECT_SPAWN_XYZ` | at a point, in tenths of a unit |
| `PLAYER_EFFECT_SPAWN` | at the player |
| `ACTOR_ICON_SHOW` | over an animal in a scene |

Each effect has a command to end it and one that asks whether it is still there ([script commands](script-commands.md)).

## Edges

- There is room for 128 effects. An effect of something breaking is left out when there is no room; any other needs it.

## For modders

The [boundary audit](../audits/effects.md) lists each unchecked access.

- An effect's number is below `EFFECT_COUNT` (111). A higher one loads files by a garbage name.
- Keep fewer than 128 effects at a time. In a full pool, every effect but the breaking ones crashes the game.
- For an effect with its own files, `spawn` takes the number of the animation in the file. For the icons and the three
  water effects it has no meaning.

## The code

Start with `EffectManager::spawn` and `build`, then `Effect::update`.

| File | What |
|---|---|
| `src/system/render/effect_manager.cpp` | `EffectManager` |
| `src/system/render/Effect.cpp` | `Effect` |
| `src/game/animals/field_actor_step.cpp` | the icon over an inhabitant or an animal |
| `src/game/animals/actor_shadow.cpp` | the shadows |
| `common/include/common/effect_ids.hpp` | the effects by name |
