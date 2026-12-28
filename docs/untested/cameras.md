# Untested: Cameras

What the tests of [Cameras](../systems/cameras.md) don't notice, for each source. [README.md](README.md) says how to read it.

## `src/game/field/Game.cpp`

150 of 150 sampled mutants are noticed or explained (of 2,438 reached; 51 of its 2,489 mutants are in code no session runs).

- Not entered: `FieldScene`'s other destructors.

| Function | What can change unnoticed |
|---|---|
| `FieldScene::music_apply` | the call to `sound_heap_restore_state` left out; the call to `sound_load_sequence` left out |

## `src/game/field/scene_camera.cpp`

| Function | What can change unnoticed |
|---|---|
| `SceneCamera::SceneCamera` | the call to `MTX_OrthoW` left out |
| `SceneCamera::update` | a value not stored; a number one higher |
| `SceneCamera::render` | a large constant one lower |
| `SceneCamera::move_to` | a large constant one lower; a large constant one higher |
| `SceneCamera::shake` | the call to `_fgr` left out; a number one lower; a large constant one higher; a large constant one lower (2 places) |
| `SceneCamera::~SceneCamera` | the call to `ObjectNode::operator delete` left out |

No session enters the destructor of `SceneCamera`.
