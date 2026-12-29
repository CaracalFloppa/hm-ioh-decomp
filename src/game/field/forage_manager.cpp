/* The forage lying on the map the player is on: showing it, picking it up and breaking it. */
#include <nitro/fx/fx_vec.h>
#include <nitro/gx/gx.h>

#include "common/object_manager.hpp"
#include "common/types.h"

#include "game/development/StructureData.hpp"
#include "game/field/crop_data.hpp"
#include "game/field/forage_types.hpp"
#include "game/field/ground.hpp"
#include "game/field/map_forage_tables.hpp"
#include "game/game_state/game_state.hpp"

#include "system/render/effect_manager.hpp"
#include "system/render/world_to_screen.hpp"

/* This include comes last: the includes' order decides how the managers' instances lie in
 * memory. */
#include "game/field/forage_manager.hpp"

// --------------------
// DATA
// --------------------

template <class T> T *Singleton<T>::s_instance;

// --------------------
// CONSTANTS
// --------------------

/* What a hit loses of its strength (break_hit): only what is left does damage. A plain Axe or
 * Hammer, strength 1, does nothing to any of the three. */
#define HARDNESS_STUMP 1
#define HARDNESS_BIG_STONE 1
#define HARDNESS_ROCK 2

/* How near the stylus forage must be drawn to be the one touched, on each axis and in all, in
 * pixels. */
#define TOUCH_RANGE 32
#define TOUCH_DISTANCE 10

// --------------------
// FUNCTIONS
// --------------------

ForageManager::ForageManager()
{
}

ForageManager::~ForageManager()
{
    int i;

    if (map != MAP_NONE) {
        for (i = 0; i < map_forage_record_count(map); i++) {
            if (objects[i] != 0)
                delete objects[i];
        }
    }
}

/* Show the forage of `map`. The ranch, the rice field and everything indoors have none. */
void ForageManager::build_objects(MapId map)
{
    MapForageRecord *record;
    int i;

    take_requested = false;
    if (map > MAP_RICE_FIELD_AREA) {
        this->map = MAP_NONE;
        return;
    }
    if (map == MAP_RANCH_AREA || map == MAP_RICE_FIELD_AREA) {
        this->map = MAP_NONE;
        return;
    }
    this->map = map;
    ground_object_break_gfx_load();
    for (i = 0; i < map_forage_record_count(this->map); i++) {
        record = map_forage_record(i, this->map);
        objects[i] = 0;
        if (record->type != -1)
            objects[i] = new (g_object_manager.pool[POOL_STRUCTURE])
                Structure(record->type, record->pos.x, record->pos.y, record->pos.z);
    }
    ground_object_break_gfx_release();
}

/* Take the shown forage away. */
void ForageManager::release_objects()
{
    int i;

    if (map == MAP_NONE)
        return;
    for (i = 0; i < map_forage_record_count(map); i++) {
        if (objects[i] != 0) {
            objects[i]->release = 1;
            delete objects[i];
            objects[i] = 0;
        }
    }
    map = MAP_NONE;
}

/* The record drawn nearest the stylus, or -1. */
int ForageManager::index_at_touch(u16 *touch_x, u16 *touch_y)
{
    int best_dist = FX32_CONST(TOUCH_DISTANCE);
    int i;
    int best_index = -1;
    MapForageRecord *record;
    VecFx32 screen;
    VecFx32 touch;
    int screen_x;
    int screen_y;
    int dx;
    int dy;
    int dist;

    if (map == MAP_NONE)
        return -1;
    if (map == MAP_RANCH_AREA || map == MAP_RICE_FIELD_AREA)
        return -1;
    for (i = 0; i < map_forage_record_count(map); i++) {
        record = map_forage_record(i, map);
        /* BUG: big stones and rocks are not skipped although they cannot be picked up either:
         * one nearer the stylus wins, item_id() answers -1, and a flower or herb beside it
         * cannot be picked by touch. */
        if (record->type == -1 || record->type == FORAGE_STUMP)
            continue;
        world_to_screen(&record->pos, &screen_x, &screen_y);
        if (screen_x < 0 || screen_x > GX_LCD_SIZE_X)
            continue;
        if (screen_y < 0 || screen_y > GX_LCD_SIZE_Y)
            continue;
        dx = (s16)(screen_x - *touch_x);
        dy = (s16)(screen_y - *touch_y);
        if (dx < 0)
            dx = -dx;
        if (dx >= TOUCH_RANGE)
            continue;
        if (dy < 0)
            dy = -dy;
        if (dy >= TOUCH_RANGE)
            continue;
        screen.x = FX32_CONST(screen_x);
        screen.y = FX32_CONST(screen_y);
        screen.z = 0;
        touch.x = FX32_CONST(*touch_x);
        touch.y = FX32_CONST(*touch_y);
        touch.z = 0;
        dist = VEC_Distance(&screen, &touch);
        if (dist < best_dist) {
            best_dist = dist;
            best_index = i;
        }
    }
    return best_index;
}

VecFx32 *ForageManager::position(int index)
{
    return &map_forage_record(index, map)->pos;
}

