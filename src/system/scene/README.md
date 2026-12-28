# system/scene

World scenes: the scene manager, the scene before the field and the scratch buffer

Notes: docs/systems/main-loop-and-scenes.md.

Files ([how to read the list](../../README.md#original-files)):

- [`field_entry_scene.cpp`](field_entry_scene.cpp) \* — FieldEntryScene, the scene before the field: it only requests WORLD_SCENE_FIELD.
- [`scene_manager.cpp`](scene_manager.cpp) \* — The world scene manager, SceneManager (system/scene/scene_manager.hpp), and its Singleton<SceneManager> functions
- [`scratch_buffer.cpp`](scratch_buffer.cpp) \* — The scratch area and its accessor

\* our name for it: the original file's is unknown.
