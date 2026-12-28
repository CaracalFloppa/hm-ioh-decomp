# Untested: 3D models and drawing

What the tests of [3D models and drawing](../systems/models-3d.md) don't notice, for each source. [README.md](README.md) says how to read it.

## `src/system/sprite/cell.cpp`

| Function | What can change unnoticed |
|---|---|
| `cell_create_files_transfer` | a number that becomes 0; a number one lower (2 places); a value not stored |
| `cell_create_files` | a number one higher (2 places); a value not stored |
| `Cell::release` | a value not stored; a condition reversed (3 places); a number one higher; the call to `operator delete` left out (2 places) |
| `cell_create_data_animated` | a value not stored |

No session enters `cell_create_data`.

## `src/system/sprite/cellVramTrans.cpp`

| Function | What can change unnoticed |
|---|---|
| `CellVramTrans::CellVramTrans` | a value not stored; a number one higher |
| `CellVramTrans::flush` | a number one higher (2 places) |

No session enters the destructors of `CellVramTrans` and `Singleton<CellVramTrans>`.

## `src/system/sprite/sprite.cpp`

- `BillboardDrawList::~BillboardDrawList()` and `Singleton<BillboardDrawList>::~Singleton()`: the game's only list is a global
  object, and the program never ends.

| Function | What can change unnoticed |
|---|---|
| `BillboardDrawList::draw_sprite` | the number 1,434 one higher; the number 1,843 one lower |
| `sprite_create_world_files` | the call to `NNS_G3dWorldPosToScrPos` left out; a number one higher |
| `std::__vec_deleter<unsigned long, std::allocator<unsigned long> >::reallocate_copy` | the call to `Metrowerks::details::compressed_pair_imp<unsigned long, std::allocator<unsigned long>, 2>::compressed_pair_imp` left out |
| `std::__vec_deleter<unsigned long, std::allocator<unsigned long> >::~__vec_deleter` | a condition reversed |
| `item_icon_sprite_create_world` | a value not stored |

## `src/system/render/model.cpp`

| Function | What can change unnoticed |
|---|---|
| `ModelList::push_if_visible` | a number that becomes 0; the number 12,481 one higher; the number 12,481 one lower; the number 12,481 that becomes 0 |
| `ModelInstance::reset` | a value not stored |
| `model_load_file` | the call to `DC_FlushRange` left out; a value not stored |
| `model_load_anm_file` | the call to `File::close` left out |

No session enters `model_attach_anm_file` or the destructors of `ModelList` and `Singleton<ModelList>`.
