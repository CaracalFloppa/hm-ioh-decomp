/* SubBalance.hpp: the SubBalance screen, the upper screen of the balance sheet
 * (ShisanSyushi.cpp makes and deletes it). */
#ifndef IOH_SUB_BALANCE_HPP
#define IOH_SUB_BALANCE_HPP

#include "common/object_manager.hpp"
#include "common/types.h"

#include "system/filesystem/xbb_file.hpp"
#include "system/objects/object_node.hpp"
#include "system/text/SubFontManager.hpp"

#include "ui/sub_bg_scroll.hpp"
#include "ui/sub_screen_base.hpp"

struct GameState;

/* The balance panel: an object node with three more bases, like SubMine: a SubScreenBase, a
 * SubFontManager and a SubBgScroll. update and vblank override SubBgScroll's too. */
struct SubBalance : ObjectNode, SubScreenBase, SubFontManager, SubBgScroll {
    SubBalance();
    virtual ~SubBalance();
    virtual bool update(); /* steps the BG3 scroll */
    virtual void render(); /* empty */
    virtual void vblank(); /* BG3 scroll, the BG uploads */

    struct GameState *game_state; /* GameState::instance() */
    u8 *gfx;                      /* the panel's .bin, loaded whole */
    XbbTable *gfx_table;          /* the .bin's gfx table */
};

IOH_CHECK_OFFSET(SubBalance, game_state, 0x38);
IOH_CHECK_OFFSET(SubBalance, gfx, 0x3C);
IOH_CHECK_OFFSET(SubBalance, gfx_table, 0x40);
IOH_CHECK_SIZE(SubBalance, 0x44);

#endif
