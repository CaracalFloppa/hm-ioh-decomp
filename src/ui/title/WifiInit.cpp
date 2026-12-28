/* WifiInit.cpp: the title scene's first page: checks the Nintendo WFC user data in the save,
 * shows the communication window when the check fails or DWC erased the data, then requests the
 * license logo page. */
#include "system/filesystem/File.hpp"
#include "ui/title/WifiInit.hpp"

#include <nitro/gx/gx.h>
#include <nitro/gx/gx_load.h>
#include <dwc.h>

#include "common/heap.h"
#include "common/language.hpp"
#include "common/message_ids.hpp"
#include "common/object_manager.hpp"
#include "common/types.h"

#include "game/wifi/friend_roster.hpp"

#include "system/filesystem/xbb_file.hpp"
#include "system/input/input.hpp"
#include "system/save/save_backup.hpp"
#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/brightness_fade.hpp"
#include "system/sprite/sprite.hpp"
#include "system/text/Font.hpp"
#include "system/text/MessageManager.hpp"
#include "system/text/Msg.hpp"

#include "ui/title/title_scene.hpp"

struct CellSprite;

// --------------------
// DATA
// --------------------

/* DWC_Init's work area (32-byte aligned as the library requires). */
static u8 s_dwc_work[DWC_INIT_WORK_SIZE] ATTRIBUTE_ALIGN(32);

/* The sub screen's background palette, and the window's .bin by language. */
static const u16 s_palette[] = {0x7FFF, 0x7FFF};
static const char *const s_gfx_paths[LANGUAGE_COUNT] = {
    /* LANGUAGE_ENGLISH */ "rom/console/communication_Eng.bin",
    /* LANGUAGE_FRENCH */ "rom/console/communication_Fre.bin",
    /* LANGUAGE_GERMAN */ "rom/console/communication_Ger.bin",
    /* LANGUAGE_ITALIAN */ "rom/console/communication_Ita.bin",
    /* LANGUAGE_SPANISH */ "rom/console/communication_Spa.bin",
};

// --------------------
// FUNCTIONS
// --------------------

/* Constructor: load the .bin and its table, hide the sub screen, set its background palette, the
 * text pool g_object_manager.pool[POOL_MSG] and the window sprite. */
WifiInit::WifiInit()
{
    {
        File file;
        file.open(s_gfx_paths[LANGUAGE_ENGLISH]);
        gfx = new ("WifiInit.cpp(74)") u8[file.length()];
        file.read(file.length(), gfx);
        file.close();
        gfx_table = new ("WifiInit.cpp(78)") XbbTable(gfx);
    }
    GXS_SetVisiblePlane(GX_PLANEMASK_NONE);
    GXS_LoadBGPltt(s_palette, 0, sizeof(s_palette));
    font_load_index();
    g_object_manager.pool[POOL_MSG] = new ObjectPool(sizeof(Msg), MSG_POOL_BLOCKS);
    window = sprite_create_screen_named(gfx_table->data_by_name("com_window00.NCBR"),
                                        gfx_table->data_by_name("com_window00.NCLR"), 128, 128,
                                        "com_window00.NCBR", "com_window00.NCLR", 0, 0);
    window->set_depth(1);
    texts[1] = 0;
    texts[0] = 0;
    state = WIFI_INIT_READ_SAVE;
}

/* Free the texts, the text pool, the window, the .bin and its table; a deleted page goes back to
 * the title pool. */
WifiInit::~WifiInit()
{
    int i;

    for (i = 0; i < ARRAY_COUNT(texts); i++) {
        if (texts[i] != 0) {
            texts[i]->dispose();
            delete texts[i];
        }
    }
    g_object_manager.pool[POOL_MSG]->release_all();
    g_object_manager.pool[POOL_MSG]->update();
    delete g_object_manager.pool[POOL_MSG];
    CellSprite::destroy(window);
    font_unload_all();
    delete gfx_table;
    delete[] gfx;
}

