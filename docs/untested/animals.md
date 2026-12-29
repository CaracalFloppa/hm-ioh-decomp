# Untested: Animals

What the tests of [Animals](../systems/animals.md) don't notice, for each source. [README.md](README.md) says how to read it.

## `src/game/animals/animal_record.cpp`

149 of 150 sampled mutants are noticed or explained. Sessions reach 2,641 of the 2,939 mutants that can be made; the 298 others
are in the code named here.

- The destructors of `AnimalRecord`, `AnimalPosition` and the decks (`SpawnPositionDeck`, `BirthingPenDeck`,
  `RanchGrassDeck`, `BarnFeederDeck`, `CoopFeederDeck`, `PetBinDeck`) with their bases: no session enters them, and
  the game never calls them. The records and the decks last as long as the game.
- `begin`, `end`, `empty`, `size` and the constant `operator[]` of the decks' lists, and the empty `fill_entries` of
  `IdDeck`: no session enters them. They are there for the classes' virtual tables.
- `AnimalRecord::class_title_get()`, `food_position_get(VecFx32*)` and `animal_home_map(int)`, the answer for a type
  or a feeder that does not exist: never runs.

**In the game:** with a number that becomes 0 in `AnimalRecord::set_outdoor_time`, an animal that was outdoors for 1 to 3 hours in rain, drizzle or snow gets a different friendship, and the save keeps it.

| Function | What can change unnoticed |
|---|---|
| `AnimalRecord::reset_status` | a number one higher |
| `AnimalRecord::set_outdoor_time` | a number that becomes 0 |

## `src/game/animals/pool_base.cpp`

No behavior to test: the constructor's vtable store is overwritten by each pool's constructor,
and the destructors are empty.

## `src/ui/assets_book/SubAnimal.cpp`

| Function | What can change unnoticed |
|---|---|
| `SubAnimal::SubAnimal` | the call to `SpriteScreen::SpriteScreen` left out; a value not stored (2 places) |
| `SubAnimal::~SubAnimal` | a number one lower |
| `SubAnimal::render` | a number one lower |
| `SubAnimal::vblank` | a condition reversed |
| `SubAnimal::icon_streams_load` | a number that becomes 0; a value not stored; a number one lower |

No session enters the destructor of `SubAnimal`.

## `src/game/animals/animal_manager.cpp`

145 of 150 sampled mutants are noticed or explained. Sessions reach 1,111 of the 1,162 mutants that can be made; the 51 others
are in the code named here.

- `AnimalManager::AnimalManager`: the count of frames before the next butterfly or frog sound starts at 0; no check looks right after power-on.
- `AnimalManager::spawn_critters`: the question whether there was room for one more butterfly; no session fills all places.
- The destructors of `AnimalManager`, `FixedList<long, 27>`, `Singleton<AnimalManager>` and `FixedArray<long>`: no session
  enters them, and the game never calls them. The one manager is a global that lives as long as the game.
- `begin`, `end` and `empty` of `FixedList<long, 27>`: no session enters them. The code uses the list by its index; these
  are there for the class's virtual table.

| Function | What can change unnoticed |
|---|---|
| `AnimalManager::animals_push_stop` | a value not stored (2 places) |
| `AnimalManager::touched_egg_pick_up` | a number that becomes 0; a value not stored |

## `src/game/animals/wild_dog_target_pool.cpp`

| Function | What can change unnoticed |
|---|---|
| `WildDogTargetPool::WildDogTargetPool` | the call to `PoolBase::PoolBase` left out; a value not stored; a number one higher |
| `WildDogTargetPool::insert` | a number one higher |
| `WildDogTargetPool::random_actor` | a condition reversed (2 places) |

No session enters `empty`, `operator[]` and `size` of `FixedList<Slot<AnimalActorBase>, 24>`, its destructors, or those of
`WildDogTargetPool`.

## `src/game/animals/script_actor_pool.cpp`

