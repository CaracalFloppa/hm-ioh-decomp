/* SubCow.cpp: the upper screen of the milking minigame: the player, whose face and speech
 * bubble follow the progress, beside the cow, the word TIME and the notes that count the time.
 * The class is in game/minigames/SubCow.hpp. */
#include "system/filesystem/File.hpp"
#include "game/minigames/SubCow.hpp"

#include <nitro/gx/gx_load.h>
#include <nitro/mi/memory.h>
#include <nitro/gx/g2.h>
#include <nitro/gx/gx_bgcnt.h>
#include <nitro/fx/fx.h>

#include "common/game_stat_ids.hpp"
#include "common/heap.h"
#include "common/language.hpp"
#include "common/map_ids.hpp"

#include "game/calendar/game_clock.hpp"
#include "game/game_state/game_state.hpp"
#include "game/minigames/minigame.hpp"

#include "system/debug/debug_print.hpp"
#include "system/filesystem/xbb_file.hpp"
#include "system/input/input.hpp"
#include "system/render/gx_display_init.hpp"
#include "system/sprite/screen_entries_copy.hpp"
#include "system/sprite/sprite_engine.hpp"

#include "ui/sub_screen_base.hpp"

// --------------------
// CONSTANTS
// --------------------

/* The light of the cow's art (the palettes), by the hour: day from DAY_START_HOUR, evening from
 * COW_EVENING_HOUR:COW_EVENING_MINUTE, night from COW_NIGHT_HOUR. */
enum SubCowLight {
    SUB_COW_LIGHT_DAY,
    SUB_COW_LIGHT_EVENING,
    SUB_COW_LIGHT_NIGHT,
    SUB_COW_LIGHTS,
};
#define COW_EVENING_HOUR 15
#define COW_EVENING_MINUTE 30
#define COW_NIGHT_HOUR 18

/* screens' columns: BG3 and BG2 (two backgrounds), BG1 (the milk can's body), then BG0's three
 * faces of the player (worried, smiling, laughing). */
enum SubCowScreen {
    SUB_COW_SCREEN_BACK,
    SUB_COW_SCREEN_MIDDLE,
    SUB_COW_SCREEN_MILK_CAN,
    SUB_COW_SCREEN_PLAYER_WORRIED,
    SUB_COW_SCREEN_PLAYER_SMILING,
    SUB_COW_SCREEN_PLAYER_LAUGHING,
    SUB_COW_SCREENS,
};

/* The streams' animations: the reaction's speech bubble (dots, a note, notes, a heart, a big
 * heart), the word TIME, flashing and still, a note. */
#define COW_ANIM_TIME_FLASHING 5
#define COW_ANIM_TIME 6
#define COW_ANIM_NOTE 7

/* reaction_update: the progress past which each reaction shows: the marks the arrow's speed
 * changes at too (milk_bottle_row.cpp), so the face and the speed change together. */
#define COW_REACTION_PROGRESS_1 16
#define COW_REACTION_PROGRESS_2 36
#define COW_REACTION_PROGRESS_3 56
#define COW_REACTION_PROGRESS_4 76

/* reaction_update's steps (SubCow::reaction): how many of those marks the progress has passed;
 * the speech bubble plays the reaction's animation. */
enum CowReaction {
    COW_REACTION_DOTS,
    COW_REACTION_NOTE,
    COW_REACTION_NOTES,
    COW_REACTION_HEART,
    COW_REACTION_BIG_HEART,
};

#define COW_TIME_FLASH_FRAMES 300 /* the countdown's frames left when TIME starts to flash */

/* SubCow::update's debug key (R): it raises the progress by one up to COW_DEBUG_PROGRESS_MAX
 * (progress_update copies the minigame's progress over it the same frame) and adds
 * COW_DEBUG_COUNTER_STEP to sub_cow_debug_counter, which nothing reads. */
#define COW_DEBUG_PROGRESS_MAX 24
#define COW_DEBUG_COUNTER_STEP 16

// --------------------
// TYPES
// --------------------