/* Render: the window while a text shows, and the texts. */
void WifiInit::render()
{
    if (texts[0] != 0)
        BillboardDrawList::instance()->submit(window);
    g_object_manager.pool[POOL_MSG]->render();
}

/* Nothing. */
void WifiInit::vblank()
{
}

/* Update.
 *    WIFI_INIT_READ_SAVE: the save's header unread: MSG_LABEL_READ_FAILED, then
 *    WIFI_INIT_READ_FAILED;
 *       else WIFI_INIT_CHECK_USER_DATA.
 *    WIFI_INIT_CHECK_USER_DATA: check the user data (DWC); when DWC erased it:
 *    MSG_WFC_USER_INFO_ERASED
 *       and WIFI_INIT_ERASED_NOTICE; otherwise WIFI_INIT_DONE.
 *    WIFI_INIT_ERASED_NOTICE: after `wait`, a touch closes the message (WIFI_INIT_DONE).
 *    WIFI_INIT_DONE: request the license logo page (TITLE_PAGE_LICENSE_LOGO). */
bool WifiInit::update()
{
    u8 header[4];
    char text[100];
    char erased_text[190];
    int init_result;
    int i;

    g_object_manager.pool[POOL_MSG]->update();
    if (brightness_fade_active(1) || brightness_fade_active(0))
        return true;
    switch (state) {
    case WIFI_INIT_READ_SAVE:
        if (save_backup_read(0, header, 4)) {
            state = WIFI_INIT_CHECK_USER_DATA;
            break;
        }
        MessageManager::instance()->copy_text(MSG_BANK_LABELS, MSG_LABEL_READ_FAILED, text, 100);
        texts[0] =
            MessageManager::instance()->create_text(text, 8, 8, MSG_MODE_INSTANT, FONT_WINDOW, 1);
        texts[0]->set_depth(2);
        brightness_fade_start(BRIGHTNESS_FADE_FROM_WHITE, 0, 1);
        state = WIFI_INIT_READ_FAILED;
        break;
    case WIFI_INIT_CHECK_USER_DATA:
        init_result = DWC_Init(s_dwc_work);
        FriendRoster::instance()->clear();
        FriendRoster::instance()->user_data_create();
        DWC_ClearDirtyFlag(FriendRoster::instance()->user_data_get());
        if (init_result != DWC_INIT_RESULT_DESTROY_OTHER_SETTING) {
            state = WIFI_INIT_DONE;
            break;
        }
        MessageManager::instance()->copy_text(MSG_BANK_WFC, MSG_WFC_USER_INFO_ERASED, erased_text,
                                              190);
        texts[0] = MessageManager::instance()->create_text(erased_text, 8, 8, MSG_MODE_INSTANT,
                                                           FONT_WINDOW, 1);
        texts[0]->set_depth(2);
        brightness_fade_start(BRIGHTNESS_FADE_FROM_WHITE, 0, 1);
        state = WIFI_INIT_ERASED_NOTICE;
        break;
    case WIFI_INIT_ERASED_NOTICE:
        /* wait is never set: it starts with whatever the pool block held, so a positive leftover
         * delays the touch that closes the notice. */
        if (wait > 0) {
            wait--;
            break;
        }
        if ((g_touch_flags & TOUCH_PRESSED) == 0)
            break;
        for (i = 0; i < 1; i++) {
            if (texts[i] != 0) {
                delete texts[i];
                texts[i] = 0;
            }
        }
        g_object_manager.pool[POOL_MSG]->release_all();
        state = WIFI_INIT_DONE;
        break;
    case WIFI_INIT_DONE:
        title_page_request(TITLE_PAGE_LICENSE_LOGO, 1);
        return false;
    /* No way out: the title stays on the read error, and soft reset is off for the whole title
     * scene. */
    case WIFI_INIT_READ_FAILED:
        break;
    }
    return true;
}
