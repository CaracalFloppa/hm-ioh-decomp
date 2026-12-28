/* The tiles that show how far a charged tool reaches, drawn while the player holds the button. */
#include "game/field/tool_range_grid.hpp"

#include <string.h>
#include <nitro/fx/fx.h>
#include <nitro/gx/gxcommon.h>

#include "common/facing.hpp"

#include "game/field/ground.hpp"
#include "game/items/item_stack.hpp"

#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/sprite.hpp"

// --------------------
// CONSTANTS
// --------------------

/* The largest grid `show` lays out, by the player's facing: the rows beyond the first one (one for
 * each Red Wonderful) and the tiles on each side of the center line (one for each Blue one). */
#define GRID_AHEAD_MAX_DOWN 4 /* facing down */
#define GRID_AHEAD_MAX 5      /* facing up, left or right */
#define GRID_SIDE_MAX_X 12    /* facing down or up: the tiles to each side along x */
#define GRID_SIDE_MAX_Z 9     /* facing left or right: along z */
#define GRID_SIDES 2          /* Blue's tiles go on both sides: 2 * Blue + 1 across */

/* A tile's size in the world. */
#define GRID_TILE_WIDTH 4.5 /* along x */
#define GRID_TILE_DEPTH 6.4 /* along z */

#define GRID_TILE_ALPHA 12 /* the tiles' translucency (of CELL_ALPHA_OPAQUE) */

// --------------------
// FUNCTIONS
// --------------------

ToolRangeGrid::ToolRangeGrid()
{
    VecFx32 pos;
    int i;

    enabled = 0;
    memset(&pos, 0, sizeof(pos));
    template_mark = sprite_create_world_files("rom/pics/GROUND_OBJECT/ITA2.NCBR",
                                              "rom/pics/GROUND_OBJECT/ITA2.NCLR", pos,
                                              CELL_SPRITE_TINTED | CELL_SPRITE_PROJECTED);
    for (i = 0; i < ARRAY_COUNT(marks); i++) {
        marks[i] = *template_mark;
        marks[i].draw_flags |= CELL_SPRITE_HIDDEN;
    }
}

ToolRangeGrid::~ToolRangeGrid()
{
    CellSprite::destroy(template_mark);
}

bool ToolRangeGrid::update()
{
    return true;
}

void ToolRangeGrid::render()
{
    int i;

    if (!enabled)
        return;
    for (i = 0; i < ARRAY_COUNT(marks); i++) {
        marks[i].draw_flags_set(CELL_SPRITE_WORLD_DEPTH);
        marks[i].set_z(marks[i].world.z);
        BillboardDrawList::instance()->submit(&marks[i]);
    }
}

/* Show the tiles a tool charged this far will work, from `pos` (just ahead of the player) in the
 * direction faced: a row more for each Red Wonderful, a column on each side for each Blue one. */
void ToolRangeGrid::show(const VecFx32 *pos, const ItemStack *stack, int facing)
{
    int index = 0;
    int columns = 0;
    int rows = 0;
    bool reverse = false;
    fx32 x = pos->x;
    fx32 z = pos->z;
    int i;
    int j;

    hide_all();
    fx32 shift = 0;
    switch (facing) {
    case FACING_QUARTER_DOWN:
        rows = stack->red;
        columns = stack->blue;
        if (rows > GRID_AHEAD_MAX_DOWN)
            rows = GRID_AHEAD_MAX_DOWN;
        if (columns > GRID_SIDE_MAX_X)
            columns = GRID_SIDE_MAX_X;
        if (columns != 0)
            shift = FX_F32_TO_FX32((float)GRID_TILE_WIDTH * columns);
        x -= shift;
        columns *= GRID_SIDES;
        break;
    case FACING_QUARTER_RIGHT:
        rows = stack->blue;
        columns = stack->red;
        if (rows > GRID_SIDE_MAX_Z)
            rows = GRID_SIDE_MAX_Z;
        if (columns > GRID_AHEAD_MAX)
            columns = GRID_AHEAD_MAX;
        if (rows != 0)
            shift = FX_F32_TO_FX32((float)GRID_TILE_DEPTH * rows);
        z -= shift;
        rows *= GRID_SIDES;
        break;
    case FACING_QUARTER_UP:
        rows = stack->red;
        columns = stack->blue;
        if (rows > GRID_AHEAD_MAX)
            rows = GRID_AHEAD_MAX;
        if (columns > GRID_SIDE_MAX_X)
            columns = GRID_SIDE_MAX_X;
        if (columns != 0)
            shift = FX_F32_TO_FX32((float)GRID_TILE_WIDTH * columns);
        x -= shift;
        reverse = true;
        columns *= GRID_SIDES;
        break;
    case FACING_QUARTER_LEFT:
        rows = stack->blue;
        columns = stack->red;
        if (rows > GRID_SIDE_MAX_Z)
            rows = GRID_SIDE_MAX_Z;
        if (columns > GRID_AHEAD_MAX)
            columns = GRID_AHEAD_MAX;
        if (rows != 0)
            shift = FX_F32_TO_FX32((float)GRID_TILE_DEPTH * rows);
        z -= shift;
        reverse = true;
        rows *= GRID_SIDES;
        break;
    }
    VecFx32 column = *pos;
    column.x = x;
    column.z = z;
    VecFx32 tile;
    for (i = 0; i < columns + 1; i++) {
        tile = column;
        for (j = 0; j < rows + 1; j++) {
            mark_place(&tile, &index);
            index++;
            if (facing == FACING_QUARTER_UP && reverse)
                tile.z -= GROUND_CELL_DEPTH;
            else
                tile.z += GROUND_CELL_DEPTH;
        }
        if (facing == FACING_QUARTER_LEFT && reverse)
            column.x -= GROUND_CELL_WIDTH;
        else
            column.x += GROUND_CELL_WIDTH;
    }
    enabled = true;
}

void ToolRangeGrid::hide_all()
{
    int i;

    for (i = 0; i < ARRAY_COUNT(marks); i++)
        marks[i].draw_flags_set(CELL_SPRITE_HIDDEN);
}

/* The next tile, a copy of the template. */
void ToolRangeGrid::mark_place(const VecFx32 *pos, int *index)
{
    CellSprite *mark = &marks[*index];

    mark->world = *pos;
    mark->image = template_mark->image;
    mark->chr = template_mark->chr;
    mark->image_data = template_mark->image_data;
    mark->vram_key = template_mark->vram_key;
    mark->image_attr = template_mark->image_attr;
    mark->palette = template_mark->palette;
    mark->palette_data = template_mark->palette_data;
    mark->palette_key = template_mark->palette_key;
    mark->rect.alpha = GRID_TILE_ALPHA;
    mark->tint = GX_RGB(31, 4, 4);
    mark->draw_flags = template_mark->draw_flags;
}
