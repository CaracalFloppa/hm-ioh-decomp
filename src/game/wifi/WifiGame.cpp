/* WifiGame.cpp: the Wi-Fi mode's scene: its pages, the lower screen's message window with its
 * choice buttons, the text sprites and the touch test its child screens share, and the records it
 * uploads. The class is in game/wifi/WifiGame.hpp. */
#include "system/filesystem/File.hpp"
#include "game/wifi/WifiGame.hpp"

#include <nitro/gx/g3imm.h>
#include <nitro/gx/gx.h>
#include <nitro/fx/fx.h>
#include <nitro/gx/g3x.h>
#include <nitro/gx/gx_vramcnt.h>
#include <nitro/mi/memory.h>
#include <nitro/os/common/system.h>
#include <string.h>
#include <nnsys/g2d/fmt/g2d_Common_data.h>
#include <nnsys/g3d/util.h>
#include <nitro.h>
#include <nnsys/g2d/g2d_Softsprite.h>
#include <nnsys/g3d/glbstate.h>
#include <base/dwc_ranking.h>

#include "common/game_stat_ids.hpp"
#include "common/heap.h"
#include "common/item_ids.hpp"
#include "common/language.hpp"
#include "common/message_ids.hpp"
#include "common/npc_ids.hpp"
#include "common/object_manager.hpp"
#include "common/ranking_labels.hpp"
#include "common/sound_labels.hpp"
#include "common/types.h"

#include "game/animals/animal_record.hpp"
#include "game/game_state/game_state.hpp"
#include "game/game_state/records_object.hpp"
#include "game/items/item_containers.hpp"
#include "game/items/item_stack.hpp"
#include "game/items/ItemDataBase.hpp"
#include "game/wifi/ChatLobby.hpp"
#include "game/wifi/friend_roster.hpp"
#include "game/wifi/Friendcode.hpp"
#include "game/wifi/FriendList.hpp"
#include "game/wifi/RankingDisp.hpp"
#include "game/wifi/SubFriendList.hpp"
#include "game/wifi/SubVChatRoom.hpp"
#include "game/wifi/wifi_voice_chat.hpp"
#include "game/wifi/Wifisystem.hpp"
#include "game/wifi/wm_exchange_node.hpp"
#include "game/wifi/wm_scene.hpp"

#include "main/FarmMain.hpp"

#include "system/input/input.hpp"
#include "system/math/random.hpp"
#include "system/objects/object_node.hpp"
#include "system/render/gx_display_init.hpp"
#include "system/render/model.hpp"
#include "system/render/widget_list.hpp"
#include "system/save/save_data.hpp"
#include "system/scene/scene_manager.hpp"
#include "system/sound/sound.hpp"
#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/brightness_fade.hpp"
#include "system/sprite/cell.hpp"
#include "system/sprite/sprite.hpp"
#include "system/sprite/sprite_types.hpp"
#include "system/text/Font.hpp"
#include "system/text/MessageManager.hpp"
#include "system/text/Msg.hpp"
#include "system/text/MsgSelect.hpp"
#include "system/text/sjis.hpp"

#include "ui/name_entry/InputScreen.hpp"
#include "ui/name_entry/SubNameBirth.hpp"
#include "ui/rucksack/BoxSutekiWeapon.hpp"

// --------------------
// CONSTANTS
// --------------------

/* dog_cell_names: each mark's three file names, in this order */
enum WindowMarkFile { WINDOW_MARK_TILES, WINDOW_MARK_CELLS, WINDOW_MARK_ANIMS, WINDOW_MARK_FILES };
#define SAVING_TEXT_FRAMES 3 /* the saving message's dots */
#define SAVING_TEXT_FRAME_TIME 20

#define WIFI_REGISTERED_NOTICE_FRAMES 120    /* the "registered" message stays this long */
#define WIFI_EXCHANGE_PARENT_DELAY_FRAMES 60 /* before the parent waits for a child */
#define WIFI_EXCHANGE_SEND_DELAY 120         /* before the first packet */

// --------------------
// DATA
// --------------------

/* The number of banned words banned_word_in_name checks (from MSG_LABEL_NAMES on). Nothing
 * writes it, so it stays 0 and the check passes every name. */
static u16 banned_word_count;
/* The choice buttons' rectangles (x, y, w, h), one per key before WIFI_KEY_RETURN. */
static const short s_choice_rects[WIFI_KEY_RETURN][WIFI_RECT_FIELDS] = {
    /* WIFI_KEY_YES */ {56, 152, 64, 32},
    /* WIFI_KEY_NO */ {136, 152, 64, 32},
    /* WIFI_KEY_OK */ {96, 152, 64, 32},
};
/* The running dog's and its shadow's tile, cell and animation names. */
static const char *dog_cell_names[] = {
    "dog_icon.NCBR",        "dog_icon.NCER",        "dog_icon.NANR",
    "dog_icon_shadow.NCBR", "dog_icon_shadow.NCER", "dog_icon_shadow.NANR",
};
/* The lower screen's pictures, the return button's among them, per language. */
static const char *const console_bins[LANGUAGE_COUNT] = {
    /* LANGUAGE_ENGLISH */ "rom/console/communication_Eng.bin",
    /* LANGUAGE_FRENCH */ "rom/console/communication_Fre.bin",
    /* LANGUAGE_GERMAN */ "rom/console/communication_Ger.bin",
    /* LANGUAGE_ITALIAN */ "rom/console/communication_Ita.bin",
    /* LANGUAGE_SPANISH */ "rom/console/communication_Spa.bin",
};
static const char *const return_button_tiles[LANGUAGE_COUNT] = {
    /* LANGUAGE_ENGLISH */ "rom/pics/console/bin/return_button_Eng.NCBR",
    /* LANGUAGE_FRENCH */ "rom/pics/console/bin/return_button_Fre.NCBR",
    /* LANGUAGE_GERMAN */ "rom/pics/console/bin/return_button_Ger.NCBR",
    /* LANGUAGE_ITALIAN */ "rom/pics/console/bin/return_button_Ita.NCBR",
    /* LANGUAGE_SPANISH */ "rom/pics/console/bin/return_button_Spa.NCBR",
};
static const char *const return_button_cells[LANGUAGE_COUNT] = {
    /* LANGUAGE_ENGLISH */ "rom/pics/console/bin/return_button_Eng.NCER",
    /* LANGUAGE_FRENCH */ "rom/pics/console/bin/return_button_Fre.NCER",
    /* LANGUAGE_GERMAN */ "rom/pics/console/bin/return_button_Ger.NCER",
    /* LANGUAGE_ITALIAN */ "rom/pics/console/bin/return_button_Ita.NCER",
    /* LANGUAGE_SPANISH */ "rom/pics/console/bin/return_button_Spa.NCER",
};
static const char *const return_button_anims[LANGUAGE_COUNT] = {
    /* LANGUAGE_ENGLISH */ "rom/pics/console/bin/return_button_Eng.NANR",
    /* LANGUAGE_FRENCH */ "rom/pics/console/bin/return_button_Fre.NANR",
    /* LANGUAGE_GERMAN */ "rom/pics/console/bin/return_button_Ger.NANR",
    /* LANGUAGE_ITALIAN */ "rom/pics/console/bin/return_button_Ita.NANR",
    /* LANGUAGE_SPANISH */ "rom/pics/console/bin/return_button_Spa.NANR",
};

// --------------------
// FUNCTIONS
// --------------------

/* Soft reset off, the fade, the Wi-Fi system and the displays; the scene's object pools;
 * rom/console/communication_<lang>.bin and its table; the background, the message window, the
 * choice buttons, the return button and the dog; the 0x100 text slots; the upper screen. */
WifiGame::WifiGame()
{
    soft_reset_allowed = 0;
    brightness_fade_state_reset();
    wifi_start();
    wm_scene_flags_clear();
    display_init();

    for (int i = 0; i < OBJECT_POOL_COUNT; ++i)
        g_object_manager.pool[i] = 0;

    g_object_manager.pool[POOL_WIFISYSTEM] = new ObjectPool(sizeof(Wifisystem), 1);
    g_object_manager.pool[POOL_FRIENDCODE] = new ObjectPool(sizeof(Friendcode), 1);
    g_object_manager.pool[POOL_FRIEND_LIST] = new ObjectPool(sizeof(FriendList), 1);
    g_object_manager.pool[POOL_CHAT_LOBBY] = new ObjectPool(sizeof(ChatLobby), 1);
    g_object_manager.pool[POOL_RANKING_DISP] = new ObjectPool(sizeof(RankingDisp), 1);
    g_object_manager.pool[POOL_INPUT_SCREEN] = new ObjectPool(sizeof(InputScreen), 1);
    g_object_manager.pool[POOL_WM_EXCHANGE_NODE] = new ObjectPool(sizeof(WmExchangeNode), 1);
    g_object_manager.pool[POOL_SUB_FRIEND_LIST] = new ObjectPool(sizeof(SubFriendList), 1);
    g_object_manager.pool[POOL_SUB_VCHAT_ROOM] = new ObjectPool(sizeof(SubVChatRoom), 1);
    g_object_manager.pool[POOL_SUB_NAME_BIRTH] = new ObjectPool(sizeof(SubNameBirth), 1);
    g_object_manager.pool[POOL_MSG] = new ObjectPool(sizeof(Msg), MSG_POOL_BLOCKS);

    background = sprite_create_screen_sized("rom/pics/console/bin/bg00.NCBR",
                                            "rom/pics/console/bin/bg00.NCLR", 128, 96, 256, 192,
                                            CELL_SPRITE_SCROLL);
    background->scroll_s_step = -1;
    background->scroll_t_step = -1;
    background->set_depth(0);

    {
        File file;
        file.open(console_bins[LANGUAGE_ENGLISH]);
        gfx = new ("WifiGame.cpp(169)") u8[file.length()];
        file.read(file.length(), gfx);
        file.close();
        gfx_table = new ("WifiGame.cpp(173)") XbbTable(gfx);
    }

    {
        NNSG2dBinaryFileHeader *chr =
            static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name("com_window00.NCBR"));
        NNSG2dBinaryFileHeader *pltt =
            static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name("com_window00.NCLR"));
        window = sprite_create_screen_named(chr, pltt, 128, 128, "com_window00.NCBR",
                                            "com_window00.NCLR", 0, 1);
        window->set_depth(1);
    }

    for (int i = 0; i < WIFI_CHOICE_BUTTONS; ++i) {
        NNSG2dBinaryFileHeader *chr =
            static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name("com_yesno.NCBR"));
        NNSG2dBinaryFileHeader *pltt =
            static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name("com_window00.NCLR"));
        NNSG2dBinaryFileHeader *cells =
            static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name("com_yesno.NCER"));
        NNSG2dBinaryFileHeader *anims =
            static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name("com_yesno.NANR"));
        (choice_buttons[i] = cell_create_data_animated(
             chr, pltt, cells, anims, "com_yesno.NCBR", "com_window00.NCLR", "com_yesno.NCER",
             "com_yesno.NANR", s_choice_rects[i][WIFI_RECT_X], s_choice_rects[i][WIFI_RECT_Y]))
            ->set_depth(10);
        choice_buttons[i]->sequence_set(i * WIFI_CHOICE_LOOK_COUNT);
        choice_timers[i] = 0;
    }

    return_button = cell_create_files(
        return_button_tiles[LANGUAGE_ENGLISH], "rom/pics/console/bin/return_button.NCLR",
        return_button_cells[LANGUAGE_ENGLISH], return_button_anims[LANGUAGE_ENGLISH], 256, 192);
    return_button->sequence_set(0);
    return_button->set_depth(1);

    return_pressed = 0;
    for (int i = 0, name_index = 0; i < ARRAY_COUNT(dog_cells); ++i) {
        const char *animation = dog_cell_names[name_index + WINDOW_MARK_ANIMS];
        NNSG2dBinaryFileHeader *chr = static_cast<NNSG2dBinaryFileHeader *>(
            gfx_table->data_by_name(dog_cell_names[name_index + WINDOW_MARK_TILES]));
        NNSG2dBinaryFileHeader *pltt =
            static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name("dog_icon.NCLR"));
        NNSG2dBinaryFileHeader *cells = static_cast<NNSG2dBinaryFileHeader *>(
            gfx_table->data_by_name(dog_cell_names[name_index + WINDOW_MARK_CELLS]));
        NNSG2dBinaryFileHeader *anims =
            static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(animation));
        (dog_cells[i] = cell_create_data_animated(
             chr, pltt, cells, anims, dog_cell_names[name_index + WINDOW_MARK_TILES],
             "dog_icon.NCLR", dog_cell_names[name_index + WINDOW_MARK_CELLS], animation, 0, 0))
            ->set_depth(3 - i);
        dog_cells[i]->sequence_set(0);
        name_index += WINDOW_MARK_FILES;
    }

    {
        NNSG2dBinaryFileHeader *chr =
            static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name("voice_chat07.NCBR"));
        NNSG2dBinaryFileHeader *pltt =
            static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name("voice_chat07.NCLR"));
        NNSG2dBinaryFileHeader *cells =
            static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name("voice_chat07.NCER"));
        NNSG2dBinaryFileHeader *anims =
            static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name("voice_chat07.NANR"));
        vchat_icon = cell_create_data_animated(chr, pltt, cells, anims, "voice_chat07.NCBR",
                                               "voice_chat07.NCLR", "voice_chat07.NCER",
                                               "voice_chat07.NANR", 128, 96);
        vchat_icon->set_depth(3);
        vchat_icon->sequence_set(0);
    }

    for (int i = 0; i < ARRAY_COUNT(comm_icons); ++i) {
        NNSG2dBinaryFileHeader *chr = static_cast<NNSG2dBinaryFileHeader *>(
            gfx_table->data_by_name("communication_icon.NCBR"));
        NNSG2dBinaryFileHeader *pltt = static_cast<NNSG2dBinaryFileHeader *>(
            gfx_table->data_by_name("communication_icon.NCLR"));
        NNSG2dBinaryFileHeader *cells = static_cast<NNSG2dBinaryFileHeader *>(
            gfx_table->data_by_name("communication_icon.NCER"));
        NNSG2dBinaryFileHeader *anims = static_cast<NNSG2dBinaryFileHeader *>(
            gfx_table->data_by_name("communication_icon.NANR"));
        (comm_icons[i] = cell_create_data_animated(
             chr, pltt, cells, anims, "communication_icon.NCBR", "communication_icon.NCLR",
             "communication_icon.NCER", "communication_icon.NANR", 128, 96))
            ->set_depth(11);
        comm_icons[i]->sequence_set(i);
    }

    next_scene = WORLD_SCENE_NONE;
    page = WIFI_PAGE_FADE_IN;
    background_visible = 1;
    shown_parts = 0;
    for (int i = 0; i < WIFI_TEXT_SLOT_COUNT; ++i)
        texts[i] = 0;

    menu = new ("WifiGame.cpp(392)") MsgSelect;
    unk_4AC = -1;
    for (int i = 0; i < WIFI_WINDOW_TEXT_COUNT; ++i)
        window_block_slots[i] = -1;

    window_blocks_left = 0;
    next_window_block = 0;
    wifi_system = 0;
    friendcode = 0;
    friend_list = 0;
    input_screen = 0;
    chat_lobby = 0;
    ranking = 0;
    exchange_node = 0;
    panel = 0;
    records_buffer = 0;
    panel = new (g_object_manager.pool[POOL_SUB_VCHAT_ROOM]) SubVChatRoom;

    unk_014 = 0;
    for (int i = 0; i < ARRAY_COUNT(unk_034); ++i) {
        unk_018[i] = 0;
        unk_034[i] = -1;
    }
    unk_018[2] = 1;
    unk_018[3] = 1;
    vblank_handler_install(1);
}

/* The usual V-blank handler back, the voice chat room's and the texts' nodes released, the menu,
 * the cells, sprites and the .bin freed, every object pool emptied and deleted, the fonts and draw
 * lists cleared; then the next scene. */
WifiGame::~WifiGame()
{
    int i;

    vblank_handler_install(0);
    if (panel != 0)
        panel->release = 1;
    for (i = 0; i < WIFI_TEXT_SLOT_COUNT; i++) {
        if (texts[i] != 0)
            texts[i]->release = 1;
    }
    menu->clear_items();
    delete menu;
    for (i = 0; i < ARRAY_COUNT(comm_icons); i++)
        Cell::release(comm_icons[i], 1);
    Cell::release(vchat_icon, 1);
    for (i = 0; i < ARRAY_COUNT(dog_cells); i++)
        Cell::release(dog_cells[i], 1);
    Cell::release(return_button, 0);
    for (i = 0; i < WIFI_CHOICE_BUTTONS; i++)
        Cell::release(choice_buttons[i], 1);
    CellSprite::destroy(window);
    delete gfx_table;
    delete[] gfx;
    CellSprite::destroy(background);
    for (i = 0; i < OBJECT_POOL_COUNT; i++) {
        if (g_object_manager.pool[i] != 0) {
            g_object_manager.pool[i]->release_all();
            g_object_manager.pool[i]->update();
        }
    }
    for (i = 0; i < OBJECT_POOL_COUNT; i++)
        delete g_object_manager.pool[i];
    font_unload_all();
    BillboardDrawList::instance()->clear();
    WidgetList::instance()->clear();
    ModelList::instance()->clear();
    SceneManager::instance()->request(next_scene);
    soft_reset_allowed = 1;
}

void WifiGame::render()
{
    const u8 *color = gx_light_color_get();

    gx_light_color_set(GX_LIGHT_CHANNEL_FULL, GX_LIGHT_CHANNEL_FULL, GX_LIGHT_CHANNEL_FULL);
    G3_MaterialColorDiffAmb(GX_RGB(31, 31, 31), GX_RGB(31, 31, 31), TRUE);
    G3_MaterialColorSpecEmi(GX_RGB(16, 16, 16), GX_RGB(0, 0, 0), FALSE);
    G3_PolygonAttr(GX_LIGHTMASK_NONE, GX_POLYGONMODE_MODULATE, GX_CULL_NONE, 0, 31,
                   GX_POLYGON_ATTR_MISC_FAR_CLIPPING | GX_POLYGON_ATTR_MISC_DISP_1DOT);
    G3_Begin(GX_BEGIN_TRIANGLES);
    G3_End();

    NNS_G3dGlbLightVector(GX_LIGHTID_0, 0, -FX16_ONE, -FX16_ONE);
    NNS_G3dGlbLightColor(GX_LIGHTID_0,
                         GX_RGB(color[GX_LIGHT_RED], color[GX_LIGHT_GREEN], color[GX_LIGHT_BLUE]));
    NNS_G3dGlbLightVector(GX_LIGHTID_1, 0, -FX16_ONE, -FX16_ONE);
    NNS_G3dGlbLightColor(GX_LIGHTID_1, GX_RGB(31, 31, 31));
    G3_LightVector(GX_LIGHTID_0, 0, -FX16_ONE, -FX16_ONE);
    G3_LightColor(GX_LIGHTID_0,
                  GX_RGB(color[GX_LIGHT_RED], color[GX_LIGHT_GREEN], color[GX_LIGHT_BLUE]));

    if (window_block_slots[0] != -1) {
        window->set_depth(window_z - 1);
        BillboardDrawList::instance()->submit(window);
    }
    if (background_visible)
        BillboardDrawList::instance()->submit(background);

    g_object_manager.pool[POOL_RANKING_DISP]->render();
    g_object_manager.pool[POOL_SUB_VCHAT_ROOM]->render();
    g_object_manager.pool[POOL_SUB_FRIEND_LIST]->render();
    g_object_manager.pool[POOL_FRIENDCODE]->render();
    g_object_manager.pool[POOL_FRIEND_LIST]->render();
    g_object_manager.pool[POOL_CHAT_LOBBY]->render();
    g_object_manager.pool[POOL_INPUT_SCREEN]->render();
    g_object_manager.pool[POOL_SUB_NAME_BIRTH]->render();
    g_object_manager.pool[POOL_MSG]->render();

    NNS_G2dSetupSoftwareSpriteCamera();
    render_ticks = OS_GetTick();
    BillboardDrawList::instance()->draw();
    render_ticks = OS_GetTick() - render_ticks;

    widget_ticks = OS_GetTick();
    WidgetList::instance()->render();
    widget_ticks = OS_GetTick() - widget_ticks;
}

