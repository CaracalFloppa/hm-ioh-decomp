# Architecture

How the program of *Harvest Moon DS: Island of Happiness* is put together: its modules and when each is in memory, the
folders of `src/`, the kinds of objects, where memory goes, and one frame from start to end. The parts themselves are in
[systems/](systems/README.md).

## Modules

The ARM9 program is a static module that is always loaded plus ten overlays, of which at most two are loaded at once.
The ARM7 runs NitroSDK's own ARM7 component (built from the SDK's sources too); the game has no ARM7
code of its own.

| Module | Address | Size (code + bss) | Holds | Loaded |
|---|---|---|---|---|
| ARM9 | 0x02000000 | 0xE0260 + 0x8BB20 | the engine (`src/system/`), the game's always-resident code, the libraries (NitroSDK, NitroSystem, MSL) | always |
| ITCM | 0x01FF8000 | 0x2E00 | the SDK's interrupt code, NitroSystem G3D routines and the game's tightest draw loops | always (copied at boot) |
| DTCM | 0x027E0000 | 0x60 + 0x20 | the SDK's interrupt table | always |
| ov000 | 0x0216BD80 | 0x20 | no game code | never |
| ov001 | 0x0216BD80 | 0xA0 | `FieldEntryScene`, world scene 0: a stub that requests the field | scene 0 |
| ov002 | 0x0216BD80 | 0x3B500 + 0x40 | the field: `FieldScene`, the map (`Map3d`), many of the field's menus and screens | scene 1 |
| ov003 | 0x0216BD80 | 0x75C0 + 0xA0 | world scene 2: the animal minigames (`MinigameScene`) | scene 2 |
| ov004 | 0x0216BD80 | 0x3660 + 0x740 | the title screen's pages (`TitleScene`) | scene 6 |
| ov005 | 0x0216BD80 | 0x17F80 + 0x22BE0 | the Wi-Fi game (`WifiGame`), the voice-chat library, the wireless helper | scene 4 |
| ov006 | 0x0216BD80 | 0x26CC0 + 0x26C0 | the Wi-Fi setup scene and the Nintendo Wi-Fi Connection setup utility | scene 3 |
| ov007 | 0x0216BD80 | 0xD60 + 0x20 | a 3D test scene (`Test3DScene`) | scene 5 |
| ov008 | 0x021A72C0 | 0x543E0 + 0x3420 | the Wi-Fi libraries: NitroWiFi, DWC, GameSpy | with scenes 3, 4 and 6 |
| ov009 | 0x021A72C0 | 0x20 + 0x4C000 | a scratch buffer (the player's motion cells are decompressed into it) | with scenes 0, 1, 2 and 5 |

Overlays 0-7 share one address: one world scene's overlay is loaded at a time. Overlays 8 and 9 share the next one,
which starts where the largest scene overlay (ov002) ends: every scene loads one of the two beside its own.
`SceneManager` does the loading, with the SDK's blocking `FS_LoadOverlay`, when the game switches world scene
([systems/main-loop-and-scenes.md](systems/main-loop-and-scenes.md)). Code a scene needs but that lives in the ARM9
module is reachable from every scene; code in ov002 (the field's menus, `XbbArcManager`, `FontManager`) exists only
while the field runs.

```mermaid
flowchart LR
    subgraph ARM9["ARM9 module, always loaded (0x02000000)"]
        code["code and data"] --> bss[".bss: the global objects"]
    end
    subgraph A["0x0216BD80: one world scene"]
        ov1["ov001 stub"] ~~~ ov2["ov002 field"] ~~~ ov3["ov003 minigames"] ~~~ ov4["ov004 title"]
        ov5["ov005 Wi-Fi game"] ~~~ ov6["ov006 Wi-Fi setup"] ~~~ ov7["ov007 3D test"]
    end
    subgraph B["0x021A72C0: one resident"]
        ov8["ov008 Wi-Fi libraries"] ~~~ ov9["ov009 scratch"]
    end
    heap["main arena: the game heap"]
    ARM9 --> A --> B --> heap
```

## Layers of the source

`src/` is sorted by purpose ([../src/README.md](../src/README.md)); each folder's README lists its original files.

| Folder | Layer | Holds |
|---|---|---|
| `src/main/` | the application | `NitroMain`, the global objects, `GameApp` (`FarmMain.cpp`): start-up and the frame loop |
| `src/game/` | gameplay, one folder per system | the field, the player, inhabitants, animals, items, shops, the script VM, the calendar, the mines, cooking, the Wi-Fi modes, ... |
| `src/ui/` | the menu framework and the screens | `MenuWidget`, the upper-screen bases, the rucksack consoles, the assets book, the diary, name entry, the title |
| `src/system/` | the engine | objects and pools, the heap, files, rendering, sprites and cells, text, input, the save device, sound, scenes, debug, random numbers |
| `src/lib/` | libraries | NitroSDK, NitroSystem (NNS), MSL, the Wi-Fi and voice-chat libraries |

```mermaid
flowchart TB
    main["main/: GameApp, the frame loop"]
    game["game/: gameplay systems"]
    ui["ui/: menus and screens"]
    system["system/: the engine"]
    lib["lib/: NitroSDK, NitroSystem, MSL, Wi-Fi"]
    main --> system
    main --> game
    game --> ui
    game --> system
    ui --> system
    system --> lib
    game --> lib
    ui --> lib
```

An arrow means "calls into". The layers are a reading aid, not a rule the original code kept: game code also calls the
libraries directly (the field drives NitroSystem's G3D, the screens set BG registers), and a few engine pieces read game
state (`Msg` inserts the player's names from `GameState`).

## The object model

Four kinds of object carry the game ([systems/object-pools.md](systems/object-pools.md)):

- **Pool objects.** The objects that take part in the frame derive from `ObjectNode` (virtual `update`, `render`,
  `vblank`) and live in a fixed-block `ObjectPool`: the world scenes, the field's objects and actors, effects, text, the
  rucksack consoles. A scene owns its pools and empties them by releasing every node. The menus' widgets (`MenuWidget`)
  and the upper-screen panels (`SubScreenBase`) are class families of their own that their screens own and drive.
- **List nodes.** `ManageList` keeps heap-allocated `ManageListNode`s in key order: a screen's touch rows, text labels,
  loaded bank segments.
- **Singletons.** `Singleton<T>` gives one global instance: the draw lists, the VRAM transfer object, the game state,
  the message manager, the item and fish databases, the inhabitant manager and others, constructed before `NitroMain`
  runs, and the scene manager, built at start-up in the frame pool.
- **Plain objects** on the stack or the heap: `File`, the resource banks, archive handles, the heap's own structures.

```mermaid
flowchart BT
    scenes["world scenes: FieldScene, TitleScene, MinigameScene, WifiGame, ..."] --> ObjectNode
    actors["field objects: FieldObject and its actors"] --> ObjectNode
    consoles["ConsoleBase: the rucksack consoles"] --> ObjectNode
    widgets["menu widgets"] --> MenuWidget
    panels["upper-screen panels"] --> SubScreenBase
    text["Msg, Effect, ScreenFade"] --> ObjectNode
    rows["TouchManagerRow, FontNode, XbbArcEntry"] --> ManageListNode
    lists["TouchManager, FontManager, XbbArcManager"] --> ManageList
    singletons["GameState, MessageManager, WidgetList, ..."] --> Singleton["Singleton&lt;T&gt;"]
```

## Memory

| Area | What lives there | Page |
|---|---|---|
| the ARM9 module's .bss | the global objects (the application, the singletons), the pool table `g_object_manager`, the resource caches, the input state | [systems/object-pools.md](systems/object-pools.md) |
| the overlay areas | one scene overlay, and ov008 or ov009's scratch buffer | above |
| the game heap: the main arena after the overlays | everything allocated with `new`: pools and their blocks, loaded files, banks, the draw lists' vectors | [systems/heap.md](systems/heap.md) |
| `sound.cpp`'s static sound heap (0x50000 bytes) | the sound data | [systems/sound.md](systems/sound.md) |
| VRAM | textures and texture palettes for the lower screen's 3D (managed by NitroSystem's VRAM managers), the BG and OBJ banks of both screens | [systems/rendering.md](systems/rendering.md) |
| the cartridge's backup flash | the two save slots | [systems/save-device.md](systems/save-device.md) |

Many files end in a word such as `static u32 s_unk_02107c24;` that no code reads or writes. Retail has it at the end of
the file's .bss, after the file's own variables. It is most likely a variable that a header of the SDK gave every file
that included it; the headers we have give no such word at that place, so the sources define it by hand. A mod can
ignore these words.

There is one heap and no per-scene heap: a scene's memory is returned by freeing its objects, and a scene switch
releases the scene's pool before the next one is built.

## One frame

The game runs at 30 frames a second: each frame is two V-blanks. `GameApp::run`
([systems/main-loop-and-scenes.md](systems/main-loop-and-scenes.md)):

```mermaid
sequenceDiagram
    participant Loop as GameApp::run
    participant Pool as frame pool
    participant SM as SceneManager
    participant Scene as world scene
    participant VB as V-blank handler
    Loop->>Loop: wait for the V-blank; read keys and touch
    Loop->>Loop: lid (sleep), soft reset (unless saving)
    Loop->>Pool: update
    Pool->>SM: update (switch scenes, load overlays)
    SM->>Scene: update
    Scene->>Scene: clear the draw lists; update its pools, the fades
    alt the frame so far is within 33.33 ms
        Loop->>Pool: render
        Pool->>SM: render
        SM->>Scene: render
        Scene->>Scene: pools queue sprites, cells, models; draw the three lists
        Loop->>Loop: swap the 3D buffers
    end
    Loop->>Loop: wait for the next V-blank
    VB->>VB: VRAM transfers, OAM (after a rendered frame)
    VB->>Pool: vblank (the scene's pools copy their screens to the hardware)
```

1. **Input** ([systems/input.md](systems/input.md)): the keys and the touch screen are read into globals.
2. **Update**: the frame pool's single object, the scene manager, updates the current world scene (or switches scenes);
   the scene clears its draw lists and updates its object pools in a fixed order. Systems do their work here: the player
   moves, inhabitants walk, the clock ticks, the script runs.
3. **Render** (skipped when the update ran long): the scene's pools queue what they draw, then the scene draws the
   billboard sprites, the cells and the models ([systems/rendering.md](systems/rendering.md),
   [systems/models-3d.md](systems/models-3d.md)), and the loop swaps the 3D buffers.
4. **V-blank**: the queued VRAM uploads and the OAM go to the hardware, and each pool's `vblank` pass copies the upper
   screen's prepared OAM and BG data.

## References

- [classes.md](classes.md): every class with virtual functions
- [data-files.md](data-files.md): every file of the ROM and the code that loads it
- [formats/](formats/README.md): what is in the files
