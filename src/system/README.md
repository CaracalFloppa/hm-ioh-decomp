# system

The engine services the game is built on, one folder per service

Folders:

- [`debug/`](debug/) The assert handler with its screen, and the debug print layer, which is empty
- [`filesystem/`](filesystem/) ROM files, archives, the reader of XBB files, the resource caches and banks, the file cache
- [`heap/`](heap/) The heap allocator (memory_manager.c, Memory.cpp)
- [`input/`](input/) Keys and the touch screen: the pad / touch reader and TouchManager with its rows
- [`math/`](math/) The game's random numbers and geometry helpers
- [`objects/`](objects/) The object manager: ManageList, the pool object base ObjectNode, ObjectPoolList
- [`render/`](render/) 3D and display: model.cpp (models and the model list), effects, light, the GX display set-up, the cell draw list and its renderer, world-to-screen
- [`save/`](save/) The CARD backup device and the save slots
- [`scene/`](scene/) World scenes: the scene manager, the scene before the field and the scratch buffer
- [`sound/`](sound/) The sound layer over NNS_Snd
- [`sprite/`](sprite/) 2D: cells, sprites, the OBJ stream engine, fades
- [`text/`](text/) Messages, fonts, text boxes and the message choice box (MsgSelect)