| Function | What can change unnoticed |
|---|---|
| `FixedList<Slot<AnimalActorBase>, 16>::end` | a number one higher |
| `ScriptActorPool::release_all` | a number that becomes 0 |
| `ScriptActorPool::set_target_x` | a number one higher |
| `ScriptActorPool::set_target_z` | a number one higher |
| `ScriptActorPool::insert` | a number one higher |
| `ScriptActorPool::remove` | a condition reversed; a number one higher |
| `ActorMaker<ScriptActor>::make` | the call to `ActorMove::activate` left out |
| `int ScriptActorPool::create<ScriptIdleActor>` | a condition reversed |

No session enters `ScriptActorPool::set_type`, `ScriptActorPool::set_pose`, `ScriptActorPool::set_facing`,
`ScriptActorPool::face_point`, `ScriptActorPool::icon_show`, `ScriptActorPool::icon_clear`, `ScriptActorPool::effect_alive`,
`FixedList<Slot<AnimalActorBase>, 16>::empty` or the destructors of `FixedList<Slot<AnimalActorBase>, 16>`, `Slot<AnimalActorBase>`,
`ScriptActorPool` and `FixedArray<Slot<AnimalActorBase> >`.

## `src/game/animals/script_actor.cpp`

| Function | What can change unnoticed |
|---|---|
| `ScriptActor::ScriptActor` | a number one higher |

No session enters the destructor of `ScriptActor`.

## `src/game/animals/script_idle_actor.cpp`

No session enters the destructor of `ScriptIdleActor`.

## `src/game/animals/animal_actor.cpp`

59 of 60 sampled mutants are noticed or explained. Sessions reach 748 of the 768 mutants that can be made; the 20 others are
in the code named here.

- `AnimalActor::walk_step`: a pushed cow looks 1.3 units ahead; with 1/4096 of a unit more no check sees it.
- `AnimalActor::~AnimalActor`: which part of the actor the follow behavior's destructor is given; no check sees it.
- `AnimalActor::~AnimalActor()`, the form for an object that is no actor of the pool: no session enters it, and the
  game never calls it. An actor is always deleted through its pool.
- `AnimalActor::door_transfer()`, a chick or a chicken at the coop's door: never runs. `can_be_pushed` has turned both
  away before; they are carried in.

## `src/game/animals/animal_behavior.cpp`

148 of 150 sampled mutants are noticed or explained. Sessions reach 2,223 of the 2,345 mutants that can be made; the 122 others
are in the code named here.

- `AnimalActorBase::~AnimalActorBase`: an animal without a record that leaves the field asks no record whether it is held; no check sees it.
- `AnimalActorBase::hears_bell`: no animal hears the bell on a field without the farmer; no session has such a field.
- `AnimalPose::AnimalPose`: a new animal's step length starts at 0; no check sees it.
- `FixedPtrSet<AnimalActorBase, 8>::clear`: the last place of the walking animals' list is emptied too; no check sees it.
- The destructors of the behaviors, the pose, the move, the selector, `RegionBox`, and the two registries of walking
  and following animals: no session enters the forms that free memory, and the game never calls them. These objects
  are parts of an actor or globals.
- `AnimalActorBase::~AnimalActorBase()`, two of its three forms: no session enters them. Every actor is of a derived
  class, whose destructor calls the third.
- `begin`, `end`, `empty`, `size` and the constant `operator[]` of `FixedList<AnimalBehavior*, 4>` and `FixedPtrSet`: no session
  enters them. They are there for the classes' virtual tables.
- The defaults of `AnimalBehavior` (`update`, `start`, `stop`) and of `AnimalActorBase` (`walk_step`, `bell_answer`,
  `approach_arrived`, `vblank`): no session enters them. Each actor that is asked has its own.

| Function | What can change unnoticed |
|---|---|
| `AnimalActorBase::held_draw_update` | the call to `ActorShadow::show` left out |
| `AnimalFollowBehavior::update` | the call to `VEC_Add` left out |
| `AnimalPose::step_pending` | a condition reversed |

## `src/game/animals/field_actor.cpp`

| Function | What can change unnoticed |
|---|---|
| `FieldActor::FieldActor` | a value not stored (4 places) |
| `FieldActor::~FieldActor` | a value not stored; the call to `MotionCellSet::release` left out; the call to `MotionCellSet::~MotionCellSet` left out |
| `FieldActor::face_player` | a number one higher |
| `FieldObject::player_face_toward` | a number one higher |

