/* An item shown in the field: lying there, carried, or thrown, and what happens where it lands. */
#include "game/items/Item.hpp"

#include <nitro/fx/fx_vec.h>

#include "common/event_ids.hpp"
#include "common/game_stat_ids.hpp"
#include "common/heap.h"
#include "common/item_ids.hpp"
#include "common/map_ids.hpp"
#include "common/npc_ids.hpp"
#include "common/sound_labels.hpp"

#include "game/field/Game.hpp"
#include "game/field/ground.hpp"
#include "game/field/map3d.hpp"
#include "game/game_state/game_state.hpp"
#include "game/npcs/InhabitantManager.hpp"

#include "system/filesystem/resource_bank.hpp"
#include "system/render/effect_manager.hpp"
#include "system/render/world_to_screen.hpp"
#include "system/sound/sound.hpp"
#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/sprite.hpp"

// --------------------
// FUNCTIONS
// --------------------

Item::Item(const ItemStack &source, VecFx32 *pos, struct FieldScene *scene, u8 variant, s8 delay,
           s8 life)
    : stack(source)
{
    int i;
    int j;
    int k;
    ResourceBank *bank;

    this->scene = scene;
    carrier = 0;
    this->delay = delay;
    this->life = life;
    landed_life = 10;
    no_landing = 0;
    no_litter = 0;
    mode = ITEM_MODE_IDLE;
    ground = 0;
    this->variant = variant;
    for (i = 0; i < ARRAY_COUNT(sprites); i++)
        sprites[i] = 0;
    for (j = 0; j < ARRAY_COUNT(buffers); j++)
        for (k = 0; k < ARRAY_COUNT(buffers[j]); k++)
            buffers[j][k] = 0;
    bank = new ("Item.cpp(41)") ResourceBank("rom/pics/item/item.bin");
    load_picture(bank, stack.item_id, 0, pos);
    if (stack.item_id == ITEM_ALEXANDRITE)
        load_picture(bank, stack.item_id + 1, 1, pos);
    delete bank;
    set_pos(pos);
}

Item::~Item()
{
    int i;
    int j;
    int k;

    for (i = 0; i < ARRAY_COUNT(sprites); i++)
        CellSprite::destroy(sprites[i]);
    for (j = 0; j < ARRAY_COUNT(buffers); j++)
        for (k = 0; k < ARRAY_COUNT(buffers[j]); k++)
            delete[] buffers[j][k];
}

bool Item::update()
{
    bool not_placed;

    if (delay > 0)
        return true;

    if (life > 0) {
        life = life - 1;
        if (life <= 0)
            return false;
    }

    switch (mode) {
    case ITEM_MODE_IDLE:
    case ITEM_MODE_RAISED:
        break;
    case ITEM_MODE_FOLLOW: {
        VecFx32 *position = carrier->target_pos();
        set_xyz(position->x, position->y + FX32_CONST(12), position->z);
        break;
    }
    case ITEM_MODE_THROWN: {
        VecFx32 next = *pos();
        velocity[1] += TOSS_GRAVITY;
        VecFx32 fallen = *pos();
        fallen.y -= FX_F32_TO_FX32(velocity[1]);
        if (fallen.y <= 0) {
            next = destination;
            mode = ITEM_MODE_IDLE;
            life = landed_life;
            not_placed = true;
            if (ground != 0)
                not_placed = !ground->place_material_item(cell_index, &stack);
            if (land(not_placed))
                return false;
        } else {
            next.x += FX_F32_TO_FX32(velocity[0]);
            next.y -= FX_F32_TO_FX32(velocity[1]);
            next.z += FX_F32_TO_FX32(velocity[2]);
        }
        set_pos(&next);

        break;
    }
    }

    return true;
}