void WifiGame::vblank()
{
    g_object_manager.pool[POOL_WM_EXCHANGE_NODE]->vblank();
    g_object_manager.pool[POOL_SUB_FRIEND_LIST]->vblank();
    g_object_manager.pool[POOL_SUB_VCHAT_ROOM]->vblank();
    g_object_manager.pool[POOL_SUB_NAME_BIRTH]->vblank();
}

/* Release the VRAM banks, set both screens up again, load the font and the sound group
 * GROUP_SE_MEMORY. */
void WifiGame::display_init()
{
    GX_DisableBankForBG();
    GX_DisableBankForOBJ();
    GX_DisableBankForBGExtPltt();
    GX_DisableBankForOBJExtPltt();
    GX_DisableBankForTex();
    GX_DisableBankForTexPltt();
    GX_DisableBankForClearImage();
    FX_Init();
    NNS_G3dInit();
    gx_display_init_hook_pre_main();
    gx_display_init_main();
    gx_display_init_hook_pre_sub();
    gx_display_init_sub();
    GX_SetDispSelect(GX_DISP_SELECT_SUB_MAIN);
    gx_light_color_reset();
    font_load_index();
    sound_heap_set_state(1);
    sound_load_group(GROUP_SE_MEMORY);
    sound_heap_save_state();
    OS_WaitVBlankIntr();
}

/* Empty the draw lists before a page update. */
void WifiGame::lists_clear()
{
    BillboardDrawList::instance()->clear();
    WidgetList::instance()->clear();
    ModelList::instance()->clear();
    G3X_Reset();
    G3X_ResetMtxStack();
    sound_update();
}

/* The return button's rectangle (x, y, w, h): the pages' cancel key, WIFI_KEY_RETURN. */
static const short return_button_rect[WIFI_RECT_FIELDS] = {
    /* WIFI_RECT_X */ 224,
    /* WIFI_RECT_Y */ 172,
    /* WIFI_RECT_W */ 32,
    /* WIFI_RECT_H */ 24,
};

/* The saving message's three frames (update's save step). */
static const char *saving_texts[SAVING_TEXT_FRAMES] = {
    "Saving.@nPlease wait.",
    "Saving..@nPlease wait.",
    "Saving...@nPlease wait.",
};

/* The scene's pages: the opening question and the save, the ESRB notice, the player's name
 * (InputScreen) when none is set, the Wi-Fi menu (the friend list, the voice-chat lobby, the
 * local exchange, the ranking menu, quit), each page's child screen with its fades, and the
 * saves after a change to the friend roster; then the window's next block every other frame,
 * the child screens' pools, the antenna, and the window, choice and icon cells. */
