/* OpeningScreen.hpp: OpeningScreen (OpeningScreen.cpp), the storm picture of a new game's
 * opening. */
#ifndef IOH_OPENINGSCREEN_HPP
#define IOH_OPENINGSCREEN_HPP

#include "common/types.h"

#include "system/objects/object_node.hpp"

struct XbbTable;
struct Cell;

/* The opening's storm picture (SCENE_OPENING_SCREEN): one full-screen cell of
 * rom/console/Opening.bin. The new game's opening event, EVENT_WALK_THIS_WAY, shows it. */
struct OpeningScreen : ObjectNode {
    OpeningScreen();
    virtual ~OpeningScreen();
    virtual bool update();
    virtual void render(); /* nothing */
    virtual void vblank(); /* nothing */

    u8 *gfx;             /* rom/console/Opening.bin */
    XbbTable *gfx_table; /* the table over gfx */
    Cell *cell;          /* the picture */
};
IOH_CHECK_SIZE(OpeningScreen, 0x20);
IOH_CHECK_OFFSET(OpeningScreen, gfx, 0x14);
IOH_CHECK_OFFSET(OpeningScreen, gfx_table, 0x18);
IOH_CHECK_OFFSET(OpeningScreen, cell, 0x1C);

#endif
