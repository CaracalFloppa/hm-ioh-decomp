/* What stands on a ground cell, on screen. */
#include "game/field/ground_object.hpp"

#include <nitro/fx/fx_vec.h>
#include <nitro/gx/gx.h>

#include "game/field/crop_data.hpp"
#include "game/field/ground.hpp"

#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/sprite.hpp"

// --------------------
// DATA
// --------------------

static char ore_stone_ncbr_path[] = "rom/pics/GROUND_OBJECT/ORE_STONE.NCBR";
static char ore_stone_nclr_path[] = "rom/pics/GROUND_OBJECT/ORE_STONE.NCLR";

/* The ground whose cells the objects show. */
static Ground *s_ground;

// --------------------
// FUNCTIONS
// --------------------

void GroundObject::set_context(Ground *context)
{
    s_ground = context;
}

/* Make the sprites of what the cell holds at its stage. A crop past its last stage is a dead
 * one, except for a picked mushroom log. */
GroundObject::GroundObject(int x, int y, int z, int index, MapId map)
{
    int type;
    signed char shown_stage;
    int i;

    this->map = map;
    this->index = (unsigned short)index;
    done = false;

    set_xyz(x, y, z);
    for (i = 0; i < ARRAY_COUNT(sprites); i++)
        sprites[i] = 0;

    type = s_ground->cell_type(this->index);
    shown_stage = s_ground->cell_stage(this->index);

    if (crop_type_is_mine_rock(type)) {
        mine_rock_sprite_create();
    } else if (crop_type_is_break_object(type)) {
        break_object_sprite_create(type);
    } else if (crop_type_is_fruit(type)) {
        fruit_sprite_create(type, shown_stage);
    } else if (shown_stage == 0) {
        if (type == CROP_RICE) {
            sprites[0] = rice_seed_sprite_create(pos());
        } else if (!crop_type_is_mushroom(type)) {
            sprites[0] = seed_sprite_create(pos());
        }
    } else if (shown_stage > crop_max_stage(type)) {
        if (type == CROP_RICE) {
            sprites[0] = dead_rice_sprite_create(pos());
        } else if (!crop_type_is_mushroom(type)) {
            sprites[0] = dead_crop_sprite_create(pos());
        } else if (shown_stage == MUSHROOM_STAGE_REGROW) {
            crop_sprites_create(type, MUSHROOM_STAGE_SPROUT_2);
        }
    } else {
        crop_sprites_create(type, shown_stage);
    }
}

GroundObject::~GroundObject()
{
    sprite_release();
}

bool GroundObject::update()
{
    return !done;
}

/* Draw the sprites at the cell's place on screen. A crop's foot is 8 pixels below the cell's
 * middle; a 2x2 object stands half a cell to the right, between its two columns. */
void GroundObject::render()
{
    int type;
    int z;
    int i;

    if (done)
        return;

    type = s_ground->cell_type(index);

    for (i = 0; i < ARRAY_COUNT(sprites); i++) {
        if (sprites[i] == 0)
            continue;

        if (s_ground->screen_position(index)->x < -GROUND_OBJECT_MARGIN_BEFORE)
            continue;
        if (s_ground->screen_position(index)->x > GX_LCD_SIZE_X + GROUND_OBJECT_MARGIN_AFTER)
            continue;
        if (s_ground->screen_position(index)->y < -GROUND_OBJECT_MARGIN_BEFORE)
            continue;
        if (s_ground->screen_position(index)->y > GX_LCD_SIZE_Y + GROUND_OBJECT_MARGIN_AFTER)
            continue;

        sprites[i]->rect.x = s_ground->screen_position(index)->x;
        sprites[i]->rect.y = s_ground->screen_position(index)->y;

        if (s_ground->cell_attr(index) & FIELD_ATTR_WITHERED) {
            sprites[i]->rect.y += 8;
            sprites[i]->rect.y -= sprites[i]->draw_size_y >> 1;
        } else if (!crop_type_is_fruit(type)) {
            if (!crop_type_is_break_object(type) && !crop_type_is_mine_rock(type)) {
                sprites[i]->rect.y += 8;
                sprites[i]->rect.y -= sprites[i]->draw_size_y >> 1;
            } else if (crop_type_is_2x2(s_ground->cell_type(index))) {
                sprites[i]->rect.x += 12;
            }
        }

        z = s_ground->cell_position(index)->z - FX32_CONST(2);
        if (s_ground->cell_stage(index) == 0) {
            z -= FX32_CONST(5);
        } else if (crop_type_is_fruit_tree(s_ground->cell_type(index))) {
            z -= FX32_ONE;
        } else if (crop_type_is_mushroom(s_ground->cell_type(index))) {
            z = s_ground->cell_position(index)->z;
            sprites[i]->world.z = s_ground->cell_position(index)->z;
        }

        sprites[i]->set_z(z);
        if (i != 0)
            sprites[i]->set_z(z + FX32_ONE);
        if (type == CROP_GRASS)
            sprites[i]->set_z(z + FX32_CONST(1.5));
        sprites[i]->draw_flags_set(CELL_SPRITE_LIT_BRIGHT);
        sprites[i]->draw_flags_set(CELL_SPRITE_WORLD_DEPTH);

        ground_object_sprite_offset(s_ground->cell_type(index), s_ground->cell_stage(index),
                                    &sprites[i]->rect.x, &sprites[i]->rect.y, i);
        BillboardDrawList::instance()->submit(sprites[i]);
    }
}

