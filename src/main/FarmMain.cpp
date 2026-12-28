/* FarmMain.cpp: the game's main file: the application object and its frame loop and the two V-blank
 * handlers.
 *
 * The application object is GameApp (main/FarmMain.hpp). */
#include "main/FarmMain.hpp"

#include <nitro/gx/gx.h>
#include <nitro/hw/ARM9/mmap_global.h>
#include <nitro/os/common/arena.h>
#include <nitro/os/common/init.h>
#include <nitro/os/common/tick.h>
#include <nitro/os/common/alarm.h>
#include <nitro/os/common/interrupt.h>
#include <nitro/os/common/reset.h>
#include <nitro/mi/dma.h>
#include <nitro/rtc/ARM9/api.h>
#include <nitro/card/pullOut.h>
#include <nitro/pad/common/pad.h>
#include <nitro/spi/ARM9/pm.h>
#include <nitro/gx/g3imm.h>

#include "common/heap.h"
#include "common/object_manager.hpp"
#include "common/sound_labels.hpp"

#include "game/game_state/game_state.hpp"
#include "game/wifi/wifi_voice_chat.hpp"
#include "game/wifi/Wifisystem.hpp"

#include "system/debug/debug_print.hpp"
#include "system/filesystem/File.hpp"
#include "system/filesystem/file_cache.hpp"
#include "system/filesystem/loader.hpp"
#include "system/input/input.hpp"
#include "system/input/input_touch_init.hpp"
#include "system/math/random.hpp"
#include "system/objects/object_node.hpp"
#include "system/render/gx_display_init.hpp"
#include "system/render/model.hpp"
#include "system/render/widget_list.hpp"
#include "system/save/save_backup.hpp"
#include "system/save/save_data.hpp"
#include "system/scene/scene_manager.hpp"
#include "system/sound/sound.hpp"
#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/cellVramTrans.hpp"

// --------------------
// CONSTANTS
// --------------------

/* A frame is two V-blanks. */
#define FRAME_MICROSECONDS 33430.0f /* the frame-time meters' 100% */
#define RENDER_DEADLINE_MS 33.3332f /* a frame whose update ends later than this is not drawn */
#define FRAME_METER_PEAK_LIMIT 200  /* a frame longer than this percentage is not kept as a peak */

// --------------------
// DATA
// --------------------

/* The L+R+START+SELECT soft reset is allowed (main/FarmMain.hpp). */
bool soft_reset_allowed = true;

/* The frame loop's state, shared with the V-blank handlers. The three frame-time meters
 * (GameApp::show_frame_meters) each keep a tick count (the start, then the elapsed ticks), the last
 * percentage of a frame and its peak: update = input and the scene objects' update pass, render =
 * the render pass, frame = the whole frame. */
int wifi_vchat_send_countdown; /* game/wifi/wifi_voice_chat.hpp */
static u8 s_unk_02107ad5;      /* cleared by the constructor, read nowhere */
static bool s_lid_closed;      /* the lid is closed and only the screens are off (Wi-Fi up) */
static unsigned int s_update_peak;
static int s_frame_count; /* frames run; the V-blank handlers wait for the first */
static unsigned int s_frame_percent;
static unsigned int s_update_percent;
static unsigned int s_frame_peak;
static ObjectPool *s_frame_pool; /* the scene manager's pool: update, render and V-blank passes */
static int s_frame_ran;          /* set once a frame rendered, cleared by the V-blank handler */
static unsigned int s_render_peak;
static int s_skip_wait; /* the V-blank came before the frame ran: skip the next wait */
static OSTick s_update_time;
static unsigned int s_unk_02107ad8; /* cleared by the constructor, read nowhere */
static unsigned int s_render_percent;
static int s_unk_02107b08; /* cleared by the constructor, read nowhere */
static OSTick s_render_time;
static OSTick s_frame_time;

/* The object manager (common/object_manager.hpp): the object pools every scene builds its actors in
 * (the field scene's constructor fills it). */

ObjectManager g_object_manager;

// --------------------
// FUNCTIONS
// --------------------

/* The soft reset: both displays off, the DMA channels stopped, then OS_ResetSystem(parameter). */
void soft_reset(u32 parameter)
{
    GX_DispOff();
    GXS_DispOff();
    /* MI_DMA_MAX_NUM is the last channel's number, not their count, so that channel is not stopped
     * (harmless: the reset follows). */
    for (int i = 0; i < MI_DMA_MAX_NUM; i++)
        MI_StopDma(i);
    OS_ResetSystem(parameter);
}

