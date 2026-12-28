# Untested: Animal minigames

What the tests of [Animal minigames](../systems/minigames.md) don't notice, for each source. [README.md](README.md) says how to read it.

## `src/game/minigames/minigame.cpp`

58 of 60 sampled mutants are noticed or explained.

- `Minigame::~Minigame`: the destructor skips `pool_list.clear()`. The list's own destructor clears the pools
  a moment later, after `release_gfx`, so only the order the heap frees the blocks in changes.
- Not entered: `Minigame`'s complete and deleting destructors and `Singleton<Minigame>`'s (a minigame is destroyed
  through its own deleting destructor), and the empty `pre_update` / `post_update` every minigame overrides.

| Function | What can change unnoticed |
|---|---|
| `Minigame::~Minigame` | a number one lower |

## `src/game/minigames/hand_node.cpp`

57 of 60 sampled mutants are noticed or explained.

- Not entered: `HandNode`'s complete destructor (the pool deletes nodes through the deleting one).

| Function | What can change unnoticed |
|---|---|
| `HandNode::HandNode` | a value not stored (2 places) |
| `HandNode::measure_stroke` | a value not stored |

## `src/game/minigames/nadenade_animal_node.cpp`

52 of 60 sampled mutants are noticed or explained. With each of these changes the tests
still pass:

- `NadenadeAnimalNode::NadenadeAnimalNode`: the constructor leaves `hotspot_x` unset. The first picture drawn sets it
  (the head callback). It is read before that only when the stylus is already down on the scene's first update.
- `watch_head` registers the head callback one step earlier in the drawing (NitroSystem's timing B instead of
  C); the hotspot it projects is the same in the sessions.
- Not entered: the complete destructors of `NadenadeAnimalNode` and `NadenadeAnimalPart`, and the deleting destructors of
  `NadenadeAnimalPart`, `NadenadeAnimalBody`, `NadenadeAnimalFanim` and `NadenadeAnimalCheek` (the parts are members, destroyed in
  place).

| Function | What can change unnoticed |
|---|---|
| `NadenadeAnimalBody::NadenadeAnimalBody` | a value not stored; a number one lower |
| `NadenadeAnimalNode::setup_closing` | a value not stored (2 places) |
| `NadenadeAnimalNode::update_parts` | a call left out |
| `NadenadeAnimalNode::load_model` | a number one higher |
| `NadenadeAnimalNode::place_camera` | a number one higher |

## `src/game/minigames/nadenade_closing_node.cpp`

31 of 31 reached mutants are noticed or explained.

- Not entered: `NadenadeClosingNode`'s complete destructor.

## `src/game/minigames/words_node.cpp`

| Function | What can change unnoticed |
|---|---|
| `WordsNode::~WordsNode` | the call to `ObjectNode::operator delete` left out |
| `WordsNode::enter_state` | a condition reversed; a number that becomes 0 |

No session enters `Minigame::next_step` or the destructor of `WordsNode`.

## `src/game/minigames/touch_button_node.cpp`

With each of these changes the tests still pass:

- `TouchButtonNode::TouchButtonNode`: the rectangle's vtable pointer is left unset.
- `TouchButtonNode::~TouchButtonNode`: the destructor releases the node's first word as a cell instead of its cell.
- `TouchButtonNode::~TouchButtonNode`: the destructor does not store the vtable pointer.
- `TouchButtonNode::~TouchButtonNode`: the destructor skips `cell.release()` (the cell's destructor, next,
  releases it).
- `TouchButtonNode::~TouchButtonNode`: the cell's destructor runs one byte past the cell.
- `TouchButtonNode::~TouchButtonNode`: the cell's destructor is skipped.
- `TouchButtonNode::update`: the press's inside test keeps 2 instead of 1 for a passed edge (still
  true).
- `TouchButtonNode::update`: while the stylus is down the hold test runs whether or not the button is
  held, so a press outside slid onto the button draws it pressed.
- `TouchButtonNode::update`: a release inside the button notifies even when the press began
  outside it.
- Not entered: `TouchButtonNode`'s deleting destructor and the empty `notify` (every subclass overrides it).

| Function | What can change unnoticed |
|---|---|
| `TouchButtonNode::update` | a number one higher (3 places) |

## `src/game/minigames/milk_bottle_row.cpp`

No session enters `MilkBottleArray::empty`, `MilkBottleArray::operator[]`, `MilkBottleArray::size`, `MilkBottleArray::end`,
`MilkBottleArray::begin` or the destructors of `MilkBottleArray`, `MilkBottleRow` and `FixedArray<MilkBottle>`.

## `src/game/minigames/cow_minigame.cpp`

