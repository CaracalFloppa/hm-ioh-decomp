/* SubMine.hpp: the SubMine screen, the minerals page's upper screen. The minerals page
 * allocates it from its object pool and constructs it; its assets are
 * rom/console/SubMineral_<lang>.bin (s_gfx_paths). Its rows: rocks smashed, falls, digs
 * and the lowest floor reached. */
#ifndef IOH_SUBMINE_HPP
#define IOH_SUBMINE_HPP

#include "common/object_manager.hpp"
#include "common/types.h"

#include "system/filesystem/xbb_file.hpp"
#include "system/objects/object_node.hpp"
#include "system/text/SubFontManager.hpp"

#include "ui/sub_bg_scroll.hpp"
#include "ui/sub_screen_base.hpp"

struct GameState;

/* The upper screen beside the mineral page (ShisanMineral): an object node with three more bases, a
 * SubScreenBase, a SubFontManager and a SubBgScroll. update and vblank override both ObjectNode's
 * and SubBgScroll's. */
struct SubMine : ObjectNode, SubScreenBase, SubFontManager, SubBgScroll {
    SubMine();
    virtual ~SubMine();
    virtual bool update(); /* steps the BG3 scroll */
    virtual void render(); /* empty */
    virtual void vblank(); /* BG3 scroll, the BG uploads */

    struct GameState *game_state; /* GameState::instance() */
    u8 *gfx;                      /* SubMineral_<lang>.bin, loaded whole */
    XbbTable *gfx_table;          /* the .bin's gfx table */
};

IOH_CHECK_OFFSET(SubMine, game_state, 0x38);
IOH_CHECK_OFFSET(SubMine, gfx, 0x3C);
IOH_CHECK_OFFSET(SubMine, gfx_table, 0x40);
IOH_CHECK_SIZE(SubMine, 0x44);

#endif