/* The notes' places on their staff, from the screen's center. */
struct SubCowOffset {
    int x;
    int y;
};

// --------------------
// DATA
// --------------------

/* The art by place and player (row: SubCow::art, STAT_PLAYER_IS_GIRL plus 2 outdoors, map <=
 * MAP_RICE_FIELD_AREA): the BG characters, BG3..BG0's screens (columns 0..2: two backgrounds and
 * the milk can's body, columns 3..5: the player's three faces) and the palettes by light (day,
 * evening, night). */
static const char *bg_chars[SUB_COW_ARTS] = {
    /* SUB_COW_INSIDE_M */ "UPPER_COW_I_M.kncg",
    /* SUB_COW_INSIDE_W */ "UPPER_COW_I_W.kncg",
    /* SUB_COW_OUTDOORS_M */ "UPPER_COW_O_M.kncg",
    /* SUB_COW_OUTDOORS_W */ "UPPER_COW_O_W.kncg",
};
static const char *screens[SUB_COW_ARTS][SUB_COW_SCREENS] = {
    /* SUB_COW_INSIDE_M */ {"UPPER_COW_I_M_00.knsc", "UPPER_COW_I_M_01.knsc",
                            "UPPER_COW_02_00.knsc", "UPPER_COW_I_M_03_00.knsc",
                            "UPPER_COW_I_M_03_01.knsc", "UPPER_COW_I_M_03_02.knsc"},
    /* SUB_COW_INSIDE_W */
    {"UPPER_COW_I_W_00.knsc", "UPPER_COW_I_W_01.knsc", "UPPER_COW_02_00.knsc",
     "UPPER_COW_I_W_03_00.knsc", "UPPER_COW_I_W_03_01.knsc", "UPPER_COW_I_W_03_02.knsc"},
    /* SUB_COW_OUTDOORS_M */
    {"UPPER_COW_O_M_00.knsc", "UPPER_COW_O_M_01.knsc", "UPPER_COW_02_00.knsc",
     "UPPER_COW_O_M_03_00.knsc", "UPPER_COW_O_M_03_01.knsc", "UPPER_COW_O_M_03_02.knsc"},
    /* SUB_COW_OUTDOORS_W */
    {"UPPER_COW_O_W_00.knsc", "UPPER_COW_O_W_01.knsc", "UPPER_COW_02_00.knsc",
     "UPPER_COW_O_W_03_00.knsc", "UPPER_COW_O_W_03_01.knsc", "UPPER_COW_O_W_03_02.knsc"},
};
static const char *palettes[SUB_COW_ARTS * SUB_COW_LIGHTS] = {
    /* SUB_COW_INSIDE_M, day */ "UPPER_COW_I_M_0.kncl",
    /* SUB_COW_INSIDE_M, evening */ "UPPER_COW_I_M_1.kncl",
    /* SUB_COW_INSIDE_M, night */ "UPPER_COW_I_M_2.kncl",
    /* SUB_COW_INSIDE_W, day */ "UPPER_COW_I_W_0.kncl",
    /* SUB_COW_INSIDE_W, evening */ "UPPER_COW_I_W_1.kncl",
    /* SUB_COW_INSIDE_W, night */ "UPPER_COW_I_W_2.kncl",
    /* SUB_COW_OUTDOORS_M, day */ "UPPER_COW_O_M_0.kncl",
    /* SUB_COW_OUTDOORS_M, evening */ "UPPER_COW_O_M_1.kncl",
    /* SUB_COW_OUTDOORS_M, night */ "UPPER_COW_O_M_2.kncl",
    /* SUB_COW_OUTDOORS_W, day */ "UPPER_COW_O_W_0.kncl",
    /* SUB_COW_OUTDOORS_W, evening */ "UPPER_COW_O_W_1.kncl",
    /* SUB_COW_OUTDOORS_W, night */ "UPPER_COW_O_W_2.kncl",
};
/* The screen's .bin, by language (only the first is loaded). */
static const char *gfx_paths[LANGUAGE_COUNT] = {
    /* LANGUAGE_ENGLISH */ "rom/console/SubMiniCow.bin",
    /* LANGUAGE_FRENCH */ "rom/console/SubMiniCow_Fre.bin",
    /* LANGUAGE_GERMAN */ "rom/console/SubMiniCow_Ger.bin",
    /* LANGUAGE_ITALIAN */ "rom/console/SubMiniCow_Ita.bin",
    /* LANGUAGE_SPANISH */ "rom/console/SubMiniCow_Spa.bin",
};