bool WifiGame::update()
{
    /* unk_04, unk_08 and unk_18: no code reads them. */
    static int unk_04;
    static int unk_08;
    static int save_frames;  /* the save's frames so far */
    static int saving_frame; /* saving_texts' frame */
    static u8 line_frame;    /* the window shows its next block every other frame */
    static int unk_18;

    lists_clear();
    if (next_scene != WORLD_SCENE_NONE)
        return false;

    switch (page) {
    case WIFI_PAGE_FADE_IN:
        brightness_fade_start(BRIGHTNESS_FADE_FROM_BLACK, 2, FADE_SCREEN_MAIN);
        brightness_fade_start(BRIGHTNESS_FADE_FROM_BLACK, 2, FADE_SCREEN_SUB);
        page = WIFI_PAGE_FADE_IN_WAIT;
        break;
    case WIFI_PAGE_FADE_IN_WAIT:
        if (!brightness_fade_active(FADE_SCREEN_MAIN) && !brightness_fade_active(FADE_SCREEN_SUB)) {
            FriendRoster::instance()->own_name_set(GameState::s_instance->player_name);
            page = WIFI_PAGE_SAVE_PROMPT;
        }
        break;
    case WIFI_PAGE_SAVE_PROMPT: {
        char text[90];

        MessageManager::instance()->copy_text(MSG_BANK_LABELS, MSG_LABEL_SAVE_FIRST_PROMPT, text,
                                              sizeof(text));
        window_text_set(text, 8, 8, 10, FONT_WINDOW);
        shown_parts = WIFI_GAME_SHOW_CHOICE_PAIR;
        choice_reset(s_choice_rects[WIFI_KEY_YES][WIFI_RECT_Y]);
        page = WIFI_PAGE_SAVE_PROMPT_WAIT;
        break;
    }
    case WIFI_PAGE_SAVE_PROMPT_WAIT: {
        int choice = choice_update();

        if (choice < 0)
            break;
        shown_parts = 0;
        window_text_clear();
        if (choice == WIFI_KEY_YES) {
            message_create(MSG_BANK_WFC, MSG_WFC_SAVING, 8, 8, 10, FONT_WINDOW);
            save_job_start(GameState::s_instance->save_slot_get());
            page = WIFI_PAGE_SAVING;
            save_frames = 0;
        } else {
            page = WIFI_PAGE_QUIT;
        }
        break;
    }
    case WIFI_PAGE_SAVING: {
        /* The save: SaveJobResult. */
        SaveJobResult result = save_job_update();

        if (result != SAVE_JOB_RESULT_RUNNING) {
            shown_parts = 0;
            window_text_clear();
            if (result == SAVE_JOB_RESULT_WRITTEN) {
                char saved_text[130];

                MessageManager::instance()->copy_text(MSG_BANK_LABELS, MSG_LABEL_AUTOSAVE_NOTICE,
                                                      saved_text, 130);
                window_text_set(saved_text, 8, 8, 10, FONT_WINDOW);
                shown_parts = WIFI_GAME_SHOW_CHOICE_ONE;
                choice_reset(s_choice_rects[WIFI_KEY_YES][WIFI_RECT_Y]);
                page = WIFI_PAGE_SAVED_NOTICE_WAIT;
            } else {
                message_create(MSG_BANK_WFC, MSG_WFC_WRITE_FAILED, 8, 8, 10, FONT_WINDOW);
                page = WIFI_PAGE_SAVE_FAILED;
            }
            break;
        }
        if (save_frames == 0)
            window_text_clear();
        save_frames++;
        saving_frame = save_frames / SAVING_TEXT_FRAME_TIME % SAVING_TEXT_FRAMES;
        if (window_block_slots[0] != -1) {
            text_release(window_block_slots[0]);
            window_block_slots[0] = -1;
        }
        window_block_slots[0] = text_create(saving_texts[saving_frame], 8, 8, 10, FONT_WINDOW);
        break;
    }
    case WIFI_PAGE_SAVED_NOTICE_WAIT: {
        if (choice_update() < 0)
            break;
        shown_parts = 0;
        window_text_clear();
        char notice[] = "Online Interactions Not Rated@nby the ESRB";
        window_text_set(notice, 8, 8, 10, FONT_WINDOW);
        shown_parts = WIFI_GAME_SHOW_CHOICE_ONE;
        choice_reset(s_choice_rects[WIFI_KEY_YES][WIFI_RECT_Y]);
        page = WIFI_PAGE_RATING_NOTICE_WAIT;
        break;
    }
    case WIFI_PAGE_RATING_NOTICE_WAIT:
        if (choice_update() < 0)
            break;
        shown_parts = 0;
        window_text_clear();
        if (page == WIFI_PAGE_RATING_NOTICE_WAIT) /* always */
            page = WIFI_PAGE_NAME_CHECK;
        else
            page = WIFI_PAGE_QUIT;
        break;
    case WIFI_PAGE_SAVE_FAILED:
        break;
    case WIFI_PAGE_NAME_CHECK:
        if (strlen(FriendRoster::instance()->own_name_get()) == 0) {
            /* panel keeps the address of the released screen: the antenna is still set there. */
            if (panel != 0)
                panel->release = 1;
            input_screen =
                new (g_object_manager.pool[POOL_INPUT_SCREEN]) InputScreen(INPUT_MODE_NAME);
            page = WIFI_PAGE_NAME_ENTRY;
        } else {
            page = WIFI_PAGE_MAIN_MENU;
        }
        break;
    case WIFI_PAGE_NAME_ENTRY:
        if (input_screen->is_done() == true) {
            strcpy(friend_name, input_screen->name_get());
            FriendRoster::instance()->own_name_set(friend_name);
            input_screen->release = 1;
            page = WIFI_PAGE_NAME_DONE;
        }
        break;
    case WIFI_PAGE_NAME_DONE:
        panel = new (g_object_manager.pool[POOL_SUB_VCHAT_ROOM]) SubVChatRoom;
        page = WIFI_PAGE_MAIN_MENU;
        break;
    case WIFI_PAGE_QUIT:
        brightness_fade_start(BRIGHTNESS_FADE_TO_BLACK, 2, FADE_SCREEN_MAIN);
        brightness_fade_start(BRIGHTNESS_FADE_TO_BLACK, 2, FADE_SCREEN_SUB);
        page = WIFI_PAGE_QUIT_WAIT;
        break;
    case WIFI_PAGE_QUIT_WAIT:
        if (!brightness_fade_active(FADE_SCREEN_MAIN) && !brightness_fade_active(FADE_SCREEN_SUB))
            next_scene = WORLD_SCENE_FIELD;
        break;
    case WIFI_PAGE_MAIN_MENU: {
        char rankings[16];
        char voice_chat[16];
        char roster[16];
        char exchange[32];
        char quit[8];

        menu->reset();
        MessageManager::instance()->copy_text(MSG_BANK_LABELS, MSG_LABEL_RANKINGS, rankings, 16);
        MessageManager::instance()->copy_text(MSG_BANK_LABELS, MSG_LABEL_VOICE_CHAT, voice_chat,
                                              16);
        MessageManager::instance()->copy_text(MSG_BANK_LABELS, MSG_LABEL_FRIEND_ROSTER, roster, 16);
        MessageManager::instance()->copy_text(MSG_BANK_LABELS, MSG_LABEL_EXCHANGE_FRIEND_CODES,
                                              exchange, 32);
        MessageManager::instance()->copy_text(MSG_BANK_LABELS, MSG_LABEL_QUIT, quit, 8);
        menu->append(rankings, 16);
        menu->append(voice_chat, 16);
        menu->append(roster, 16);
        menu->append(exchange, 32);
        menu->append(quit, 8);
        menu->layout(128, 96, 5);
        shown_parts = WIFI_GAME_SHOW_MENU;
        shown_parts |= WIFI_GAME_SHOW_MENU_ICONS;
        page = WIFI_PAGE_MAIN_MENU_WAIT;
        break;
    }
    case WIFI_PAGE_MAIN_MENU_WAIT:
        if (!menu->is_finished())
            break;
        shown_parts = 0;
        menu->clear_items();
        save_needed = 0;
        switch (menu->cursor_get()) {
        case WIFI_MAIN_MENU_RANKINGS:
            page = WIFI_PAGE_RANKING_MENU;
            break;
        case WIFI_MAIN_MENU_VOICE_CHAT:
            error_reset();
            page = WIFI_PAGE_CONNECT;
            page_state = WIFI_CONNECT_CHECK;
            ranking_task = WIFI_RANKING_TASK_NONE;
            break;
        case WIFI_MAIN_MENU_ROSTER:
            page = WIFI_PAGE_ROSTER;
            break;
        case WIFI_MAIN_MENU_EXCHANGE:
            page_state = WIFI_EXCHANGE_ROSTER_CHECK;
            page = WIFI_PAGE_EXCHANGE;
            break;
        case WIFI_MAIN_MENU_QUIT:
            page = WIFI_PAGE_QUIT;
            break;
        }
        break;
    case WIFI_PAGE_ROSTER:
        brightness_fade_start(BRIGHTNESS_FADE_TO_BLACK, 2, FADE_SCREEN_MAIN);
        brightness_fade_start(BRIGHTNESS_FADE_TO_BLACK, 2, FADE_SCREEN_SUB);
        page = WIFI_PAGE_ROSTER_FADE_OUT_WAIT;
        break;
    case WIFI_PAGE_ROSTER_FADE_OUT_WAIT:
        if (!brightness_fade_active(FADE_SCREEN_MAIN) && !brightness_fade_active(FADE_SCREEN_SUB)) {
            if (panel != 0)
                panel->release = 1;
            page = WIFI_PAGE_ROSTER_OPEN;
        }
        break;
    case WIFI_PAGE_ROSTER_OPEN:
        friend_list = new (g_object_manager.pool[POOL_FRIEND_LIST]) FriendList(this);
        brightness_fade_start(BRIGHTNESS_FADE_FROM_BLACK, 2, FADE_SCREEN_MAIN);
        brightness_fade_start(BRIGHTNESS_FADE_FROM_BLACK, 2, FADE_SCREEN_SUB);
        shown_parts = WIFI_GAME_SHOW_RETURN;
        page = WIFI_PAGE_ROSTER_FADE_IN_WAIT;
        break;
    case WIFI_PAGE_ROSTER_FADE_IN_WAIT:
        if (!brightness_fade_active(FADE_SCREEN_MAIN) && !brightness_fade_active(FADE_SCREEN_SUB))
            page = WIFI_PAGE_ROSTER_WAIT;
        break;
    case WIFI_PAGE_ROSTER_WAIT:
        if (friend_list->result_get() != FRIEND_LIST_RUNNING) {
            brightness_fade_start(BRIGHTNESS_FADE_TO_BLACK, 2, FADE_SCREEN_MAIN);
            brightness_fade_start(BRIGHTNESS_FADE_TO_BLACK, 2, FADE_SCREEN_SUB);
            page = WIFI_PAGE_ROSTER_CLOSE_WAIT;
        }
        break;
    case WIFI_PAGE_ROSTER_CLOSE_WAIT:
        if (!brightness_fade_active(FADE_SCREEN_MAIN) && !brightness_fade_active(FADE_SCREEN_SUB)) {
            page = friend_list->result_get() == FRIEND_LIST_BACK ? WIFI_PAGE_ROSTER_BACK
                                                                 : WIFI_PAGE_FRIEND_CODE;
            shown_parts = 0;
            friend_list->release = 1;
        }
        break;
    case WIFI_PAGE_ROSTER_BACK:
        panel = new (g_object_manager.pool[POOL_SUB_VCHAT_ROOM]) SubVChatRoom;
        brightness_fade_start(BRIGHTNESS_FADE_FROM_BLACK, 2, FADE_SCREEN_MAIN);
        brightness_fade_start(BRIGHTNESS_FADE_FROM_BLACK, 2, FADE_SCREEN_SUB);
        page = WIFI_PAGE_ROSTER_BACK_WAIT;
        break;
    case WIFI_PAGE_ROSTER_BACK_WAIT:
        if (!brightness_fade_active(FADE_SCREEN_MAIN) && !brightness_fade_active(FADE_SCREEN_SUB)) {
            if (save_needed == 0) {
                page = WIFI_PAGE_MAIN_MENU;
            } else {
                return_page = WIFI_PAGE_MAIN_MENU;
                page = WIFI_PAGE_ROSTER_SAVE;
            }
        }
        break;
    case WIFI_PAGE_FRIEND_CODE:
        panel = new (g_object_manager.pool[POOL_SUB_VCHAT_ROOM]) SubVChatRoom;
        friendcode_result_set(WIFI_FRIENDCODE_PENDING);
        friendcode = new (g_object_manager.pool[POOL_FRIENDCODE]) Friendcode(this);
        brightness_fade_start(BRIGHTNESS_FADE_FROM_BLACK, 2, FADE_SCREEN_MAIN);
        brightness_fade_start(BRIGHTNESS_FADE_FROM_BLACK, 2, FADE_SCREEN_SUB);
        page = WIFI_PAGE_FRIEND_CODE_FADE_IN_WAIT;
        break;
    case WIFI_PAGE_FRIEND_CODE_FADE_IN_WAIT:
        if (!brightness_fade_active(FADE_SCREEN_MAIN) && !brightness_fade_active(FADE_SCREEN_SUB))
            page = WIFI_PAGE_FRIEND_CODE_WAIT;
        break;
    case WIFI_PAGE_FRIEND_CODE_WAIT:
        if (friendcode_result == WIFI_FRIENDCODE_PENDING)
            break;
        if (friendcode_result == WIFI_FRIENDCODE_ENTERED) {
            strcpy(friend_code, (char *)friendcode->code_get());
            page = WIFI_PAGE_FRIEND_CODE_ENTERED;
        } else {
            page = WIFI_PAGE_FRIEND_CODE_CANCELLED;
        }
        brightness_fade_start(BRIGHTNESS_FADE_TO_BLACK, 2, FADE_SCREEN_MAIN);
        brightness_fade_start(BRIGHTNESS_FADE_TO_BLACK, 2, FADE_SCREEN_SUB);
        break;
    case WIFI_PAGE_FRIEND_CODE_CANCELLED:
    case WIFI_PAGE_FRIEND_CODE_ENTERED:
        if (!brightness_fade_active(FADE_SCREEN_MAIN) && !brightness_fade_active(FADE_SCREEN_SUB)) {
            friendcode->release = 1;
            if (page == WIFI_PAGE_FRIEND_CODE_CANCELLED) {
                page = WIFI_PAGE_ROSTER_FADE_OUT_WAIT;
            } else {
                if (panel != 0)
                    panel->release = 1;
                page = WIFI_PAGE_FRIEND_NAME;
            }
        }
        break;
    case WIFI_PAGE_FRIEND_NAME:
        input_screen =
            new (g_object_manager.pool[POOL_INPUT_SCREEN]) InputScreen(INPUT_MODE_FRIEND_NAME);
        brightness_fade_start(BRIGHTNESS_FADE_FROM_BLACK, 2, FADE_SCREEN_MAIN);
        brightness_fade_start(BRIGHTNESS_FADE_FROM_BLACK, 2, FADE_SCREEN_SUB);
        page = WIFI_PAGE_FRIEND_NAME_FADE_IN_WAIT;
        break;
    case WIFI_PAGE_FRIEND_NAME_FADE_IN_WAIT:
        if (!brightness_fade_active(FADE_SCREEN_MAIN) && !brightness_fade_active(FADE_SCREEN_SUB))
            page = WIFI_PAGE_FRIEND_NAME_WAIT;
        break;
    case WIFI_PAGE_FRIEND_NAME_WAIT:
        if (input_screen->is_done() == true) {
            strcpy(friend_name, input_screen->name_get());
            brightness_fade_start(BRIGHTNESS_FADE_TO_BLACK, 2, FADE_SCREEN_MAIN);
            brightness_fade_start(BRIGHTNESS_FADE_TO_BLACK, 2, FADE_SCREEN_SUB);
            page = WIFI_PAGE_FRIEND_NAME_CLOSE_WAIT;
        }
        break;
    case WIFI_PAGE_FRIEND_NAME_CLOSE_WAIT:
        if (!brightness_fade_active(FADE_SCREEN_MAIN) && !brightness_fade_active(FADE_SCREEN_SUB)) {
            input_screen->release = 1;
            page = WIFI_PAGE_FRIEND_RANCH;
        }
        break;
    case WIFI_PAGE_FRIEND_RANCH:
        input_screen = new (g_object_manager.pool[POOL_INPUT_SCREEN])
            InputScreen(INPUT_MODE_FRIEND_RANCH_NAME);
        brightness_fade_start(BRIGHTNESS_FADE_FROM_BLACK, 2, FADE_SCREEN_MAIN);
        brightness_fade_start(BRIGHTNESS_FADE_FROM_BLACK, 2, FADE_SCREEN_SUB);
        page = WIFI_PAGE_FRIEND_RANCH_FADE_IN_WAIT;
        break;
    case WIFI_PAGE_FRIEND_RANCH_FADE_IN_WAIT:
        if (!brightness_fade_active(FADE_SCREEN_MAIN) && !brightness_fade_active(FADE_SCREEN_SUB))
            page = WIFI_PAGE_FRIEND_RANCH_WAIT;
        break;
    case WIFI_PAGE_FRIEND_RANCH_WAIT:
        if (input_screen->is_done() == true) {
            strcpy(friend_ranch_name, input_screen->name_get());
            int slot = FriendRoster::instance()->friend_add_code(friend_code);
            if (slot >= 0) {
                FriendRoster::instance()->friend_name_set(slot, friend_name);
                FriendRoster::instance()->friend_ranch_name_set(slot, friend_ranch_name);
                save_needed = 1;
            }
            brightness_fade_start(BRIGHTNESS_FADE_TO_BLACK, 2, FADE_SCREEN_MAIN);
            brightness_fade_start(BRIGHTNESS_FADE_TO_BLACK, 2, FADE_SCREEN_SUB);
            page = WIFI_PAGE_FRIEND_RANCH_CLOSE_WAIT;
        }
        break;
    case WIFI_PAGE_FRIEND_RANCH_CLOSE_WAIT:
        if (!brightness_fade_active(FADE_SCREEN_MAIN) && !brightness_fade_active(FADE_SCREEN_SUB)) {
            input_screen->release = 1;
            page = WIFI_PAGE_ROSTER_OPEN;
        }
        break;
    case WIFI_PAGE_CONNECT:
        connect_page_update();
        if (page_state == WIFI_CONNECT_CANCELLED) {
            if (ranking_task == WIFI_RANKING_TASK_NONE)
                page = WIFI_PAGE_MAIN_MENU;
            else
                page = WIFI_PAGE_RANKING_MENU;
        } else if (page_state == WIFI_CONNECT_DISCONNECT) {
            return_page = ranking_task == WIFI_RANKING_TASK_NONE ? WIFI_PAGE_MAIN_MENU
                                                                 : WIFI_PAGE_RANKING_MENU;
            page = WIFI_PAGE_DISCONNECT;
        } else if (page_state == WIFI_CONNECT_DONE) {
            if (ranking_task == WIFI_RANKING_TASK_NONE) {
                page = WIFI_PAGE_LOBBY;
            } else if (ranking_task == WIFI_RANKING_TASK_REGISTER) {
                page_state = WIFI_RECORDS_TIME_CHECK;
                page = WIFI_PAGE_RECORDS_REGISTER;
            } else {
                page_state = WIFI_RECORDS_TIME_CHECK;
                page = WIFI_PAGE_RECORDS_SUBMIT;
            }
        }
        break;
    case WIFI_PAGE_DISCONNECT:
        if (!wifi_silent_shutdown)
            message_create(MSG_BANK_WFC, MSG_WFC_DISCONNECTING, 8, 8, 10, FONT_WINDOW);
        page = WIFI_PAGE_DISCONNECT_START;
        break;
    case WIFI_PAGE_DISCONNECT_START:
        if (wifi_shutdown_begin())
            page = WIFI_PAGE_DISCONNECT_WAIT;
        break;
    case WIFI_PAGE_DISCONNECT_WAIT:
        if (wifi_state_get() != WIFI_STATE_SHUTDOWN_DONE)
            break;
        if (wifi_system != 0) {
            wifi_system->release = 1;
            wifi_system = 0;
            GameState::s_instance->wireless_active = false;
        }
        if (!wifi_silent_shutdown) {
            window_text_clear();
            message_create(MSG_BANK_WFC, MSG_WFC_DISCONNECTED, 8, 8, 10, FONT_WINDOW);
            shown_parts = WIFI_GAME_SHOW_CHOICE_ONE;
            choice_reset(s_choice_rects[WIFI_KEY_YES][WIFI_RECT_Y]);
        }
        page = WIFI_PAGE_DISCONNECTED_WAIT;
        break;
    case WIFI_PAGE_DISCONNECTED_WAIT:
        if (choice_update() >= 0 || wifi_silent_shutdown == true) {
            shown_parts = 0;
            window_text_clear();
            if (wifi_friends_changed_take() == true)
                save_needed = 1;
            if (save_needed == 1)
                page = WIFI_PAGE_ROSTER_SAVE;
            else
                page = return_page;
        }
        wifi_silent_shutdown = 0;
        break;
    case WIFI_PAGE_LOBBY:
        error_reset();
        chat_lobby = new (g_object_manager.pool[POOL_CHAT_LOBBY]) ChatLobby(this);
        shown_parts = 0;
        page = WIFI_PAGE_LOBBY_WAIT;
        break;
    case WIFI_PAGE_LOBBY_WAIT: {
        ChatLobbyResult result = chat_lobby->result_get();

        if (result == CHAT_LOBBY_RUNNING)
            break;
        chat_lobby->release = 1;
        shown_parts = 0;
        switch (result) {
        case CHAT_LOBBY_ERROR:
            page = WIFI_PAGE_LOBBY_ERROR;
            break;
        case CHAT_LOBBY_QUIT:
            return_page = WIFI_PAGE_MAIN_MENU;
            page = WIFI_PAGE_DISCONNECT;
            break;
        case CHAT_LOBBY_MATCHED:
            page = WIFI_PAGE_LOBBY_MATCHED;
            break;
        case CHAT_LOBBY_HOSTING:
            page = WIFI_PAGE_LOBBY_HOSTING;
            break;
        }
        break;
    }
    case WIFI_PAGE_LOBBY_ERROR:
        error_reset();
        page = WIFI_PAGE_LOBBY_ERROR_WAIT;
        break;
    case WIFI_PAGE_LOBBY_ERROR_WAIT:
        switch (error_update()) {
        case WIFI_ERROR_LOGGED_IN:
            page = WIFI_PAGE_LOBBY;
            break;
        case WIFI_ERROR_LOGGED_OUT:
            return_page = WIFI_PAGE_MAIN_MENU;
            page = WIFI_PAGE_DISCONNECT;
            break;
        }
        break;
    case WIFI_PAGE_LOBBY_HOSTING:
    case WIFI_PAGE_LOBBY_MATCHED:
        page_state = WIFI_VCHAT_FADE_OUT;
        page = WIFI_PAGE_VOICE_CHAT;
        break;
    case WIFI_PAGE_VOICE_CHAT:
        voice_chat_page_update();
        if (page_state == WIFI_VCHAT_ERROR_DONE) {
            shown_parts &= ~WIFI_GAME_SHOW_VCHAT_ICON;
            return_page = WIFI_PAGE_MAIN_MENU;
            page = WIFI_PAGE_DISCONNECT;
        } else if (page_state == WIFI_VCHAT_CLOSED) {
            shown_parts &= ~WIFI_GAME_SHOW_VCHAT_ICON;
            return_page = WIFI_PAGE_MAIN_MENU;
            page = WIFI_PAGE_DISCONNECT;
        }
        break;
    case WIFI_PAGE_RANKING_MENU: {
        char *item = new ("WifiGame.cpp(1526)") char[WIFI_MENU_ITEM_SIZE];

        menu->reset();
        for (int i = 0; i < WIFI_RANKING_MENU_COUNT; i++) {
            MessageManager::instance()->copy_text(MSG_BANK_WIFI_MENU, MSG_WIFI_RANKING_MENU + i,
                                                  item, WIFI_MENU_ITEM_SIZE);
            menu->append(item, 30);
        }
        delete[] item;
        menu->layout(128, 96, 5);
        shown_parts = WIFI_GAME_SHOW_MENU;
        shown_parts |= WIFI_GAME_SHOW_RANKING_ICONS;
        page = WIFI_PAGE_RANKING_MENU_WAIT;
        break;
    }
    case WIFI_PAGE_RANKING_MENU_WAIT:
        if (!menu->is_finished())
            break;
        shown_parts = 0;
        menu->clear_items();
        switch (menu->cursor_get()) {
        case WIFI_RANKING_MENU_REGISTER:
            error_reset();
            save_needed = 0;
            page = WIFI_PAGE_CONNECT;
            page_state = WIFI_CONNECT_CHECK;
            ranking_task = WIFI_RANKING_TASK_REGISTER;
            break;
        case WIFI_RANKING_MENU_SUBMIT:
            error_reset();
            save_needed = 0;
            page = WIFI_PAGE_CONNECT;
            page_state = WIFI_CONNECT_CHECK;
            ranking_task = WIFI_RANKING_TASK_SUBMIT;
            break;
        case WIFI_RANKING_MENU_EXPLANATION:
            step = 0;
            page = WIFI_PAGE_RANKING_HELP;
            break;
        case WIFI_RANKING_MENU_VIEW:
            page = WIFI_PAGE_RANKINGS;
            break;
        case WIFI_RANKING_MENU_BACK:
            page = WIFI_PAGE_MAIN_MENU;
            break;
        }
        break;
    case WIFI_PAGE_RANKING_HELP:
        window_text_clear();
        message_create(MSG_BANK_WIFI_MENU, step + MSG_WIFI_RANKING_EXPLANATION, 8, 8, 10,
                       FONT_WINDOW);
        shown_parts = WIFI_GAME_SHOW_CHOICE_ONE;
        choice_reset(s_choice_rects[WIFI_KEY_YES][WIFI_RECT_Y]);
        page = WIFI_PAGE_RANKING_HELP_WAIT;
        break;
    case WIFI_PAGE_RANKING_HELP_WAIT:
        if (choice_update() < 0)
            break;
        if (++step < WIFI_RANKING_HELP_PAGES) {
            page = WIFI_PAGE_RANKING_HELP;
        } else {
            page = WIFI_PAGE_RANKING_MENU;
            shown_parts = 0;
            window_text_clear();
        }
        break;
    case WIFI_PAGE_RANKINGS:
        brightness_fade_start(BRIGHTNESS_FADE_TO_BLACK, 2, FADE_SCREEN_MAIN);
        brightness_fade_start(BRIGHTNESS_FADE_TO_BLACK, 2, FADE_SCREEN_SUB);
        page = WIFI_PAGE_RANKINGS_OPEN;
        break;
    case WIFI_PAGE_RANKINGS_OPEN:
        if (!brightness_fade_active(FADE_SCREEN_MAIN) && !brightness_fade_active(FADE_SCREEN_SUB)) {
            background_visible = false;
            ranking = new (g_object_manager.pool[POOL_RANKING_DISP]) RankingDisp(this);
            panel->bg_set(SUB_VCHAT_BG_RANKING);
            shown_parts = WIFI_GAME_SHOW_RETURN;
            page_timer = 4; /* the fade starts at once: nothing counts this down */
            page = WIFI_PAGE_RANKINGS_FADE_IN;
        }
        break;
    case WIFI_PAGE_RANKINGS_FADE_IN:
        if (page_timer > 0) {
            brightness_fade_start(BRIGHTNESS_FADE_FROM_BLACK, 2, FADE_SCREEN_MAIN);
            brightness_fade_start(BRIGHTNESS_FADE_FROM_BLACK, 2, FADE_SCREEN_SUB);
            page = WIFI_PAGE_RANKINGS_FADE_IN_WAIT;
        }
        break;
    case WIFI_PAGE_RANKINGS_FADE_IN_WAIT:
        if (!brightness_fade_active(FADE_SCREEN_MAIN) && !brightness_fade_active(FADE_SCREEN_SUB))
            page = WIFI_PAGE_RANKINGS_WAIT;
        break;
    case WIFI_PAGE_RANKINGS_WAIT:
        if (ranking->is_done() != 0) {
            brightness_fade_start(BRIGHTNESS_FADE_TO_BLACK, 2, FADE_SCREEN_MAIN);
            brightness_fade_start(BRIGHTNESS_FADE_TO_BLACK, 2, FADE_SCREEN_SUB);
            page = WIFI_PAGE_RANKINGS_CLOSE;
        } else {
            panel->bg_set((u8)(ranking->column_get() + SUB_VCHAT_BG_RANKING));
        }
        break;
    case WIFI_PAGE_RANKINGS_CLOSE:
        if (!brightness_fade_active(FADE_SCREEN_MAIN) && !brightness_fade_active(FADE_SCREEN_SUB)) {
            ranking->release = 1;
            panel->bg_set(SUB_VCHAT_BG_COMMON);
            shown_parts = 0;
            background_visible = true;
            brightness_fade_start(BRIGHTNESS_FADE_FROM_BLACK, 2, FADE_SCREEN_MAIN);
            brightness_fade_start(BRIGHTNESS_FADE_FROM_BLACK, 2, FADE_SCREEN_SUB);
            page = WIFI_PAGE_RANKINGS_CLOSE_WAIT;
        }
        break;
    case WIFI_PAGE_RANKINGS_CLOSE_WAIT:
        if (!brightness_fade_active(FADE_SCREEN_MAIN) && !brightness_fade_active(FADE_SCREEN_SUB))
            page = WIFI_PAGE_RANKING_MENU;
        break;
    case WIFI_PAGE_RECORDS_REGISTER:
        records_page_update();
        if (page_state == WIFI_RECORDS_FINISHED) {
            if (save_needed == 1) {
                return_page = WIFI_PAGE_PRIZES;
                page = WIFI_PAGE_DISCONNECT;
            } else {
                return_page = WIFI_PAGE_RANKING_MENU;
                page = WIFI_PAGE_DISCONNECT;
            }
        }
        break;
    case WIFI_PAGE_PRIZES:
        step = 0;
        gift_count = 0;
        page = WIFI_PAGE_PRIZE_NEXT;
        /* fall through */
    case WIFI_PAGE_PRIZE_NEXT: {
        s32 stats[RANK_GRID_STATS];

        page = WIFI_PAGE_PRIZE_GIFT;
        if (RecordsObject::s_instance->last_week_stats_fill(stats) == -1)
            break;
        for (; step < RANK_GRID_STATS; step++) {
            StatEntry *stat_entry = RecordsObject::s_instance->stat_entry(stats[step]);
            char label[64];
            char rank[5];
            char text[70];
            int digits;
            char *letter;
            int unit;
            int order;

            if (stat_entry->place == 0 || stat_entry->place > WIFI_PRIZE_PLACE_LAST)
                continue;
            if (stat_entry->place <= WIFI_GIFT_PLACE_LAST)
                gift_count += stat_entry->place == 1 ? WIFI_FIRST_PLACE_GIFTS : 1;
            MI_CpuFill8(label, 0, 0x40);
            record_label_load(stats[step], label);
            MessageManager::instance()->slot_set(0, label);
            order = stat_entry->place;
            digits = 0;
            letter = rank;
            unit = WIFI_PRIZE_PLACE_LAST;
            for (int i = 0; i < WIFI_PRIZE_PLACE_DIGITS; i++) {
                int digit = order / unit;

                if (digit != 0 || digits > 0) {
                    *letter++ = digit + '0';
                    digits++;
                    order -= digit * unit;
                }
                unit /= 10;
            }
            rank[digits] = 0;
            MessageManager::instance()->slot_set(1, rank);
            MessageManager::instance()->copy_text(MSG_BANK_LABELS, MSG_LABEL_RANK_PRIZE_WON, text,
                                                  sizeof(text));
            window_text_set(text, 8, 8, 10, FONT_WINDOW);
            shown_parts = WIFI_GAME_SHOW_CHOICE_ONE;
            choice_reset(s_choice_rects[WIFI_KEY_YES][WIFI_RECT_Y]);
            page = WIFI_PAGE_PRIZE_WAIT;
            break;
        }
        break;
    }
    case WIFI_PAGE_PRIZE_WAIT:
        if (choice_update() < 0)
            break;
        shown_parts = 0;
        window_text_clear();
        if (++step < RANK_GRID_STATS)
            page = WIFI_PAGE_PRIZE_NEXT;
        else
            page = WIFI_PAGE_PRIZE_GIFT;
        break;
    case WIFI_PAGE_PRIZE_GIFT:
        if (gift_count > 0) {
            int item = rand_range(ITEM_BLUE_WONDERFUL, ITEM_INDIGO_WONDERFUL);
            char count[5];
            char text[52];
            ItemStack gift;

            MessageManager::instance()->slot_set(0, (ItemDataBase::instance())->record(item)->name);
            int digit_count = 0;
            if (gift_count >= 10)
                count[digit_count++] = gift_count / 10 + '0';
            count[digit_count] = gift_count % 10 + '0';
            count[digit_count + 1] = 0;
            MessageManager::instance()->slot_set(1, count);
            MessageManager::instance()->copy_text(MSG_BANK_LABELS, MSG_LABEL_PRIZE_RECEIVED, text,
                                                  sizeof(text));
            window_text_set(text, 8, 8, 10, FONT_WINDOW);
            shown_parts = WIFI_GAME_SHOW_CHOICE_ONE;
            choice_reset(s_choice_rects[WIFI_KEY_YES][WIFI_RECT_Y]);
            gift.reset();
            gift.item_id = item;
            gift.count = gift_count;
            gift.quality = ITEM_GRADE_MAX;
            gift.size = ITEM_GRADE_MAX;
            gift.freshness = ITEM_GRADE_MAX;
            gift.wonderful_slots = 0;
            /* BUG: with the toolbar and the Rucksack full the prize is lost, though the message
             * says it was received: what fits neither is stored nowhere. */
            if (!gift.store_units(CONTAINER_TOOLBAR))
                gift.store_units(CONTAINER_RUCKSACK);
            page = WIFI_PAGE_PRIZE_GIFT_WAIT;
        } else {
            page = WIFI_PAGE_RANKING_MENU;
        }
        break;
    case WIFI_PAGE_PRIZE_GIFT_WAIT:
        if (choice_update() < 0)
            break;
        shown_parts = 0;
        window_text_clear();
        page = WIFI_PAGE_RANKING_MENU;
        break;
    case WIFI_PAGE_RECORDS_SUBMIT:
        records_page_update();
        if (page_state == WIFI_RECORDS_FINISHED) {
            return_page = WIFI_PAGE_RANKING_MENU;
            page = WIFI_PAGE_DISCONNECT;
        }
        break;
    case WIFI_PAGE_EXCHANGE:
        exchange_page_update();
        if (page_state == WIFI_EXCHANGE_FINISHED) {
            if (save_needed == 0) {
                page = WIFI_PAGE_MAIN_MENU;
            } else {
                return_page = WIFI_PAGE_MAIN_MENU;
                page = WIFI_PAGE_ROSTER_SAVE;
            }
        }
        break;
    case WIFI_PAGE_ROSTER_SAVE:
        message_create(MSG_BANK_WFC, MSG_WFC_SAVING, 8, 8, 10, FONT_WINDOW);
        save_job_start_wifi_page(GameState::s_instance->save_slot_get());
        page = WIFI_PAGE_ROSTER_SAVING;
        break;
    case WIFI_PAGE_ROSTER_SAVING: {
        /* The save: SaveJobResult. */
        SaveJobResult result = save_job_wifi_update();

        if (result != SAVE_JOB_RESULT_RUNNING) {
            shown_parts = 0;
            window_text_clear();
            save_needed = 0;
            if (result == SAVE_JOB_RESULT_WRITTEN) {
                page = return_page;
            } else {
                message_create(MSG_BANK_WFC, MSG_WFC_WRITE_FAILED, 8, 8, 10, FONT_WINDOW);
                page = WIFI_PAGE_ROSTER_SAVE_FAILED;
            }
        }
        break;
    }
    case WIFI_PAGE_ROSTER_SAVE_FAILED:
        break;
    }

    if (++line_frame > 1)
        line_frame = 0;
    else
        window_text_step();

    g_object_manager.pool[POOL_WIFISYSTEM]->update();
    g_object_manager.pool[POOL_WM_EXCHANGE_NODE]->update();
    g_object_manager.pool[POOL_FRIEND_LIST]->update();
    g_object_manager.pool[POOL_FRIENDCODE]->update();
    g_object_manager.pool[POOL_CHAT_LOBBY]->update();
    g_object_manager.pool[POOL_RANKING_DISP]->update();
    g_object_manager.pool[POOL_INPUT_SCREEN]->update();
    g_object_manager.pool[POOL_SUB_FRIEND_LIST]->update();
    g_object_manager.pool[POOL_SUB_VCHAT_ROOM]->update();
    g_object_manager.pool[POOL_SUB_NAME_BIRTH]->update();
    g_object_manager.pool[POOL_MSG]->update();

    if (panel != 0) {
        if (wifi_system != 0) {
            panel->antenna_set(1, 1, wifi_link_level());
        } else if (exchange_node != 0) {
            int level = wm_scene_link_level_get();

            if (level != 0xff)
                panel->antenna_set(1, 0, level);
            else
                panel->antenna_set(0, 0, 0);
        } else {
            panel->antenna_set(0, 0, 0);
        }
    }
    if (shown_parts & WIFI_GAME_SHOW_MENU)
        menu->run();
    if (shown_parts & WIFI_GAME_SHOW_CHOICE_PAIR) {
        for (int i = WIFI_KEY_YES; i < WIFI_KEY_NO + 1; i++)
            WidgetList::instance()->add(choice_buttons[i]);
    }
    if (shown_parts & WIFI_GAME_SHOW_CHOICE_ONE)
        WidgetList::instance()->add(choice_buttons[WIFI_KEY_OK]);
    if (shown_parts & WIFI_GAME_SHOW_RETURN) {
        return_button->sequence_set(return_pressed);
        WidgetList::instance()->add(return_button);
    } else {
        return_pressed = 0;
    }
    if (shown_parts & WIFI_GAME_SHOW_DOG) {
        WidgetList::instance()->add(dog_cells[0]);
        WidgetList::instance()->add(dog_cells[1]);
    }
    if ((shown_parts & WIFI_GAME_SHOW_VCHAT_ICON) && wifi_vchat_send_countdown == 0)
        WidgetList::instance()->add(vchat_icon);
    if (menu != 0 && (shown_parts & (WIFI_GAME_SHOW_MENU_ICONS | WIFI_GAME_SHOW_RANKING_ICONS))) {
        if (shown_parts & WIFI_GAME_SHOW_MENU_ICONS) {
            comm_icons[0]->sequence_set(1);
            comm_icons[1]->sequence_set(0);
            const int lobby_dx[LANGUAGE_COUNT] = {
                /* LANGUAGE_ENGLISH */ -20,
                /* LANGUAGE_FRENCH */ -20,
                /* LANGUAGE_GERMAN */ -44,
                /* LANGUAGE_ITALIAN */ -16,
                /* LANGUAGE_SPANISH */ -16,
            };
            const int exchange_dx[LANGUAGE_COUNT] = {
                /* LANGUAGE_ENGLISH */ 24,
                /* LANGUAGE_FRENCH */ 12,
                /* LANGUAGE_GERMAN */ 36,
                /* LANGUAGE_ITALIAN */ 20,
                /* LANGUAGE_SPANISH */ 50,
            };
            comm_icons[0]->set_position(lobby_dx[LANGUAGE_ENGLISH] + 56 + menu->item_x_get(1), 56);
            comm_icons[1]->set_position(exchange_dx[LANGUAGE_ENGLISH] + 56 + menu->item_x_get(3),
                                        120);
        } else {
            comm_icons[0]->sequence_set(1);
            comm_icons[1]->sequence_set(1);
            const int first_dx[LANGUAGE_COUNT] = {
                /* LANGUAGE_ENGLISH */ 12,
                /* LANGUAGE_FRENCH */ 12,
                /* LANGUAGE_GERMAN */ 12,
                /* LANGUAGE_ITALIAN */ 12,
                /* LANGUAGE_SPANISH */ 12,
            };
            const int second_dx[LANGUAGE_COUNT] = {
                /* LANGUAGE_ENGLISH */ 12,
                /* LANGUAGE_FRENCH */ 32,
                /* LANGUAGE_GERMAN */ -8,
                /* LANGUAGE_ITALIAN */ 0,
                /* LANGUAGE_SPANISH */ 4,
            };
            comm_icons[0]->set_position(first_dx[LANGUAGE_ENGLISH] + 88 + menu->item_x_get(0), 24);
            comm_icons[1]->set_position(second_dx[LANGUAGE_ENGLISH] + 56 + menu->item_x_get(1), 56);
        }
        for (int i = 0; i < ARRAY_COUNT(comm_icons); i++)
            WidgetList::instance()->add(comm_icons[i]);
    }
    WidgetList::instance()->update();
    brightness_fade_update();
    return true;
}

