# Boundary audit: minigames

The checklist of the known bug classes for the files of [minigames](../systems/minigames.md). Each row is a site whose shape matches a class; its verdict is the reviewer's: `safe:` and why the value stays in range, or `bug:` and what goes wrong (the function at fault has a `BUG:` comment). A `safe:` verdict names its kind: `guarded` (the code checks), `data` (retail's data never reaches it) or `callers` (retail's callers never pass it); each `data` / `callers` one is an invariant in the system page's "For modders" section.

Classes: unsigned-sub (an unsigned subtraction compared, divided or used as an index), calendar-wrap (a date or time moved with no wrap), small-counter (an 8 / 16-bit counter with no cap), table-index (a table indexed by an unchecked value), divide (by a value that may be zero), count-index (a pointer table indexed by a value never compared with the count kept beside it), zero-wrap (an unsigned count taken down and then tested for 0: from 0 it wraps to its maximum).

## `src/game/minigames/Test3DSheepWool.cpp`

No sites.

## `src/game/minigames/cell_sprite_handles.cpp`

No sites.

## `src/game/minigames/cow_minigame.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `CowMinigame::show_icon` | table-index | `ObjectPoolEntry &entry = Minigame::instance()->pool_list.pools[pool]` | pools[pool]: pool unchecked | safe: callers: its two callers, show_good_icon and show_bad_icon, pass COW_POOL_GOOD_ICONS and COW_POOL_BAD_ICONS, pools the minigame's pool_list.assign(COW_POOL_COUNT) made |

## `src/game/minigames/cow_music_node.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `CowMusicFanim::update` | table-index | `wrapper.hold_frame(s_frames[owner->anim.index])` | s_frames[owner -> anim . index]: index unchecked | safe: guarded: anim.index is set only by CowMusicAnim::play, from 0 or a queued MilkBottleRow::speed_stage (its loop's index 0..4, or 0), inside s_frames' five entries |

## `src/game/minigames/effect_node.cpp`

No sites.

## `src/game/minigames/end_button_node.cpp`

No sites.

## `src/game/minigames/full_screen_sprite.cpp`

No sites.

## `src/game/minigames/hand_node.cpp`

No sites.

## `src/game/minigames/icon_node.cpp`

No sites.

## `src/game/minigames/kemuri_node.cpp`

No sites.

## `src/game/minigames/looping_effect_node.cpp`

No sites.

## `src/game/minigames/milk_bottle_row.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `MilkBottleRow::MilkBottleRow` | table-index | `const BottleSlot *layout = s_layouts[rand_range(0, MILK_ROW_LAYOUTS - 1)]` | s_layouts[rand_range ( 0 , MILK_ROW_LAYOUTS - 1 )]: rand_range unchecked | safe: guarded: rand_range(0, MILK_ROW_LAYOUTS - 1) is inclusive, 0..2, the three layouts |
| `BottleArrow::update` | table-index | `s32 step = s_speeds[row->speed_stage()]` | s_speeds[row -> speed_stage ( )]: speed_stage unchecked | safe: guarded: MilkBottleRow::speed_stage returns its loop's index 0..4 or 0, the five speeds |
| `MilkBottle::update` | table-index | `s32 width = s_widths[size]` | s_widths[size]: size unchecked | safe: data: size is set only by configure, from s_layouts' rows, which hold only MILK_BOTTLE_L / M / S (0..2), the three sizes |
| `MilkBottle::score` | table-index | `result = s_points[size]` | s_points[size]: size unchecked | safe: data: size is set only by configure, from s_layouts' rows, which hold only MILK_BOTTLE_L / M / S (0..2), the three sizes |
| `MilkBottle::build_frame` | table-index | `const FrameFiles &files = s_frame_files[size]` | s_frame_files[size]: size unchecked | safe: data: size is set only by configure, from s_layouts' rows, which hold only MILK_BOTTLE_L / M / S (0..2), the three sizes |
| `MilkBottle::build_bottle` | table-index | `const SpriteFiles &files = s_milk_files[size]` | s_milk_files[size]: size unchecked | safe: data: size is set only by configure, from s_layouts' rows, which hold only MILK_BOTTLE_L / M / S (0..2), the three sizes |
| `MilkBottle::build_bottle` | table-index | `bottle.create(files.tiles, files.palette, x + s_bottle_x_offsets[size], MILK_BOTTLE_Y, SCENE_UI_LAYER_MIDDLE)` | s_bottle_x_offsets[size]: size unchecked | safe: data: size is set only by configure, from s_layouts' rows, which hold only MILK_BOTTLE_L / M / S (0..2), the three sizes |

## `src/game/minigames/milking_machine_node.cpp`

No sites.

## `src/game/minigames/minigame.cpp`

No sites.

## `src/game/minigames/minigame_camera.cpp`

No sites.

## `src/game/minigames/model_anm_wrapper.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `ModelAnmWrapper::set_channel` | table-index | `channels[index].build(model, path)` | channels[index]: index unchecked | safe: callers: each caller has just had bind_model make the channels: bind sets channel 0 of one, or its loop index below count; NadenadeAnimalBody::load sets channels 0..7 of its eight (two for each of the four animations) |
| `ModelAnmWrapper::play` | table-index | `ModelAnmChannel &channel = channels[index]` | channels[index]: index unchecked | safe: callers: every caller plays a channel it bound: 0 after a bind of one or more (the effects, the sheep, the face and cheek animations), CowMusicAnim a progress stage 0..4 of its five names, NadenadeAnimalBody channel(row, intro) of a row 0..3 of its eight (two a row) |

## `src/game/minigames/model_effect_node.cpp`

No sites.

## `src/game/minigames/model_node.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `ModelNode::set_slot` | table-index | `slots[index] = anm` | slots[index]: index unchecked | safe: callers: every caller passes a MODEL_SLOT_* constant (JOINT 0, MATERIAL 2, TEXTURE_SRT 3), inside the four slots |

## `src/game/minigames/model_node_index.cpp`

No sites.

## `src/game/minigames/nadenade_animal_node.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `NadenadeAnimalNode::update_petted` | table-index | `fanim.set_frame(s_petted_frame[stage])` | s_petted_frame[stage]: stage (from progress_stage()) unchecked | safe: guarded: progress_stage returns its loop's index 0..6 (the first of the seven thresholds the progress has not passed) or 0, inside the seven-entry tables |
| `NadenadeAnimalNode::update_petted` | table-index | `cheek.set_state(s_petted_cheek[stage])` | s_petted_cheek[stage]: stage (from progress_stage()) unchecked | safe: guarded: progress_stage returns its loop's index 0..6 (the first of the seven thresholds the progress has not passed) or 0, inside the seven-entry tables |
| `NadenadeAnimalNode::setup_closing` | table-index | `body.queue(s_closing_anim[stage])` | s_closing_anim[stage]: stage (from progress_stage()) unchecked | safe: guarded: progress_stage returns its loop's index 0..6 (the first of the seven thresholds the progress has not passed) or 0, inside the seven-entry tables |
| `NadenadeAnimalNode::setup_closing` | table-index | `fanim.set_frame(s_closing_frame[stage])` | s_closing_frame[stage]: stage (from progress_stage()) unchecked | safe: guarded: progress_stage returns its loop's index 0..6 (the first of the seven thresholds the progress has not passed) or 0, inside the seven-entry tables |
| `NadenadeAnimalNode::setup_closing` | table-index | `sprites = s_ring_effects[stage]` | s_ring_effects[stage]: stage (from progress_stage()) unchecked | safe: guarded: progress_stage returns its loop's index 0..6 (the first of the seven thresholds the progress has not passed) or 0, inside the seven-entry tables |
| `NadenadeAnimalBody::has_intro` | table-index | `return intro[index]` | intro[index]: index unchecked | safe: data: its one caller, set_anim, gets row 0 (load) or a queued row, and the only queue is setup_closing's s_closing_anim entry, 1..3: inside intro's four rows |
| `NadenadeAnimalFanim::set_frame` | table-index | `wrapper.hold_frame(frames[index])` | frames[index]: index unchecked | safe: data: every caller passes 0, IDLE_LONG_FACE_FRAME or an entry of s_petted_frame / s_closing_frame, all 0..4 (IDLE_LONG_FACE_FRAME is 4, the last), inside the five frames |
| `NadenadeAnimalNode::camera_position` | table-index | `return &s_camera_positions[model_of(animal_type)]` | s_camera_positions[model_of ( animal_type )]: model_of, animal_type unchecked | safe: data: animal_type is the petted animal's AnimalRecord type (NadenadeMinigame::create_nodes passes nadenade_animal_type, which only AnimalRecord::minigame_prepare sets for petting), 0..10; model_of has a case for every one of those, each giving a model 0..8 inside the nine-entry tables; the critter types (11..17) have no record and never reach a minigame |
| `NadenadeAnimalNode::closing_camera_position` | table-index | `return &s_closing_camera_positions[model_of(animal_type)]` | s_closing_camera_positions[model_of ( animal_type )]: model_of, animal_type unchecked | safe: data: animal_type is the petted animal's AnimalRecord type (NadenadeMinigame::create_nodes passes nadenade_animal_type, which only AnimalRecord::minigame_prepare sets for petting), 0..10; model_of has a case for every one of those, each giving a model 0..8 inside the nine-entry tables; the critter types (11..17) have no record and never reach a minigame |
| `NadenadeAnimalNode::camera_target` | table-index | `return &s_camera_targets[model_of(animal_type)]` | s_camera_targets[model_of ( animal_type )]: model_of, animal_type unchecked | safe: data: animal_type is the petted animal's AnimalRecord type (NadenadeMinigame::create_nodes passes nadenade_animal_type, which only AnimalRecord::minigame_prepare sets for petting), 0..10; model_of has a case for every one of those, each giving a model 0..8 inside the nine-entry tables; the critter types (11..17) have no record and never reach a minigame |
| `NadenadeAnimalNode::ring_center` | table-index | `return &s_ring_centers[model_of(animal_type)]` | s_ring_centers[model_of ( animal_type )]: model_of, animal_type unchecked | safe: data: animal_type is the petted animal's AnimalRecord type (NadenadeMinigame::create_nodes passes nadenade_animal_type, which only AnimalRecord::minigame_prepare sets for petting), 0..10; model_of has a case for every one of those, each giving a model 0..8 inside the nine-entry tables; the critter types (11..17) have no record and never reach a minigame |
| `NadenadeAnimalNode::ring_radius` | table-index | `return s_ring_radii[model_of(animal_type)]` | s_ring_radii[model_of ( animal_type )]: model_of, animal_type unchecked | safe: data: animal_type is the petted animal's AnimalRecord type (NadenadeMinigame::create_nodes passes nadenade_animal_type, which only AnimalRecord::minigame_prepare sets for petting), 0..10; model_of has a case for every one of those, each giving a model 0..8 inside the nine-entry tables; the critter types (11..17) have no record and never reach a minigame |
| `NadenadeAnimalNode::ring_scale` | table-index | `return s_ring_scales[model_of(animal_type)]` | s_ring_scales[model_of ( animal_type )]: model_of, animal_type unchecked | safe: data: animal_type is the petted animal's AnimalRecord type (NadenadeMinigame::create_nodes passes nadenade_animal_type, which only AnimalRecord::minigame_prepare sets for petting), 0..10; model_of has a case for every one of those, each giving a model 0..8 inside the nine-entry tables; the critter types (11..17) have no record and never reach a minigame |
| `NadenadeAnimalNode::anim_path` | table-index | `char *name = s_anim_names[model_of(animal_type)][anim][!intro]` | s_anim_names[model_of ( animal_type )]: model_of, animal_type unchecked; s_anim_names[anim]: anim unchecked; s_anim_names[! intro]: intro unchecked | safe: data: animal_type is the petted animal's AnimalRecord type (NadenadeMinigame::create_nodes passes nadenade_animal_type, which only AnimalRecord::minigame_prepare sets for petting), 0..10; model_of has a case for every one of those, each giving a model 0..8 inside the nine-entry tables; the critter types (11..17) have no record and never reach a minigame; anim is NadenadeAnimalBody::load's loop index, 0..3, the four rows |
| `NadenadeAnimalNode::model_dir` | table-index | `strcat(path, s_dirs[model_of(animal_type)])` | s_dirs[model_of ( animal_type )]: model_of, animal_type unchecked | safe: data: animal_type is the petted animal's AnimalRecord type (NadenadeMinigame::create_nodes passes nadenade_animal_type, which only AnimalRecord::minigame_prepare sets for petting), 0..10; model_of has a case for every one of those, each giving a model 0..8 inside the nine-entry tables; the critter types (11..17) have no record and never reach a minigame |

## `src/game/minigames/nadenade_closing_node.cpp`

No sites.

## `src/game/minigames/nadenade_minigame.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `nadenade_effect_show` | table-index | `ObjectPoolEntry &entry = Minigame::instance()->pool_list.pools[pools[effect]]` | pools[pools [ effect ]]: effect, pools[...] (an entry) unchecked; pools[effect]: effect unchecked | safe: data: its one caller, NadenadeAnimalNode::setup_closing, passes the effect of an s_ring_effects entry, each a NADENADE_EFFECT_* (0..2) inside the three pools, which are the minigame's own |

## `src/game/minigames/paw_button_node.cpp`

No sites.

## `src/game/minigames/sheep_head_hide.cpp`

No sites.

## `src/game/minigames/sheep_minigame.cpp`

No sites.

## `src/game/minigames/sheep_node.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `sheep_run_speed` | table-index | `return scales[sheep_shear_stage(sheared)]` | scales[sheep_shear_stage ( sheared )]: sheep_shear_stage, sheared unchecked | safe: guarded: sheep_shear_stage returns 0, 1 or 2, the three stages |
| `sheep_run_frame_step` | table-index | `return steps[sheep_shear_stage(sheared)]` | steps[sheep_shear_stage ( sheared )]: sheep_shear_stage, sheared unchecked | safe: guarded: sheep_shear_stage returns 0, 1 or 2, the three stages |
| `sheep_fanim_frame` | table-index | `return frames[sheep_shear_stage(sheared)]` | frames[sheep_shear_stage ( sheared )]: sheep_shear_stage, sheared unchecked | safe: guarded: sheep_shear_stage returns 0, 1 or 2, the three stages |
| `sheep_ring_points_pick` | table-index | `*start = sheep.directions[i]` | directions[i]: i (from rand_range()) unchecked | safe: guarded: rand_range(0, 7) is inclusive, the eight directions |
| `sheep_ring_points_pick` | table-index | `*target = sheep.directions[j]` | directions[j]: j (from facing_opposite()) unchecked | safe: guarded: facing_opposite reads no table, it is (facing + 4) & 7, so j is 0..7 whatever i is |

## `src/game/minigames/sheep_wool_model_node.cpp`

No sites.

## `src/game/minigames/sheep_wool_node.cpp`

No sites.

## `src/game/minigames/sprite_effect_node.cpp`

No sites.

## `src/game/minigames/test3d_scene.cpp`

No sites.

## `src/game/minigames/touch_button_node.cpp`

No sites.

## `src/game/minigames/words_node.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `WordsNode::operator new` | table-index | `ObjectPoolEntry &entry = Minigame::instance()->pool_list.pools[pool]` | pools[pool]: pool (from current_pool()) unchecked | safe: callers: the node is made only by WordsNode::create, which sets the bank to its pool for the new and back to -1; its callers (the three minigames) pass their WORDS / END pool constants, inside each minigame's pool list |

## `src/game/minigames/words_paw_node.cpp`

No sites.