// --------------------
// FUNCTIONS
// --------------------

/* Load the .bin, pick the art and, from the time of day, the light, set up the four BGs and the
 * sprites. */
SubCow::SubCow(MapId map)
    : SubScreenBase(SUB_SCREEN_BG0 | SUB_SCREEN_BG1 | SUB_SCREEN_BG2 | SUB_SCREEN_BG3)
{
    int size;
    int light;

    art = 0;
    progress = 0;
    reaction = 0;
    note_count = 0;
    time_flashing = 0;
    counting = 0;
    bg3_vofs = 0;
    bg3_hofs = 0;
    debug_print_mode(1);
    gx_planes_enable_and_bg_scroll_reset(0);
    if (map <= MAP_RICE_FIELD_AREA) /* outdoors */
        art = GameState::instance()->stat_get(STAT_PLAYER_IS_GIRL) + SUB_COW_OUTDOORS_M;
    else
        art = GameState::instance()->stat_get(STAT_PLAYER_IS_GIRL);
    Clock now = *game_clock_get();
    int hour = now.hour;
    int minute = now.minute;
    if (hour >= DAY_START_HOUR && hour < COW_EVENING_HOUR)
        light = SUB_COW_LIGHT_DAY;
    else if (hour == COW_EVENING_HOUR)
        light = minute >= COW_EVENING_MINUTE; /* SUB_COW_LIGHT_DAY, then _EVENING */
    else if (hour >= COW_EVENING_HOUR + 1 && hour < COW_NIGHT_HOUR)
        light = SUB_COW_LIGHT_EVENING;
    else
        light = SUB_COW_LIGHT_NIGHT;
    G2S_SetBG0Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x2000,
                      GX_BG_CHARBASE_0x04000, GX_BG_EXTPLTT_01);
    G2S_SetBG0Priority(3);
    G2S_SetBG1Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x2800,
                      GX_BG_CHARBASE_0x04000, GX_BG_EXTPLTT_01);
    G2S_SetBG1Priority(3);
    G2S_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x3000,
                          GX_BG_CHARBASE_0x04000);
    G2S_SetBG2Priority(3);
    G2S_SetBG3ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x3800,
                          GX_BG_CHARBASE_0x04000);
    G2S_SetBG3Priority(3);
    File loader;
    gfx = (u8 *)loader.load_all(gfx_paths[LANGUAGE_ENGLISH]);
    gfx_table = new ("SubCow.cpp(161)") XbbTable(gfx);
    GXS_LoadBG0Char(gfx_table->data_by_name(bg_chars[art]), 0,
                    gfx_table->size_by_name(bg_chars[art]));
    GXS_LoadBGPltt(gfx_table->data_by_name(palettes[art * SUB_COW_LIGHTS + light]), 0,
                   gfx_table->size_by_name(palettes[art * SUB_COW_LIGHTS + light]));
    size = gfx_table->size_by_name(screens[art][SUB_COW_SCREEN_PLAYER_WORRIED]);
    MIi_CpuCopy32(gfx_table->data_by_name(screens[art][SUB_COW_SCREEN_PLAYER_WORRIED]),
                  bg_screen_buffers[SUB_LAYER_BG0], size);
    size = gfx_table->size_by_name(screens[art][SUB_COW_SCREEN_MILK_CAN]);
    MIi_CpuCopy32(gfx_table->data_by_name(screens[art][SUB_COW_SCREEN_MILK_CAN]),
                  bg_screen_buffers[SUB_LAYER_BG1], size);
    size = gfx_table->size_by_name(screens[art][SUB_COW_SCREEN_MIDDLE]);
    MIi_CpuCopy32(gfx_table->data_by_name(screens[art][SUB_COW_SCREEN_MIDDLE]),
                  bg_screen_buffers[SUB_LAYER_BG2], size);
    size = gfx_table->size_by_name(screens[art][SUB_COW_SCREEN_BACK]);
    MIi_CpuCopy32(gfx_table->data_by_name(screens[art][SUB_COW_SCREEN_BACK]),
                  bg_screen_buffers[SUB_LAYER_BG3], size);
    stream_init();
}

