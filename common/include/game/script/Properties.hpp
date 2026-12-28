/* Properties.hpp: the four-row property manager the script reaches through FieldScene::properties
 * and script commands SCRIPT_CMD_PROP_ADD..SCRIPT_CMD_PROP_MOVING.
 *
 * Each row is one 2D cell of rom/properties/ (create_row): BIG_ROCK, GOSHINTAI or TURIZAO. The
 * manager steps each row toward its target. */
#ifndef IOH_PROPERTIES_H
#define IOH_PROPERTIES_H

#include "common/fx.hpp"
#include "common/object_manager.hpp"
#include "common/types.h"

#include "system/sprite/cell.hpp"

/* PropertyRow::row_flags' bits. */
enum PropertyRowFlag {
    PROPERTY_ROW_SHOWN = 0x01, /* its cell goes in the widget list each frame (set when built) */
    /* walking to its move target (set_target sets it, step_row clears it) */
    PROPERTY_ROW_MOVING = 0x02,
};

/* One property row. */
struct PropertyRow {
    Cell *cell;       /* the prop's sprite */
    VecFx32 position; /* current position (y = height, never set by a script move) */
    VecFx32 target;   /* move target; its y is the old y */
    fx32 speed;       /* the most it moves along each axis in a frame */
    u8 row_flags;     /* PropertyRowFlag bits */
};

/* The props a script can stand on the map (SCRIPT_CMD_PROP_ADD's kind), by their files' names
 * (properties_name_table). */
enum PropertyKind {
    PROPERTY_BIG_ROCK = 0,
    PROPERTY_GOSHINTAI = 1,
    PROPERTY_TURIZAO = 2, /* the fishing rod */
};

/* A row's move speed (Properties::speed_from_mode: the script's mode). */
enum PropertySpeed {
    PROPERTY_SPEED_SLOW = -1,
    PROPERTY_SPEED_NORMAL,
    PROPERTY_SPEED_FAST,
};

/* The manager. */
struct Properties : ObjectNode {
    Properties();
    virtual ~Properties();
    virtual bool update();                  /* step the rows; 1 */
    virtual void render();                  /* empty */
    static void *operator new(size_t size); /* a block of its object pool */

    /* The script interface (FieldScene::cmd_properties, SCRIPT_CMD_PROP_ADD ..
     * SCRIPT_CMD_PROP_MOVING). */
    void remove_all();
    void remove(int index);
    int add(int kind, fx32 x, fx32 y, fx32 z); /* the new row's index */
    void set_target(int index, fx32 x, fx32 z, int speed);
    void set_position(int index, fx32 x, fx32 y, fx32 z);
    void set_visible(int index, int visible);
    VecFx32 position(int index);
    bool is_idle(int index);

    PropertyRow *create_row(fx32 x, fx32 y, fx32 z, const char *name);
    void update_row(PropertyRow *row);
    void step_row(PropertyRow *row);
    fx32 axis_step(fx32 target, fx32 current, fx32 step);
    void set_row_position(PropertyRow *row, fx32 x, fx32 y, fx32 z);
    int free_slot();
    fx32 speed_from_mode(int speed);

    PropertyRow *rows[4]; /* 0 when free (free_slot) */
};

IOH_CHECK_OFFSET(PropertyRow, cell, 0x00);
IOH_CHECK_OFFSET(PropertyRow, position, 0x04);
IOH_CHECK_OFFSET(PropertyRow, target, 0x10);
IOH_CHECK_OFFSET(PropertyRow, speed, 0x1C);
IOH_CHECK_OFFSET(PropertyRow, row_flags, 0x20);
IOH_CHECK_SIZE(PropertyRow, 0x24);
IOH_CHECK_OFFSET(Properties, rows, 0x14);
IOH_CHECK_SIZE(Properties, 0x24);

/* The props' file names, indexed by PropertyKind. */
extern char *properties_name_table[3];

#endif /* IOH_PROPERTIES_H */