void GroundObject::sprite_release()
{
    int i;

    for (i = 0; i < ARRAY_COUNT(sprites); i++) {
        if (sprites[i] != 0) {
            CellSprite::destroy(sprites[i]);
            sprites[i] = 0;
        }
    }
}

/* The crop was picked: remove the object, unless the plant stays and bears again. Returns
 * whether it goes. */
bool GroundObject::finish_unless_regrows()
{
    if (regrows())
        return false;
    done = true;
    return true;
}

/* Remove the object at its next update. */
bool GroundObject::set_done()
{
    done = true;
    return true;
}

bool GroundObject::regrows()
{
    return crop_type_regrows(s_ground->cell_type(index));
}

/* Show the plant without what was picked: a mushroom log's sprout, cut grass, or a crop's first
 * sprite alone. */
void GroundObject::regrow_sprites_create()
{
    int type = s_ground->cell_type(index);

    if (crop_type_is_fruit_tree(type))
        return;

    if (crop_type_is_mushroom(type)) {
        CellSprite::destroy(sprites[0]);
        sprites[0] = 0;
        ground_object_mushroom_gfx_load();
        sprites[0] = ground_object_sprite_create(type, MUSHROOM_STAGE_SPROUT_2, pos(), 0);
        if (sprites[0] != 0)
            sprites[0]->draw_flags_clear(CELL_SPRITE_WORLD);
        ground_object_mushroom_gfx_release();
        return;
    }

    if (type == CROP_GRASS) {
        CellSprite::destroy(sprites[0]);
        sprites[0] = 0;
        sprites[0] = grass_sprite_create(pos());
        if (sprites[0] != 0)
            sprites[0]->draw_flags_clear(CELL_SPRITE_WORLD);
        return;
    }

    if (sprites[1] != 0) {
        CellSprite::destroy(sprites[1]);
        sprites[1] = 0;
    }
}

/* The sprites of a crop at a stage. Where a stage shows two, the first is the plant and the
 * second what it bears; for a grain, the plant's lower part and its head. */
void GroundObject::crop_sprites_create(int type, int stage)
{
    int i;
    signed char shown_stage;

    if (stage > crop_max_stage(type))
        return;

    const int pepper_stage = stage - 2;
    const int default_stage = stage - 1;

    for (i = 0; i < ARRAY_COUNT(sprites); i++) {
        if (i < crop_stage_sprites_lookup(type, stage)) {
            sprites[i] = 0;

            if (i == 0 && crop_stage_two_sprite_check(type, stage)) {
                if (crop_type_is_grass_or_grain(type)) {
                    sprites[i] = ground_object_sprite_create(type, stage, pos(), i != 0);
                } else if (crop_type_is_fruit_tree(type)) {
                    /* a fruit tree's plant is the young tree */
                    sprites[i] = ground_object_sprite_create(type, TREE_STAGE_YOUNG, pos(), 0);
                } else if (type == CROP_BELL_PEPPER) {
                    /* The ripe plant is stage 2's: stage 3's own sprite is the flower. */
                    /* BUG: stage 3 shows two sprites as well, and two stages back from it is the
                     * small plant of stage 1. The plant is tall at stage 2, small again while it
                     * flowers, and tall when it is ripe. */
                    shown_stage = pepper_stage;
                    sprites[i] = ground_object_sprite_create(type, shown_stage, pos(), 0);
                } else {
                    shown_stage = default_stage;
                    sprites[i] = ground_object_sprite_create(type, shown_stage, pos(), 0);
                }
            } else {
                sprites[i] = ground_object_sprite_create(type, stage, pos(), i != 0);
            }

            if (sprites[i] != 0)
                sprites[i]->draw_flags_clear(CELL_SPRITE_WORLD);
        }
    }
}

void GroundObject::fruit_sprite_create(int type, int stage)
{
    sprites[0] = 0;
    sprites[0] = ground_object_sprite_create(type, stage, pos(), 0);
    if (sprites[0] != 0)
        sprites[0]->draw_flags_clear(CELL_SPRITE_WORLD);
}

void GroundObject::break_object_sprite_create(int type)
{
    sprites[0] = 0;
    sprites[0] = ground_object_sprite_create(type, 0, pos(), 0);
    if (sprites[0] != 0)
        sprites[0]->draw_flags_clear(CELL_SPRITE_WORLD);
}

void GroundObject::mine_rock_sprite_create()
{
    sprites[0] = 0;
    sprites[0] = sprite_create_world_files(ore_stone_ncbr_path, ore_stone_nclr_path, *pos(), 0);
    if (sprites[0] != 0)
        sprites[0]->draw_flags_clear(CELL_SPRITE_WORLD);
}

/* Never used. Many files have such a word: docs/architecture.md, "Memory". */
static u32 s_unk_0216a3e0;
