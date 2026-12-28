/* SubShisanMain.hpp: the SubShisanMain screen, the upper screen of the asset list (ShisanShisan.cpp
 * makes and deletes it). */
#ifndef IOH_SUBSHISANMAIN_HPP
#define IOH_SUBSHISANMAIN_HPP

#include "common/object_manager.hpp"
#include "common/types.h"

#include "system/filesystem/xbb_file.hpp"
#include "system/objects/object_node.hpp"
#include "system/sprite/sprite_types.hpp"
#include "system/text/SubFontManager.hpp"

#include "ui/sprite_screen.hpp"
#include "ui/sub_screen_base.hpp"

struct GameState;

/* SubShisanMain::portraits (draw_portraits). */
enum ShisanPortrait {
    SHISAN_PORTRAIT_PLAYER, /* the player */
    SHISAN_PORTRAIT_SPOUSE, /* the spouse, once married */
    SHISAN_PORTRAIT_CHILD,  /* the child, once born */
    SHISAN_PORTRAIT_COUNT
};

/* The assets panel: a pool object with three more bases, a SubScreenBase (its draw_number draws the
 * stat digits), a SpriteScreen and a SubFontManager. */
struct SubShisanMain : ObjectNode, SubScreenBase, SpriteScreen, SubFontManager {
    SubShisanMain();
    virtual ~SubShisanMain();
    virtual bool update(); /* returns 1 */
    virtual void render(); /* the portraits */
    virtual void vblank(); /* the BG uploads */

    void load_portraits(); /* their sprites and palettes */
    void draw_portraits();
    void draw_spouse_block();
    void draw_child_block();
    void draw_hearts(int count, int x, int y); /* `count` hearts from (x, y) */

    struct GameState *game_state; /* GameState::instance() */
    u8 *gfx;                      /* SubShisan_<lang>.bin, loaded whole */
    XbbTable *gfx_table;          /* the .bin's gfx table */
    ObjStream portraits[SHISAN_PORTRAIT_COUNT];
    u16 white_digits; /* table index of shisan_num_w_0.knsc */
    u16 black_digits; /* table index of shisan_num_b_0.knsc */
};

IOH_CHECK_OFFSET(SubShisanMain, game_state, 0x34);
IOH_CHECK_OFFSET(SubShisanMain, gfx, 0x38);
IOH_CHECK_OFFSET(SubShisanMain, gfx_table, 0x3C);
IOH_CHECK_OFFSET(SubShisanMain, portraits, 0x40);
IOH_CHECK_OFFSET(SubShisanMain, white_digits, 0xE8);
IOH_CHECK_OFFSET(SubShisanMain, black_digits, 0xEA);
IOH_CHECK_SIZE(SubShisanMain, 0xEC);

#endif