/* Load a ranking record's label into `out`: the stat's name with its item ("Name:item" for the top
 * shipper and the quality stat, "item name" for the others that have an item). */
void WifiGame::record_label_load(int stat, char *out)
{
    char stat_name[20];
    int id;
    int rank;
    int len;
    char *item_name;

    id = RecordsObject::s_instance->stat_label_index(stat);
    rank = RecordsObject::s_instance->stat_item_id(stat);
    if (id == RANKING_TOP_SHIPPER || id == RANKING_QUALITY) {
        if (rank != -1) {
            MessageManager::instance()->copy_text(MSG_BANK_WIFI_MENU, id + MSG_WIFI_RANKING_TITLES,
                                                  stat_name, 20);
            len = strlen(stat_name);
            MI_CpuCopy8(stat_name, out, len);
            out += len;
            MI_CpuCopy8(":", out, 1);
            out += 1;
        }
        item_name = (ItemDataBase::instance())->record(rank)->name;
        len = strlen(item_name);
        MI_CpuCopy8(item_name, out, len);
        return;
    }
    if (rank != -1) {
        item_name = (ItemDataBase::instance())->record(rank)->name;
        len = strlen(item_name);
        MI_CpuCopy8(item_name, out, len);
        out += len;
        MI_CpuCopy8(" ", out, 1);
        out += 1;
    }
    MessageManager::instance()->copy_text(MSG_BANK_WIFI_MENU, id + MSG_WIFI_RANKING_TITLES, out,
                                          32);
}

/* The local (DS Wireless) friend exchange: with room in the roster, open the wireless scene and ask
 * Search / Wait / Done; as parent, send the game info and wait for a child; as child, take the
 * first parent found. Then the two consoles trade names (steps 1 and 2), then their answers and
 * friend data (steps 3 and 4); when both accepted, the new friend is stored. The return button
 * cancels the wait; an error of the wireless scene ends the exchange with a message. */
void WifiGame::exchange_page_update()
{
    const char *search_texts[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "Search",
        /* LANGUAGE_FRENCH */ "Rechercher",
        /* LANGUAGE_GERMAN */ "Suchen",
        /* LANGUAGE_ITALIAN */ "Ricerca",
        /* LANGUAGE_SPANISH */ "Buscar",
    };
    const char *wait_texts[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "Wait",
        /* LANGUAGE_FRENCH */ "Attendre",
        /* LANGUAGE_GERMAN */ "Warten",
        /* LANGUAGE_ITALIAN */ "Attendi",
        /* LANGUAGE_SPANISH */ "Esperar",
    };
    const char *done_texts[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "Done",
        /* LANGUAGE_FRENCH */ "Terminer",
        /* LANGUAGE_GERMAN */ "Beenden",
        /* LANGUAGE_ITALIAN */ "Fine",
        /* LANGUAGE_SPANISH */ "Acabar",
    };

    switch (page_state) {
    case WIFI_EXCHANGE_ROSTER_CHECK:
        exchange_open = false;
        if (FriendRoster::instance()->friend_count() < FRIEND_ROSTER_FRIENDS) {
            page_state = WIFI_EXCHANGE_WIRELESS_PROMPT;
        } else {
            message_create(MSG_BANK_WIFI_MENU, MSG_WIFI_ROSTER_FULL, 8, 8, 10, FONT_WINDOW);
            shown_parts = WIFI_GAME_SHOW_CHOICE_ONE;
            choice_reset(s_choice_rects[WIFI_KEY_YES][WIFI_RECT_Y]);
            page_state = WIFI_EXCHANGE_ROSTER_FULL_WAIT;
        }
        break;
    case WIFI_EXCHANGE_ROSTER_FULL_WAIT:
        if (choice_update() < 0)
            break;
        shown_parts = 0;
        window_text_clear();
        page_state = WIFI_EXCHANGE_FINISHED;
        break;
    case WIFI_EXCHANGE_WIRELESS_PROMPT:
        message_create(MSG_BANK_WIFI_MENU, MSG_WIFI_WIRELESS_PROMPT, 8, 8, 10, FONT_WINDOW);
        shown_parts = WIFI_GAME_SHOW_CHOICE_PAIR;
        choice_reset(s_choice_rects[WIFI_KEY_YES][WIFI_RECT_Y]);
        page_state = WIFI_EXCHANGE_WIRELESS_PROMPT_WAIT;
        break;
    case WIFI_EXCHANGE_WIRELESS_PROMPT_WAIT: {
        int choice = choice_update();

        if (choice < 0)
            break;
        shown_parts = 0;
        window_text_clear();
        if (choice == WIFI_KEY_YES)
            page_state = WIFI_EXCHANGE_OPEN;
        else
            page_state = WIFI_EXCHANGE_FINISHED;
        break;
    }
    case WIFI_EXCHANGE_OPEN:
        exchange_node = new (g_object_manager.pool[POOL_WM_EXCHANGE_NODE]) WmExchangeNode;
        exchange_open = true;
        page_state = WIFI_EXCHANGE_OPEN_WAIT;
        break;
    case WIFI_EXCHANGE_OPEN_WAIT:
        if (wm_scene_state_get() == WM_FLOW_IDLE)
            page_state = WIFI_EXCHANGE_MENU;
        break;
    case WIFI_EXCHANGE_MENU:
        menu->reset();
        menu->append(search_texts[LANGUAGE_ENGLISH], 16);
        menu->append(wait_texts[LANGUAGE_ENGLISH], 16);
        menu->append(done_texts[LANGUAGE_ENGLISH], 16);
        menu->layout(128, 96, 3);
        shown_parts = WIFI_GAME_SHOW_MENU;
        page_state = WIFI_EXCHANGE_MENU_WAIT;
        break;
    case WIFI_EXCHANGE_MENU_WAIT:
        if (!menu->is_finished())
            break;
        shown_parts = 0;
        menu->clear_items();
        switch (menu->cursor_get()) {
        case WIFI_EXCHANGE_MENU_SEARCH:
            page_state = WIFI_EXCHANGE_SEARCH;
            break;
        case WIFI_EXCHANGE_MENU_WAIT_FOR_CHILD:
            page_state = WIFI_EXCHANGE_PARENT;
            break;
        case WIFI_EXCHANGE_MENU_DONE:
            page_state = WIFI_EXCHANGE_CLOSE;
            break;
        }
        break;
    case WIFI_EXCHANGE_PARENT:
        MI_CpuFill8(parents, 0, sizeof(parents));
        parents[0].peer_step = WIFI_EXCHANGE_PARENT_INFO;
        if (wm_parent_game_info_send(parents, sizeof(parents[0]))) {
            message_create(MSG_BANK_WIFI_MENU, MSG_WIFI_EXCHANGE_WAITING, 8, 8, 10, FONT_WINDOW);
            shown_parts = WIFI_GAME_SHOW_RETURN;
            page_timer = WIFI_EXCHANGE_PARENT_DELAY_FRAMES;
            page_state = WIFI_EXCHANGE_PARENT_DELAY;
        }
        break;
    case WIFI_EXCHANGE_PARENT_DELAY:
        if (--page_timer <= 0) {
            shown_parts = WIFI_GAME_SHOW_RETURN;
            page_state = WIFI_EXCHANGE_PARENT_WAIT;
        }
        break;
    case WIFI_EXCHANGE_PARENT_WAIT:
        if (wm_scene_state_get() == WM_FLOW_SHARING) {
            window_text_clear();
            shown_parts = 0;
            page_state = WIFI_EXCHANGE_NAMES;
            break;
        }
        touch_hit(return_button_rect, WIFI_KEY_RETURN, WIFI_KEY_RETURN + 1);
        if (touch_released(WIFI_KEY_RETURN)) {
            window_text_clear();
            shown_parts = 0;
            sound_play(SEQ_DECIDE, SOUND_VOICE_SE);
            wm_scene_session_stop();
            page_state = WIFI_EXCHANGE_OPEN_WAIT;
        }
        break;
    case WIFI_EXCHANGE_SEARCH:
        MI_CpuFill8(parents, 0, sizeof(parents));
        if (wm_child_begin()) {
            message_create(MSG_BANK_WIFI_MENU, MSG_WIFI_EXCHANGE_SEARCHING, 8, 8, 10, FONT_WINDOW);
            shown_parts = WIFI_GAME_SHOW_RETURN;
            page_state = WIFI_EXCHANGE_SEARCH_WAIT;
        }
        break;
    case WIFI_EXCHANGE_SEARCH_WAIT:
        if (wm_scene_row_change_take() > 0) {
            int found = -1;

            for (int i = 0; i < ARRAY_COUNT(parents); i++) {
                memcpy(&parents[i], wm_scene_row_get(i), sizeof(parents[i]));
                if (parents[i].peer_step != 0 && found < 0)
                    found = i;
            }
            if (found >= 0) {
                if (!wm_scan_peer_select(found)) {
                    window_text_clear();
                    page_state = WIFI_EXCHANGE_FAILED;
                } else {
                    page_state = WIFI_EXCHANGE_CHILD_CONNECT_WAIT;
                }
            }
            break;
        }
        touch_hit(return_button_rect, WIFI_KEY_RETURN, WIFI_KEY_RETURN + 1);
        if (touch_released(WIFI_KEY_RETURN)) {
            window_text_clear();
            shown_parts = 0;
            sound_play(SEQ_DECIDE, SOUND_VOICE_SE);
            wm_scene_session_stop();
            page_state = WIFI_EXCHANGE_OPEN_WAIT;
        }
        break;
    case WIFI_EXCHANGE_CHILD_CONNECT_WAIT:
        if (wm_scene_state_get() == WM_FLOW_SHARING) {
            window_text_clear();
            shown_parts = 0;
            MI_CpuFill8(&packet, 0, sizeof(packet));
            page_state = WIFI_EXCHANGE_NAMES;
            break;
        }
        touch_hit(return_button_rect, WIFI_KEY_RETURN, WIFI_KEY_RETURN + 1);
        if (touch_released(WIFI_KEY_RETURN)) {
            window_text_clear();
            shown_parts = 0;
            sound_play(SEQ_DECIDE, SOUND_VOICE_SE);
            page_state = WIFI_EXCHANGE_FAILED;
        }
        break;
    case WIFI_EXCHANGE_NAMES:
        message_create(MSG_BANK_WIFI_MENU, MSG_WIFI_EXCHANGE_COMMUNICATING, 8, 8, 10, FONT_WINDOW);
        shown_parts = 0;
        MI_CpuCopy8(FriendRoster::instance()->own_name_get(), packet.names.name, 12);
        MI_CpuCopy8(GameState::s_instance->ranch_name, packet.names.ranch_name, 12);
        MI_CpuFill8(peer_name, 0, 13);
        MI_CpuFill8(peer_ranch_name, 0, 13);
        packet.step = WIFI_EXCHANGE_STEP_NAMES;
        send_timer = WIFI_EXCHANGE_SEND_DELAY;
        page_state = WIFI_EXCHANGE_NAMES_WAIT;
        break;
    case WIFI_EXCHANGE_NAMES_WAIT: {
        WifiExchangePacket *peer;

        if (send_timer > 0) {
            send_timer--;
            break;
        }
        peer = (WifiExchangePacket *)wm_shared_data_row_get();
        switch (peer->step) {
        case WIFI_EXCHANGE_STEP_NAMES:
            MI_CpuCopy8(peer->names.name, peer_name, 12);
            MI_CpuCopy8(peer->names.ranch_name, peer_ranch_name, 12);
            packet.peer_step = WIFI_EXCHANGE_STEP_NAMES_SEEN;
            break;
        case WIFI_EXCHANGE_STEP_NAMES_SEEN:
            if (packet.step == peer->step) {
                window_text_clear();
                shown_parts = 0;
                page_state = WIFI_EXCHANGE_ACCEPT_PROMPT;
            }
            packet.peer_step = WIFI_EXCHANGE_STEP_NAMES_SEEN;
            break;
        default:
            packet.peer_step = WIFI_EXCHANGE_STEP_NAMES;
            break;
        }
        packet.step = peer->peer_step;
        wm_send_data_store(&packet, sizeof(packet));
        break;
    }
    case WIFI_EXCHANGE_ACCEPT_PROMPT:
        MessageManager::instance()->slot_set(0, peer_name);
        MessageManager::instance()->slot_set(1, peer_ranch_name);
        message_create(MSG_BANK_WIFI_MENU, MSG_WIFI_EXCHANGE_PROMPT, 8, 8, 10, FONT_WINDOW);
        shown_parts = WIFI_GAME_SHOW_CHOICE_PAIR;
        choice_reset(s_choice_rects[WIFI_KEY_YES][WIFI_RECT_Y]);
        page_state = WIFI_EXCHANGE_ACCEPT_PROMPT_WAIT;
        break;
    case WIFI_EXCHANGE_ACCEPT_PROMPT_WAIT: {
        int choice = choice_update();
        DWCFriendData token;

        if (choice < 0)
            break;
        shown_parts = 0;
        window_text_clear();
        MI_CpuFill8(&packet, 0, sizeof(packet));
        FriendRoster::instance()->exchange_token(&token);
        packet.token.answer = choice;
        MI_CpuCopy8(&token, packet.token.token, 12);
        packet.step = WIFI_EXCHANGE_STEP_TOKEN;
        page_state = WIFI_EXCHANGE_TOKENS_WAIT;
        message_create(MSG_BANK_WIFI_MENU, MSG_WIFI_EXCHANGE_CONFIRMING, 8, 8, 10, FONT_WINDOW);
        break;
    }
    case WIFI_EXCHANGE_TOKENS_WAIT: {
        WifiExchangePacket *peer = (WifiExchangePacket *)wm_shared_data_row_get();

        switch (peer->step) {
        case WIFI_EXCHANGE_STEP_TOKEN:
            peer_answer = peer->token.answer;
            MI_CpuCopy8(peer->token.token, &peer_token, 12);
            packet.peer_step = WIFI_EXCHANGE_STEP_TOKEN_SEEN;
            break;
        case WIFI_EXCHANGE_STEP_TOKEN_SEEN:
            if (packet.step == peer->step) {
                window_text_clear();
                shown_parts = 0;
                if (packet.token.answer == 0 && peer_answer == 0)
                    page_state = WIFI_EXCHANGE_STORE;
                else
                    page_state = WIFI_EXCHANGE_CANCELLED;
            }
            packet.peer_step = WIFI_EXCHANGE_STEP_TOKEN_SEEN;
            break;
        default:
            packet.peer_step = WIFI_EXCHANGE_STEP_TOKEN;
            break;
        }
        packet.step = peer->peer_step;
        wm_send_data_store(&packet, sizeof(packet));
        break;
    }
    case WIFI_EXCHANGE_STORE: {
        int slot = FriendRoster::instance()->friend_insert(&peer_token);

        if (slot >= 0) {
            FriendRoster::instance()->friend_name_set(slot, peer_name);
            FriendRoster::instance()->friend_ranch_name_set(slot, peer_ranch_name);
            MessageManager::instance()->slot_set(0, peer_name);
            message_create(MSG_BANK_WIFI_MENU, MSG_WIFI_EXCHANGE_DONE, 8, 8, 10, FONT_WINDOW);
            save_needed = 1;
            page_state = WIFI_EXCHANGE_DONE_WAIT;
        } else {
            message_create(MSG_BANK_WIFI_MENU, MSG_WIFI_EXCHANGE_REGISTRATION_FAILED, 8, 8, 10,
                           FONT_WINDOW);
            page_state = WIFI_EXCHANGE_NOTICE_WAIT;
        }
        exchange_open = false;
        wm_scene_close();
        shown_parts = WIFI_GAME_SHOW_CHOICE_ONE;
        choice_reset(s_choice_rects[WIFI_KEY_YES][WIFI_RECT_Y]);
        break;
    }
    case WIFI_EXCHANGE_DONE_WAIT:
        if (choice_update() < 0)
            break;
        shown_parts = 0;
        window_text_clear();
        page_state = WIFI_EXCHANGE_CLOSE_WAIT;
        break;
    case WIFI_EXCHANGE_CANCELLED:
        exchange_open = false;
        wm_scene_close();
        message_create(MSG_BANK_WIFI_MENU, MSG_WIFI_EXCHANGE_CANCELED, 8, 8, 10, FONT_WINDOW);
        shown_parts = WIFI_GAME_SHOW_CHOICE_ONE;
        choice_reset(s_choice_rects[WIFI_KEY_YES][WIFI_RECT_Y]);
        page_state = WIFI_EXCHANGE_NOTICE_WAIT;
        break;
    case WIFI_EXCHANGE_NOTICE_WAIT:
        if (choice_update() < 0)
            break;
        shown_parts = 0;
        window_text_clear();
        page_state = WIFI_EXCHANGE_CLOSE_WAIT;
        break;
    case WIFI_EXCHANGE_CLOSE:
        wm_scene_close();
        page_state = WIFI_EXCHANGE_CLOSE_WAIT;
        break;
    case WIFI_EXCHANGE_CLOSE_WAIT:
        if (wm_scene_state_get() == WM_FLOW_CLOSED) {
            exchange_node->release = 1;
            exchange_node = 0;
            page_state = WIFI_EXCHANGE_FINISHED;
        }
        break;
    case WIFI_EXCHANGE_FINISHED:
        break;
    case WIFI_EXCHANGE_FAILED:
        message_create(MSG_BANK_WIFI_MENU, MSG_WIFI_EXCHANGE_FAILED, 8, 8, 10, FONT_WINDOW);
        wm_scene_close();
        shown_parts = WIFI_GAME_SHOW_CHOICE_ONE;
        choice_reset(s_choice_rects[WIFI_KEY_YES][WIFI_RECT_Y]);
        page_state = WIFI_EXCHANGE_FAILED_WAIT;
        break;
    case WIFI_EXCHANGE_FAILED_WAIT:
        if (choice_update() < 0)
            break;
        shown_parts = 0;
        window_text_clear();
        page_state = WIFI_EXCHANGE_CLOSE_WAIT;
        break;
    }
    if (exchange_node == 0 || wm_scene_state_get() != WM_FLOW_ERROR || !exchange_open ||
        page_state >= WIFI_EXCHANGE_CLOSE)
        return;
    window_text_clear();
    if (shown_parts == WIFI_GAME_SHOW_MENU)
        menu->clear_items();
    shown_parts = 0;
    page_state = WIFI_EXCHANGE_FAILED;
}