With each of these changes the tests still pass:

- `CowMinigame::~CowMinigame`: the deleting destructor skips `release_background`; `Minigame`'s destructor
  releases the picture through the sprite's own destructor.
- `CowMinigame::next_step`: a pool the step shows keeps its old draw flag instead of being drawn.
- `next_step` sets only the first nine pools; the tenth (`SubCow`'s) keeps
  its flags from the step before.
- `CowMinigame::place_camera`: the camera's position is set on the camera one byte past its start.
- `release_background` releases the minigame's first word (its
  vtable pointer) as the picture's handle instead of the picture.
- Not entered: `CowMinigame`'s complete destructor.

| Function | What can change unnoticed |
|---|---|
| `CowMinigame::create_nodes` | a number one higher |

## `src/game/minigames/nadenade_minigame.cpp`

| Function | What can change unnoticed |
|---|---|
| `NadenadeMinigame::~NadenadeMinigame` | the call to `NadenadeMinigame::release_background` left out |
| `NadenadeMinigame::next_step` | a value not stored |
| `NadenadeMinigame::release_background` | a number that becomes 0 |
| `NadenadeMinigame::create_nodes` | a number one lower (2 places); a number that becomes 0 |

No session enters the destructor of `NadenadeMinigame`.

## `src/game/minigames/sheep_minigame.cpp`

| Function | What can change unnoticed |
|---|---|
| `SheepMinigame::SheepMinigame` | a value not stored |
| `SheepMinigame::~SheepMinigame` | the call to `SheepMinigame::release_background` left out |
| `SheepMinigame::next_step` | a value not stored |
| `SheepMinigame::place_camera` | a value not stored; a number one higher |
| `SheepMinigame::release_background` | a number that becomes 0 |
| `SheepMinigame::create_nodes` | a number one higher; the number 3,528 one higher; the number 3,528 one lower; the number 3,528 that becomes 0 |

No session enters the destructor of `SheepMinigame`.

## `src/game/minigames/milking_machine_node.cpp`

No session enters the destructor of `MilkingMachineNode`.

## `src/game/minigames/words_paw_node.cpp`

| Function | What can change unnoticed |
|---|---|
| `WordsPawNode::~WordsPawNode` | the call to `WordsPawNode::release_cell` left out; a number one higher; the call to `CellHandle::~CellHandle` left out; the call to `ObjectNode::operator delete` left out |
| `WordsPawNode::update` | a number one higher |
| `WordsPawNode::create_cell` | the call to `WordsPawNode::release_cell` left out; a number one higher |

No session enters the destructor of `WordsPawNode`.

## `src/game/minigames/cell_sprite_handles.cpp`

| Function | What can change unnoticed |
|---|---|
| `CellHandle::~CellHandle` | the call to `CellHandle::release` left out |
| `CellHandle::create` | the call to `CellHandle::release` left out; the call to `Cell::start_animation` left out; a number one higher |
| `CellHandle::release` | a number one lower; a number that becomes 0 |
| `SpriteHandle::~SpriteHandle` | the call to `SpriteHandle::release` left out |
| `SpriteHandle::create` | the call to `SpriteHandle::release` left out |
| `SpriteHandle::create_sized` | the call to `SpriteHandle::release` left out |

## `src/game/minigames/model_node.cpp`

| Function | What can change unnoticed |
|---|---|
| `ModelNode::~ModelNode` | a value not stored; the call to `ModelNode::free_model` left out; a number one lower; a number that becomes 0 |
| `ModelNode::load` | the call to `ModelNode::free_model` left out |
| `ModelNode::free_model` | a value not stored |
| `ModelAnmWrapperSlots::operator[]` | a number one higher |
| `ModelNode::set_callback` | a number one higher |
| `ModelNode::set_angle` | a number one higher |
| `ModelNode::rotate` | a number one higher |

No session enters `ModelAnmWrapperSlots::empty`, `ModelAnmWrapperSlots::operator[]`, `ModelAnmWrapperSlots::size`,
`ModelAnmWrapperSlots::end`, `ModelAnmWrapperSlots::begin` or the destructors of `ModelAnmWrapperSlots`, `ModelNode` and
`FixedArray<ModelAnmWrapper*>`.

## `src/game/minigames/cow_music_node.cpp`

