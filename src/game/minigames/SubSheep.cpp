/* SubSheep.cpp: the upper screen of the shearing minigame: the player, whose face and speech bubble
 * follow the progress, the pieces of wool cut, the word TIME and the notes that count the time.
 * The class is in game/minigames/SubSheep.hpp. */
#include "game/minigames/SubSheep.hpp"

#include <nitro/gx/gx_load.h>
#include <nitro/mi/memory.h>
#include <nitro/gx/g2.h>
#include <nitro/gx/gx.h>
#include <nitro/gx/gx_bgcnt.h>
#include <nitro/fx/fx.h>

#include "common/game_stat_ids.hpp"
#include "common/heap.h"
#include "common/language.hpp"
#include "common/map_ids.hpp"

#include "game/calendar/game_clock.hpp"
#include "game/game_state/game_state.hpp"
#include "game/minigames/minigame.hpp"
#include "game/minigames/sheep_node.hpp"

#include "system/debug/debug_print.hpp"
#include "system/filesystem/File.hpp"
#include "system/render/gx_display_init.hpp"
#include "system/sprite/sprite_engine.hpp"

#include "ui/sub_screen_base.hpp"

// --------------------
// CONSTANTS
// --------------------

/* The light of the sheep's art (the palettes), by the hour: day from DAY_START_HOUR, evening from
 * SHEEP_EVENING_HOUR:SHEEP_EVENING_MINUTE, night from SHEEP_NIGHT_HOUR. */
enum SubSheepLight {
    SUB_SHEEP_LIGHT_DAY,
    SUB_SHEEP_LIGHT_EVENING,
    SUB_SHEEP_LIGHT_NIGHT,
    SUB_SHEEP_LIGHTS,
};
#define SHEEP_EVENING_HOUR 15
#define SHEEP_EVENING_MINUTE 30
#define SHEEP_NIGHT_HOUR 18

/* screens' columns: BG2 and BG1 (two backgrounds), then BG0's three faces of the player
 * (worried, smiling, laughing). */
enum SubSheepScreen {
    SUB_SHEEP_SCREEN_BACK,
    SUB_SHEEP_SCREEN_MIDDLE,
    SUB_SHEEP_SCREEN_PLAYER_WORRIED,
    SUB_SHEEP_SCREEN_PLAYER_SMILING,
    SUB_SHEEP_SCREEN_PLAYER_LAUGHING,
    SUB_SHEEP_SCREENS,
};

/* The streams' animations: a note, the reaction's speech bubble (SHEEP_ANIM_REACTION + 0..4:
 * dots, a note, notes, a heart, a big heart), the word TIME, flashing and still. */
#define SHEEP_ANIM_NOTE 50
#define SHEEP_ANIM_REACTION 60
#define SHEEP_ANIM_TIME_FLASHING 65
#define SHEEP_ANIM_TIME 66

/* reaction_update: the progress past which each reaction shows. */
#define SHEEP_REACTION_PROGRESS_1 16
#define SHEEP_REACTION_PROGRESS_2 36
#define SHEEP_REACTION_PROGRESS_3 56
#define SHEEP_REACTION_PROGRESS_4 76

/* reaction_update's steps (SubSheep::reaction): how many of those marks the progress has passed;
 * the speech bubble plays the reaction's animation (SHEEP_ANIM_REACTION + the reaction). */
enum SheepReaction {
    SHEEP_REACTION_DOTS,
    SHEEP_REACTION_NOTE,
    SHEEP_REACTION_NOTES,
    SHEEP_REACTION_HEART,
    SHEEP_REACTION_BIG_HEART,
};

#define SHEEP_TIME_FLASH_FRAMES 300 /* the countdown's frames left when TIME starts to flash */

// --------------------
// TYPES
// --------------------

/* Sprite offsets from the screen's center: the notes on their staff and the pile of wool. */
struct SubSheepOffset {
    int x;
    int y;
};

// --------------------
// DATA
// --------------------

/* The art by place and player (row: SubSheep::art, STAT_PLAYER_IS_GIRL plus 2 outdoors, map <=
 * MAP_RICE_FIELD_AREA): the BG characters, BG2..BG0's screens (columns 0..2; columns 3 and 4 are
 * the player's other two faces) and the palettes by light (day, evening, night). */