/* The ranking upload and download: check the week and the server's time. Submitting uploads the
 * player's ten ranked stats, then downloads the overall rankings and the player's places in them;
 * registering and catching up upload nothing and download last week's too. The rankings go through
 * records_buffer into the records object. The return button cancels while the server works; a lost
 * connection shows the error message, then disconnects. */
void WifiGame::records_page_update()
{

    switch (page_state) {
    case WIFI_RECORDS_TIME_CHECK:
        if (RecordsObject::s_instance->is_ranking_open(&date, &time))
            page_state = WIFI_RECORDS_WEEK_CHECK;
        else
            page_state = WIFI_RECORDS_CALCULATING_NOTICE;
        break;
    case WIFI_RECORDS_CALCULATING_NOTICE: {
        char text[190];

        MessageManager::instance()->copy_text(MSG_BANK_LABELS, MSG_LABEL_RANKINGS_CALCULATING, text,
                                              190);
        window_text_set(text, 8, 8, 10, FONT_WINDOW);
        shown_parts = WIFI_GAME_SHOW_CHOICE_ONE;
        choice_reset(s_choice_rects[WIFI_KEY_YES][WIFI_RECT_Y]);
        page_state = WIFI_RECORDS_CALCULATING_WAIT;
        break;
    }
    case WIFI_RECORDS_CALCULATING_WAIT:
        if (choice_update() < 0)
            break;
        shown_parts = 0;
        window_text_clear();
        page_state = WIFI_RECORDS_FINISHED;
        break;
    case WIFI_RECORDS_WEEK_CHECK: {
        int rank_week = RecordsObject::s_instance->rank_week_index();
        int week = RecordsObject::s_instance->week_index(&date);

        if (week != -1) {
            if (week == rank_week) {
                if (ranking_task == WIFI_RANKING_TASK_REGISTER)
                    page_state = WIFI_RECORDS_INFO_CURRENT_NOTICE;
                else
                    page_state = WIFI_RECORDS_SUBMIT_CHECK;
            } else {
                if (ranking_task == WIFI_RANKING_TASK_REGISTER)
                    page_state = WIFI_RECORDS_REGISTER_PROMPT;
                else
                    page_state = WIFI_RECORDS_NOT_REGISTERED_NOTICE;
            }
        } else {
            page_state = WIFI_RECORDS_CALCULATING_NOTICE;
        }
        break;
    }
    case WIFI_RECORDS_REGISTER_PROMPT:
        message_create(MSG_BANK_WIFI_MENU, MSG_WIFI_RANKING_REGISTER_PROMPT, 8, 8, 10, FONT_WINDOW);
        shown_parts = WIFI_GAME_SHOW_CHOICE_PAIR;
        choice_reset(s_choice_rects[WIFI_KEY_YES][WIFI_RECT_Y]);
        page_state = WIFI_RECORDS_REGISTER_PROMPT_WAIT;
        break;
    case WIFI_RECORDS_REGISTER_PROMPT_WAIT: {
        int choice = choice_update();

        if (choice < 0)
            break;
        shown_parts = 0;
        window_text_clear();
        if (choice == WIFI_KEY_YES)
            page_state = WIFI_RECORDS_UPDATE;
        else
            page_state = WIFI_RECORDS_FREE;
        break;
    }
    case WIFI_RECORDS_REGISTERED_NOTICE:
        message_create(MSG_BANK_WIFI_MENU, MSG_WIFI_RANKING_REGISTERED, 8, 8, 10, FONT_WINDOW);
        page_timer = WIFI_REGISTERED_NOTICE_FRAMES;
        page_state = WIFI_RECORDS_REGISTERED_DELAY;
        break;
    case WIFI_RECORDS_REGISTERED_DELAY:
        if (page_timer > 0) {
            page_timer--;
            break;
        }
        RecordsObject::s_instance->rank_week_reset(&date);
        save_needed = 1;
        window_text_clear();
        message_create(MSG_BANK_WIFI_MENU, MSG_WIFI_RANKING_REGISTRATION_COMPLETE, 8, 8, 10,
                       FONT_WINDOW);
        shown_parts = WIFI_GAME_SHOW_CHOICE_ONE;
        choice_reset(s_choice_rects[WIFI_KEY_YES][WIFI_RECT_Y]);
        page_state = WIFI_RECORDS_REGISTERED_WAIT;
        break;
    case WIFI_RECORDS_REGISTERED_WAIT:
        if (choice_update() < 0)
            break;
        shown_parts = 0;
        window_text_clear();
        page_state = WIFI_RECORDS_FREE;
        break;
    case WIFI_RECORDS_INFO_CURRENT_NOTICE:
        message_create(MSG_BANK_WIFI_MENU, MSG_WIFI_RANKING_INFO_CURRENT, 8, 8, 10, FONT_WINDOW);
        shown_parts = WIFI_GAME_SHOW_CHOICE_ONE;
        choice_reset(s_choice_rects[WIFI_KEY_YES][WIFI_RECT_Y]);
        page_state = WIFI_RECORDS_INFO_CURRENT_WAIT;
        break;
    case WIFI_RECORDS_INFO_CURRENT_WAIT:
        if (choice_update() < 0)
            break;
        shown_parts = 0;
        window_text_clear();
        if (RecordsObject::s_instance->last_week_index() <
            RecordsObject::s_instance->week_index(&date) - 1) {
            ranking_task = WIFI_RANKING_TASK_CATCH_UP;
            page_state = WIFI_RECORDS_UPDATE;
        } else {
            page_state = WIFI_RECORDS_FREE;
        }
        break;
    case WIFI_RECORDS_NOT_REGISTERED_NOTICE:
        message_create(MSG_BANK_WIFI_MENU, MSG_WIFI_RANKING_NOT_REGISTERED, 8, 8, 10, FONT_WINDOW);
        shown_parts = WIFI_GAME_SHOW_CHOICE_ONE;
        choice_reset(s_choice_rects[WIFI_KEY_YES][WIFI_RECT_Y]);
        page_state = WIFI_RECORDS_NOT_REGISTERED_WAIT;
        break;
    case WIFI_RECORDS_NOT_REGISTERED_WAIT:
        if (choice_update() < 0)
            break;
        shown_parts = 0;
        window_text_clear();
        page_state = WIFI_RECORDS_FREE;
        break;
    case WIFI_RECORDS_SUBMIT_CHECK:
        if (!RecordsObject::s_instance->submit_allowed(&date, &time)) {
            char text[170];

            MessageManager::instance()->copy_text(MSG_BANK_LABELS,
                                                  MSG_LABEL_RECORDS_ALREADY_SUBMITTED, text, 170);
            window_text_set(text, 8, 8, 10, FONT_WINDOW);
            shown_parts = WIFI_GAME_SHOW_CHOICE_ONE;
            choice_reset(s_choice_rects[WIFI_KEY_YES][WIFI_RECT_Y]);
            page_state = WIFI_RECORDS_ALREADY_SUBMITTED_WAIT;
        } else {
            page_state = WIFI_RECORDS_SUBMIT;
        }
        break;
    case WIFI_RECORDS_ALREADY_SUBMITTED_WAIT:
        if (choice_update() < 0)
            break;
        shown_parts = 0;
        window_text_clear();
        page_state = WIFI_RECORDS_FREE;
        break;
    case WIFI_RECORDS_SUBMIT: {
        char text[40];

        MessageManager::instance()->copy_text(MSG_BANK_LABELS, MSG_LABEL_SUBMITTING_RECORDS, text,
                                              40);
        window_text_set(text, 8, 8, 10, FONT_WINDOW);
        shown_parts = WIFI_GAME_SHOW_RETURN | WIFI_GAME_SHOW_DOG;
        wifi_rank_begin();
        page_state = WIFI_RECORDS_SUBMIT_READY_WAIT;
        break;
    }
    case WIFI_RECORDS_SUBMIT_READY_WAIT:
        if (wifi_state_get() == WIFI_STATE_RANK_IDLE) {
            records_collect();
            step = 0;
            page_state = WIFI_RECORDS_SUBMIT_SCORE;
            break;
        }
        touch_hit(return_button_rect, WIFI_KEY_RETURN, WIFI_KEY_RETURN + 1);
        if (touch_released(WIFI_KEY_RETURN)) {
            sound_play(SEQ_DECIDE, SOUND_VOICE_SE);
            page_state = WIFI_RECORDS_CANCELLED_NOTICE;
        }
        break;
    case WIFI_RECORDS_SUBMIT_SCORE:
        if (wifi_state_get() == WIFI_STATE_RANK_IDLE) {
            s32 stats[RANK_SUBMIT_STATS];
            char summary[32];
            int label;
            StatEntry *stat_entry;
            u8 kind = 0;

            for (int i = 0; i < RANK_GRID_STATS; i++)
                stats[i] = i;
            RecordsObject::s_instance->rank_week_stats_fill(&stats[RANK_GRID_STATS]);
            label = RecordsObject::s_instance->stat_label_index(stats[step]);
            stat_entry = RecordsObject::s_instance->stat_entry_init(stats[step]);
            if (label == 0) {
                kind = GameState::s_instance->rancher_title_format(stat_entry->score, summary, -1);
                RecordsObject::s_instance->stat_entry_title_prefix_set(stats[step], kind);
            }
            wifi_rank_score_queue(label, kind, stat_entry->score,
                                  (u8 *)FriendRoster::instance()->own_name_get(),
                                  sizeof(WifiRankRecord));
            page_state = WIFI_RECORDS_SUBMIT_SCORE_WAIT;
            break;
        }
        touch_hit(return_button_rect, WIFI_KEY_RETURN, WIFI_KEY_RETURN + 1);
        if (touch_released(WIFI_KEY_RETURN)) {
            sound_play(SEQ_DECIDE, SOUND_VOICE_SE);
            page_state = WIFI_RECORDS_CANCELLED_NOTICE;
        }
        break;
    case WIFI_RECORDS_SUBMIT_SCORE_WAIT: {
        WifiState state = wifi_state_get();

        if (state != WIFI_STATE_RANK_PUT_WAIT) {
            if (state == WIFI_STATE_RANK_IDLE) {
                if (++step < RANK_SUBMIT_STATS) {
                    page_state = WIFI_RECORDS_SUBMIT_SCORE;
                } else {
                    window_text_clear();
                    shown_parts = 0;
                    page_state = WIFI_RECORDS_UPDATE;
                }
            } else if (state == WIFI_STATE_RANK_STOP || state == WIFI_STATE_IDLE) {
                window_text_clear();
                shown_parts = 0;
                page_state = WIFI_RECORDS_FAILED_NOTICE;
            }
        } else {
            touch_hit(return_button_rect, WIFI_KEY_RETURN, WIFI_KEY_RETURN + 1);
            if (touch_released(WIFI_KEY_RETURN)) {
                sound_play(SEQ_DECIDE, SOUND_VOICE_SE);
                wifi_rank_cancel();
                page_state = WIFI_RECORDS_CANCELLED_NOTICE;
            }
        }
        break;
    }
    case WIFI_RECORDS_UPDATE: {
        char text[40];

        wifi_rank_begin();
        MessageManager::instance()->copy_text(MSG_BANK_LABELS, MSG_LABEL_UPDATING_RECORDS, text,
                                              40);
        window_text_set(text, 8, 8, 10, FONT_WINDOW);
        shown_parts = WIFI_GAME_SHOW_RETURN | WIFI_GAME_SHOW_DOG;
        records_buffer = new ("WifiGame.cpp(3404)") RankingDownload;
        MI_CpuFill8(records_buffer, 0, sizeof(RankingDownload));
        records_flags = 0;
        if (ranking_task == WIFI_RANKING_TASK_SUBMIT)
            page_state = WIFI_RECORDS_REGULAR_ROWS_READY_WAIT;
        else
            page_state = WIFI_RECORDS_WEEKLY_ROWS_READY_WAIT;
        break;
    }
    case WIFI_RECORDS_WEEKLY_ROWS_READY_WAIT:
        if (wifi_state_get() == WIFI_STATE_RANK_IDLE) {
            step = 0;
            page_state = WIFI_RECORDS_WEEKLY_ROWS_QUERY;
            break;
        }
        touch_hit(return_button_rect, WIFI_KEY_RETURN, WIFI_KEY_RETURN + 1);
        if (touch_released(WIFI_KEY_RETURN)) {
            sound_play(SEQ_DECIDE, SOUND_VOICE_SE);
            page_state = WIFI_RECORDS_CANCELLED_NOTICE;
        }
        break;
    case WIFI_RECORDS_WEEKLY_ROWS_QUERY:
        if (wifi_state_get() == WIFI_STATE_RANK_IDLE) {
            s32 stats[RANK_GRID_STATS];
            int week = RecordsObject::s_instance->week_index(&date);

            if (week - 1 < 0) {
                page_state = WIFI_RECORDS_REGULAR_ROWS_READY_WAIT;
                break;
            }
            RecordsObject::s_instance->week_stats_fill(week - 1, stats);
            wifi_rank_query(DWC_RNK_GET_MODE_TOPLIST,
                            RecordsObject::s_instance->stat_label_index(stats[step]),
                            RecordsObject::s_instance->week_minutes(&date, &time));
            page_state = WIFI_RECORDS_WEEKLY_ROWS_WAIT;
            break;
        }
        touch_hit(return_button_rect, WIFI_KEY_RETURN, WIFI_KEY_RETURN + 1);
        if (touch_released(WIFI_KEY_RETURN)) {
            sound_play(SEQ_DECIDE, SOUND_VOICE_SE);
            page_state = WIFI_RECORDS_CANCELLED_NOTICE;
        }
        break;
    case WIFI_RECORDS_WEEKLY_ROWS_WAIT: {
        WifiState state = wifi_state_get();

        if (state != WIFI_STATE_RANK_GET_WAIT) {
            if (state == WIFI_STATE_RANK_GET_DONE) {
                wifi_rank_rows_copy(records_buffer->weekly_rows[step]);
                if (++step < RANK_GRID_STATS) {
                    page_state = WIFI_RECORDS_WEEKLY_ROWS_QUERY;
                } else {
                    records_flags |= WIFI_RECORDS_PART_WEEKLY_ROWS;
                    page_state = WIFI_RECORDS_WEEKLY_PLACES_READY_WAIT;
                }
            } else if (state == WIFI_STATE_RANK_STOP || state == WIFI_STATE_IDLE) {
                window_text_clear();
                shown_parts = 0;
                page_state = WIFI_RECORDS_FAILED_NOTICE;
            }
        } else {
            touch_hit(return_button_rect, WIFI_KEY_RETURN, WIFI_KEY_RETURN + 1);
            if (touch_released(WIFI_KEY_RETURN)) {
                sound_play(SEQ_DECIDE, SOUND_VOICE_SE);
                wifi_rank_cancel();
                page_state = WIFI_RECORDS_CANCELLED_NOTICE;
            }
        }
        break;
    }
    case WIFI_RECORDS_WEEKLY_PLACES_READY_WAIT:
        if (wifi_state_get() == WIFI_STATE_RANK_IDLE) {
            step = 0;
            page_state = WIFI_RECORDS_WEEKLY_PLACES_QUERY;
            break;
        }
        touch_hit(return_button_rect, WIFI_KEY_RETURN, WIFI_KEY_RETURN + 1);
        if (touch_released(WIFI_KEY_RETURN)) {
            sound_play(SEQ_DECIDE, SOUND_VOICE_SE);
            page_state = WIFI_RECORDS_CANCELLED_NOTICE;
        }
        break;
    case WIFI_RECORDS_WEEKLY_PLACES_QUERY:
        if (wifi_state_get() == WIFI_STATE_RANK_IDLE) {
            s32 stats[RANK_GRID_STATS];
            int week = RecordsObject::s_instance->week_index(&date);

            if (week - 1 < 0) {
                page_state = WIFI_RECORDS_REGULAR_ROWS_READY_WAIT;
                break;
            }
            RecordsObject::s_instance->week_stats_fill(week - 1, stats);
            wifi_rank_query(DWC_RNK_GET_MODE_ORDER,
                            RecordsObject::s_instance->stat_label_index(stats[step]),
                            RecordsObject::s_instance->week_minutes(&date, &time));
            page_state = WIFI_RECORDS_WEEKLY_PLACES_WAIT;
            break;
        }
        touch_hit(return_button_rect, WIFI_KEY_RETURN, WIFI_KEY_RETURN + 1);
        if (touch_released(WIFI_KEY_RETURN)) {
            sound_play(SEQ_DECIDE, SOUND_VOICE_SE);
            page_state = WIFI_RECORDS_CANCELLED_NOTICE;
        }
        break;
    case WIFI_RECORDS_WEEKLY_PLACES_WAIT: {
        WifiState state = wifi_state_get();

        if (state != WIFI_STATE_RANK_GET_WAIT) {
            if (state == WIFI_STATE_RANK_GET_DONE) {
                s32 stats[RANK_GRID_STATS];
                int week = RecordsObject::s_instance->week_index(&date) - 1;

                RecordsObject::s_instance->week_stats_fill(week, stats);
                wifi_rank_place_store(&records_buffer->stats[stats[step]]);
                if (++step < RANK_GRID_STATS) {
                    page_state = WIFI_RECORDS_WEEKLY_PLACES_QUERY;
                } else {
                    records_flags |= WIFI_RECORDS_PART_WEEKLY_PLACES;
                    page_state = WIFI_RECORDS_REGULAR_ROWS_READY_WAIT;
                }
            } else if (state == WIFI_STATE_RANK_STOP || state == WIFI_STATE_IDLE) {
                window_text_clear();
                shown_parts = 0;
                page_state = WIFI_RECORDS_FAILED_NOTICE;
            }
        } else {
            touch_hit(return_button_rect, WIFI_KEY_RETURN, WIFI_KEY_RETURN + 1);
            if (touch_released(WIFI_KEY_RETURN)) {
                sound_play(SEQ_DECIDE, SOUND_VOICE_SE);
                wifi_rank_cancel();
                page_state = WIFI_RECORDS_CANCELLED_NOTICE;
            }
        }
        break;
    }
    case WIFI_RECORDS_REGULAR_ROWS_READY_WAIT:
        if (wifi_state_get() == WIFI_STATE_RANK_IDLE) {
            step = 0;
            page_state = WIFI_RECORDS_REGULAR_ROWS_QUERY;
            break;
        }
        touch_hit(return_button_rect, WIFI_KEY_RETURN, WIFI_KEY_RETURN + 1);
        if (touch_released(WIFI_KEY_RETURN)) {
            sound_play(SEQ_DECIDE, SOUND_VOICE_SE);
            page_state = WIFI_RECORDS_CANCELLED_NOTICE;
        }
        break;
    case WIFI_RECORDS_REGULAR_ROWS_QUERY:
        if (wifi_state_get() == WIFI_STATE_RANK_IDLE) {
            s32 stats[RANK_GRID_STATS];

            for (int i = 0; i < RANK_GRID_STATS; i++)
                stats[i] = i;
            wifi_rank_query(DWC_RNK_GET_MODE_TOPLIST,
                            RecordsObject::s_instance->stat_label_index(stats[step]), 0);
            page_state = WIFI_RECORDS_REGULAR_ROWS_WAIT;
            break;
        }
        touch_hit(return_button_rect, WIFI_KEY_RETURN, WIFI_KEY_RETURN + 1);
        if (touch_released(WIFI_KEY_RETURN)) {
            sound_play(SEQ_DECIDE, SOUND_VOICE_SE);
            page_state = WIFI_RECORDS_CANCELLED_NOTICE;
        }
        break;
    case WIFI_RECORDS_REGULAR_ROWS_WAIT: {
        WifiState state = wifi_state_get();

        if (state != WIFI_STATE_RANK_GET_WAIT) {
            if (state == WIFI_STATE_RANK_GET_DONE) {
                wifi_rank_rows_copy(records_buffer->regular_rows[step]);
                if (++step < RANK_GRID_STATS) {
                    page_state = WIFI_RECORDS_REGULAR_ROWS_QUERY;
                } else {
                    records_flags |= WIFI_RECORDS_PART_REGULAR_ROWS;
                    page_state = WIFI_RECORDS_REGULAR_PLACES_READY_WAIT;
                }
            } else if (state == WIFI_STATE_RANK_STOP || state == WIFI_STATE_IDLE) {
                window_text_clear();
                shown_parts = 0;
                page_state = WIFI_RECORDS_FAILED_NOTICE;
            }
        } else {
            touch_hit(return_button_rect, WIFI_KEY_RETURN, WIFI_KEY_RETURN + 1);
            if (touch_released(WIFI_KEY_RETURN)) {
                sound_play(SEQ_DECIDE, SOUND_VOICE_SE);
                wifi_rank_cancel();
                page_state = WIFI_RECORDS_CANCELLED_NOTICE;
            }
        }
        break;
    }
    case WIFI_RECORDS_REGULAR_PLACES_READY_WAIT:
        if (wifi_state_get() == WIFI_STATE_RANK_IDLE) {
            step = 0;
            page_state = WIFI_RECORDS_REGULAR_PLACES_QUERY;
            break;
        }
        touch_hit(return_button_rect, WIFI_KEY_RETURN, WIFI_KEY_RETURN + 1);
        if (touch_released(WIFI_KEY_RETURN)) {
            sound_play(SEQ_DECIDE, SOUND_VOICE_SE);
            page_state = WIFI_RECORDS_CANCELLED_NOTICE;
        }
        break;
    case WIFI_RECORDS_REGULAR_PLACES_QUERY:
        if (wifi_state_get() == WIFI_STATE_RANK_IDLE) {
            s32 stats[RANK_GRID_STATS];

            for (int i = 0; i < RANK_GRID_STATS; i++)
                stats[i] = i;
            wifi_rank_query(DWC_RNK_GET_MODE_ORDER,
                            RecordsObject::s_instance->stat_label_index(stats[step]), 0);
            page_state = WIFI_RECORDS_REGULAR_PLACES_WAIT;
            break;
        }
        touch_hit(return_button_rect, WIFI_KEY_RETURN, WIFI_KEY_RETURN + 1);
        if (touch_released(WIFI_KEY_RETURN)) {
            sound_play(SEQ_DECIDE, SOUND_VOICE_SE);
            page_state = WIFI_RECORDS_CANCELLED_NOTICE;
        }
        break;
    case WIFI_RECORDS_REGULAR_PLACES_WAIT: {
        WifiState state = wifi_state_get();

        if (state != WIFI_STATE_RANK_GET_WAIT) {
            if (state == WIFI_STATE_RANK_GET_DONE) {
                wifi_rank_place_store(&records_buffer->stats[step]);
                if (++step < RANK_GRID_STATS) {
                    page_state = WIFI_RECORDS_REGULAR_PLACES_QUERY;
                } else {
                    records_flags |= WIFI_RECORDS_PART_REGULAR_PLACES;
                    page_state = WIFI_RECORDS_WRITE;
                }
            } else if (state == WIFI_STATE_RANK_STOP || state == WIFI_STATE_IDLE) {
                window_text_clear();
                shown_parts = 0;
                page_state = WIFI_RECORDS_FAILED_NOTICE;
            }
        } else {
            touch_hit(return_button_rect, WIFI_KEY_RETURN, WIFI_KEY_RETURN + 1);
            if (touch_released(WIFI_KEY_RETURN)) {
                sound_play(SEQ_DECIDE, SOUND_VOICE_SE);
                wifi_rank_cancel();
                page_state = WIFI_RECORDS_CANCELLED_NOTICE;
            }
        }
        break;
    }
    case WIFI_RECORDS_WRITE: {
        s32 stats[RANK_SUBMIT_STATS];

        window_text_clear();
        shown_parts = 0;
        if (ranking_task == WIFI_RANKING_TASK_REGISTER ||
            ranking_task == WIFI_RANKING_TASK_CATCH_UP)
            RecordsObject::s_instance->current_date_set(&date);
        else
            RecordsObject::s_instance->last_submit_set(&date, &time);
        for (int i = 0; i < RANK_GRID_STATS; i++)
            stats[i] = i;
        if (RecordsObject::s_instance->last_week_stats_fill(&stats[RANK_GRID_STATS]) == -1)
            records_flags &= ~(WIFI_RECORDS_PART_WEEKLY_ROWS | WIFI_RECORDS_PART_WEEKLY_PLACES);
        if (records_flags & WIFI_RECORDS_PART_REGULAR_ROWS) {
            int rank;
            int ties;
            int i;
            int j;
            RankRecord *row;

            for (i = 0; i < RANK_GRID_STATS; i++) {
                row = records_buffer->regular_rows[i];
                rank = 1;
                ties = 1;
                for (j = 0; j < RANK_GRID_PLACES; j++, row++) {
                    if (j > 0) {
                        if (row[-1].score > row->score) {
                            rank += ties;
                            ties = 1;
                        } else {
                            ties++;
                        }
                    }
                    if (row->name[0] != 0)
                        row->place = rank;
                    RecordsObject::s_instance->regular_rank_write(i, j, row);
                }
            }
        }
        if (records_flags & WIFI_RECORDS_PART_WEEKLY_ROWS) {
            int i;
            int j;
            RankRecord *row;
            int rank;
            int ties;

            for (i = 0; i < RANK_GRID_STATS; i++) {
                row = records_buffer->weekly_rows[i];
                rank = 1;
                ties = 1;
                for (j = 0; j < RANK_GRID_PLACES; j++, row++) {
                    if (j > 0) {
                        if (row[-1].score > row->score) {
                            rank += ties;
                            ties = 1;
                        } else {
                            ties++;
                        }
                    }
                    if (row->name[0] != 0)
                        row->place = rank;
                    RecordsObject::s_instance->weekly_rank_write(i, j, row);
                }
            }
        }
        if (records_flags & WIFI_RECORDS_PART_REGULAR_PLACES) {
            for (int i = 0; i < RANK_GRID_STATS; i++) {
                if (RecordsObject::s_instance->stat_entry(stats[i])->place != 0)
                    RecordsObject::s_instance->stat_entry_place_set(
                        stats[i], records_buffer->stats[stats[i]].place);
            }
        }
        if (records_flags & WIFI_RECORDS_PART_WEEKLY_PLACES) {
            for (int i = RANK_GRID_STATS; i < RANK_SUBMIT_STATS; i++) {
                if (RecordsObject::s_instance->stat_entry(stats[i])->place != STAT_PLACE_NONE) {
                    RecordsObject::s_instance->stat_entry_place_set(stats[i], 0);
                } else {
                    RecordsObject::s_instance->stat_entry_place_set(
                        stats[i], records_buffer->stats[stats[i]].place);
                    weekly_rank_points_add(records_buffer->stats[stats[i]].place);
                }
            }
        }
        save_needed = 1;
        if (ranking_task == WIFI_RANKING_TASK_REGISTER)
            page_state = WIFI_RECORDS_REGISTERED_NOTICE;
        else
            page_state = WIFI_RECORDS_FREE;
        break;
    }
    case WIFI_RECORDS_FAILED_NOTICE: {
        char text[52];

        MessageManager::instance()->copy_text(MSG_BANK_LABELS, MSG_LABEL_COMMUNICATION_FAILED, text,
                                              52);
        window_text_set(text, 8, 8, 10, FONT_WINDOW);
        shown_parts = WIFI_GAME_SHOW_CHOICE_ONE;
        choice_reset(s_choice_rects[WIFI_KEY_YES][WIFI_RECT_Y]);
        page_state = WIFI_RECORDS_FAILED_WAIT;
        break;
    }
    case WIFI_RECORDS_FAILED_WAIT:
        if (choice_update() < 0)
            break;
        shown_parts = 0;
        window_text_clear();
        page_state = WIFI_RECORDS_FREE;
        break;
    case WIFI_RECORDS_CANCELLED_NOTICE: {
        char text[32];

        window_text_clear();
        shown_parts = 0;
        MessageManager::instance()->copy_text(MSG_BANK_LABELS, MSG_LABEL_COMMUNICATION_CANCELED,
                                              text, 32);
        window_text_set(text, 8, 8, 10, FONT_WINDOW);
        shown_parts = WIFI_GAME_SHOW_CHOICE_ONE;
        choice_reset(s_choice_rects[WIFI_KEY_YES][WIFI_RECT_Y]);
        page_state = WIFI_RECORDS_CANCELLED_WAIT;
        break;
    }
    case WIFI_RECORDS_CANCELLED_WAIT:
        if (choice_update() < 0)
            break;
        shown_parts = 0;
        window_text_clear();
        page_state = WIFI_RECORDS_FREE;
        break;
    case WIFI_RECORDS_FREE:
        if (records_buffer != 0) {
            delete records_buffer;
            records_buffer = 0;
        }
        page_state = WIFI_RECORDS_FINISHED;
        break;
    case WIFI_RECORDS_ERROR:
        error_reset();
        page_state = WIFI_RECORDS_ERROR_WAIT;
        break;
    case WIFI_RECORDS_ERROR_WAIT:
        switch (error_update()) {
        case WIFI_ERROR_LOGGED_IN:
        case WIFI_ERROR_LOGGED_OUT:
            page_state = WIFI_RECORDS_FREE;
            break;
        }
        break;
    case WIFI_RECORDS_FINISHED:
        break;
    }
    if (page_state >= WIFI_RECORDS_FREE || wifi_state_get() != WIFI_STATE_ERROR)
        return;
    window_text_clear();
    shown_parts = 0;
    if (records_buffer != 0) {
        delete records_buffer;
        records_buffer = 0;
    }
    page_state = WIFI_RECORDS_ERROR;
}

