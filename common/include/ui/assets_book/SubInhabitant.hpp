/* SubInhabitant.hpp: the upper-screen panel of the assets book's inhabitant page. It shows the
 * calendar panel's background (rom/console/SubCalendar.bin, menu_up03.knc*, calendar_up.knsc)
 * and one message of MSG_BANK_INHABITANT_PROFILES for the selected inhabitant
 * (ShisanInhabitantLabel calls SubInhabitant::message_show). */
#ifndef IOH_SUBINHABITANT_HPP
#define IOH_SUBINHABITANT_HPP

#include "common/object_manager.hpp"
#include "common/types.h"

#include "system/filesystem/xbb_file.hpp"
#include "system/objects/object_node.hpp"
#include "system/text/Msg.hpp"
#include "system/text/SubFontManager.hpp"

#include "ui/sub_screen_base.hpp"

struct GameState;

struct SubInhabitant : ObjectNode, SubScreenBase, SubFontManager {
    SubInhabitant();
    virtual ~SubInhabitant();
    virtual bool update(); /* returns 1 */
    virtual void render(); /* empty */
    virtual void vblank();

    void message_show(int index); /* inhabitant `index`'s message, or none for NPC_NONE */

    struct GameState *game_state;
    bool message_shown;  /* `message` is on the screen */
    u8 *gfx;             /* SubCalendar.bin, loaded whole */
    XbbTable *gfx_table; /* the .bin's gfx table */
    Msg *message;        /* the profile shown */
};

IOH_CHECK_OFFSET(SubInhabitant, game_state, 0x30);
IOH_CHECK_OFFSET(SubInhabitant, message_shown, 0x34);
IOH_CHECK_OFFSET(SubInhabitant, gfx, 0x38);
IOH_CHECK_OFFSET(SubInhabitant, gfx_table, 0x3C);
IOH_CHECK_OFFSET(SubInhabitant, message, 0x40);
IOH_CHECK_SIZE(SubInhabitant, 0x44);

#endif