No session enters `FieldActor::cellset_create_from_array` or the destructor of `FieldActor`.

## `src/game/animals/critter.cpp`

| Function | What can change unnoticed |
|---|---|
| `ButterflyBehavior::ButterflyBehavior` | the call to `ButterflyBehavior::last_position_store` left out |
| `ButterflyBehavior::target_clear` | a value not stored |
| `CicadaBehavior::update` | a number one higher |
| `FireflyBehavior::FireflyBehavior` | a number that becomes 0; the call to `FieldActor::current_cell_sequence_set` left out |
| `FireflyBehavior::update` | a number one higher |
| `Frog::~Frog` | a number that becomes 0 |
| `FireflyBehavior::fly_step` | a value not stored (2 places) |
| `ButterflyBehavior::update` | a number one higher |

No session enters `ButterflyBehavior::stop`, `CicadaBehavior::stop`, `FireflyBehavior::stop`, `DragonflyBehavior::stop`,
`FrogBehavior::stop` or the destructors of `Butterfly`, `ButterflyBehavior`, `Cicada`, `CicadaBehavior`, `Firefly`,
`FireflyBehavior`, `Dragonfly`, `DragonflyBehavior`, `Frog` and `FrogBehavior`.

## `src/game/animals/dog_actor.cpp`

| Function | What can change unnoticed |
|---|---|
| `DogActor::~DogActor` | the call to `AnimalFollowBehavior::~AnimalFollowBehavior` left out; the call to `AnimalIdleBehavior::~AnimalIdleBehavior` left out |
| `DogActor::approach_arrived` | the call to `DogActorBase::chase_target_set` left out |
| `DogActor::walk_step` | the call to `AnimalPose::step_distance_set` left out |
| `DogActor::let_go` | the call to `AnimalActorBase::call_play` left out; a value not stored; a number one higher |
| `DogActor::chase_start` | the call to `DogActorBase::hunting_set` left out; the call to `DogActor::selector_mode_set` left out |
| `DogActor::chase_missed` | a number one lower |
| `DogActor::target_reached` | a number one higher; a condition reversed |

No session enters `DogActor::action_handler`, `DogActor::medicine` or the destructor of `DogActor`.

## `src/game/animals/dog_actor_base.cpp`

| Function | What can change unnoticed |
|---|---|
| `DogActorBase::DogActorBase` | a number one higher |
| `DogActorBase::~DogActorBase` | a number one lower; a number that becomes 0 |
| `DogActorBase::chase_target_set` | a number one higher |
| `DogActorBase::attack_target` | the call to `FieldActor::face_point` left out; a number one higher |
| `DogActorBase::target_reached` | a condition reversed; a number that becomes 0; a number one higher |

No session enters the destructors of `DogActorBase` and `DogChasePause`.

## `src/game/animals/wild_dog_actor.cpp`

| Function | What can change unnoticed |
|---|---|
| `WildDogActor::~WildDogActor` | a number one higher |
| `WildDogActor::approach_arrived` | a condition reversed |
| `WildDogActor::chase_start` | the call to `DogActorBase::chase_target_set` left out |
| `WildDogActor::target_reached` | a number one higher |

No session enters the destructor of `WildDogActor`.

## `src/game/animals/Egg.cpp`

| Function | What can change unnoticed |
|---|---|
| `Egg::render` | a number one higher |
| `Egg::load` | the call to `Egg::free` left out; a number that becomes 0 (3 places); a number one higher (3 places); the call to `MIi_CpuClearFast` left out; the call to `strncat` left out |
| `Egg::free` | a number one higher |

No session enters the destructor of `Egg`.

## `src/game/animals/egg_record.cpp`

| Function | What can change unnoticed |
|---|---|
| `EggRecord::init_from_animal` | the call to `EggRecord::freshness_set` left out |
| `EggRecord::build_stack` | the call to `ItemStack::reset` left out |
| `EggRecord::map_resolve` | a number one lower |

No session enters the destructor of `EggRecord`.