/* The XBB table, the .bin, then the base classes; deleting returns the object to its pool
 * (ObjectNode's operator delete). */
SubCow::~SubCow()
{
    delete gfx_table;
    delete gfx;
}

/* Bumped by COW_DEBUG_COUNTER_STEP on each debug R press in SubCow::update; nothing reads it. */
static int sub_cow_debug_counter;

/* R steps the progress by hand (a debug key); follow the minigame, advance every stream and
 * scroll BG3. */
bool SubCow::update()
{
    int i;

    if (g_keys_pressed & PAD_BUTTON_R) {
        if (progress < COW_DEBUG_PROGRESS_MAX)
            progress++;
        sub_cow_debug_counter += COW_DEBUG_COUNTER_STEP;
    }
    progress_update();
    if (countdown_update())
        reaction_update();
    for (i = 0; i < SUB_COW_STREAMS; i++)
        streams[i].advance(FX32_CONST(2));
    bg3_hofs++;
    return true;
}

/* Reset the sprite layer and draw the sprites. */
void SubCow::render()
{
    sprite_oam_shadow_clear(GX_DEFAULT_DMAID);
    sprite_screen_configure(sub_oam_shadow, ARRAY_COUNT(sub_oam_shadow), SPRITE_ENGINE_SUB);
    sprite_view_scroll_set(0, 0);
    sprites_draw();
    sprite_layer_drain();
}

/* Upload the BG screen buffers the base marked dirty, flush the sprites and, outdoors, set BG3's
 * scroll. */
void SubCow::vblank()
{
    if (bg_mask & SUB_SCREEN_BG0)
        GXS_LoadBG0Scr(bg_screen_buffers[SUB_LAYER_BG0], 0, BG_SCREEN_VISIBLE_BYTES);
    if (bg_mask & SUB_SCREEN_BG1)
        GXS_LoadBG1Scr(bg_screen_buffers[SUB_LAYER_BG1], 0, BG_SCREEN_VISIBLE_BYTES);
    if (bg_mask & SUB_SCREEN_BG2)
        GXS_LoadBG2Scr(bg_screen_buffers[SUB_LAYER_BG2], 0, BG_SCREEN_VISIBLE_BYTES);
    if (bg_mask & SUB_SCREEN_BG3)
        GXS_LoadBG3Scr(bg_screen_buffers[SUB_LAYER_BG3], 0, BG_SCREEN_VISIBLE_BYTES);
    sprite_oam_shadow_flush(SPRITE_ENGINE_SUB);
    if (art < SUB_COW_OUTDOORS_M) /* BG3 scrolls outdoors only */
        return;
    G2S_SetBG3Offset(bg3_hofs, bg3_vofs);
}

/* Load the UPPER_COW sprite set and give each stream its animation. */
void SubCow::stream_init()
{
    int i;
    ObjStream *stream;

    sprite_obj_vram_offset_set(SPRITE_ENGINE_SUB, 0);
    sprite_obj_vram_upload((char *)gfx_table->data_by_name("UPPER_COW.knch"), SPRITE_ENGINE_SUB,
                           sprite_obj_vram_offset_get(SPRITE_ENGINE_SUB), 0);
    for (i = 0, stream = streams; i < SUB_COW_STREAMS; stream++, i++) {
        stream->attach((char *)gfx_table->data_by_name("UPPER_COW.knce"));
        streams[i].vram_offset = sprite_obj_vram_offset_get(SPRITE_ENGINE_SUB);
        if (i >= SUB_COW_STREAM_NOTES && i <= SUB_COW_STREAMS - 1)
            stream->init(COW_ANIM_NOTE);
        else if (i == SUB_COW_STREAM_REACTION)
            stream->init(0);
        else if (i == SUB_COW_STREAM_TIME)
            stream->init(COW_ANIM_TIME);
        else
            stream->init(i);
    }
    GXS_LoadOBJPltt(gfx_table->data_by_name("UPPER_COW.kncl"), 0,
                    gfx_table->size_by_name("UPPER_COW.kncl"));
    note_count = 0;
    time_flashing = false;
}