| Function | What can change unnoticed |
|---|---|
| `CowMusicNode::~CowMusicNode` | the call to `CowMusicNode::free_model` left out |
| `CowMusicNode::update` | the number 65,408 one higher |
| `CowMusicNode::free_model` | the call to `CowMusicPart::free` left out |
| `CowMusicPart::~CowMusicPart` | a value not stored; the call to `ModelAnmWrapper::~ModelAnmWrapper` left out |
| `CowMusicAnim::~CowMusicAnim` | the call to `CowMusicPart::~CowMusicPart` left out |
| `CowMusicAnim::load` | the call to `ModelAnmWrapper::play` left out |
| `CowMusicAnim::play` | a value not stored |
| `CowMusicFanim::~CowMusicFanim` | the call to `CowMusicPart::~CowMusicPart` left out |
| `CowMusicFanim::load` | the call to `ModelNode::set_slot` left out; a number one higher; the call to `CowMusicPart::free` left out |

No session enters `CowMusicPart::update`, `CowMusicPart::post_update` or the destructors of `CowMusicNode`, `CowMusicPart`,
`CowMusicAnim` and `CowMusicFanim`.

## `src/game/minigames/icon_node.cpp`

| Function | What can change unnoticed |
|---|---|
| `IconNode::place` | a number one higher |
| `IconNode::update_hook` | a number one higher; a number one lower |
| `GoodIconNode::GoodIconNode` | a value not stored |
| `GoodIconNode::~GoodIconNode` | the call to `ObjectNode::operator delete` left out |
| `BadIconNode::BadIconNode` | a value not stored |
| `BadIconNode::~BadIconNode` | the call to `ObjectNode::operator delete` left out |

No session enters the destructors of `IconNode`, `GoodIconNode` and `BadIconNode`.

## `src/game/minigames/sheep_wool_node.cpp`

| Function | What can change unnoticed |
|---|---|
| `SheepWoolNode::SheepWoolNode` | a number one higher; a value not stored |
| `SheepWoolNode::~SheepWoolNode` | the call to `ObjectNode::operator delete` left out |
| `SheepWoolNode::post_update_hook` | a number one higher |
| `SheepWoolNode::reset` | a number one higher; a number one lower (2 places); a number that becomes 0; a large constant one higher; a large constant one lower |

No session enters the destructor of `SheepWoolNode`.

## `src/game/minigames/model_anm_wrapper.cpp`

| Function | What can change unnoticed |
|---|---|
| `ModelAnmWrapper::~ModelAnmWrapper` | the call to `ModelAnmWrapper::detach` left out; a condition reversed; the call to `__cxa_vec_delete` left out |
| `ModelAnmWrapper::bind_model` | the call to `ModelAnmWrapper::detach` left out; a condition reversed; a value not stored |
| `ModelAnmWrapper::detach` | a number one higher; the call to `__cxa_vec_delete` left out; a value not stored; the call to `ModelAnmChannel::release` left out |
| `ModelAnmWrapper::hold_frame` | the call to `ModelAnmWrapper::set_loop` left out |
| `ModelAnmChannel::~ModelAnmChannel` | the call to `ModelAnmChannel::release` left out |
| `ModelAnmChannel::release` | a value not stored |

No session enters `HeapArray<ModelAnmChannel>::begin`, `HeapArray<ModelAnmChannel>::end`, `HeapArray<ModelAnmChannel>::operator[]`
or the destructors of `HeapArray<ModelAnmChannel>` and `FixedArray<ModelAnmChannel>`.

## `src/game/minigames/sheep_node.cpp`

| Function | What can change unnoticed |
|---|---|
| `SheepNode::SheepNode` | a value not stored |
| `SheepNode::~SheepNode` | the call to `ObjectNode::operator delete` left out |
| `SheepNode::free_model` | the call to `ModelAnmWrapper::detach` left out (2 places) |
| `SheepNode::update_model` | a condition reversed |
| `SheepNode::target_passed` | a condition reversed (2 places); a number one lower |
| `sheep_hotspot_capture` | a number one lower |
| `sheep_ring_points_init` | a value not stored |
| `sheep_ring_points_pick` | a value not stored |
| `SheepNode::pick_run` | a value not stored |

No session enters the destructor of `SheepNode`.

## `src/game/minigames/SubCow.cpp`

| Function | What can change unnoticed |
|---|---|
| `SubCow::SubCow` | the call to `MIi_CpuCopy32` left out; the number 1,028 one higher |
| `SubCow::~SubCow` | a number that becomes 0 |
| `SubCow::vblank` | a number one lower |
| `SubCow::stream_init` | a number that becomes 0; a number one lower; a value not stored |
| `SubCow::sprites_draw` | a number one lower |
| `SubCow::progress_update` | a number one lower; a number one higher |
| `SubCow::countdown_update` | a condition reversed |
| `SubCow::update` | a number one lower |

No session enters the destructor of `SubCow`.

## `src/game/minigames/SubSheep.cpp`