/* The voice chat: open it with the members on the upper screen, then a menu (view the rankings /
 * quit); the rankings show on the lower screen until they are done; quitting asks first, then
 * fades out and closes the voice chat. A lost connection shows the error message, then
 * disconnects. */
void WifiGame::voice_chat_page_update()
{
    char view[32];
    char back[20];

    switch (page_state) {
    case WIFI_VCHAT_FADE_OUT:
        brightness_fade_start(BRIGHTNESS_FADE_TO_BLACK, 2, FADE_SCREEN_MAIN);
        brightness_fade_start(BRIGHTNESS_FADE_TO_BLACK, 2, FADE_SCREEN_SUB);
        page_state = WIFI_VCHAT_OPEN;
        break;
    case WIFI_VCHAT_OPEN:
        if (!brightness_fade_active(FADE_SCREEN_MAIN) && !brightness_fade_active(FADE_SCREEN_SUB)) {
            panel->voice_chat_set(1);
            ranking = new (g_object_manager.pool[POOL_RANKING_DISP]) RankingDisp(this);
            ranking->active_set(0);
            wifi_vchat_open();
            shown_parts |= WIFI_GAME_SHOW_VCHAT_ICON;
            page_timer = 8;
            page_state = WIFI_VCHAT_FADE_IN_DELAY;
        }
        break;
    case WIFI_VCHAT_FADE_IN_DELAY:
        if (page_timer > 0) {
            page_timer--;
            break;
        }
        brightness_fade_start(BRIGHTNESS_FADE_FROM_BLACK, 2, FADE_SCREEN_MAIN);
        brightness_fade_start(BRIGHTNESS_FADE_FROM_BLACK, 2, FADE_SCREEN_SUB);
        page_state = WIFI_VCHAT_FADE_IN_WAIT;
        break;
    case WIFI_VCHAT_FADE_IN_WAIT:
        if (!brightness_fade_active(FADE_SCREEN_MAIN) && !brightness_fade_active(FADE_SCREEN_SUB))
            page_state = WIFI_VCHAT_MENU;
        break;
    case WIFI_VCHAT_MENU:
        menu->reset();
        MessageManager::instance()->copy_text(MSG_BANK_LABELS, MSG_LABEL_VIEW_RANKINGS, view, 30);
        MessageManager::instance()->copy_text(MSG_BANK_LABELS, MSG_LABEL_QUIT_VOICE_CHAT, back, 20);
        menu->append(view, 30);
        menu->append(back, 20);
        menu->layout(128, 96, 2);
        shown_parts |= WIFI_GAME_SHOW_MENU;
        page_state = WIFI_VCHAT_MENU_WAIT;
        break;
    case WIFI_VCHAT_MENU_WAIT:
        if (!menu->is_finished())
            break;
        shown_parts &= ~WIFI_GAME_SHOW_MENU;
        menu->clear_items();
        switch (menu->cursor_get()) {
        case WIFI_VCHAT_MENU_VIEW_RANKINGS:
            ranking->active_set(1);
            panel->bg_set(SUB_VCHAT_BG_RANKING);
            background_visible = false;
            shown_parts |= WIFI_GAME_SHOW_RETURN;
            page_state = WIFI_VCHAT_RANKINGS;
            break;
        case WIFI_VCHAT_MENU_QUIT:
            page_state = WIFI_VCHAT_QUIT_PROMPT;
            break;
        }
        break;
    case WIFI_VCHAT_RANKINGS:
        if (ranking->is_done() != 0) {
            ranking->active_set(0);
            panel->bg_set(SUB_VCHAT_BG_COMMON);
            background_visible = true;
            shown_parts = WIFI_GAME_SHOW_VCHAT_ICON;
            page_state = WIFI_VCHAT_MENU;
        } else {
            panel->bg_set((u8)(ranking->column_get() + SUB_VCHAT_BG_RANKING));
        }
        break;
    case WIFI_VCHAT_QUIT_PROMPT:
        message_create(MSG_BANK_WFC, MSG_WFC_DISCONNECT_PROMPT, 8, 8, 10, FONT_WINDOW);
        shown_parts |= WIFI_GAME_SHOW_CHOICE_PAIR;
        choice_reset(s_choice_rects[WIFI_KEY_YES][WIFI_RECT_Y]);
        page_state = WIFI_VCHAT_QUIT_PROMPT_WAIT;
        break;
    case WIFI_VCHAT_QUIT_PROMPT_WAIT: {
        int choice = choice_update();

        if (choice < 0)
            break;
        shown_parts &= ~WIFI_GAME_SHOW_CHOICE_PAIR;
        window_text_clear();
        if (choice != WIFI_KEY_YES) {
            page_state = WIFI_VCHAT_MENU;
            break;
        }
        shown_parts = 0;
        page_state = WIFI_VCHAT_CLOSE;
        break;
    }
    case WIFI_VCHAT_CLOSE:
        brightness_fade_start(BRIGHTNESS_FADE_TO_BLACK, 2, FADE_SCREEN_MAIN);
        brightness_fade_start(BRIGHTNESS_FADE_TO_BLACK, 2, FADE_SCREEN_SUB);
        page_state = WIFI_VCHAT_CLOSE_WAIT;
        break;
    case WIFI_VCHAT_CLOSE_WAIT:
        if (!brightness_fade_active(FADE_SCREEN_MAIN) && !brightness_fade_active(FADE_SCREEN_SUB)) {
            wifi_vchat_close();
            panel->voice_chat_set(0);
            ranking->release = 1;
            ranking = 0;
            brightness_fade_start(BRIGHTNESS_FADE_FROM_BLACK, 2, FADE_SCREEN_MAIN);
            brightness_fade_start(BRIGHTNESS_FADE_FROM_BLACK, 2, FADE_SCREEN_SUB);
            page_state = WIFI_VCHAT_CLOSE_FADE_IN_WAIT;
        }
        break;
    case WIFI_VCHAT_CLOSE_FADE_IN_WAIT:
        if (!brightness_fade_active(FADE_SCREEN_MAIN) && !brightness_fade_active(FADE_SCREEN_SUB))
            page_state = WIFI_VCHAT_CLOSED;
        break;
    case WIFI_VCHAT_CLOSED:
        break;
    case WIFI_VCHAT_ERROR:
        error_reset();
        page_state = WIFI_VCHAT_ERROR_WAIT;
        break;
    case WIFI_VCHAT_ERROR_WAIT:
        switch (error_update()) {
        case WIFI_ERROR_LOGGED_IN:
        case WIFI_ERROR_LOGGED_OUT:
            page_state = WIFI_VCHAT_ERROR_DONE;
            break;
        }
        break;
    case WIFI_VCHAT_UNK_15:
    case WIFI_VCHAT_ERROR_DONE:
        break;
    }
    if (page_state < WIFI_VCHAT_MENU || page_state >= WIFI_VCHAT_CLOSE)
        return;
    if (wifi_state_get() != WIFI_STATE_ERROR || page_state >= WIFI_VCHAT_ERROR)
        return;
    if (ranking != 0)
        ranking->release = 1;
    panel->voice_chat_set(0);
    panel->message_clear();
    panel->bg_set(SUB_VCHAT_BG_COMMON);
    if (shown_parts != 0) {
        if (shown_parts & WIFI_GAME_SHOW_MENU)
            menu->clear_items();
        if (shown_parts & WIFI_GAME_SHOW_CHOICE_PAIR)
            window_text_clear();
        shown_parts = 0;
    }
    background_visible = true;
    page_state = WIFI_VCHAT_ERROR;
}

/* Connecting to Nintendo WFC. A name with a banned word is refused: InputScreen asks for a new
 * one. When the console's Wi-Fi settings were erased the player is told and it ends; when the
 * saved profile is damaged or missing the user info is saved anew once the player agrees.
 * Another console's profile is replaced after two questions. Then the Wi-Fi system logs in and,
 * for a ranking task, takes the server's date. */
