/* egg_record.cpp: the ranch's egg records, EggRecord: GameState holds the 12 (GameState::eggs). */
#include "game/animals/egg_record.hpp"

#include "common/game_stat_ids.hpp"
#include "common/item_ids.hpp"
#include "common/map_ids.hpp"

#include "game/animals/animal_record.hpp"
#include "game/game_state/game_state.hpp"
#include "game/items/item_containers.hpp"
#include "game/items/item_stack.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* A free slot. */
EggRecord::EggRecord()
{
    serial = 0xff;
    quality = 0;
    size = 0;
    freshness = ITEM_GRADE_MAX;
    x = 0;
    z = 0;
}

EggRecord::~EggRecord()
{
}

/* The egg a laying chicken leaves: its serial, its produce properties, the map and
 * the position. */
void EggRecord::init_from_animal(AnimalRecord *animal)
{
    serial_set(animal->serial);
    quality_set(animal->product_quality());
    size_set(animal->product_size());
    freshness_set(animal->product_freshness());
    map_id_set(animal->map_id);
    x_set(animal->pos_x);
    z_set(animal->pos_z);
}

/* The egg item (77) the picked-up egg becomes, with its quality, size and freshness. */
void EggRecord::build_stack(ItemStack *stack)
{
    stack->reset();
    stack->item_id = ITEM_EGG;
    stack->count = 1;
    stack->quality = quality;
    stack->size = size;
    stack->freshness = freshness;
}

/* The egg was picked up, or the day cleared the slots. */
void EggRecord::set_free()
{
    serial = 0xff;
}

bool EggRecord::is_free()
{
    return serial == 0xff;
}

/* An egg on a coop map lies on the coop variant STAT_COOP_SIZE selects. */
void EggRecord::map_resolve()
{
    MapId maps[COOP_SIZE_COUNT] = {
        /* COOP_SIZE_SMALL */ MAP_COOP_SMALL_ROOM,
        /* COOP_SIZE_MEDIUM */ MAP_COOP_MEDIUM_ROOM,
        /* COOP_SIZE_XL */ MAP_COOP_XL_ROOM,
    };
    MapId resolved;
    int id;

    resolved = MAP_NONE;
    id = map_id;
    switch (id) {
    case MAP_COOP_SMALL_ROOM:
    case MAP_COOP_MEDIUM_ROOM:
    case MAP_COOP_XL_ROOM:
        resolved = maps[GameState::instance()->stat_get(STAT_COOP_SIZE)];
        break;
    }
    if (resolved == MAP_NONE)
        return;
    map_id_set(resolved);
}

void EggRecord::serial_set(int value)
{
    serial = value;
}

void EggRecord::quality_set(int value)
{
    quality = value;
}

void EggRecord::size_set(int value)
{
    size = value;
}

void EggRecord::freshness_set(int value)
{
    freshness = value;
}

void EggRecord::map_id_set(int value)
{
    map_id = value;
}

void EggRecord::x_set(int value)
{
    x = value;
}

void EggRecord::z_set(int value)
{
    z = value;
}
