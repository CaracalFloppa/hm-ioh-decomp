/* SubInhabitant.cpp: the upper-screen panel of the assets book's inhabitant page: the calendar
 * background and the selected inhabitant's message.
 *
 * The class is in ui/assets_book/SubInhabitant.hpp; message_show changes the message.
 */
#include "system/filesystem/File.hpp"
#include "ui/assets_book/SubInhabitant.hpp"

#include <nitro/gx/struct_2d.h>
#include <nitro/gx/gx_load.h>
#include <nitro/mi/memory.h>
#include <nitro/gx/gx_bgcnt.h>

#include "common/heap.h"
#include "common/message_ids.hpp"

#include "game/game_state/game_state.hpp"

#include "system/filesystem/xbb_file.hpp"
#include "system/text/MessageManager.hpp"
#include "system/text/Msg.hpp"

#include "ui/sub_screen_base.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* Sub BG1 control, the panel's .bin with its characters, palette and screen. */
SubInhabitant::SubInhabitant() : SubScreenBase(SUB_SCREEN_BG1)
{
    XbbTable *new_table;
    int size;

    game_state = GameState::instance();

    G2S_SetBG1Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x2000,
                      GX_BG_CHARBASE_0x10000, GX_BG_EXTPLTT_01);
    G2S_SetBG1Priority(1);

    File file;

    gfx = (u8 *)file.load_all("rom/console/SubCalendar.bin");

    new_table = new ("SubInhabitant.cpp(34)") XbbTable(gfx);
    gfx_table = new_table;

    const GXCharFmt16 *characters =
        static_cast<const GXCharFmt16 *>(gfx_table->data_by_name("menu_up03.kncg"));
    size = gfx_table->size_by_name("menu_up03.kncg");
    GXS_LoadBG1Char(characters, 0, size);

    const GXRgb *palette = static_cast<const GXRgb *>(gfx_table->data_by_name("menu_up03.kncl"));
    size = gfx_table->size_by_name("menu_up03.kncl");
    GXS_LoadBGPltt(palette, 0, size);

    size = gfx_table->size_by_name("calendar_up.knsc");
    const GXScrFmtText *screen =
        static_cast<const GXScrFmtText *>(gfx_table->data_by_name("calendar_up.knsc"));
    MIi_CpuCopy32(screen, bg_screen_buffers[SUB_LAYER_BG1], size);

    message_shown = 0;
    message = 0;
}

/* The message and the table, the .bin, then the base classes; delete returns the object to its pool
 * (ObjectNode's operator delete). */
SubInhabitant::~SubInhabitant()
{
    delete message;
    delete gfx_table;
    delete gfx;
}

/* Show inhabitant `index`'s message (their profile), or none for NPC_NONE. */
void SubInhabitant::message_show(int index)
{
    if (message_shown) {
        if (message != 0) {
            delete message;
            message = 0;
        }
        message_shown = false;
    }
    if (index == NPC_NONE)
        return;
    message = MessageManager::instance()->create_msg(MSG_BANK_INHABITANT_PROFILES, index - 1, 8, 8,
                                                     MSG_MODE_INSTANT, 0, 0);
    message_shown = true;
}

/* Nothing to update. */
bool SubInhabitant::update()
{
    return true;
}

/* Nothing to draw. */
void SubInhabitant::render()
{
}

/* Upload the BG screen buffers the base marked dirty. */
void SubInhabitant::vblank()
{
    if (bg_mask & SUB_SCREEN_BG0)
        GXS_LoadBG0Scr(bg_screen_buffers[SUB_LAYER_BG0], 0, BG_SCREEN_VISIBLE_BYTES);
    if (bg_mask & SUB_SCREEN_BG1)
        GXS_LoadBG1Scr(bg_screen_buffers[SUB_LAYER_BG1], 0, BG_SCREEN_VISIBLE_BYTES);
    if (bg_mask & SUB_SCREEN_BG2)
        GXS_LoadBG2Scr(bg_screen_buffers[SUB_LAYER_BG2], 0, BG_SCREEN_VISIBLE_BYTES);
    if (bg_mask & SUB_SCREEN_BG3)
        GXS_LoadBG3Scr(bg_screen_buffers[SUB_LAYER_BG3], 0, BG_SCREEN_VISIBLE_BYTES);
}