void WifiGame::connect_page_update()
{
    switch (page_state) {
    case WIFI_CONNECT_CHECK:
        if (banned_word_in_name(FriendRoster::instance()->own_name_get())) {
            page_state = WIFI_CONNECT_NAME_REJECTED_NOTICE;
            break;
        }
        if (!wifi_is_initialized()) {
            page_state = WIFI_CONNECT_SETTINGS_ERASED_NOTICE;
            break;
        }
        {
            int profile =
                FriendRoster::instance()->profile_check(GameState::s_instance->save_slot_get());

            if (profile == 0) {
                if (!wifi_account_is_valid()) {
                    page_state = WIFI_CONNECT_MISMATCH_NOTICE;
                    break;
                }
                login_mode = WIFI_LOGIN_EXISTING;
                page_state = WIFI_CONNECT_PROMPT;
            } else if (profile == 1) {
                page_state = WIFI_CONNECT_SAVE_USER_INFO_PROMPT;
            } else {
                page_state = WIFI_CONNECT_PROFILE_DAMAGED_NOTICE;
            }
        }
        break;
    case WIFI_CONNECT_PROMPT:
        message_create(MSG_BANK_WFC, MSG_WFC_CONNECT_PROMPT, 8, 8, 10, FONT_WINDOW);
        shown_parts = WIFI_GAME_SHOW_CHOICE_PAIR;
        choice_reset(s_choice_rects[WIFI_KEY_YES][WIFI_RECT_Y]);
        page_state = WIFI_CONNECT_PROMPT_WAIT;
        break;
    case WIFI_CONNECT_PROMPT_WAIT: {
        int choice = choice_update();

        if (choice < 0)
            break;
        shown_parts = 0;
        window_text_clear();
        if (choice == WIFI_KEY_YES)
            page_state = WIFI_CONNECT_BEGIN;
        else
            page_state = WIFI_CONNECT_CANCELLED;
        break;
    }
    case WIFI_CONNECT_CANCELLED:
    case WIFI_CONNECT_UNK_4:
    case WIFI_CONNECT_UNK_5:
        break;
    case WIFI_CONNECT_SETTINGS_ERASED_NOTICE:
        message_create(MSG_BANK_WFC, MSG_WFC_USER_INFO_ERASED, 8, 8, 10, FONT_WINDOW);
        shown_parts = WIFI_GAME_SHOW_CHOICE_ONE;
        choice_reset(s_choice_rects[WIFI_KEY_YES][WIFI_RECT_Y]);
        page_state = WIFI_CONNECT_SETTINGS_ERASED_WAIT;
        break;
    case WIFI_CONNECT_SETTINGS_ERASED_WAIT:
        if (choice_update() < 0)
            break;
        shown_parts = 0;
        window_text_clear();
        page_state = WIFI_CONNECT_CANCELLED;
        break;
    case WIFI_CONNECT_PROFILE_DAMAGED_NOTICE:
        message_create(MSG_BANK_WFC, MSG_WFC_USER_INFO_ERASED, 8, 8, 10, FONT_WINDOW);
        shown_parts = WIFI_GAME_SHOW_CHOICE_ONE;
        choice_reset(s_choice_rects[WIFI_KEY_YES][WIFI_RECT_Y]);
        page_state = WIFI_CONNECT_PROFILE_DAMAGED_WAIT;
        break;
    case WIFI_CONNECT_PROFILE_DAMAGED_WAIT:
        if (choice_update() < 0)
            break;
        shown_parts = 0;
        window_text_clear();
        message_create(MSG_BANK_WFC, MSG_WFC_INITIALIZE_PROMPT, 8, 8, 10, FONT_WINDOW);
        shown_parts = WIFI_GAME_SHOW_CHOICE_PAIR;
        choice_reset(s_choice_rects[WIFI_KEY_YES][WIFI_RECT_Y]);
        page_state = WIFI_CONNECT_INITIALIZE_PROMPT_WAIT;
        break;
    case WIFI_CONNECT_INITIALIZE_PROMPT_WAIT: {
        int choice = choice_update();

        if (choice < 0)
            break;
        shown_parts = 0;
        window_text_clear();
        if (choice == WIFI_KEY_YES)
            page_state = WIFI_CONNECT_SAVE_USER_INFO_PROMPT;
        else
            page_state = WIFI_CONNECT_CANCELLED;
        break;
    }
    case WIFI_CONNECT_SAVE_USER_INFO_PROMPT:
        message_create(MSG_BANK_WFC, MSG_WFC_SAVE_USER_INFO_PROMPT, 8, 8, 10, FONT_WINDOW);
        shown_parts = WIFI_GAME_SHOW_CHOICE_PAIR;
        choice_reset(s_choice_rects[WIFI_KEY_YES][WIFI_RECT_Y]);
        page_state = WIFI_CONNECT_SAVE_USER_INFO_PROMPT_WAIT;
        break;
    case WIFI_CONNECT_SAVE_USER_INFO_PROMPT_WAIT: {
        int choice = choice_update();

        if (choice < 0)
            break;
        shown_parts = 0;
        window_text_clear();
        if (choice == WIFI_KEY_YES) {
            login_mode = WIFI_LOGIN_NEW;
            page_state = WIFI_CONNECT_BEGIN;
        } else {
            page_state = WIFI_CONNECT_CANCELLED;
        }
        break;
    }
    case WIFI_CONNECT_MISMATCH_NOTICE:
    case WIFI_CONNECT_CODE_CHANGED_NOTICE: {
        /* The notices about another console's profile, by state. */
        u16 notices[(WIFI_CONNECT_CODE_CHANGED_NOTICE - WIFI_CONNECT_MISMATCH_NOTICE) /
                        WIFI_CONNECT_NOTICE_STATES +
                    1] = {MSG_WFC_USER_INFO_MISMATCH, MSG_WFC_UPDATE_USER_INFO_PROMPT,
                          MSG_WFC_FRIEND_CODE_CHANGED};

        message_create(
            MSG_BANK_WFC,
            notices[(page_state - WIFI_CONNECT_MISMATCH_NOTICE) / WIFI_CONNECT_NOTICE_STATES], 8, 8,
            10, FONT_WINDOW);
        shown_parts = WIFI_GAME_SHOW_CHOICE_ONE;
        choice_reset(s_choice_rects[WIFI_KEY_YES][WIFI_RECT_Y]);
        page_state++;
        break;
    }
    case WIFI_CONNECT_MISMATCH_NOTICE_WAIT:
    case WIFI_CONNECT_CODE_CHANGED_NOTICE_WAIT:
        if (choice_update() < 0)
            break;
        shown_parts = 0;
        window_text_clear();
        page_state++;
        break;
    case WIFI_CONNECT_UPDATE_PROMPT:
        message_create(MSG_BANK_WFC, MSG_WFC_UPDATE_USER_INFO_PROMPT, 8, 8, 10, FONT_WINDOW);
        shown_parts = WIFI_GAME_SHOW_CHOICE_PAIR;
        choice_reset(s_choice_rects[WIFI_KEY_YES][WIFI_RECT_Y]);
        page_state++;
        break;
    case WIFI_CONNECT_UPDATE_PROMPT_WAIT: {
        int choice = choice_update();

        if (choice < 0)
            break;
        shown_parts = 0;
        window_text_clear();
        if (choice == WIFI_KEY_YES)
            page_state = WIFI_CONNECT_CODE_CHANGED_NOTICE;
        else
            page_state = WIFI_CONNECT_CANCELLED;
        break;
    }
    case WIFI_CONNECT_UPDATE_CONFIRM:
        message_create(MSG_BANK_WFC, MSG_WFC_UPDATE_CONFIRM, 8, 8, 10, FONT_WINDOW);
        shown_parts = WIFI_GAME_SHOW_CHOICE_PAIR;
        choice_reset(s_choice_rects[WIFI_KEY_YES][WIFI_RECT_Y]);
        page_state = WIFI_CONNECT_UPDATE_CONFIRM_WAIT;
        break;
    case WIFI_CONNECT_UPDATE_CONFIRM_WAIT: {
        int choice = choice_update();

        if (choice < 0)
            break;
        shown_parts = 0;
        window_text_clear();
        if (choice == WIFI_KEY_YES) {
            FriendRoster::instance()->user_data_create();
            login_mode = WIFI_LOGIN_RECREATE;
            page_state = WIFI_CONNECT_BEGIN;
        } else {
            page_state = WIFI_CONNECT_MISMATCH_NOTICE;
        }
        break;
    }
    case WIFI_CONNECT_BEGIN:
        message_create(MSG_BANK_WFC, MSG_WFC_CONNECTING, 8, 8, 10, FONT_WINDOW);
        wifi_system = new (g_object_manager.pool[POOL_WIFISYSTEM]) Wifisystem;
        GameState::s_instance->wireless_active = true;
        shown_parts = WIFI_GAME_SHOW_DOG;
        page_state = WIFI_CONNECT_BEGIN_WAIT;
        break;
    case WIFI_CONNECT_BEGIN_WAIT:
        if (wifi_state_get() == WIFI_STATE_IDLE)
            page_state = WIFI_CONNECT_LOGIN;
        if (wifi_state_get() == WIFI_STATE_ERROR) {
            window_text_clear();
            shown_parts = 0;
            page_state = WIFI_CONNECT_ERROR;
        }
        break;
    case WIFI_CONNECT_UNK_17:
        break;
    case WIFI_CONNECT_LOGIN:
        if (login_mode == WIFI_LOGIN_EXISTING) {
            wifi_login_begin();
            page_state = WIFI_CONNECT_LOGIN_WAIT;
        } else {
            wifi_login_begin();
            page_state = WIFI_CONNECT_LOGIN_NEW_WAIT;
        }
        break;
    case WIFI_CONNECT_LOGIN_WAIT:
    case WIFI_CONNECT_LOGIN_NEW_WAIT: {
        WifiState state;

        if (wifi_state_get() == WIFI_STATE_LOGGED_IN) {
            window_text_clear();
            shown_parts = 0;
            if (page_state == WIFI_CONNECT_LOGIN_NEW_WAIT) {
                if (login_mode == WIFI_LOGIN_RECREATE)
                    FriendRoster::instance()->buddy_flags_clear();
                page_state = WIFI_CONNECT_USER_INFO_SAVED_NOTICE;
            } else if (ranking_task == WIFI_RANKING_TASK_NONE) {
                page_state = WIFI_CONNECT_DONE;
            } else {
                MI_CpuFill8(&date, 0, sizeof(date));
                MI_CpuFill8(&time, 0, sizeof(time));
                wifi_datetime_jst(&date, &time);
                page_state = WIFI_CONNECT_LOGOUT;
            }
        }
        state = wifi_state_get();
        if (state == WIFI_STATE_ERROR) {
            window_text_clear();
            shown_parts = 0;
            page_state = WIFI_CONNECT_ERROR;
        }
        if (state == WIFI_STATE_INGAMESN_INVALID) {
            wifi_shutdown_begin();
            page_state = WIFI_CONNECT_NAME_REJECTED_SHUTDOWN;
        }
        break;
    }
    case WIFI_CONNECT_UNK_1A:
        break;
    case WIFI_CONNECT_USER_INFO_SAVED_NOTICE:
        message_create(MSG_BANK_WFC, MSG_WFC_USER_INFO_SAVED, 8, 8, 10, FONT_WINDOW);
        shown_parts = WIFI_GAME_SHOW_CHOICE_ONE;
        choice_reset(s_choice_rects[WIFI_KEY_YES][WIFI_RECT_Y]);
        page_state = WIFI_CONNECT_USER_INFO_SAVED_WAIT;
        break;
    case WIFI_CONNECT_USER_INFO_SAVED_WAIT:
        if (choice_update() < 0)
            break;
        shown_parts = 0;
        window_text_clear();
        save_needed = 1;
        page_state = WIFI_CONNECT_USER_INFO_SAVED;
        break;
    case WIFI_CONNECT_USER_INFO_SAVED:
        page_state = WIFI_CONNECT_DISCONNECT;
        break;
    case WIFI_CONNECT_LOGOUT:
        wifi_logout_begin();
        page_state = WIFI_CONNECT_LOGOUT_WAIT;
        break;
    case WIFI_CONNECT_LOGOUT_WAIT:
        if (wifi_state_get() == WIFI_STATE_IDLE)
            page_state = WIFI_CONNECT_DONE;
        if (wifi_state_get() == WIFI_STATE_ERROR) {
            window_text_clear();
            page_state = WIFI_CONNECT_ERROR;
        }
        break;
    case WIFI_CONNECT_DONE:
        break;
    case WIFI_CONNECT_NAME_REJECTED_SHUTDOWN:
        if (wifi_state_get() != WIFI_STATE_SHUTDOWN_DONE)
            break;
        window_text_clear();
        shown_parts = 0;
        if (wifi_system != 0) {
            wifi_system->release = 1;
            wifi_system = 0;
            GameState::s_instance->wireless_active = false;
        }
        page_state = WIFI_CONNECT_NAME_REJECTED_NOTICE;
        break;
    case WIFI_CONNECT_NAME_REJECTED_NOTICE:
        message_create(MSG_BANK_WFC, MSG_WFC_USER_NAME_REJECTED, 8, 8, 10, FONT_WINDOW);
        shown_parts = WIFI_GAME_SHOW_CHOICE_ONE;
        choice_reset(s_choice_rects[WIFI_KEY_YES][WIFI_RECT_Y]);
        page_state = WIFI_CONNECT_NAME_REJECTED_WAIT;
        break;
    case WIFI_CONNECT_NAME_REJECTED_WAIT:
        if (choice_update() < 0)
            break;
        shown_parts = 0;
        window_text_clear();
        message_create(MSG_BANK_WFC, MSG_WFC_CHANGE_NAME_PROMPT, 8, 8, 10, FONT_WINDOW);
        shown_parts = WIFI_GAME_SHOW_CHOICE_PAIR;
        choice_reset(s_choice_rects[WIFI_KEY_YES][WIFI_RECT_Y]);
        page_state = WIFI_CONNECT_CHANGE_NAME_PROMPT_WAIT;
        break;
    case WIFI_CONNECT_CHANGE_NAME_PROMPT_WAIT: {
        int choice = choice_update();

        if (choice < 0)
            break;
        shown_parts = 0;
        window_text_clear();
        if (choice == WIFI_KEY_YES) {
            brightness_fade_start(BRIGHTNESS_FADE_TO_BLACK, 2, FADE_SCREEN_MAIN);
            brightness_fade_start(BRIGHTNESS_FADE_TO_BLACK, 2, FADE_SCREEN_SUB);
            page_state = WIFI_CONNECT_NAME_FADE_OUT_WAIT;
        } else {
            page_state = WIFI_CONNECT_CANCELLED;
        }
        break;
    }
    case WIFI_CONNECT_NAME_FADE_OUT_WAIT:
        if (!brightness_fade_active(FADE_SCREEN_MAIN) && !brightness_fade_active(FADE_SCREEN_SUB)) {
            if (panel != 0)
                panel->release = 1;
            page_state = WIFI_CONNECT_NAME_ENTRY;
        }
        break;
    case WIFI_CONNECT_NAME_ENTRY:
        input_screen = new (g_object_manager.pool[POOL_INPUT_SCREEN]) InputScreen(INPUT_MODE_NAME);
        brightness_fade_start(BRIGHTNESS_FADE_FROM_BLACK, 2, FADE_SCREEN_MAIN);
        brightness_fade_start(BRIGHTNESS_FADE_FROM_BLACK, 2, FADE_SCREEN_SUB);
        page_state = WIFI_CONNECT_NAME_FADE_IN_WAIT;
        break;
    case WIFI_CONNECT_NAME_FADE_IN_WAIT:
        if (!brightness_fade_active(FADE_SCREEN_MAIN) && !brightness_fade_active(FADE_SCREEN_SUB))
            page_state = WIFI_CONNECT_NAME_ENTRY_WAIT;
        break;
    case WIFI_CONNECT_NAME_ENTRY_WAIT:
        if (input_screen->is_done() == true) {
            GameState *state;

            FriendRoster::instance()->own_name_set(input_screen->name_get());
            state = GameState::s_instance;
            state->player_name_set(input_screen->name_get());
            save_needed = 1;
            brightness_fade_start(BRIGHTNESS_FADE_TO_BLACK, 2, FADE_SCREEN_MAIN);
            brightness_fade_start(BRIGHTNESS_FADE_TO_BLACK, 2, FADE_SCREEN_SUB);
            page_state = WIFI_CONNECT_NAME_CLOSE_WAIT;
        }
        break;
    case WIFI_CONNECT_NAME_CLOSE_WAIT:
        if (!brightness_fade_active(FADE_SCREEN_MAIN) && !brightness_fade_active(FADE_SCREEN_SUB)) {
            input_screen->release = 1;
            page_state = WIFI_CONNECT_NAME_DONE;
        }
        break;
    case WIFI_CONNECT_NAME_DONE:
        panel = new (g_object_manager.pool[POOL_SUB_VCHAT_ROOM]) SubVChatRoom;
        brightness_fade_start(BRIGHTNESS_FADE_FROM_BLACK, 2, FADE_SCREEN_MAIN);
        brightness_fade_start(BRIGHTNESS_FADE_FROM_BLACK, 2, FADE_SCREEN_SUB);
        page_state = WIFI_CONNECT_NAME_DONE_WAIT;
        break;
    case WIFI_CONNECT_NAME_DONE_WAIT:
        if (!brightness_fade_active(FADE_SCREEN_MAIN) && !brightness_fade_active(FADE_SCREEN_SUB))
            page_state = WIFI_CONNECT_CANCELLED;
        break;
    case WIFI_CONNECT_ERROR:
        error_reset();
        page_state = WIFI_CONNECT_ERROR_WAIT;
        break;
    case WIFI_CONNECT_ERROR_WAIT:
        switch (error_update()) {
        case WIFI_ERROR_LOGGED_IN:
        case WIFI_ERROR_LOGGED_OUT:
            page_state = WIFI_CONNECT_DISCONNECT;
            break;
        }
        break;
    case WIFI_CONNECT_DISCONNECT:
        break;
    }
}

void WifiGame::error_reset()
{
    error_state = WIFI_ERROR_SHOW;
}

/* The connection error's message with OK, then the state the Wi-Fi system goes on in. */
WifiErrorState WifiGame::error_update()
{
    switch (error_state) {
    case WIFI_ERROR_SHOW:
        wifi_error_show();
        window_text_set(wifi_error_message_get(), 8, 8, 10, FONT_WINDOW);
        shown_parts = WIFI_GAME_SHOW_CHOICE_ONE;
        choice_reset(s_choice_rects[WIFI_KEY_YES][WIFI_RECT_Y]);
        error_state = WIFI_ERROR_WAIT;
        break;
    case WIFI_ERROR_WAIT:
        if (choice_update() >= 0) {
            shown_parts = 0;
            window_text_clear();
            wifi_error_ack();
            error_state = WIFI_ERROR_STATUS_WAIT;
        }
        break;
    case WIFI_ERROR_STATUS_WAIT:
        switch (wifi_state_get()) {
        case WIFI_STATE_ERROR:
            error_state = WIFI_ERROR_SHOW;
            break;
        case WIFI_STATE_LOGGED_IN:
            error_state = WIFI_ERROR_LOGGED_IN;
            break;
        case WIFI_STATE_IDLE:
        case WIFI_STATE_RANK_IDLE:
        case WIFI_STATE_SHUTDOWN:
            error_state = WIFI_ERROR_LOGGED_OUT;
            break;
        case WIFI_STATE_FATAL:
            error_state = WIFI_ERROR_POWER_OFF;
            break;
        }
        break;
    case WIFI_ERROR_POWER_OFF:
        message_create(MSG_BANK_WFC, MSG_WFC_TURN_POWER_OFF, 8, 8, 10, FONT_WINDOW);
        error_state = WIFI_ERROR_POWER_OFF_WAIT;
        break;
    case WIFI_ERROR_POWER_OFF_WAIT:
        break;
    }
    return error_state;
}

void WifiGame::friendcode_result_set(WifiFriendcodeResult result)
{
    friendcode_result = result;
}

void WifiGame::save_needed_set()
{
    save_needed = 1;
}