**In the game:** with a number one higher in `SubSheep::SubSheep`, the outdoor sheep minigame has the colors of the night from 16:00 to 17:59, instead of the evening.

| Function | What can change unnoticed |
|---|---|
| `SubSheep::SubSheep` | the call to `gx_planes_enable_and_bg_scroll_reset` left out; a number one higher (2 places); the number 1,028 one higher |
| `SubSheep::~SubSheep` | a number one lower; the call to `SpriteScreen::~SpriteScreen` left out |
| `SubSheep::render` | a number one higher |
| `SubSheep::vblank` | a number one higher |
| `SubSheep::stream_init` | a number that becomes 0; a value not stored |
| `SubSheep::countdown_update` | a condition reversed |
| `SubSheep::progress_update` | a number one lower |

No session enters the destructor of `SubSheep`.

## `src/game/minigames/looping_effect_node.cpp`

| Function | What can change unnoticed |
|---|---|
| `LoopingEffectNode::LoopingEffectNode` | a number one higher (3 places); a value not stored |
| `OnpuNode::OnpuNode` | a value not stored |
| `OnpuNode::~OnpuNode` | the call to `ObjectNode::operator delete` left out |
| `HeartNode::HeartNode` | a value not stored |
| `HeartNode::~HeartNode` | the call to `ObjectNode::operator delete` left out |
| `KirakiraNode::KirakiraNode` | a value not stored |
| `KirakiraNode::~KirakiraNode` | the call to `ObjectNode::operator delete` left out |

No session enters the destructors of `LoopingEffectNode`, `OnpuNode`, `HeartNode` and `KirakiraNode`.

## `src/game/minigames/kemuri_node.cpp`

| Function | What can change unnoticed |
|---|---|
| `KemuriNode::~KemuriNode` | the call to `ObjectNode::operator delete` left out |
| `KemuriNode::post_update_hook` | a number one higher (2 places) |

No session enters the destructor of `KemuriNode`.

## `src/game/minigames/minigame_camera.cpp`

| Function | What can change unnoticed |
|---|---|
| `MinigameCamera::apply` | a number one higher (3 places); a value not stored (4 places); a number that becomes 0 |
| `MinigameCamera::set_target` | a value not stored (2 places) |

## `src/game/minigames/minigame_scene.cpp`

No session enters the destructor of `MinigameScene`.

## `src/game/minigames/test3d_scene.cpp`

- The game never runs this file. It belongs to the test scene (`Test3DScene`, world scene 5), and no code asks for that
  scene. Every function is untested.

## `src/game/minigames/Test3DSheepWool.cpp`

- The game never runs this file. It belongs to the test scene (`Test3DScene`, world scene 5), and no code asks for that
  scene. Every function is untested.

## `src/game/minigames/sheep_wool_model_node.cpp`

- The game never runs this file. It belongs to the test scene (`Test3DScene`, world scene 5), and no code asks for that
  scene. Every function is untested.

## `src/game/minigames/sheep_head_hide.cpp`

- The game never runs this file. It belongs to the test scene (`Test3DScene`, world scene 5), and no code asks for that
  scene. Every function is untested.

## `src/game/minigames/model_effect_node.cpp`

| Function | What can change unnoticed |
|---|---|
| `ModelEffectNode::load_model` | a number one higher |

No session enters the destructor of `ModelEffectNode`.

## `src/game/minigames/effect_node.cpp`

No session enters `EffectNode::update_hook`, `EffectNode::render_hook` or the destructor of `EffectNode`.

## `src/game/minigames/end_button_node.cpp`

| Function | What can change unnoticed |
|---|---|
| `EndButtonNode::~EndButtonNode` | the call to `ObjectNode::operator delete` left out |

## `src/game/minigames/full_screen_sprite.cpp`

| Function | What can change unnoticed |
|---|---|
| `FullScreenSprite::create` | the call to `FullScreenSprite::release` left out |
| `FullScreenSprite::~FullScreenSprite` | the call to `FullScreenSprite::release` left out; the call to `SpriteHandle::~SpriteHandle` left out |

## `src/game/minigames/paw_button_node.cpp`

| Function | What can change unnoticed |
|---|---|
| `PawButtonNode::~PawButtonNode` | the call to `ObjectNode::operator delete` left out |

## `src/game/minigames/sprite_effect_node.cpp`

| Function | What can change unnoticed |
|---|---|
| `SpriteEffectNode::~SpriteEffectNode` | the call to `SpriteHandle::release` left out; a value not stored; a number that becomes 0; the call to `SpriteHandle::~SpriteHandle` left out; a number one higher |
