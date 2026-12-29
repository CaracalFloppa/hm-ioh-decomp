/* BoxTool.cpp: the storage console of the four boxes and the Quality Improver: the rucksack trunk,
 * the box's trunk and the detail panel.
 *
 * The class is in ui/rucksack/BoxTool.hpp, its base in ui/rucksack/BoxBase.hpp. */
#include "ui/rucksack/BoxTool.hpp"

#include "common/game_stat_ids.hpp"
#include "common/heap.h"

#include "game/game_state/game_state.hpp"
#include "game/items/item_containers.hpp"
#include "game/items/item_stack.hpp"

#include "ui/rucksack/box_trunk_storage.hpp"
#include "ui/rucksack/BoxTrunkRuck.hpp"
#include "ui/rucksack/console_kind.hpp"
#include "ui/rucksack/item_cell.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* Console kind `kind` (a storage box or the Quality Improver) with the return button; the rucksack
 * trunk with its equipment page, the box's BoxTrunkStorage and the detail panel. */
BoxTool::BoxTool(struct FieldScene *scene, ConsoleKind kind) : BoxBase(scene, kind, 1)
{
    GameState *game_state;

    gfx_load("rom/console/BoxTool.bin");
    trunk_set(new ("BoxTool.cpp(30)") BoxTrunkRuck(this, 1));
    game_state = GameState::instance();
    switch (kind) {
    case CONSOLE_KIND_TOOL_BOX:
        partner_trunk_set(new ("BoxTool.cpp(38)")
                              BoxTrunkStorage(this, game_state->tool_box_upgrade_level(),
                                              game_state->stat_get(STAT_TOOL_BOX_MATERIAL) & 0xff));
        break;
    case CONSOLE_KIND_REFRIGERATOR:
        partner_trunk_set(new ("BoxTool.cpp(42)") BoxTrunkStorage(
            this, game_state->refrigerator_upgrade_level(),
            game_state->stat_get(STAT_REFRIGERATOR_MATERIAL) & 0xff));
        break;
    case CONSOLE_KIND_CABINET:
        partner_trunk_set(new ("BoxTool.cpp(46)")
                              BoxTrunkStorage(this, game_state->cabinet_upgrade_level(),
                                              game_state->stat_get(STAT_CABINET_MATERIAL) & 0xff));
        break;
    case CONSOLE_KIND_BEAUTY_BOX:
        partner_trunk_set(new ("BoxTool.cpp(50)") BoxTrunkStorage(
            this, game_state->beauty_box_upgrade_level(),
            game_state->stat_get(STAT_BEAUTY_BOX_MATERIAL) & 0xff));
        break;
    case CONSOLE_KIND_QUALITY_IMPROVER:
        partner_trunk_set(new ("BoxTool.cpp(54)") BoxTrunkStorage(this, STORAGE_UPGRADE_NONE, 0));
        break;
    }
    detail = new (g_object_manager.pool[POOL_SUB_ITEM_DETAIL]) SubItemDetail(scene);
}

BoxTool::~BoxTool()
{
    delete detail;
}

/* Clear the detail panel. */
void BoxTool::detail_clear()
{
    detail->clear_item();
}

/* Show the held cell's stack in the detail panel, as a tool (ITEM_CLASS_TOOL) or as an item. */
void BoxTool::detail_show(ItemCell *cell)
{
    if (cell->item_class_get() != ITEM_CLASS_TOOL) {
        ItemStack *stack = cell->item_stack();
        SubItemDetail *panel = detail;

        panel->set_item_stack(stack);
    } else {
        ItemStack *stack = cell->item_stack();
        SubItemDetail *panel = detail;

        panel->set_tool_stack(stack);
    }
}