/* Draw the notes (note_count of them), the speech bubble while counting, and the word TIME. */
void SubCow::sprites_draw()
{
    const SubCowOffset notes[SUB_COW_TIME_NOTES] = {
        {-83, -49}, {-61, -57}, {-42, -49}, {-20, -57}, {-1, -49},
        {21, -57},  {40, -49},  {62, -57},  {81, -49},  {103, -57},
    };
    int i;
    ObjStream *stream = streams;

    for (i = 0; i < SUB_COW_STREAMS; i++, stream++) {
        int x = 128;
        int y = 96;

        if (i >= SUB_COW_STREAM_NOTES && i <= SUB_COW_STREAMS - 1) {
            if (note_count <= i - SUB_COW_STREAM_NOTES)
                continue;
            x += notes[i - SUB_COW_STREAM_NOTES].x;
            y += notes[i - SUB_COW_STREAM_NOTES].y + 8;
        } else if (i == SUB_COW_STREAM_REACTION && !counting) {
            continue;
        }
        sprite_layer_submit(1, 0, x << FX32_SHIFT, y << FX32_SHIFT, stream);
    }
}

/* The tile of BG1 the milk gauge is drawn at. */
static int gauge_tile_x = 10;
static int gauge_tile_y = 15;

/* Copy the minigame's progress and draw the milk gauge's frame for it (one frame for each four
 * steps) into BG1. */
void SubCow::progress_update()
{
    int tile;

    progress = Minigame::instance()->progress;
    tile = gauge_tile_x + (gauge_tile_y << 5);
    if (tile > BG_SCREEN_ENTRIES)
        tile = -1;
    /* The gauge frames are found by position, not by name: UPPER_COW_MILK_02..26 must follow
     * UPPER_COW_MILK_01 in SubMiniCow.bin's table (progress >> 2 is 0..25). */
    screen_entries_copy(gfx_table->data_at(gfx_table->index_by_name("UPPER_COW_MILK_01.knsc") +
                                           ((unsigned int)progress >> 2)),
                        bg_screen_buffers[SUB_LAYER_BG1] + tile, 6, 9);
}

/* Follow the minigame's countdown: once it runs, TIME flashes in the last 300 frames and one
 * note stays for each tenth of the duration still left. Returns 0 while it has not started. */
bool SubCow::countdown_update()
{
    u32 left;
    u32 i;

    if (Minigame::instance()->countdown == Minigame::instance()->countdown_start)
        return false;
    counting = true;
    note_count = 0;
    left = Minigame::instance()->countdown;
    if (!time_flashing && left <= COW_TIME_FLASH_FRAMES) {
        streams[SUB_COW_STREAM_TIME].init(COW_ANIM_TIME_FLASHING);
        time_flashing = true;
    }
    /* left rounds down: no note is left for the last 100 frames while time remains. */
    left = left / (Minigame::instance()->countdown_start / SUB_COW_TIME_NOTES);
    for (i = 0; i < left; i++)
        note_count += 1;
    if (left == 0)
        note_count = 0;
    return true;
}

/* The reaction: as the progress passes each mark, swap in the next face and speech bubble; when
 * it drops back, step back. */
