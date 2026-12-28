/* The tiles that show how far a charged tool reaches. */
#ifndef IOH_TOOL_RANGE_GRID_HPP
#define IOH_TOOL_RANGE_GRID_HPP

#include "common/types.h"

#include "system/objects/object_node.hpp"
#include "system/sprite/sprite_types.hpp"

struct ItemStack;

#define RANGE_TILE_COUNT 561 /* more than any tool shows: 25 columns by 6 rows at most */

/* The cells a charged tool will reach, shown around the player while the charge is held. */
struct ToolRangeGrid : ObjectNode {
    ToolRangeGrid();
    virtual ~ToolRangeGrid();
    virtual bool update();
    virtual void render();
    void show(const VecFx32 *pos, const ItemStack *stack, int facing);
    void hide_all();
    void mark_place(const VecFx32 *pos, int *index);

    CellSprite *template_mark;          /* the tile the others are copied from */
    CellSprite marks[RANGE_TILE_COUNT]; /* the shown ones are not CELL_SPRITE_HIDDEN */
    bool enabled;                       /* set by the first show and never cleared */
};
IOH_CHECK_OFFSET(ToolRangeGrid, template_mark, 0x14);
IOH_CHECK_OFFSET(ToolRangeGrid, marks, 0x18);
IOH_CHECK_OFFSET(ToolRangeGrid, enabled, 0x1446C);
IOH_CHECK_SIZE(ToolRangeGrid, 0x14470);

#endif