static const char *bg_chars[SUB_SHEEP_ARTS] = {
    /* SUB_SHEEP_INSIDE_M */ "UPPER_SHEEP_I_M.kncg",
    /* SUB_SHEEP_INSIDE_W */ "UPPER_SHEEP_I_W.kncg",
    /* SUB_SHEEP_OUTDOORS_M */ "UPPER_SHEEP_O_M.kncg",
    /* SUB_SHEEP_OUTDOORS_W */ "UPPER_SHEEP_O_W.kncg",
};
static const char *screens[SUB_SHEEP_ARTS][SUB_SHEEP_SCREENS] = {
    /* SUB_SHEEP_INSIDE_M */
    {"UPPER_SHEEP_I_M_00.knsc", "UPPER_SHEEP_I_M_01.knsc", "UPPER_SHEEP_I_M_02_00.knsc",
     "UPPER_SHEEP_I_M_02_01.knsc", "UPPER_SHEEP_I_M_02_02.knsc"},
    /* SUB_SHEEP_INSIDE_W */
    {"UPPER_SHEEP_I_W_00.knsc", "UPPER_SHEEP_I_W_01.knsc", "UPPER_SHEEP_I_W_02_00.knsc",
     "UPPER_SHEEP_I_W_02_01.knsc", "UPPER_SHEEP_I_W_02_02.knsc"},
    /* SUB_SHEEP_OUTDOORS_M */
    {"UPPER_SHEEP_O_M_00.knsc", "UPPER_SHEEP_O_M_01.knsc", "UPPER_SHEEP_O_M_02_00.knsc",
     "UPPER_SHEEP_O_M_02_01.knsc", "UPPER_SHEEP_O_M_02_02.knsc"},
    /* SUB_SHEEP_OUTDOORS_W */
    {"UPPER_SHEEP_O_W_00.knsc", "UPPER_SHEEP_O_W_01.knsc", "UPPER_SHEEP_O_W_02_00.knsc",
     "UPPER_SHEEP_O_W_02_01.knsc", "UPPER_SHEEP_O_W_02_02.knsc"},
};
static const char *palettes[SUB_SHEEP_ARTS * SUB_SHEEP_LIGHTS] = {
    /* SUB_SHEEP_INSIDE_M, day */ "UPPER_SHEEP_I_M.kncl",
    /* SUB_SHEEP_INSIDE_M, evening */ "UPPER_SHEEP_I_M.kncl",
    /* SUB_SHEEP_INSIDE_M, night */ "UPPER_SHEEP_I_M.kncl",
    /* SUB_SHEEP_INSIDE_W, day */ "UPPER_SHEEP_I_W.kncl",
    /* SUB_SHEEP_INSIDE_W, evening */ "UPPER_SHEEP_I_W.kncl",
    /* SUB_SHEEP_INSIDE_W, night */ "UPPER_SHEEP_I_W.kncl",
    /* SUB_SHEEP_OUTDOORS_M, day */ "UPPER_SHEEP_O_M_0.kncl",
    /* SUB_SHEEP_OUTDOORS_M, evening */ "UPPER_SHEEP_O_M_1.kncl",
    /* SUB_SHEEP_OUTDOORS_M, night */ "UPPER_SHEEP_O_M_2.kncl",
    /* SUB_SHEEP_OUTDOORS_W, day */ "UPPER_SHEEP_O_W_0.kncl",
    /* SUB_SHEEP_OUTDOORS_W, evening */ "UPPER_SHEEP_O_W_1.kncl",
    /* SUB_SHEEP_OUTDOORS_W, night */ "UPPER_SHEEP_O_W_2.kncl",
};
/* The screen's .bin, by language (only the first is loaded). */
static const char *gfx_paths[LANGUAGE_COUNT] = {
    /* LANGUAGE_ENGLISH */ "rom/console/SubMiniSheep.bin",
    /* LANGUAGE_FRENCH */ "rom/console/SubMiniSheep_Fre.bin",
    /* LANGUAGE_GERMAN */ "rom/console/SubMiniSheep_Ger.bin",
    /* LANGUAGE_ITALIAN */ "rom/console/SubMiniSheep_Ita.bin",
    /* LANGUAGE_SPANISH */ "rom/console/SubMiniSheep_Spa.bin",
};

// --------------------
// FUNCTIONS
// --------------------