/* The V-blank handler: once a frame has run, run the queued VRAM transfers and the frame pool's
 * V-blank pass and flush the debug print, else ask the loop to skip its wait; then set the IRQ
 * check flag. */
void game_vblank_handler(void)
{
    if (s_frame_count > 0) {
        if (s_frame_ran == 0) {
            s_skip_wait = 1;
        } else {
            CellVramTrans::instance()->flush();
            s_frame_pool->vblank();
            s_frame_ran = 0;
            debug_print_flush();
        }
    }
    OS_SetIrqCheckFlag(OS_IE_V_BLANK);
}

/* The Wi-Fi game's V-blank handler (WifiGame installs it while it runs): it does what
 * game_vblank_handler does, line for line. */
void game_vblank_handler_copy(void)
{
    if (s_frame_count > 0) {
        if (s_frame_ran == 0) {
            s_skip_wait = 1;
        } else {
            CellVramTrans::instance()->flush();
            s_frame_pool->vblank();
            s_frame_ran = 0;
            debug_print_flush();
        }
    }
    OS_SetIrqCheckFlag(OS_IE_V_BLANK);
}

/* Bring up the SDK and the game's systems, the assert handler, the frame loop's pool and
 * the scene manager, and ask for the first scene. */
GameApp::GameApp()
{
    RTCTime time;

    OS_DisableMainExArena();
    s_unk_02107ad5 = 0;
    s_unk_02107b08 = 0;
    s_frame_ran = 0;
    s_unk_02107ad8 = 0;
    s_update_percent = 0;
    s_update_peak = 0;
    OS_Init();
    RTC_Init();
    OS_InitTick();
    OS_InitAlarm();
    GX_Init();
    GX_DispOff();
    GX_SetDefaultDMA(1);
    OS_SetIrqFunction(OS_IE_V_BLANK, game_vblank_handler);
    OS_EnableIrqMask(OS_IE_V_BLANK);
    OS_EnableIrq();
    GX_VBlankIntr(TRUE);
    GX_SetDispSelect(GX_DISP_SELECT_SUB_MAIN);
    GX_DispOn();
    GXS_DispOn();
    heap_create_main();
    fs_archive_table_init(FILE_DMA_NO);
    save_device_init();
    input_touch_init();
    input_touch_start();
    game_app_display_reset();
    file_cache_reset();
    debug_print_init();
    sound_system_init();
    sound_archive_open("rom/sound/sound_data.sdat");
    sound_voices_clear();
    sound_set_master_volume(127);
    sound_stream_setup_player();
    sound_stream_handle_reset();
    sound_heap_save_state();
    sound_load_group(GROUP_SE_MEMORY);
    sound_heap_save_state();
    assert_ctx = new ("FarmMain.cpp(263)") DebugAssertDisplayCtx;
    RTC_GetTime(&time);
    /* BUG: the product is 0 for the whole first hour after midnight, the first minute of every
     * hour and the first second of every minute (one power-on in fourteen), and many other times
     * share a product. Nothing seeds the generator again until the next soft reset, so all these
     * starts draw the same random numbers. (hour * 60 + minute) * 60 + second would tell every
     * time of the day apart. */
    rand_seed_set(time.hour * time.minute * time.second);
    resource_cache_crc32_init();
    s_frame_pool = new ObjectPool(sizeof(SceneManager), 1);
    scene_manager = new (s_frame_pool) SceneManager;
    SceneManager::instance()->request(WORLD_SCENE_FIELD);
    s_lid_closed = 0;
}

/* Make this the assert handler. */
void DebugAssertCtx::install()
{
    debug_assert_current_context = this;
}

/* The debug-print rows of the three frame-time meters. */
enum FrameMeterRow { FRAME_METER_ROW_UPDATE, FRAME_METER_ROW_RENDER, FRAME_METER_ROW_FRAME };

/* One frame-time meter (printed while show_frame_meters is set): the ticks since `time` as a
 * percentage of a frame, with the peak kept until B is pressed. */
static inline void frame_meter_update(OSTick &time, unsigned int &value, unsigned int &peak,
                                      const char *format, int row)
{
    OSTick elapsed = OS_GetTick() - time;
    time = elapsed;
    value = frame_time_percent((float)OS_TicksToMicroSeconds(elapsed));
    if (peak < value && value < FRAME_METER_PEAK_LIMIT)
        peak = value;
    if (g_keys_pressed & PAD_BUTTON_B)
        peak = 0;
    debug_print_at(1, 0, row, format, value, peak);
}

