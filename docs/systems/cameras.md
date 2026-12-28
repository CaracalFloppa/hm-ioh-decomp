# Cameras

On the field the camera looks down at the island from a fixed angle and follows the player. It never turns and never
zooms; only the scripts move it: to another person or place, along a path, or in a shake. The animal minigames have a
camera of their own.

## The field camera

`SceneCamera` stands 100 units above and 100 units south of the point it looks at. The picture is 48 units wide and 36
high, which is about 52 units of ground from north to south, and it has no perspective: a thing is the same size
wherever it stands.

With a **target**, any person or thing on the field, the camera goes where the target goes. It takes over the target's x
and z but not its height. Without one it looks at a fixed point. The player is a target like any other: the scripts set
it when a map starts.

## What the scripts can do

| Command | Does |
|---|---|
| `CAMERA_CREATE` | makes the camera, without a target |
| `CAMERA_SET_TARGET`, `CAMERA_CLEAR_TARGET` | follow something; stop following, and stay where you are |
| `CAMERA_PLACE` | jump to a point |
| `CAMERA_MOVE_TO` | slide to a point, at so many hundredths of a unit per frame |
| `CAMERA_SHAKE` | swing to the left and right for a number of frames |
| `CAMERA_STOP_SHAKE` | stop, back where the shake began |
| `CAMERA_MOVING`, `CAMERA_SHAKING` | ask whether that is still going on |

Points are given in tenths of a unit, but the last digit is lost: 125 means 12, not 12.5 ([bug](../bugs.md#script-commands)).

## Where a point is on the screen

`world_to_screen` turns a point of the world into a point of the screen and says whether it is on it. The flat pictures
that stand in the world are placed with it ([sprites and cells](sprites-and-cells.md)), and a touch is compared with it
([the map](maps.md)).

The screen's edge still counts as on it. A point off the screen gets its place all the same, as many pixels outside the
edge as it is away.

## The minigames' camera

`MinigameCamera` has a perspective. Each minigame places it: level with the cow, above the sheep, and the animal that is
petted from a point that fits its size ([minigames](minigames.md)).

## Edges

- The shake is faster than the script says. Its speed is divided by 100 twice, and the number in between is a
  fixed-point one, so a speed of 100 moves the picture about 41 units per frame, not 1.
- A shake of -1 frames, which looks as if it meant "until stopped", lasts as long as one of 1.

## For modders

The [boundary audit](../audits/cameras.md) lists each unchecked access.

- Keep the speed of `CAMERA_MOVE_TO` at 200 or less. The move ends within one unit of the goal; with longer steps the
  camera can jump over that place and slide on forever.
- Only `CAMERA_CREATE` makes the camera. Every other camera command needs it to be there.
- With a camera that has perspective, ask `world_to_screen` only about points before it. A point behind it comes out
  mirrored and can count as on the screen. A point exactly beside the camera, neither before nor behind it, is given as
  the middle of the screen. The field's camera has no perspective, so there every point is fine.

## The code

Start with `SceneCamera::update`.

| File | What |
|---|---|
| `src/game/field/scene_camera.cpp` | `SceneCamera` |
| `src/game/script/field_scene_commands.cpp` | the commands (`FieldScene::cmd_camera`) |
| `src/system/render/world_to_screen.cpp` (made by `kiloflop setup`) | `world_to_screen` |
| `src/game/minigames/minigame_camera.cpp` | `MinigameCamera` |
