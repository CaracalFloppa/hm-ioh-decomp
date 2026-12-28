/* animal_manager.hpp: AnimalManager (animal_manager.cpp), the animals, eggs, critters and wild dog
 * on the current map, and its two pools. Also the pools' layouts. */
#ifndef IOH_ANIMAL_MANAGER_HPP
#define IOH_ANIMAL_MANAGER_HPP

#include "common/singleton.h"

#include "common/event_ids.hpp"
#include "common/fixed_array.hpp"
#include "common/fx.hpp"
#include "common/types.h"

#include "game/animals/script_actor_pool.hpp"
#include "game/animals/slot_functors.hpp"
#include "game/animals/slot_pool.hpp"
#include "game/animals/wild_dog_target_pool.hpp"

struct AnimalRecord;
struct FieldScene;
class RegionBox;
struct ItemStack;
class DogActor;
class WildDogActor;
struct Egg;

#define ANIMAL_CELL_COUNT 27 /* the ranch's animals (ANIMAL_RECORD_COUNT) and the wild dog */

/* The ground cells animals stand on: rebuilt every frame from their positions, -1 = free. */
class AnimalCellList : public FixedArray<s32>
{
  public:
    virtual bool empty() const
    {
        return false;
    }
    virtual s32 *end()
    {
        return entries + ARRAY_COUNT(entries);
    }
    virtual const s32 *end() const
    {
        return entries + ARRAY_COUNT(entries);
    }
    virtual s32 *begin()
    {
        return entries;
    }
    virtual const s32 *begin() const
    {
        return entries;
    }
    virtual u32 size() const;
    virtual s32 &operator[](u32 i);
    virtual const s32 &operator[](u32 i) const;

    s32 entries[ANIMAL_CELL_COUNT];
};
IOH_CHECK_SIZE(AnimalCellList, 0x70);

/* The animals on the field: the one global object, a Singleton<AnimalManager> built at
 * startup. The field scene sets it up for a map (setup), ticks it and closes it. */
class AnimalManager : public Singleton<AnimalManager>
{
  public:
    AnimalManager();
    virtual ~AnimalManager();
    void scene_set(FieldScene *scene);
    void setup(int map_id); /* spawn map `map_id`'s animals */
    void close();           /* release them */
    void tick();
    bool has_animal_on_cell(int index) const; /* an animal stands on ground cell `index` */
    bool dog_chase_ready();
    void touched_egg_find();                    /* remembers the egg under the stylus */
    bool touched_egg_pick_up(ItemStack *stack); /* pick the touched egg up */
    void animal_cells_rebuild();
    void animal_cell_add(int index);
    void animal_cells_clear();
    void dogs_update();
    void
    wild_dog_night_update(); /* every frame: 0:00-5:59 sends a hunting wild dog away and disarms
                              it, 20:00 rolls the night once */
    void wild_dog_target_pick();
    void wild_dog_state_save();
    void dog_chase_update();                /* sends the dog after the wild dog, or calls it off */
    void spawn_actor(AnimalRecord *record); /* one animal's actor */
    void spawn_critters(int map_id);
    void spawn_wild_dog_at_entrance();
    void spawn_wild_dog();
    void spawn_eggs(int map_id); /* an Egg per laid egg on map `map_id` */
    int critter_sound_play(int stream, int guard_frames);
    void sound_guard_tick();

    /* The player's scans of the animals (Player's tool uses, its walk and touch polls). */
    bool animal_touch_poll(RegionBox *unused);
    bool animals_brush_in_box(RegionBox *box, bool sweep);
    bool animals_milk_in_box(RegionBox *box, bool sweep);
    bool animals_shear_in_box(RegionBox *box, bool sweep);
    bool animals_miracle_potion_in_box(RegionBox *box);
    bool animals_medicine_in_box(RegionBox *box);
    bool animals_call_by_bell(RegionBox *unused);
    bool animals_tool_hit_in_box(RegionBox *box, bool charged);
    int animals_push_in_box(const RegionBox &box, VecFx32 *step);
    int animals_push_stop();
    bool tool_sweep_finish(int minigame, EventId event);
    static const VecFx32 *wild_dog_entrance_random();
    static const VecFx32 *wild_dog_ranch_position_random(); /* the 20:00 visit */
    static u32 largest_actor_block_size();

    ScriptActorPool script_actors;      /* the animals a field script is moving */
    WildDogTargetPool wild_dog_targets; /* the animals the wild dog may go for */
    FieldScene *scene;
    DogActor *dog;          /* the player's dog, while it is on this map */
    WildDogActor *wild_dog; /* the wild dog, while it is on this map */
    Egg *touched_egg;       /* the egg under the stylus (touched_egg_find) */
    u32 actor_block_size;   /* the largest animal actor's size: the pool's block size */
    AnimalCellList animal_cells;
    s32 sound_guard_frames;     /* critter_sound_play / sound_guard_tick */
    bool wild_dog_night_rolled; /* tonight's visit is decided (wild_dog_night_update) */
};
IOH_CHECK_OFFSET(AnimalManager, script_actors, 0x004);
IOH_CHECK_OFFSET(AnimalManager, wild_dog_targets, 0x08C);
IOH_CHECK_OFFSET(AnimalManager, scene, 0x154);
IOH_CHECK_OFFSET(AnimalManager, touched_egg, 0x160);
IOH_CHECK_OFFSET(AnimalManager, animal_cells, 0x168);
IOH_CHECK_OFFSET(AnimalManager, sound_guard_frames, 0x1D8);
IOH_CHECK_OFFSET(AnimalManager, wild_dog_night_rolled, 0x1DC);
IOH_CHECK_SIZE(AnimalManager, 0x1E0);

#endif