/* A raised item is drawn nearer, by four times its height. */
void Item::render()
{
    CellSprite *sprite;

    if (delay > 0) {
        delay = delay - 1;
        return;
    }
    if (stack.item_id == ITEM_ALEXANDRITE && variant != 0)
        sprite = sprites[1];
    else
        sprite = sprites[0];
    sprite->world.x = pos()->x;
    sprite->world.y = pos()->y;
    sprite->world.z = pos()->z;
    if (mode == ITEM_MODE_RAISED) {
        VecFx32 *position = pos();
        sprite->z = position->z + pos()->y * 4;
        sprite->draw_flags_set(CELL_SPRITE_NO_DEPTH_PULL);
    } else {
        sprite->z = pos()->z;
    }
    BillboardDrawList::instance()->submit(sprite);
}

void Item::load_picture(ResourceBank *bank, int item_id, int variant, VecFx32 *pos)
{
    int segment = item_id * ITEM_ICON_SEGMENTS;
    int tiles_size = bank->size(segment);
    int palette_size = bank->size(segment + 1);

    buffers[variant][0] = new ("Item.cpp(170)") u8[tiles_size];
    buffers[variant][1] = new ("Item.cpp(171)") u8[palette_size];
    bank->read(segment, tiles_size, buffers[variant][0]);
    bank->read(segment + 1, palette_size, buffers[variant][1]);
    sprites[variant] =
        item_icon_sprite_create_world(item_id, buffers[variant][0], buffers[variant][1], pos, 0, 1);
}

void Item::follow(FieldObject *carrier)
{
    this->carrier = carrier;
    mode = ITEM_MODE_FOLLOW;
}

/* Throw the item to `destination` from the carrier's place, with the first
 * TOSS_HEAD_START_FRAMES already flown. */
void Item::toss(VecFx32 *destination, int landed_life, u8 no_landing, u8 no_litter)
{
    VecFx32 point;
    int i;

    mode = ITEM_MODE_THROWN;
    this->destination = *destination;

    set_pos(carrier->pos());
    VEC_Subtract(destination, carrier->pos(), &point);

    velocity[0] = FX_FX32_TO_F32(point.x) / TOSS_FLIGHT_FRAMES;
    velocity[1] = FX_FX32_TO_F32(point.y) - TOSS_LIFT;
    velocity[2] = FX_FX32_TO_F32(point.z) / TOSS_FLIGHT_FRAMES;

    point = *carrier->pos();
    for (i = 0; i < TOSS_HEAD_START_FRAMES; i++) {
        velocity[1] += TOSS_GRAVITY;
        point.x += FX_F32_TO_FX32(velocity[0]);
        point.y -= FX_F32_TO_FX32(velocity[1]);
        point.z += FX_F32_TO_FX32(velocity[2]);
    }
    set_pos(&point);

    this->landed_life = landed_life;
    this->no_landing = no_landing;
    this->no_litter = no_litter;
}

/* Throw `stack` to `destination`, where it is put down in cell `cell_index` of `ground`. */
void Item::toss_onto(VecFx32 *destination, Ground *ground, int cell_index, ItemStack *stack,
                     u8 no_landing, u8 no_litter)
{
    VecFx32 point;
    int i;

    this->ground = ground;
    this->cell_index = cell_index;
    this->stack = *stack;
    mode = ITEM_MODE_THROWN;
    this->destination = *destination;

    set_pos(carrier->pos());
    VEC_Subtract(destination, carrier->pos(), &point);

    velocity[0] = FX_FX32_TO_F32(point.x) / TOSS_FLIGHT_FRAMES;
    velocity[1] = FX_FX32_TO_F32(point.y) - TOSS_LIFT;
    velocity[2] = FX_FX32_TO_F32(point.z) / TOSS_FLIGHT_FRAMES;

    point = *carrier->pos();
    for (i = 0; i < TOSS_HEAD_START_FRAMES; i++) {
        velocity[1] += TOSS_GRAVITY;
        point.x += FX_F32_TO_FX32(velocity[0]);
        point.y -= FX_F32_TO_FX32(velocity[1]);
        point.z += FX_F32_TO_FX32(velocity[2]);
    }
    set_pos(&point);

    this->no_landing = no_landing;
    this->no_litter = no_litter;
}

/* Draw the item as held up above the ground. */
void Item::raise()
{
    mode = ITEM_MODE_RAISED;
}

