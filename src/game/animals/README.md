# game/animals

The animal records and actors (AnimalActorBase, AnimalActor, dogs, critters, eggs), their behaviors and pools, and the base class of the field actors

Notes: docs/systems/animals.md.

Files ([how to read the list](../../README.md#original-files)):

- [`actor_shadow.cpp`](actor_shadow.cpp) \* — An actor's two effect sub-objects, ActorShadow (a spawned Effect) and CellShadow (an animated cell from a named container), and the animals' sprite names (game/animals/actor_shadow.hpp)
- [`animal_actor.cpp`](animal_actor.cpp) \* — The animals' actor AnimalActor (game/animals/animal_actor.hpp)
- [`animal_behavior.cpp`](animal_behavior.cpp) \* — The animal actors: their base class AnimalActorBase and its behaviors (the pose request, the scripted move, the behavior selector and the selector's behaviors), game/animals/animal_behavior.hpp
- [`animal_manager.cpp`](animal_manager.cpp) \* — The animals, eggs, critters and wild dog on the current map
- [`animal_record.cpp`](animal_record.cpp) \* — AnimalRecord, one of the player's animals: its day and night, food, health, mood, products, minigames and death; and the decks that deal the animals on a map their positions and food
- [`critter.cpp`](critter.cpp) \* — The field critters: butterflies, cicadas, fireflies, dragonflies and frogs, the AnimalActorBase actors of ANIMAL_BUTTERFLY to ANIMAL_FROG, and the behavior each drives (game/animals/critter.hpp)
- [`dog_actor.cpp`](dog_actor.cpp) \* — The dog's actor DogActor (game/animals/dog_actor.hpp)
- [`dog_actor_base.cpp`](dog_actor_base.cpp) \* — The chase base DogActorBase of the two dogs and its chase pause (game/animals/dog_actor_base.hpp)
- [`Egg.cpp`](Egg.cpp) — An egg on the field: its sprite, pool and pick-up
- [`egg_record.cpp`](egg_record.cpp) \* — The ranch's egg records, EggRecord: GameState holds the 12 (GameState::eggs)
- [`field_actor.cpp`](field_actor.cpp) \* — The field actors' base FieldActor: its constructors and destructors, the motion cells and the facing, and FieldObject::player_face_toward
- [`field_actor_step.cpp`](field_actor_step.cpp) \* — The field actors' (FieldActor) facing, effect and step helpers, the step's check against the field's cells, and the facing's animation sequence
- [`pool_base.cpp`](pool_base.cpp) \* — The slot pools' common base PoolBase
- [`script_actor.cpp`](script_actor.cpp) \* — The script-placed animal actor ScriptActor: an AnimalActorBase that starts its scripted move at once (game/animals/script_actor.hpp)
- [`script_actor_pool.cpp`](script_actor_pool.cpp) \* — ScriptActorPool, the animal actors a field script places and drives (AnimalManager::script_actors), and its slot list
- [`script_idle_actor.cpp`](script_idle_actor.cpp) \* — ScriptIdleActor, the animal actor a script places that runs the idle behavior (game/animals/script_idle_actor.hpp)
- [`wild_dog_actor.cpp`](wild_dog_actor.cpp) \* — The wild dog WildDogActor (game/animals/wild_dog_actor.hpp)
- [`wild_dog_target_pool.cpp`](wild_dog_target_pool.cpp) \* — WildDogTargetPool, the animals the wild dog may go for (AnimalManager::wild_dog_targets)

\* our name for it: the original file's is unknown.
