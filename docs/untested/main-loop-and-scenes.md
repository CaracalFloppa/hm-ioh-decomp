# Untested: Main loop and world scenes

What the tests of [Main loop and world scenes](../systems/main-loop-and-scenes.md) don't notice, for each source. [README.md](README.md) says how to read it.

## `src/system/scene/field_entry_scene.cpp`

| Function | What can change unnoticed |
|---|---|
| `FieldEntryScene::~FieldEntryScene` | the call to `ObjectNode::operator delete` left out |

No session enters the destructor of `FieldEntryScene`.

## `src/system/scene/scene_manager.cpp`

| Function | What can change unnoticed |
|---|---|
| `SceneManager::SceneManager` | a value not stored (3 places) |
| `SceneManager::update` | a condition reversed; a number that becomes 0; a number one higher; the number 2,116 one lower |
| `Singleton<SceneManager>::Singleton` | a value not stored |

No session enters the destructors of `SceneManager` and `Singleton<SceneManager>`.

## `src/game/field/scene_request.cpp`

- `SceneRequest::~SceneRequest()`, the version that destroys without deleting: no session enters it. Nothing calls it: the game deletes the request through its class, which takes the version that also gives the block back to its pool.

## `src/system/scene/scratch_buffer.cpp`

- there is nothing in it to change for a mutant: `scratch_buffer` only returns the area's address. The
  drawing-layers session checks that address (the start of overlay 9's area, with the field loaded).

## `src/main/global_objects.cpp`

The game never runs these three destructors. The static initializer registers them (`__register_global_object`) for the
end of the program, and only `__destroy_global_chain` calls them, which only `exit` runs. Nothing in the game reaches
`exit`: `NitroMain` never returns, `GameApp::run` ends in `OS_Halt` once the card is pulled out, `abort` sets the flag
that makes `exit` skip the chain, and the assert handler's `report` is never called (the game's asserts are compiled
out). `abort` first calls `raise` (its only caller), which calls `exit` only for a signal other than `SIGABRT` with no
handler; no handler is ever set, so `raise` returns and `abort` goes on to set the flag. The one other reader of the
chain, `FS_EndOverlay`, runs only the entries whose object (or, with none, destructor) lies in the overlay being
unloaded; these three objects and their destructors are in ARM9, below every overlay. The static initializer itself runs
before any session's first frame, so the sessions check what it built (the singletons' first state) but cannot replay
it.

No session enters the destructors of `CellVramTrans`, `GameApp` and `Singleton<CellVramTrans>`.