bool Item::touched()
{
    if (delay > 0)
        return false;
    return FieldObject::touched();
}

/* The item has landed. A target there that takes items (a feeder, a maker, the shipping bin)
 * gets its event; an item thrown into the goddess's spring is an offering; anything else is
 * litter. True when it fell into water and is gone. */
bool Item::land(int not_placed)
{
    Map3d *map;
    VecFx32 *position;
    EventId event_id;
    EventId screen_event;
    int x;
    int y;
    u16 screen_x;
    u16 screen_y;

    map = scene->map3d;
    if (map == 0)
        return false;
    if (no_landing != 0)
        return false;

    event_id = EVENT_NONE;
    if (map != 0) {
        if (map->type != MAP_MEADOW_AREA)
            event_id = map->target_event_id_at_point(&destination);
    }

    if ((event_id >= EVENT_CHEESE_MAKER && event_id <= EVENT_QUALITY_IMPROVER) ||
        (event_id >= EVENT_PET_FOOD_DISPENSER && event_id <= EVENT_PET_FEEDER_2) ||
        (event_id >= EVENT_FODDER_DISPENSER && event_id <= EVENT_BIRTHING_PEN_4) ||
        (event_id >= EVENT_BIRD_FEED_DISPENSER && event_id <= EVENT_INCUBATOR_4) ||
        event_id == EVENT_SUN_SPOT || event_id == EVENT_TRASH_CAN_HOUSE ||
        event_id == EVENT_TRASH_CAN_OUTDOORS || event_id == EVENT_SHIPPING_BIN ||
        event_id == EVENT_SUPPLY_SHED) {
        scene->start_event(event_id, stack.item_id, stack.count, stack.quality, stack.size,
                           stack.freshness, 0, 0);
    } else if (no_litter == 0) {
        position = pos();
        if (world_to_screen(position, &x, &y) >= 0) {
            screen_x = x;
            screen_y = y;
            screen_event = scene->map3d->target_under_screen_point(&screen_x, &screen_y, 1000, 0);
            if (screen_event == EVENT_GODDESS_OFFERING) {
                splash();
                if (GameState::instance()->inhabitant_state_get(NPC_HARVEST_GODDESS) ==
                    INHABITANT_NOT_COME) {
                    scene->start_event(EVENT_MYSTERY_OF_SPRING, 0, 0, 0, 0, 0, 0, 0);
                } else {
                    scene->start_event(screen_event, stack.item_id, stack.count, stack.quality,
                                       stack.size, stack.freshness, 0, 0);
                }
            } else if (no_litter == 0 && not_placed != 0) {
                /* Whoever minds litter on this map likes the player less for it, near or not. The
                 * statistic counts it on every map. */
                InhabitantManager::instance()->litter_penalty_apply(scene->map3d->type);
                GameState::instance()->stat_add_clamped(STAT_ITEMS_THROWN, 1);
            }
        } else if (not_placed != 0) {
            InhabitantManager::instance()->litter_penalty_apply(scene->map3d->type);
            GameState::instance()->stat_add_clamped(STAT_ITEMS_THROWN, 1);
        }
    }

    {
        VecFx32 here = *pos();
        Map3d *water_map = scene->map3d;

        /* Water is only tested here, after the litter: an item thrown into a river, a pond or
         * the sea still costs the inhabitants' friendship and counts as thrown away. */
        if (water_map->is_fishing_water_at(pos()) ||
            scene->map3d->type == MAP_RICE_FIELD_AREA && scene->ground->point_in_area(&here)) {
            splash();
            return true;
        }
    }
    return false;
}

void Item::splash()
{
    sound_play(SEQ_THROW_WATER, SOUND_VOICE_SE);
    EffectManager::instance()->spawn(EFFECT_MENTALICON_1C, pos()->x, 0, pos()->z, 2, 0, 0, 0);
}

/* Draw the item at its depth in the world, not in front of everything. */
void Item::world_depth_set()
{
    sprites[0]->draw_flags_set(CELL_SPRITE_WORLD_DEPTH);
}