void SubCow::reaction_update()
{
    int size;

    switch (reaction) {
    case COW_REACTION_DOTS:
        if (progress <= COW_REACTION_PROGRESS_1)
            return;
        size = gfx_table->size_by_name(screens[art][SUB_COW_SCREEN_PLAYER_SMILING]);
        MIi_CpuCopy32(gfx_table->data_by_name(screens[art][SUB_COW_SCREEN_PLAYER_SMILING]),
                      bg_screen_buffers[SUB_LAYER_BG0], size);
        streams[SUB_COW_STREAM_REACTION].init(COW_REACTION_NOTE);
        reaction++;
        return;
    case COW_REACTION_NOTE:
        if (progress <= COW_REACTION_PROGRESS_1) {
            size = gfx_table->size_by_name(screens[art][SUB_COW_SCREEN_PLAYER_WORRIED]);
            MIi_CpuCopy32(gfx_table->data_by_name(screens[art][SUB_COW_SCREEN_PLAYER_WORRIED]),
                          bg_screen_buffers[SUB_LAYER_BG0], size);
            streams[SUB_COW_STREAM_REACTION].init(COW_REACTION_DOTS);
            reaction--;
            return;
        }
        if (progress <= COW_REACTION_PROGRESS_2)
            return;
        size = gfx_table->size_by_name(screens[art][SUB_COW_SCREEN_PLAYER_LAUGHING]);
        MIi_CpuCopy32(gfx_table->data_by_name(screens[art][SUB_COW_SCREEN_PLAYER_LAUGHING]),
                      bg_screen_buffers[SUB_LAYER_BG0], size);
        streams[SUB_COW_STREAM_REACTION].init(COW_REACTION_NOTES);
        reaction++;
        return;
    case COW_REACTION_NOTES:
        if (progress <= COW_REACTION_PROGRESS_2) {
            size = gfx_table->size_by_name(screens[art][SUB_COW_SCREEN_PLAYER_SMILING]);
            MIi_CpuCopy32(gfx_table->data_by_name(screens[art][SUB_COW_SCREEN_PLAYER_SMILING]),
                          bg_screen_buffers[SUB_LAYER_BG0], size);
            streams[SUB_COW_STREAM_REACTION].init(COW_REACTION_NOTE);
            reaction--;
            return;
        }
        if (progress <= COW_REACTION_PROGRESS_3)
            return;
        streams[SUB_COW_STREAM_REACTION].init(COW_REACTION_HEART);
        reaction++;
        return;
    case COW_REACTION_HEART:
        if (progress <= COW_REACTION_PROGRESS_3) {
            size = gfx_table->size_by_name(screens[art][SUB_COW_SCREEN_PLAYER_LAUGHING]);
            MIi_CpuCopy32(gfx_table->data_by_name(screens[art][SUB_COW_SCREEN_PLAYER_LAUGHING]),
                          bg_screen_buffers[SUB_LAYER_BG0], size);
            streams[SUB_COW_STREAM_REACTION].init(COW_REACTION_NOTES);
            reaction--;
            return;
        }
        if (progress <= COW_REACTION_PROGRESS_4)
            return;
        streams[SUB_COW_STREAM_REACTION].init(COW_REACTION_BIG_HEART);
        reaction++;
        return;
    default:
        /* BUG: the step back from COW_REACTION_BIG_HEART restarts COW_REACTION_BIG_HEART's
         * animation instead of COW_REACTION_HEART's: after a miss drops the progress back into
         * the heart's range, the speech bubble keeps the big heart. */
        if (progress <= COW_REACTION_PROGRESS_4) {
            streams[SUB_COW_STREAM_REACTION].init(COW_REACTION_BIG_HEART);
            reaction--;
            return;
        }
        size = gfx_table->size_by_name(screens[art][SUB_COW_SCREEN_PLAYER_LAUGHING]);
        MIi_CpuCopy32(gfx_table->data_by_name(screens[art][SUB_COW_SCREEN_PLAYER_LAUGHING]),
                      bg_screen_buffers[SUB_LAYER_BG0], size);
        return;
    }
}

/* Never used. Many files have such a word: docs/architecture.md, "Memory". */
static u32 s_unk_0216bd30;