/* Load the .bin, pick the art and, from the time of day, the light, set up BG0..BG2 and the
 * sprites. */
SubSheep::SubSheep(MapId map) : SubScreenBase(SUB_SCREEN_BG0 | SUB_SCREEN_BG1 | SUB_SCREEN_BG2)
{
    int size;
    int light;

    art = 0;
    reaction = 0;
    wool_count = 0;
    note_count = 0;
    time_flashing = 0;
    counting = 0;
    bg2_vofs = 0;
    bg2_hofs = 0;
    debug_print_mode(1);
    gx_planes_enable_and_bg_scroll_reset(0);
    GXS_SetVisiblePlane(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2 | GX_PLANEMASK_OBJ);
    if (map <= MAP_RICE_FIELD_AREA) /* outdoors */
        art = GameState::instance()->stat_get(STAT_PLAYER_IS_GIRL) + SUB_SHEEP_OUTDOORS_M;
    else
        art = GameState::instance()->stat_get(STAT_PLAYER_IS_GIRL);
    Clock now = *game_clock_get();
    int hour = now.hour;
    int minute = now.minute;
    if (hour >= DAY_START_HOUR && hour < SHEEP_EVENING_HOUR)
        light = SUB_SHEEP_LIGHT_DAY;
    else if (hour == SHEEP_EVENING_HOUR)
        light = minute >= SHEEP_EVENING_MINUTE; /* SUB_SHEEP_LIGHT_DAY, then _EVENING */
    else if (hour >= SHEEP_EVENING_HOUR + 1 && hour < SHEEP_NIGHT_HOUR)
        light = SUB_SHEEP_LIGHT_EVENING;
    else
        light = SUB_SHEEP_LIGHT_NIGHT;
    G2S_SetBG0Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x2000,
                      GX_BG_CHARBASE_0x04000, GX_BG_EXTPLTT_01);
    G2S_SetBG0Priority(3);
    G2S_SetBG1Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x2800,
                      GX_BG_CHARBASE_0x04000, GX_BG_EXTPLTT_01);
    G2S_SetBG1Priority(3);
    G2S_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x3000,
                          GX_BG_CHARBASE_0x04000);
    G2S_SetBG2Priority(3);
    File loader;
    gfx = (u8 *)loader.load_all(gfx_paths[LANGUAGE_ENGLISH]);
    gfx_table = new ("SubSheep.cpp(166)") XbbTable(gfx);
    GXS_LoadBG0Char(gfx_table->data_by_name(bg_chars[art]), 0,
                    gfx_table->size_by_name(bg_chars[art]));
    GXS_LoadBGPltt(gfx_table->data_by_name(palettes[art * SUB_SHEEP_LIGHTS + light]), 0,
                   gfx_table->size_by_name(palettes[art * SUB_SHEEP_LIGHTS + light]));
    /* The size of the smiling screen: the two are equal. */
    size = gfx_table->size_by_name(screens[art][SUB_SHEEP_SCREEN_PLAYER_SMILING]);
    MIi_CpuCopy32(gfx_table->data_by_name(screens[art][SUB_SHEEP_SCREEN_PLAYER_WORRIED]),
                  bg_screen_buffers[SUB_LAYER_BG0], size);
    size = gfx_table->size_by_name(screens[art][SUB_SHEEP_SCREEN_MIDDLE]);
    MIi_CpuCopy32(gfx_table->data_by_name(screens[art][SUB_SHEEP_SCREEN_MIDDLE]),
                  bg_screen_buffers[SUB_LAYER_BG1], size);
    size = gfx_table->size_by_name(screens[art][SUB_SHEEP_SCREEN_BACK]);
    MIi_CpuCopy32(gfx_table->data_by_name(screens[art][SUB_SHEEP_SCREEN_BACK]),
                  bg_screen_buffers[SUB_LAYER_BG2], size);
    stream_init();
}

/* The XBB table, the .bin, then the base classes; deleting returns the object to its pool
 * (ObjectNode's operator delete). */
SubSheep::~SubSheep()
{
    delete gfx_table;
    delete gfx;
}