/* What a record picks up as; -1 for an empty one, a stump, a big stone or a rock. */
int ForageManager::item_id(int index)
{
    int type;

    if (index == -1)
        return -1;
    type = map_forage_record(index, map)->type;
    if (type == -1 || type == FORAGE_STUMP || type == FORAGE_BIG_STONE || type == FORAGE_ROCK)
        return -1;
    return map_forage_type_item_id(type);
}

int ForageManager::type(int index)
{
    if (index == -1)
        return -1;
    return map_forage_record(index, map)->type;
}

/* Describe a record's item in `out`. With take_requested set, also take it: the record empties,
 * and the request is done. */
bool ForageManager::pickup(int index, ItemStack *out)
{
    int type;
    MapForageRecord *record;

    if (index == -1)
        return false;
    record = map_forage_record(index, map);
    if (objects[index] == 0)
        return false;
    type = record->type;
    if (type == -1 || type == FORAGE_STUMP || type == FORAGE_BIG_STONE || type == FORAGE_ROCK)
        return false;
    out->item_id = map_forage_type_item_id(type);
    if ((unsigned int)record->type <= FORAGE_STUMP) {
        out->quality = 0;
        out->size = 0;
        out->freshness = 0;
    } else {
        out->quality = record->quality;
        out->size = record->size;
        out->freshness = record->freshness;
    }
    out->count = 1;
    if (!take_requested)
        return false;
    MapForageRecord::clear(GameState::instance()->forage_table_at(map), index, map);
    objects[index]->release = 1;
    delete objects[index];
    objects[index] = 0;
    take_requested = false;
    return true;
}

/* The first record within 3 units of `point`, or -1. */
int ForageManager::index_near(VecFx32 *point)
{
    int i;

    for (i = 0; i < map_forage_record_count(map); i++) {
        MapForageRecord *record = map_forage_record(i, map);

        /* The first record in range wins, not the nearest, and the tools test only its type: a
         * flower listed before a rock within 3 units leaves the rock untouched by the Hammer. */
        if (record->type != -1 && VEC_Distance(point, &record->pos) < FX32_CONST(3))
            return i;
    }
    return -1;
}

/* Whether something that blocks a step lies near `point`: a stone, branch, stump, big stone or rock
 * (or one of the two night kinds that break things, which never lie on a map). Its position goes to
 * `out`. */
bool ForageManager::breakable_near(VecFx32 *point, VecFx32 *out)
{
    int i;

    for (i = 0; i < map_forage_record_count(map); i++) {
        MapForageRecord *record = map_forage_record(i, map);
        int type = record->type;
        int record_x, point_x, record_z, point_z, dx, dz;

        if (type == -1)
            continue;
        record_x = record->pos.x;
        point_x = point->x;
        record_z = record->pos.z;
        point_z = point->z;
        dx = record_x - point_x;
        dz = record_z - point_z;
        if (dx < 0)
            dx = -dx;
        if (dx >= GROUND_CELL_HALF_WIDTH)
            continue;
        if (dz < 0)
            dz = -dz;
        if (dz >= GROUND_CELL_HALF_DEPTH)
            continue;
        switch (type) {
        case FORAGE_STONE:
        case FORAGE_BRANCH:
        case FORAGE_STUMP:
        case FORAGE_BIG_STONE:
        case FORAGE_ROCK:
        case FORAGE_NIGHT_LUMBER_BREAK:
        case FORAGE_NIGHT_TREE_FELL:
            break;
        default:
            continue;
        }
        if (out != 0)
            *out = record->pos;
        return true;
    }
    return false;
}

/* Hit a record with `strength`. When it breaks, what is left of it goes to `out`, and true is
 * returned. */
bool ForageManager::break_hit(int index, int strength, ItemStack *out, int direction)
{
    bool result;
    int hardness;
    int left;
    MapForageRecord *record;
    int effect;

    if (index >= map_forage_record_count(map))
        return false;
    if (index < 0)
        return false;
    record = map_forage_record(index, map);
    if (record->type == -1)
        return false;
    switch (record->type) {
    case FORAGE_STUMP:
        hardness = HARDNESS_STUMP;
        break;
    case FORAGE_BIG_STONE:
        hardness = HARDNESS_BIG_STONE;
        break;
    case FORAGE_ROCK:
        hardness = HARDNESS_ROCK;
        break;
    default:
        hardness = 0;
        break;
    }
    if (strength - hardness < 0)
        return false;
    left = record->count - (strength - hardness);
    if (left <= 0) {
        record->count = 0;
        result = true;
    } else {
        result = false;
        record->count = left;
    }
    if (result) {
        if (record->type >= FORAGE_STONE && record->type <= FORAGE_ROCK) {
            break_object_yield(map_forage_type_crop_type(record->type), &out->item_id, &out->count);
            out->quality = 0;
            out->size = 0;
            out->freshness = 0;
        }
        effect = map_forage_type_effect(record->type);
        if (effect == EFFECT_SICKLE_SWING_GLASS) {
            EffectManager::instance()->spawn(effect, record->pos.x, record->pos.y, record->pos.z, 2,
                                             0, 0, (unsigned short)direction);
        } else {
            EffectManager::instance()->spawn(effect, record->pos.x, record->pos.y, record->pos.z, 2,
                                             0, 0, 0);
        }
        MapForageRecord::clear(GameState::instance()->forage_table_at(map), index, map);
        objects[index]->release = 1;
        delete objects[index];
        objects[index] = 0;
    }
    return result;
}