/* Show the two choice buttons, or the single one. */
void WifiGame::choice_open(bool single)
{
    if (!single)
        shown_parts = WIFI_GAME_SHOW_CHOICE_PAIR;
    else
        shown_parts = WIFI_GAME_SHOW_CHOICE_ONE;
    choice_reset(s_choice_rects[WIFI_KEY_YES][WIFI_RECT_Y]);
}

void WifiGame::choice_hide()
{
    shown_parts = WIFI_GAME_SHOW_RETURN;
}

/* The buttons' normal look, `top` pixels down. */
void WifiGame::choice_reset(int top)
{
    int i;

    for (i = 0; i < WIFI_CHOICE_BUTTONS; i++) {
        choice_timers[i] = 0;
        choice_buttons[i]->sequence_set(i * WIFI_CHOICE_LOOK_COUNT + WIFI_CHOICE_LOOK_NORMAL);
        choice_buttons[i]->set_position(s_choice_rects[i][WIFI_RECT_X], top);
    }
    touch_phase = WIFI_TOUCH_NONE;
    touch_key = WIFI_TOUCH_HIT_NONE;
}

/* The buttons' pressed look and their touches; the chosen button once its look ends,
 * else -1. */
int WifiGame::choice_update()
{
    int i;
    int parts;
    int key;
    int key_end;
    int count;

    for (i = 0; i < WIFI_CHOICE_BUTTONS; i++) {
        if (choice_timers[i] > 0) {
            choice_buttons[i]->sequence_set(i * WIFI_CHOICE_LOOK_COUNT + WIFI_CHOICE_LOOK_PRESSED);
            choice_timers[i]--;
            if (choice_timers[i] >= WIFI_CHOICE_CHOSEN) {
                if (choice_timers[i] != WIFI_CHOICE_CHOSEN)
                    return -1;
                choice_timers[i] = 0;
                return i;
            }
        } else {
            choice_buttons[i]->sequence_set(i * WIFI_CHOICE_LOOK_COUNT + WIFI_CHOICE_LOOK_NORMAL);
        }
    }

    parts = shown_parts;
    if ((parts & (WIFI_GAME_SHOW_CHOICE_PAIR | WIFI_GAME_SHOW_CHOICE_ONE)) != 0) {
        key = WIFI_KEY_YES;
        count = 2;
        if (parts & WIFI_GAME_SHOW_CHOICE_ONE) {
            key = WIFI_KEY_OK;
            count = 1;
        }
        key_end = key + count;
        touch_hit(s_choice_rects[key], key, key_end);
        for (; key < key_end; key++) {
            switch (touch_phase_get(key)) {
            case WIFI_TOUCH_HELD:
                choice_timers[key] = WIFI_CHOICE_PRESS_FRAMES;
                break;
            case WIFI_TOUCH_RELEASED:
                choice_timers[key] = WIFI_CHOICE_CHOSEN + WIFI_CHOICE_CHOSEN_FRAMES;
                sound_play(SEQ_DECIDE, SOUND_VOICE_SE);
                break;
            }
        }
    }
    return -1;
}

/* The touch on the keys start..end-1 (rects: a row of WifiRectField values each): the key touched,
 * or a WifiTouchHit. */
int WifiGame::touch_hit(const short *rects, int start, int end)
{
    int hit = WIFI_TOUCH_HIT_NONE;
    int touched;
    int i;

    for (i = start; i < end; i++, rects += WIFI_RECT_FIELDS) {
        if (g_touch_x >= rects[WIFI_RECT_X] &&
            g_touch_x < rects[WIFI_RECT_X] + rects[WIFI_RECT_W] &&
            g_touch_y >= rects[WIFI_RECT_Y] &&
            g_touch_y < rects[WIFI_RECT_Y] + rects[WIFI_RECT_H] && hit == WIFI_TOUCH_HIT_NONE)
            hit = i;
    }
    if (g_touch_flags & TOUCH_PRESSED) {
        if (hit == WIFI_TOUCH_HIT_NONE) {
            touched = WIFI_TOUCH_HIT_MISS;
        } else {
            touch_key = hit;
            touch_phase = WIFI_TOUCH_DOWN;
            touched = touch_key;
        }
    } else if (g_touch_flags & TOUCH_DOWN) {
        if (touch_key == hit && touch_key != WIFI_TOUCH_HIT_NONE) {
            touch_phase = WIFI_TOUCH_HELD;
            touched = touch_key;
        } else {
            touch_phase = WIFI_TOUCH_SLID_OFF;
            touch_key = WIFI_TOUCH_HIT_NONE;
            touched = WIFI_TOUCH_HIT_MISS;
        }
    } else if (g_touch_flags & TOUCH_RELEASED) {
        if (touch_phase == WIFI_TOUCH_HELD) {
            touch_phase = WIFI_TOUCH_RELEASED;
            touched = touch_key;
        } else {
            touch_phase = WIFI_TOUCH_NONE;
            touch_key = WIFI_TOUCH_HIT_NONE;
            touched = WIFI_TOUCH_HIT_NONE;
        }
    } else {
        touch_phase = WIFI_TOUCH_NONE;
        touched = WIFI_TOUCH_HIT_NONE;
    }
    return touched;
}

/* The touch phase of key, WIFI_TOUCH_NONE when another key is touched. */
WifiTouchPhase WifiGame::touch_phase_get(int key)
{
    if (touch_key == key)
        return touch_phase;
    return WIFI_TOUCH_NONE;
}

void WifiGame::return_button_visible_set(bool visible)
{
    if (visible)
        shown_parts |= WIFI_GAME_SHOW_RETURN;
    else
        shown_parts &= ~WIFI_GAME_SHOW_RETURN;
}

/* True once key is released on it; return_pressed is set while it is held. */
bool WifiGame::touch_released(int key)
{
    WifiTouchPhase state;

    state = touch_phase_get(key);
    if (state == WIFI_TOUCH_HELD) {
        return_pressed = 1;
    } else {
        return_pressed = 0;
        if (state == WIFI_TOUCH_RELEASED)
            return true;
    }
    return false;
}

void WifiGame::panel_message_set(const char *text)
{
    if (panel != 0)
        panel->message_set(text);
}

void WifiGame::panel_message_clear()
{
    if (panel != 0)
        panel->message_clear();
}

/* A text sprite in a free slot; returns the slot. */
int WifiGame::text_create(const char *text, short x, short y, u8 z, u8 color)
{
    int idx;

    idx = text_slot_take();
    if (text != 0) {
        texts[idx] =
            MessageManager::instance()->create_text(text, x, y, MSG_MODE_INSTANT, color, 1);
        texts[idx]->set_depth(z);
    }
    return idx;
}

void WifiGame::text_release(int slot)
{
    Msg *text;

    if (slot < 0 || slot >= WIFI_TEXT_SLOT_COUNT)
        return;
    text = texts[slot];
    if (text == 0)
        return;
    text->release = 1;
    texts[slot] = 0;
}

/* The first free slot; with none free, slot 0's text is released for it. */
int WifiGame::text_slot_take()
{
    int slot;

    for (slot = 0; slot < WIFI_TEXT_SLOT_COUNT; slot++) {
        if (texts[slot] == 0)
            return slot;
    }
    if (texts[0] != 0) {
        texts[0]->release = 1;
        texts[0] = 0;
    }
    return 0;
}

/* A message of the bank in the window. */
int WifiGame::message_create(MessageBank bank, int id, int x, short y, u8 z, u8 color)
{
    char *text = new ("WifiGame.cpp(5886)") char[WIFI_MESSAGE_SIZE];
    int block_count;

    MessageManager::instance()->copy_text(bank, id, text, WIFI_MESSAGE_SIZE);
    block_count = window_text_set(text, x, y, z, color);
    delete[] text;
    return block_count;
}

/* Split text into the window's blocks (a block ends after its third "@n"); window_text_step
 * creates them, one every other frame. Returns the number of blocks. */
int WifiGame::window_text_set(char *text, int x, int y, u8 z, u8 color)
{
    int line;
    int row;
    bool done;
    int col;
    signed char *letters;
    int i;

    window_z = z;
    window_color = color;
    window_x = x;
    window_y = y;
    line = 0;
    row = 0;
    done = 0;
    col = 0;
    letters = (signed char *)text;
    while (!done) {
        unsigned int character;

        character = *letters;
        if ((character >= SJIS_LEAD_SYMBOLS_FIRST && character <= SJIS_LEAD_SYMBOLS_LAST) ||
            (character >= SJIS_LEAD_KANJI1_FIRST && character <= SJIS_LEAD_KANJI1_LAST) ||
            (character >= SJIS_LEAD_KANJI2_FIRST && character <= SJIS_LEAD_KANJI2_LAST) ||
            (character >= SJIS_LEAD_IBM_FIRST && character <= SJIS_LEAD_IBM_LAST)) {
            window_blocks[row][col] = (char)character;
            window_blocks[row][col + 1] = (char)letters[1];
            letters += SJIS_CHAR_BYTES;
            col += SJIS_CHAR_BYTES;
        } else if (character == 0) {
            window_blocks[row][col] = (char)character;
            done = 1;
            row++;
        } else if (character == '@') {
            if (letters[1] == 'n')
                line++;
            if (line < WIFI_WINDOW_TEXT_ROWS) {
                window_blocks[row][col] = (char)character;
                window_blocks[row][col + 1] = (char)letters[1];
                col += TEXT_CONTROL_BYTES;
            } else {
                window_blocks[row][col] = 0;
                row++;
                col = 0;
                line = 0;
                if (row >= WIFI_WINDOW_TEXT_COUNT)
                    break;
            }
            letters += TEXT_CONTROL_BYTES;
        } else {
            window_blocks[row][col] = (char)character;
            letters++;
            col++;
        }
    }
    window_blocks_left = row;
    next_window_block = 0;
    for (i = 0; i < ARRAY_COUNT(dog_cells); i++) {
        dog_cells[i]->set_depth(window_z + (1 - i));
        dog_cells[i]->set_position(window_x + 224 - i * 2, window_y + 128);
    }
    return row;
}

/* Create the window's next block; false when none is left. */
bool WifiGame::window_text_step()
{
    if (window_blocks_left == 0)
        return false;
    window_block_slots[next_window_block] =
        text_create(window_blocks[next_window_block], window_x,
                    window_y + next_window_block * (WIFI_WINDOW_TEXT_ROWS * WIFI_WINDOW_ROW_HEIGHT),
                    window_z, window_color);
    window_blocks_left--;
    next_window_block++;
    return true;
}

void WifiGame::window_text_clear()
{
    int i;

    window_blocks_left = 0;
    for (i = 0; i < WIFI_WINDOW_TEXT_COUNT; i++) {
        if (window_block_slots[i] != -1) {
            text_release(window_block_slots[i]);
            window_block_slots[i] = -1;
        }
    }
}

/* Fill the records object before an upload: the rancher title's points, the bankroll, the step
 * count, each season's income, the animals' affection, the Wonderfuls owned (those fitted to
 * tools too), the natto collector's points, the popularity and the flirt points, the day's
 * longest catch and the day's fullness. */
#pragma push
#pragma opt_strength_reduction off
#pragma opt_dead_assignments off
void WifiGame::records_collect()
{
    GameState *game_state = GameState::s_instance;
    RecordsObject *records = RecordsObject::instance();
    int points = 0;
    int value;

    int total = game_state->stat_get(STAT_RANCHER_POINTS);

    records->rancher_title_set(total);
    records->bankroll_set(game_state->money);
    records->pedometer_count_set(game_state->pedometer_steps);
    for (int i = 0; i < SEASON_COUNT; i++)
        records->season_income_set(i, game_state->ledger_season(i)->income);
    total = 0;
    for (int i = 0; i < ANIMAL_RECORD_COUNT; i++) {
        AnimalRecord *animal = &game_state->animals[i];

        if (!animal->is_free())
            total += animal->friendship_x10 / 10;
    }
    records->animal_affection_set(total);
    total = 0;
    for (int i = ITEM_BLUE_WONDERFUL; i < ITEM_INDIGO_WONDERFUL + 1; i++)
        total += item_count_owned(i);
    total += container_wonderful_points(CONTAINER_TOOLBAR, 1);
    total += container_wonderful_points(CONTAINER_RUCKSACK,
                                        (u8)game_state->stat_get(STAT_RUCKSACK_PAGES));
    if (game_state->stat_get(STAT_TOOL_BOX_OWNED) != 0)
        total += container_wonderful_points(
            CONTAINER_TOOL_BOX, storage_page_count(game_state->tool_box_upgrade_level()));
    records->wonderfuls_collection_set(total);
    points = 0;
    points += item_count_owned(ITEM_NATTO);
    points += item_count_owned(ITEM_MIX_NATTO) * 10;
    points += item_count_owned(ITEM_FISH_NATTO) * 10;
    points += item_count_owned(ITEM_DAIRY_NATTO) * 10;
    points += item_count_owned(ITEM_GEM_NATTO) * 10;
    points += item_count_owned(ITEM_MOCHI_MIX_NATTO) * 100;
    points += item_count_owned(ITEM_RED_FLOWER_MIX_NATTO) * 100;
    records->natto_collector_set(points);
    points = 0;
    total = 0;
    for (int i = NPC_MARK; i < NPC_HORSE; i++) { /* every inhabitant record before the horse's */
        if (game_state->inhabitant_state_get(i) == INHABITANT_PRESENT) {
            value = game_state->inhabitant_friendship_get(i);
            total += value;
            /* Flirt: the friendship of six people of the opposite sex, the other protagonist and
             * the five marriage candidates */
            switch (i) {
            case NPC_MARK:
            case NPC_VAUGHN:
            case NPC_ELLIOT:
            case NPC_DENNY:
            case NPC_SHEA:
            case NPC_PIERRE:
                if (game_state->stat_get(STAT_PLAYER_IS_GIRL) == 1)
                    points += value;
                break;
            case NPC_CHELSEA:
            case NPC_JULIA:
            case NPC_NATALIE:
            case NPC_LANNA:
            case NPC_SABRINA:
            case NPC_WITCH_PRINCESS:
                if (game_state->stat_get(STAT_PLAYER_IS_GIRL) == 0)
                    points += value;
                break;
            }
        }
    }
    records->popularity_set(total);
    records->flirt_set(points);
    records->day_catch_length_keep_best();
    records->day_fullness_keep_best();
}
#pragma pop

/* The Wonderfuls fitted to the tools on the container's first `pages` pages (the toolbar's four
 * slots, else twelve a page). */
int WifiGame::container_wonderful_points(ContainerKind container, int pages)
{
    ItemStack *stack;
    int sum = 0;
    int i;
    int j;
    int slots;

    for (i = 0; i < pages; i++) {
        slots = (container == CONTAINER_TOOLBAR) ? TOOLBAR_SLOT_COUNT : ITEM_SLOTS_PER_PAGE;
        for (j = 0; j < slots; j++) {
            stack = container_stack_read(container, i, j);
            if (stack->item_id == -1)
                continue;
            const SutekiToolStack *fitted = reinterpret_cast<const SutekiToolStack *>(stack);
            sum += fitted->red_count;
            sum += fitted->blue_count;
            sum += fitted->yellow_count;
            sum += fitted->orange_count;
            sum += fitted->indigo_count;
            sum += fitted->green_count;
            sum += fitted->purple_count;
        }
    }
    return sum;
}

/* The weekly reward's steps: places 1 .. WEEKLY_TOP_PLACES one step each, then six bands of places,
 * each up to its last place (the sixth's is WIFI_PRIZE_PLACE_LAST). */
#define WEEKLY_TOP_PLACES 10
enum WeeklyRewardBand {
    WEEKLY_BAND_1 = WEEKLY_TOP_PLACES, /* places 11-20 */
    WEEKLY_BAND_2,                     /* 21-50 */
    WEEKLY_BAND_3,                     /* 51-100 */
    WEEKLY_BAND_4,                     /* 101-300 */
    WEEKLY_BAND_5,                     /* 301-500 */
    WEEKLY_BAND_6,                     /* 501-1000 */
};
#define WEEKLY_REWARD_STEPS 16 /* the top places and the six bands */
#define WEEKLY_BAND_1_LAST 20
#define WEEKLY_BAND_2_LAST 50
#define WEEKLY_BAND_3_LAST 100
#define WEEKLY_BAND_4_LAST 300
#define WEEKLY_BAND_5_LAST 500

/* Add the points a weekly ranking place earns to the Cumulative Rank stat (its description:
 * MSG_BANK_WIFI_MENU). The caller passes the place wifi_rank_place_store read for each weekly
 * stat after the ranking download. */
void WifiGame::weekly_rank_points_add(unsigned int place)
{
    unsigned char rewards[WEEKLY_REWARD_STEPS] = {100, 80, 70, 50, 45, 40, 35, 30,
                                                  25,  20, 10, 7,  5,  3,  2,  1};
    int idx;

    idx = -1;
    if (place <= WEEKLY_TOP_PLACES)
        idx = place - 1;
    else if (place <= WEEKLY_BAND_1_LAST)
        idx = WEEKLY_BAND_1;
    else if (place <= WEEKLY_BAND_2_LAST)
        idx = WEEKLY_BAND_2;
    else if (place <= WEEKLY_BAND_3_LAST)
        idx = WEEKLY_BAND_3;
    else if (place <= WEEKLY_BAND_4_LAST)
        idx = WEEKLY_BAND_4;
    else if (place <= WEEKLY_BAND_5_LAST)
        idx = WEEKLY_BAND_5;
    else if (place <= WIFI_PRIZE_PLACE_LAST)
        idx = WEEKLY_BAND_6;
    if (idx < 0)
        return;
    if (idx > WEEKLY_BAND_6)
        return;
    RecordsObject::s_instance->cumulative_rank_add(rewards[idx]);
}

/* 1 when the name (its katakana read as hiragana) holds a word of the banned list (from
 * MSG_LABEL_NAMES on). No word is counted (banned_word_count), so it passes every name. */
bool WifiGame::banned_word_in_name(char *name)
{
    char folded_name[FRIEND_ROSTER_NAME_SIZE];
    char word[20];
    u16 character;
    int i;
    char *banned;
    unsigned int len;
    int k;

    MI_CpuCopy8(name, folded_name, sizeof(folded_name));
    len = strlen(folded_name);
    for (i = 0; i < (FRIEND_ROSTER_NAME_SIZE - 1) / SJIS_CHAR_BYTES; i++) {
        if (folded_name[i * SJIS_CHAR_BYTES] == 0)
            break;
        character = (folded_name[i * SJIS_CHAR_BYTES] << 8) & SJIS_LEAD_BITS;
        character |= (u8)folded_name[i * SJIS_CHAR_BYTES + 1];
        if (character >= SJIS_KATAKANA_SMALL_A && character <= SJIS_KATAKANA_MU - 1)
            character -= SJIS_KATAKANA_SMALL_A - SJIS_HIRAGANA_SMALL_A;
        else if (character >= SJIS_KATAKANA_MU && character <= SJIS_KATAKANA_N)
            character -= SJIS_KATAKANA_MU - SJIS_HIRAGANA_MU;
        else if (character == SJIS_KATAKANA_VU)
            character = SJIS_HIRAGANA_U;
        folded_name[i * SJIS_CHAR_BYTES] = (character & SJIS_LEAD_BITS) >> 8;
        folded_name[i * SJIS_CHAR_BYTES + 1] = character;
    }
    for (k = 0; k < banned_word_count; k++) {
        unsigned int word_len;
        char *letters;
        unsigned int letters_left;

        MessageManager::instance()->copy_text(MSG_BANK_LABELS, k + MSG_LABEL_NAMES, word, 20);
        banned = word;
        word_len = strlen(banned);
        letters = folded_name;
        for (letters_left = len; letters_left > SJIS_CHAR_BYTES; letters_left -= SJIS_CHAR_BYTES) {
            if (word_len <= letters_left) {
                unsigned int j;

                for (j = 0; j < word_len; j++) {
                    if (banned[j] != letters[j])
                        break;
                }
                if (j == word_len)
                    return true;
                letters += SJIS_CHAR_BYTES;
            }
        }
    }
    return false;
}