/* Follow the minigame, advance every stream and scroll BG2. */
bool SubSheep::update()
{
    int i;
    ObjStream *stream;

    progress_update();
    if (countdown_update())
        reaction_update();
    stream = streams;
    for (i = 0; i < SUB_SHEEP_STREAMS; i++, stream++)
        stream->advance(FX32_CONST(2));
    bg2_hofs += 1;
    return true;
}

/* Reset the sprite layer and draw the sprites. */
void SubSheep::render()
{
    sprite_oam_shadow_clear(GX_DEFAULT_DMAID);
    sprite_screen_configure(sub_oam_shadow, ARRAY_COUNT(sub_oam_shadow), SPRITE_ENGINE_SUB);
    sprite_view_scroll_set(0, 0);
    sprites_draw();
    sprite_layer_drain();
}

/* Upload the BG screen buffers the base marked dirty, flush the sprites and, outdoors, set BG2's
 * scroll. */
void SubSheep::vblank()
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
    if (art < SUB_SHEEP_OUTDOORS_M)
        return;
    G2S_SetBG2Offset(bg2_hofs, bg2_vofs);
}

/* Load the UPPER_SHEEP sprite set and give each stream its animation. */
void SubSheep::stream_init()
{
    int i;
    ObjStream *stream;

    sprite_obj_vram_offset_set(SPRITE_ENGINE_SUB, 0);
    sprite_obj_vram_upload((char *)gfx_table->data_by_name("UPPER_SHEEP.knch"), SPRITE_ENGINE_SUB,
                           sprite_obj_vram_offset_get(SPRITE_ENGINE_SUB), 0);
    i = 0;
    stream = streams;
    for (; i < SUB_SHEEP_STREAMS; stream++, i++) {
        stream->attach((char *)gfx_table->data_by_name("UPPER_SHEEP.knce"));
        streams[i].vram_offset = sprite_obj_vram_offset_get(SPRITE_ENGINE_SUB);
        if (i >= SUB_SHEEP_STREAM_NOTES && i <= SUB_SHEEP_STREAM_REACTION - 1)
            stream->init(SHEEP_ANIM_NOTE);
        else if (i == SUB_SHEEP_STREAM_REACTION)
            stream->init(SHEEP_ANIM_REACTION);
        else if (i == SUB_SHEEP_STREAM_TIME)
            stream->init(SHEEP_ANIM_TIME);
        else
            stream->init(i);
    }
    GXS_LoadOBJPltt(gfx_table->data_by_name("UPPER_SHEEP.kncl"), 0,
                    gfx_table->size_by_name("UPPER_SHEEP.kncl"));
    note_count = 0;
    time_flashing = false;
}

/* Draw the pile of wool (wool_count pieces), the notes (note_count of them), the speech bubble
 * while counting, and the word TIME. */
void SubSheep::sprites_draw()
{
    const SubSheepOffset notes[SUB_SHEEP_TIME_NOTES] = {
        {-83, -49}, {-61, -57}, {-42, -49}, {-20, -57}, {-1, -49},
        {21, -57},  {40, -49},  {62, -57},  {81, -49},  {103, -57},
    };
    const SubSheepOffset wool[SUB_SHEEP_WOOL_SPRITES] = {
        {10, 80},  {-35, 85}, {-50, 76}, {-80, 80},  {-110, 80}, {-100, 70}, {-70, 70},
        {0, 70},   {-80, 70}, {-30, 70}, {-110, 70}, {-45, 50},  {0, 55},    {-100, 50},
        {-10, 50}, {-70, 50}, {-95, 35}, {-30, 40},  {-50, 40},  {-70, 25},  {-50, 20},
        {-80, 10}, {-70, -5}, {-25, 20}, {-50, -3},
    };
    int i;
    ObjStream *stream = streams;

    for (i = 0; i < SUB_SHEEP_STREAMS; i++, stream++) {
        int x = 128;
        int y = 96;

        if (i <= SUB_SHEEP_STREAM_WOOL - 1) {
            continue;
        }
        if (i >= SUB_SHEEP_STREAM_WOOL && i <= SUB_SHEEP_STREAM_NOTES - 1) {
            if (i - SUB_SHEEP_STREAM_WOOL >= wool_count)
                continue;
            x += wool[i - SUB_SHEEP_STREAM_WOOL].x;
            y += wool[i - SUB_SHEEP_STREAM_WOOL].y;
        } else if (i >= SUB_SHEEP_STREAM_NOTES && i <= SUB_SHEEP_STREAM_REACTION - 1) {
            if (note_count <= i - SUB_SHEEP_STREAM_NOTES)
                continue;
            x += notes[i - SUB_SHEEP_STREAM_NOTES].x;
            y += notes[i - SUB_SHEEP_STREAM_NOTES].y;
        } else {
            if (i == SUB_SHEEP_STREAM_REACTION && !counting) {
                continue;
            }
        }
        sprite_layer_submit(1, 0, x << FX32_SHIFT, y << FX32_SHIFT, stream);
    }
}

