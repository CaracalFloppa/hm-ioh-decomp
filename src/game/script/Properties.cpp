/* Properties.cpp: the script VM's four-row property manager. Each row is one rom/properties/<name>
 * 2D cell (BIG_ROCK, GOSHINTAI, TURIZAO) that script commands
 * SCRIPT_CMD_PROP_ADD..SCRIPT_CMD_PROP_MOVING create, move, show and destroy
 * (game/script/Properties.hpp).
 *
 * Every function of the file is a Properties member; operator new takes the manager from
 * POOL_PROPERTIES for the field scene's constructor. */
#include "game/script/Properties.hpp"

#include <nitro/fx/fx_vec.h>
#include <stdlib.h>
#include <stdio.h>

#include "common/heap.h"
#include "common/object_manager.hpp"
#include "common/types.h"

#include "system/render/widget_list.hpp"
#include "system/sprite/cell.hpp"
#include "system/sprite/cell_files.hpp"

// --------------------
// DATA
// --------------------

char *properties_name_table[] = {"BIG_ROCK", "GOSHINTAI", "TURIZAO"};

// --------------------
// FUNCTIONS
// --------------------

/* No rows. */
Properties::Properties()
{
    int i;

    for (i = 0; i < ARRAY_COUNT(rows); i++)
        rows[i] = 0;
}

/* Destroy the four rows; deleting returns the node to its pool. */
Properties::~Properties()
{
    remove_all();
}

/* Destroy the four rows. */
void Properties::remove_all()
{
    int i;

    for (i = 0; i < ARRAY_COUNT(rows); i++)
        remove(i);
}

/* Destroy one row (SCRIPT_CMD_PROP_REMOVE): release its cell, clear the handle
 * and the flags, free it and empty the slot. */
void Properties::remove(int index)
{
    PropertyRow *row = rows[index];

    if (row == 0)
        return;
    Cell::release(row->cell, 0);
    row->cell = 0;
    row->row_flags = 0;
    delete row;
    rows[index] = 0;
}

/* Step every live row; always 1. */
bool Properties::update()
{
    int i;

    for (i = 0; i < ARRAY_COUNT(rows); i++)
        if (rows[i] != 0)
            update_row(rows[i]);
    return true;
}

/* Nothing to draw (the rows' cells are in the widget list). */
void Properties::render()
{
}

/* Create a row of property `kind` (SCRIPT_CMD_PROP_ADD) in the first free slot
 * and return its index. */
int Properties::add(int kind, fx32 x, fx32 y, fx32 z)
{
    /* BUG: with all four rows taken free_slot() returns 0, and row 0 is overwritten without
     * remove(): the old prop's row and cell are never freed and both adds return index 0.
     * Shipped scripts never hold more than two props. */
    int index = free_slot();

    rows[index] = create_row(x, y, z, properties_name_table[kind]);
    return index;
}

/* Set a row's move target (SCRIPT_CMD_PROP_MOVE_X / _Z / _XZ). The row's y is kept, x/z get the
 * operands and the step limit comes from the speed mode; the row is marked moving
 * (PROPERTY_ROW_MOVING). */
void Properties::set_target(int index, fx32 x, fx32 z, int speed)
{
    PropertyRow *row = rows[index];
    fx32 y = row->position.y;

    row->target.x = x;
    row->target.y = y;
    row->target.z = z;
    row->speed = speed_from_mode(speed);
    row->row_flags |= PROPERTY_ROW_MOVING;
}

/* Teleport a row (SCRIPT_CMD_PROP_SET_POSITION). */
void Properties::set_position(int index, fx32 x, fx32 y, fx32 z)
{
    set_row_position(rows[index], x, y, z);
}

/* Show/hide a row (SCRIPT_CMD_PROP_SET_VISIBLE): PROPERTY_ROW_SHOWN puts its cell in
 * the widget list. */
void Properties::set_visible(int index, int visible)
{
    PropertyRow *row = rows[index];

    if (visible)
        row->row_flags |= PROPERTY_ROW_SHOWN;
    else
        row->row_flags &= ~PROPERTY_ROW_SHOWN;
}

/* A row's current position (SCRIPT_CMD_PROP_MOVE_X / _Z keep its other axis). */
VecFx32 Properties::position(int index)
{
    return rows[index]->position;
}

