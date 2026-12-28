# The main loop and the scenes

The game runs at 30 frames a second. In each frame it reads the buttons and the stylus, moves everything on, and draws.
What there is to move and draw depends on the **world scene**: the title, the field, a minigame or one of the Wi-Fi
parts. Only one is in memory at a time.

## Start-up

1. The program builds its [global objects](object-pools.md). The first is `GameApp`; its constructor starts the
   hardware, the [heap](heap.md), the files, the save chip, the [sound](sound.md) and the touch screen, and seeds the
   random numbers from the clock.
2. It asks for the field. The first field prepares the [game state](game-state-and-saves.md) and, before anything is
   seen, asks for the title.
3. The [title](title-and-opening.md) shows the logos and the menu. New Game and Continue lead back to the field.

The seed is hour x minute x second. That is a [bug](../bugs.md): it is 0 whenever one of the three is 0.

## A frame

`GameApp::run` repeats this until the card is pulled out:

1. Wait for the V-blank, then read the [input](input.md).
2. If the DS is closed, sleep. If L, R, START and SELECT are held together, restart the console. Neither happens while a
   save is being written, and there is no restart on the title or during Wi-Fi play.
3. Update the scene.
4. Draw it ([rendering](rendering.md)), unless the frame has already taken longer than 33.3 ms.
5. Wait for the next V-blank. The hardware has 60 a second, so a frame is two of them.

A frame that isn't drawn still counts: the game moves on, and only the picture stays.

## World scenes

Each scene's code is in an overlay, a part of the program that is loaded when it is needed.

| Scene | Class | Overlay |
|---|---|---|
| the field: the island, its menus, its shops | `FieldScene` ([field](field.md)) | 2 |
| the title | `TitleScene` ([title](title-and-opening.md)) | 4 |
| the animal [minigames](minigames.md) | `MinigameScene` | 3 |
| the Wi-Fi settings | `WifiSetupScene` ([Wi-Fi](wifi.md)) | 6 |
| the Wi-Fi game | `WifiGame` ([Wi-Fi](wifi.md)) | 5 |
| a step on the way back to the field | `FieldEntryScene` | 1 |
| a 3D test, which nothing starts | `Test3DScene` | 7 |

A second overlay is loaded beside each. The title and the two Wi-Fi scenes get overlay 8, Nintendo's Wi-Fi library. The
others get overlay 9, which is empty: 311,296 bytes of scratch space, where the player's motions are unpacked.

`SceneManager::request` asks for a scene. In the next frame the old one releases what it has, and in the one after it is
deleted and the new one loaded.

| From the field | To | When |
|---|---|---|
| `EXIT_TO_MINIGAME` | the minigames | a script: you pet, milk or shear an animal |
| `EXIT_TO_WIFI_GAME` | the Wi-Fi game | a script |
| `EXIT_TO_TITLE`, the diary | the title | the end of a game, or the diary closed without one |
| the diary | the field entry | a save has been loaded |

## Screens inside the field

A menu, a shop or the diary is not a world scene. The field stays, and `SceneRequest` changes what is on its screen.
Going from one map to another is no change of scene either ([the map](maps.md)).

A request (`SceneRequest::begin`) takes one step per frame, and waits while a screen is fading:

1. The old screen goes.
2. The map goes too, unless the new screen shows the world: the HUD, a festival's card and the tutorials do
   (`keeps_world`).
3. The map comes back if it was away and is wanted.
4. The new screen is made, and faded in if the request asked for a fade.

While a request runs, another is refused.

## Edges

- With `SCENE_EMPTY` nothing is made and nothing fades in. After a fade-out the screens stay black, until a script fades
  them in.
- With Wi-Fi on, closing the DS only turns the lights off. The game goes on.
- If a second world scene is asked for before the first has come, the second wins.

## For modders

The [boundary audit](../audits/main-loop-and-scenes.md) lists each unchecked access.

- `SceneManager::request` takes a `WorldSceneId` from 0 to 6. The numbers 7 and 8 stand for the two extra overlays (8
  and 9), which are no scenes. Nothing checks the number.
- The program never ends, so a global object's destructor never runs. Don't let one save or free anything.
- Don't go from a scene to the same scene. Its overlay isn't unloaded, and its global objects are built a second time
  over the first.

## The code

Start with `GameApp::run`, then `SceneManager::update`.

| File | What |
|---|---|
| `src/main/FarmMain.cpp` | `GameApp`, the V-blank handler, the restart |
| `src/main/global_objects.cpp` | the global objects, `NitroMain` |
| `src/system/scene/scene_manager.cpp` | `SceneManager`, the overlays |
| `src/system/scene/field_entry_scene.cpp` | `FieldEntryScene` |
| `src/game/field/scene_request.cpp` | `SceneRequest` |