/* Copy the minigame's progress. */
void SubSheep::progress_update()
{
    progress = Minigame::instance()->progress;
    wool_count = progress / SHEEP_PIECE_POINTS;
}

/* Follow the minigame's countdown: once it runs, TIME flashes in the last 300 frames and one
 * note stays for each tenth of the duration still left. Returns 0 while it has not started. */
bool SubSheep::countdown_update()
{
    u32 left;
    u32 i;

    if (Minigame::instance()->countdown == Minigame::instance()->countdown_start)
        return false;
    counting = true;
    note_count = 0;
    left = Minigame::instance()->countdown;
    if (!time_flashing && left <= SHEEP_TIME_FLASH_FRAMES) {
        streams[SUB_SHEEP_STREAM_TIME].init(SHEEP_ANIM_TIME_FLASHING);
        time_flashing = true;
    }
    /* BUG: the staff never shows all ten notes: the function returns while the countdown is
     * still full, and the first value counted gives nine. It also rounds down, so no note is
     * left for the last 89 frames. */
    left = left / (Minigame::instance()->countdown_start / SUB_SHEEP_TIME_NOTES);
    for (i = 0; i < left; i++)
        note_count += 1;
    if (left == 0)
        note_count = 0;
    return true;
}

/* The reaction: as the progress passes each mark, swap in the next face and speech bubble. */
void SubSheep::reaction_update()
{
    int size;

    switch (reaction) {
    case SHEEP_REACTION_DOTS:
        if (progress <= SHEEP_REACTION_PROGRESS_1)
            break;
        size = gfx_table->size_by_name(screens[art][SUB_SHEEP_SCREEN_PLAYER_SMILING]);
        MIi_CpuCopy32(gfx_table->data_by_name(screens[art][SUB_SHEEP_SCREEN_PLAYER_SMILING]),
                      bg_screen_buffers[SUB_LAYER_BG0], size);
        streams[SUB_SHEEP_STREAM_REACTION].init(SHEEP_ANIM_REACTION + SHEEP_REACTION_NOTE);
        reaction += 1;
        break;
    case SHEEP_REACTION_NOTE:
        if (progress <= SHEEP_REACTION_PROGRESS_2)
            break;
        size = gfx_table->size_by_name(screens[art][SUB_SHEEP_SCREEN_PLAYER_LAUGHING]);
        MIi_CpuCopy32(gfx_table->data_by_name(screens[art][SUB_SHEEP_SCREEN_PLAYER_LAUGHING]),
                      bg_screen_buffers[SUB_LAYER_BG0], size);
        streams[SUB_SHEEP_STREAM_REACTION].init(SHEEP_ANIM_REACTION + SHEEP_REACTION_NOTES);
        reaction += 1;
        break;
    case SHEEP_REACTION_NOTES:
        if (progress <= SHEEP_REACTION_PROGRESS_3)
            break;
        streams[SUB_SHEEP_STREAM_REACTION].init(SHEEP_ANIM_REACTION + SHEEP_REACTION_HEART);
        reaction += 1;
        break;
    case SHEEP_REACTION_HEART:
        if (progress <= SHEEP_REACTION_PROGRESS_4)
            break;
        streams[SUB_SHEEP_STREAM_REACTION].init(SHEEP_ANIM_REACTION + SHEEP_REACTION_BIG_HEART);
        reaction += 1;
        break;
    default:
        size = gfx_table->size_by_name(screens[art][SUB_SHEEP_SCREEN_PLAYER_LAUGHING]);
        MIi_CpuCopy32(gfx_table->data_by_name(screens[art][SUB_SHEEP_SCREEN_PLAYER_LAUGHING]),
                      bg_screen_buffers[SUB_LAYER_BG0], size);
        break;
    }
}