/* 1 while the row is not moving (PROPERTY_ROW_MOVING clear); SCRIPT_CMD_PROP_MOVING. */
bool Properties::is_idle(int index)
{
    return (rows[index]->row_flags & PROPERTY_ROW_MOVING) == 0;
}

/* A Properties is a block of the object manager's POOL_PROPERTIES. */
void *Properties::operator new(size_t size)
{
    return ObjectNode::operator new(size, g_object_manager.pool[POOL_PROPERTIES]);
}

/* Create a row: the cell of rom/properties/<name>, in the world and not on the screen
 * (CELL_SCREEN_SPACE cleared), shown, at (x, y, z). */
PropertyRow *Properties::create_row(fx32 x, fx32 y, fx32 z, const char *name)
{
    PropertyRow *row = new ("Properties.cpp(264)") PropertyRow;
    char path[CELL_FILE_KIND_COUNT][0x20];

    sprintf(path[CELL_FILE_TILES], "rom/properties/%s.NCBR", name);
    sprintf(path[CELL_FILE_PALETTE], "rom/properties/%s.NCLR", name);
    sprintf(path[CELL_FILE_CELLS], "rom/properties/%s.NCER", name);
    sprintf(path[CELL_FILE_ANIMS], "rom/properties/%s.NANR", name);
    row->cell = cell_create_files(path[CELL_FILE_TILES], path[CELL_FILE_PALETTE],
                                  path[CELL_FILE_CELLS], path[CELL_FILE_ANIMS], 0, 0);
    row->cell->draw_flags_clear(CELL_SCREEN_SPACE);
    row->row_flags = PROPERTY_ROW_SHOWN;
    set_row_position(row, x, y, z);
    return row;
}

/* One row's frame: step it when moving, move its cell and, when shown, put the
 * cell in the widget list. */
void Properties::update_row(PropertyRow *row)
{
    if (row->row_flags & PROPERTY_ROW_MOVING)
        step_row(row);
    row->cell->set_world_position(&row->position);
    if (row->row_flags & PROPERTY_ROW_SHOWN)
        WidgetList::instance()->add(row->cell);
}

/* Step a moving row toward its target by at most speed per axis (x and z); on
 * arrival snap to the target and clear the moving flag. */
void Properties::step_row(PropertyRow *row)
{
    VecFx32 step = {0, 0, 0};
    VecFx32 next;
    VecFx32 current;

    current = row->position;
    step.x = axis_step(row->target.x, row->position.x, row->speed);
    step.y = 0;
    step.z = axis_step(row->target.z, row->position.z, row->speed);
    if (VEC_Mag(&step) > 0) {
        VEC_Add(&current, &step, &next);
    } else {
        next = row->target;
        row->row_flags &= ~PROPERTY_ROW_MOVING;
    }
    set_row_position(row, next.x, next.y, next.z);
}

/* One axis of a frame's step: the whole remaining delta when it is shorter than the step, else
 * the step with the delta's sign. */
fx32 Properties::axis_step(fx32 target, fx32 current, fx32 step)
{
    fx32 delta = target - current;
    fx32 limit = labs(step);
    fx32 result = delta;

    if (labs(delta) >= limit) {
        if (delta < 0)
            step = -step;
        result = step;
    }
    return result;
}

/* Put a row and its cell at (x, y, z). */
void Properties::set_row_position(PropertyRow *row, fx32 x, fx32 y, fx32 z)
{
    row->position.x = x;
    row->position.y = y;
    row->position.z = z;
    row->cell->set_world_position(&row->position);
}

/* The first empty row slot (0 when all four are used). */
int Properties::free_slot()
{
    int slot = 0;
    int i;

    for (i = 0; i < ARRAY_COUNT(rows); i++) {
        if (rows[i] == 0) {
            slot = i;
            break;
        }
    }
    return slot;
}

/* The step a frame for a PropertySpeed; 0 for any other mode. */
fx32 Properties::speed_from_mode(int speed)
{
    /* Any other mode gives 0, and a zero step snaps the row onto its target on the next frame. */
    fx32 step = 0;

    switch (speed) {
    case PROPERTY_SPEED_NORMAL:
        step = FX32_CONST(0.25);
        break;
    case PROPERTY_SPEED_FAST:
        step = FX32_CONST(0.5);
        break;
    case PROPERTY_SPEED_SLOW:
        step = FX32_CONST(0.125);
        break;
    }
    return step;
}
