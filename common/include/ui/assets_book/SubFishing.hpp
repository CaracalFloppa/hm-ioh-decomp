/* SubFishing.hpp: the SubFishing screen, the upper screen of the fish book page (ShisanFish.cpp
 * makes and deletes it; ShisanFishLabel.cpp shows a fish with SubFishing::show_fish). */
#ifndef IOH_SUBFISHING_HPP
#define IOH_SUBFISHING_HPP

#include "common/object_manager.hpp"
#include "common/types.h"

#include "system/filesystem/xbb_file.hpp"
#include "system/objects/object_node.hpp"
#include "system/sprite/sprite_types.hpp"
#include "system/text/SubFontManager.hpp"

#include "ui/sprite_screen.hpp"
#include "ui/sub_screen_base.hpp"

struct GameState;

/* The fishing panel: an object node with three more bases, a SubScreenBase, a SpriteScreen and a
 * SubFontManager. */
struct SubFishing : ObjectNode, SubScreenBase, SpriteScreen, SubFontManager {
    SubFishing();
    virtual ~SubFishing();
    virtual bool update();          /* advance the icon */
    virtual void render();          /* draw the icons */
    virtual void vblank();          /* the BG uploads */
    void show_fish(int fish_index); /* show fish `fish_index` (-1: none) */
    void load_habitat_icon();       /* the habitat icon's sprite set */
    void draw_habitat();            /* an icon per water the shown fish lives in */

    struct GameState *game_state; /* GameState::instance() */
    u8 *gfx;                      /* SubFishing_<lang>.bin, loaded whole */
    XbbTable *gfx_table;          /* the .bin's gfx table */
    ObjStream habitat_icon;       /* the habitat icon ("fishing_icon") */
    u8 unk_78[4];                 /* no code touches these bytes */
    s32 fish;                     /* the fish shown, -1 none */
};

IOH_CHECK_OFFSET(SubFishing, game_state, 0x34);
IOH_CHECK_OFFSET(SubFishing, gfx, 0x38);
IOH_CHECK_OFFSET(SubFishing, gfx_table, 0x3C);
IOH_CHECK_OFFSET(SubFishing, habitat_icon, 0x40);
IOH_CHECK_OFFSET(SubFishing, fish, 0x7C);
IOH_CHECK_SIZE(SubFishing, 0x80);

#endif