/* The frame loop, run until the card is pulled out: wait for the V-blank, read the input, handle
 * the lid (sleep, or with Wi-Fi up only the screens off) and the soft reset, update the scene
 * objects and render them unless the frame is already late (RENDER_DEADLINE_MS); then release
 * everything and halt. */
void GameApp::run()
{
    s_frame_count = 0;
    s_frame_ran = 0;
    BillboardDrawList::instance()->reserve();
    WidgetList::instance()->reserve();
    ModelList::instance()->reserve();

    while (!CARD_IsPulledOut()) {
        s_frame_time = OS_GetTick();
        if (s_skip_wait == 0)
            OS_WaitIrq(TRUE, OS_IE_V_BLANK);
        s_skip_wait = 0;
        if (GameState::instance()->wireless_active)
            wifi_vchat_frame_update();
        OSTick start = OS_GetTick();
        s_update_time = OS_GetTick();
        input_update();

        if (save_job_is_busy() == 0) {
            if (PAD_DetectFold()) {
                if (GameState::instance()->wireless_active && !s_lid_closed) {
                    PM_SetLCDPower(PM_LCD_POWER_OFF);
                    s_lid_closed = 1;
                }
                if (!s_lid_closed)
                    PM_GoSleepMode((PMWakeUpTrigger)(PM_TRIGGER_COVER_OPEN | PM_TRIGGER_CARD),
                                   PM_PAD_LOGIC_OR, 0);
                else
                    input_state_reset();
            } else if (s_lid_closed) {
                if (PM_SetLCDPower(PM_LCD_POWER_ON)) {
                    if (s_lid_closed == true)
                        wifi_vchat_send_countdown = 60;
                    s_lid_closed = 0;
                    GX_SetMasterBrightness(0);
                    GXS_SetMasterBrightness(0);
                }
            }
            if ((g_keys_held &
                 (PAD_BUTTON_L | PAD_BUTTON_R | PAD_BUTTON_START | PAD_BUTTON_SELECT)) ==
                (PAD_BUTTON_L | PAD_BUTTON_R | PAD_BUTTON_START | PAD_BUTTON_SELECT)) {
                if (soft_reset_allowed)
                    soft_reset(0);
            }
        } else if (PAD_DetectFold() && s_lid_closed) {
            input_state_reset();
        }

        debug_print_vblank();
        s_frame_pool->update();
        if (show_frame_meters != 0)
            frame_meter_update(s_update_time, s_update_percent, s_update_peak, "%3d%% %3d%%",
                               FRAME_METER_ROW_UPDATE);

        s_render_time = OS_GetTick();
        OS_GetTick();
        if ((float)(OS_TicksToMilliSeconds(OS_GetTick()) - OS_TicksToMilliSeconds(start)) <=
            RENDER_DEADLINE_MS) {
            s_frame_pool->render();
            G3_SwapBuffers(GX_SORTMODE_MANUAL, GX_BUFFERMODE_Z);
            s_frame_ran = 1;
            if (show_frame_meters != 0)
                frame_meter_update(s_render_time, s_render_percent, s_render_peak, "%3d%% %3d%%",
                                   FRAME_METER_ROW_RENDER);
            if (show_frame_meters != 0)
                frame_meter_update(s_frame_time, s_frame_percent, s_frame_peak, "%3d%% %3d%%",
                                   FRAME_METER_ROW_FRAME);
        }

        OS_WaitIrq(TRUE, OS_IE_V_BLANK);
        if (GameState::instance()->wireless_active)
            wifi_vchat_frame_update();
        s_frame_count++;
    }

    debug_print_card_event();
    delete scene_manager;
    delete assert_ctx;
    s_frame_pool->release_all();
    delete s_frame_pool;
    file_cache_unload_all();
    CARD_TerminateForPulledOut();
    OS_Halt();
}

/* A time in microseconds as a percentage of a frame. */
int frame_time_percent(float value)
{
    return (unsigned int)(100.0f * (value / FRAME_MICROSECONDS));
}

/* Install one of the two V-blank handlers: `alternate`, the Wi-Fi game's. */
void vblank_handler_install(bool alternate)
{
    if (!alternate) {
        OS_SetIrqFunction(OS_IE_V_BLANK, game_vblank_handler);
        return;
    }
    OS_SetIrqFunction(OS_IE_V_BLANK, game_vblank_handler_copy);
}

/* Never used. Many files have such a word: docs/architecture.md, "Memory". */
static u32 s_unk_02107c0c;
