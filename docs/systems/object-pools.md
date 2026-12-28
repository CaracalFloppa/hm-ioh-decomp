# Objects, pools and lists

Everything that moves or shows itself in the game is an object that is updated and drawn once a frame: the player, a
crop, a falling leaf, a window. There can be many of a kind and they come and go all the time, so each kind has a
**pool**, a row of blocks made in advance. Two other ways to keep objects are described here too: lists in order of a
key, and the objects of which there is only one.

## Pools

An `ObjectNode` is an object that lives in an `ObjectPool`. It has three functions, and the pool calls them for each of
its objects in turn:

| Function | When | Does |
|---|---|---|
| `update()` | first in a frame | moves the object on; answers false when the object is finished |
| `render()` | after all updates | says what is to be drawn |
| `vblank()` | while the screen isn't being drawn | copies prepared pictures to the hardware |

`new (pool) Item(...)` takes a free block and puts the object at the end of the pool's row. **In a full pool it gives
0.** The most recently freed block is used first. All blocks of a pool have one size, so a pool serves one class or a
few similar ones.

An object is never deleted in the middle of a frame. It is marked (`release`, set when its `update` answers false or
when the pool is told `release_all`), and the pool's next update deletes it. In between it is still drawn.

| Pools | Owner |
|---|---|
| one block for the `SceneManager` | `GameApp`: the frame loop runs this pool, and with it everything else ([main loop](main-loop-and-scenes.md)) |
| one block for the scene that runs | `SceneManager` |
| `g_object_manager`, 58 pools (`ObjectPoolId`) | the field, which makes them and runs them in a fixed order ([field](field.md)), and the Wi-Fi game |
| an `ObjectPoolList`, made from a table of sizes | the minigames, where a table says for each step which pools are updated and which are only drawn ([minigames](minigames.md)) |

## Lists in order

`ManageList` keeps its objects in order of a key, lowest first; among equal keys the newest comes first. Its objects
(`ManageListNode`) come from the [heap](heap.md). `deactivate()` marks one, and `remove_inactive` deletes the marked
ones.

| List | Of | Key |
|---|---|---|
| `TouchManager` | what can be touched on a screen ([input](input.md)) | which comes first under the stylus |
| `FontManager` | pieces of text ([text and fonts](text-and-fonts.md)) | the depth |
| `XbbArcManager` | loaded pictures ([files and archives](files-and-archives.md)) | the segment number, plus 1 |

## The only one of its kind

A class made from `Singleton<T>` has one object, `T::instance()`. `src/main/global_objects.cpp` defines them, and they
are built in the order of that file before the program's main function runs: the drawing lists, `InhabitantManager`,
`AnimalManager`, `GameState`, `EffectManager`, `MessageManager`, `ItemDataBase`, `FishDataBase`, `ForageManager`,
`FriendRoster`, `FadeOverlay` and `RecordsObject`. `SceneManager` is one too, but it is built later, in its pool.

## Edges

- An object made during an update is updated in that same frame.
- An `ObjectNode` that is not made with `new (pool)` still joins a pool: the one that was used last.
- In an `ObjectPoolList` a pool that isn't updated is drawn only if its step says so, and gets no V-blank pass.

## For modders

- Test what `new (pool)` gives. Much of the code doesn't, because its pools never fill up.
- A class with more data needs bigger blocks: they are usually `sizeof` the class, but the unused
  `POOL_UNK_16`, `POOL_UNK_1A`, `POOL_UNK_1B` and `POOL_UNK_1F` have a plain number in `FieldScene`'s constructor.
- A key of a `ManageList` stays below 0xFFFF, the key of the list's end. An object with that key is never reached
  again.

## The code

Start with `ObjectPool::update`.

| File | What |
|---|---|
| `src/system/objects/object_node.cpp` | `ObjectNode`, `ObjectPool` |
| `src/system/objects/object_pool_list.cpp` | `ObjectPoolList`, `ObjectPoolEntry` |
| `src/system/objects/ManageList.cpp` | `ManageList`, `ManageListNode` |
| `common/include/common/singleton.h` | `Singleton<T>` |
| `common/include/common/object_manager.hpp` | `g_object_manager` and the names of its pools |
