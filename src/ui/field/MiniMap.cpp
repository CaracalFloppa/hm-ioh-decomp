/* MiniMap.cpp: the field HUD on the upper screen: the minimap (MiniMap0_<lang>.bin, MiniMap1.bin),
 * the clock and date, the stamina and fullness gauges, the inhabitants' icons, the landmarks, the
 * roads (dirt or paved) and the festival badge. One object, the class MiniMap
 * (ui/field/MiniMap.hpp), kept in g_field_hud and allocated from its own pool by its operator new.
 *
 * The functions that work on the HUD are MiniMap's members (MiniMap::open, static, makes and
 * reopens it). Those that update and draw its pool, which other files call, are free
 * functions. */
#include "ui/field/MiniMap.hpp"

#include <nitro/gx/gx_load.h>
#include <nitro/gx/gx_vramcnt.h>
#include <nitro/mi/dma.h>
#include <nitro/mi/memory.h>
#include <nitro/os/ARM9/cache.h>
#include <nitro/hw/ARM9/ioreg.h>
#include <nitro/gx/g2.h>
#include <nitro/gx/gx.h>
#include <nitro/gx/gx_bgcnt.h>
#include <nnsys/g2d/fmt/g2d_Vec_data.h>

#include "common/game_stat_ids.hpp"
#include "common/heap.h"
#include "common/language.hpp"
#include "common/map_ids.hpp"
#include "common/npc_ids.hpp"

#include "game/calendar/festival_calendar.hpp"
#include "game/calendar/game_clock.hpp"
#include "game/calendar/weather.hpp"
#include "game/game_state/game_state.hpp"
#include "game/npcs/InhabitantManager.hpp"

#include "system/filesystem/File.hpp"
#include "system/filesystem/xbb_file.hpp"
#include "system/render/gx_display_init.hpp"
#include "system/sprite/screen_entries_copy.hpp"
#include "system/sprite/sprite_engine.hpp"

#include "ui/sub_screen_base.hpp"

// --------------------
// CONSTANTS
// --------------------

#define HOURS_HALF_DAY 12 /* the 12-hour clock */
#define DATE_DAY_DIGITS 2 /* the day of the season */
#define ONE_DIGIT_MAX 9   /* the highest day of one digit */

/* The clock's parts among the HUD's BG parts: the digits 0-9 come first, then these. */
enum {
    HUD_CLOCK_COLON = 10,
    HUD_CLOCK_BLANK = 11,
    HUD_CLOCK_AM = 12,
    HUD_CLOCK_PM = 13,
    HUD_CLOCK_SEASONS = 14,
    HUD_CLOCK_WEEKDAYS = 18,
    HUD_CLOCK_WEATHER = 25
};

// --------------------
// DATA
// --------------------

/* The one MiniMap (MiniMap::open) and the pool it is allocated from. */
MiniMap *g_field_hud;
ObjectPool g_field_hud_pool = ObjectPool(sizeof(MiniMap), 1);

// --------------------
// FUNCTIONS
// --------------------

/* Show the gauges at the current values, load the minimap, the BG and the sprites,
 * then build the parts. */
MiniMap::MiniMap()
{
    stamina_display = GameState::instance()->stamina;
    fullness_display = GameState::instance()->fullness;
    load_gfx();
    load_bg();
    init_sprites();
    release_gfx0();
    build_parts();
}

/* Clear the BGs, hide the sprites, free MiniMap1 and its table, forget the instance. */
MiniMap::~MiniMap()
{
    release_bg();
    hide_sprites();
    delete[] gfx[1];
    delete gfx_table[1];
    g_field_hud = 0;
}

/* Keep the sub screen's BG0, BG1 and OBJ visible. */
bool MiniMap::update()
{
    GXS_SetVisiblePlane(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1 | GX_PLANEMASK_OBJ);
    return true;
}

/* The clock, the gauges, the badge, the inhabitants and the landmarks. */
void MiniMap::render()
{
    sprite_oam_shadow_clear(GX_DEFAULT_DMAID);
    sprite_screen_configure(sub_oam_shadow, ARRAY_COUNT(sub_oam_shadow), SPRITE_ENGINE_SUB);
    sprite_view_scroll_set(0, 0);
    draw_clock();
    tick_gauges();
    draw_festival_badge();
    draw_inhabitant_icons();
    draw_landmarks();
    sprite_layer_drain();
}

/* Upload the BG screens and set the gauge windows; flush the OAM shadow. */
void MiniMap::vblank()
{
    set_gauge_windows();
    flush_sub_oam();
}

/* The inhabitants' icons, the landmarks, the roads' colors and the badge. */
void MiniMap::build_parts()
{
    place_inhabitant_icons();
    update_landmarks();
    set_road_colors();
    update_festival_badge();
}

/* Take the HUD's memory from its own pool. */
void *MiniMap::operator new(size_t size)
{
    return ObjectNode::operator new(size, &g_field_hud_pool);
}

/* The HUD, made on first use; afterwards set the sub screen's BG registers again. */
MiniMap *MiniMap::open()
{
    if (g_field_hud == 0) {
        g_field_hud = new MiniMap;
    } else {
        GX_SetBankForSubBG(GX_VRAM_SUB_BG_128_C);
        G2S_SetBG0Priority(2);
        G2S_SetBG1Priority(1);
        GXS_SetVisiblePlane(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1 | GX_PLANEMASK_OBJ);
        G2S_SetBG0Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x4000,
                          GX_BG_CHARBASE_0x08000, GX_BG_EXTPLTT_01);
        G2S_SetBG1Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x5000,
                          GX_BG_CHARBASE_0x08000, GX_BG_EXTPLTT_01);
        G2S_SetWnd0InsidePlane(GX_WND_PLANEMASK_BG0 | GX_WND_PLANEMASK_BG3 | GX_WND_PLANEMASK_OBJ,
                               FALSE);
        G2S_SetWnd1InsidePlane(GX_WND_PLANEMASK_BG0 | GX_WND_PLANEMASK_BG3 | GX_WND_PLANEMASK_OBJ,
                               FALSE);
        G2S_SetWndOutsidePlane(GX_WND_PLANEMASK_BG0 | GX_WND_PLANEMASK_BG1 | GX_WND_PLANEMASK_BG3 |
                                   GX_WND_PLANEMASK_OBJ,
                               FALSE);
        GXS_SetVisibleWnd(GX_WNDMASK_W0 | GX_WNDMASK_W1);
    }
    return g_field_hud;
}

/* Release the pool's objects; the HUD is gone. */
void hud_pool_release(void)
{
    g_field_hud_pool.release_all();
    g_field_hud = 0;
}

/* The pool's update, render and vblank passes. */
void hud_pool_update(void)
{
    g_field_hud_pool.update();
}

void hud_pool_render(void)
{
    g_field_hud_pool.render();
}

void hud_pool_vblank(void)
{
    g_field_hud_pool.vblank();
}

/* Load MiniMap0_<lang>.bin and MiniMap1.bin whole, each with its XBB table. */
void MiniMap::load_gfx()
{
    /* MiniMap0 in each language, an empty slot, and MiniMap1. */
    static const struct {
        const char *map0[LANGUAGE_COUNT];
        const char *unused;
        const char *map1;
    } files = {
        {
            /* LANGUAGE_ENGLISH */ "rom/console/MiniMap0_US.bin",
            /* LANGUAGE_FRENCH */ "rom/console/MiniMap0_Fre.bin",
            /* LANGUAGE_GERMAN */ "rom/console/MiniMap0_Ger.bin",
            /* LANGUAGE_ITALIAN */ "rom/console/MiniMap0_Ita.bin",
            /* LANGUAGE_SPANISH */ "rom/console/MiniMap0_Spa.bin",
        },
        0,
        "rom/console/MiniMap1.bin",
    };
    const char *paths[2];
    int i;

    paths[1] = files.map1;
    paths[0] = files.map0[LANGUAGE_ENGLISH];
    File file;
    for (i = 0; i < ARRAY_COUNT(gfx); i++) {
        file.open(paths[i]);
        gfx[i] = new ("MiniMap.cpp(229)") u8[file.length()];
        file.read(file.length(), gfx[i]);
        DC_FlushRange(gfx[i], file.length());
        file.close();
        gfx_table[i] = new ("MiniMap.cpp(237)") XbbTable(gfx[i]);
    }
}

/* Free MiniMap0 and its table (the sprites are built). */
void MiniMap::release_gfx0()
{
    delete[] gfx[0];
    delete gfx_table[0];
}

/* Map VRAM bank C to the sub BG and clear it, set BG0 (the frame) and BG1 (the map), load their
 * graphics and both screens from MiniMap0, copy its first files, the HUD's parts, and set the
 * gauge windows. */
#pragma push
#pragma optimization_level 2
#pragma opt_arithtransformation off
void MiniMap::load_bg()
{
    unsigned int i;

    GX_DisableBankForSubBG();
    GX_SetBankForLCDC(GX_VRAM_LCDC_C);
    MI_CpuClearFast((void *)HW_LCDC_VRAM_C, HW_VRAM_C_SIZE);
    GX_SetBankForSubBG(GX_VRAM_SUB_BG_128_C);
    G2S_SetBG0Priority(2);
    G2S_SetBG1Priority(1);
    GXS_SetVisiblePlane(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1 | GX_PLANEMASK_OBJ);

    /* Both BGs share every control bit but the screen base. */
    u32 common_control = REG_G2S_DB_BG0CNT_FIELD(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_EXTPLTT_01, 0,
                                                 GX_BG_COLORMODE_16, 0, GX_BG_CHARBASE_0x08000, 0);

    reg_G2S_DB_BG0CNT =
        (reg_G2S_DB_BG0CNT & (REG_G2S_DB_BG0CNT_PRIORITY_MASK | REG_G2S_DB_BG0CNT_MOSAIC_MASK)) |
        (GX_BG_SCRBASE_0x4000 << REG_G2S_DB_BG0CNT_SCREENBASE_SHIFT) | common_control;
    reg_G2S_DB_BG1CNT =
        (reg_G2S_DB_BG1CNT & (REG_G2S_DB_BG1CNT_PRIORITY_MASK | REG_G2S_DB_BG1CNT_MOSAIC_MASK)) |
        (GX_BG_SCRBASE_0x5000 << REG_G2S_DB_BG1CNT_SCREENBASE_SHIFT) | common_control;

    GXS_LoadBG0Char(gfx_table[0]->data_by_name("menu_up00.kncg"), 0,
                    gfx_table[0]->size_by_name("menu_up00.kncg"));
    GXS_LoadBGPltt(gfx_table[0]->data_by_name("menu_up00.kncl"), 0x60,
                   gfx_table[0]->size_by_name("menu_up00.kncl"));
    MI_CpuCopy32(gfx_table[0]->data_by_name("minimap_up00.knsc"), bg_screen_buffers[SUB_LAYER_BG0],
                 gfx_table[0]->size_by_name("minimap_up00.knsc"));
    GXS_LoadBG0Scr(gfx_table[0]->data_by_name("minimap_up00.knsc"), 0,
                   gfx_table[0]->size_by_name("minimap_up00.knsc"));
    MI_CpuCopy32(gfx_table[0]->data_by_name("minimap_up01.knsc"), bg_screen_buffers[SUB_LAYER_BG1],
                 gfx_table[0]->size_by_name("minimap_up01.knsc"));
    GXS_LoadBG1Scr(gfx_table[0]->data_by_name("minimap_up01.knsc"), 0,
                   gfx_table[0]->size_by_name("minimap_up01.knsc"));

    for (i = 0; i < MINIMAP_BG_PARTS; i++) {
        const int size = gfx_table[0]->size_at(i);
        bg_parts[i] = new ("MiniMap.cpp(325)") u8[size];
        MI_CpuCopy32(gfx_table[0]->data_at(i), bg_parts[i], size);
    }

    G2S_SetWnd0InsidePlane(GX_WND_PLANEMASK_BG0 | GX_WND_PLANEMASK_BG3 | GX_WND_PLANEMASK_OBJ,
                           FALSE);
    G2S_SetWnd1InsidePlane(GX_WND_PLANEMASK_BG0 | GX_WND_PLANEMASK_BG3 | GX_WND_PLANEMASK_OBJ,
                           FALSE);
    G2S_SetWndOutsidePlane(GX_WND_PLANEMASK_BG0 | GX_WND_PLANEMASK_BG1 | GX_WND_PLANEMASK_BG3 |
                               GX_WND_PLANEMASK_OBJ,
                           FALSE);
    GXS_SetVisibleWnd(GX_WNDMASK_W0 | GX_WNDMASK_W1);
}
#pragma pop

/* Free the HUD parts, turn the sub windows off and clear the BG screens. */
#pragma push
#pragma optimization_level 2
void MiniMap::release_bg()
{
    unsigned int i;

    for (i = 0; i < MINIMAP_BG_PARTS; i++)
        delete[] bg_parts[i];

    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    MI_DmaFill32(3, bg_screen_buffers, 0, sizeof(bg_screen_buffers));
    GXS_LoadBG0Scr(bg_screen_buffers[SUB_LAYER_BG0], 0, BG_SCREEN_VISIBLE_BYTES);
    GXS_LoadBG1Scr(bg_screen_buffers[SUB_LAYER_BG1], 0, BG_SCREEN_VISIBLE_BYTES);
}
#pragma pop

/* Upload both BG screens and set the gauge windows from the caps to the bars' right end: they hide
 * the bar past the cap. */
void MiniMap::set_gauge_windows()
{
    GXS_LoadBG0Scr(bg_screen_buffers[SUB_LAYER_BG0], 0, BG_SCREEN_VISIBLE_BYTES);
    GXS_LoadBG1Scr(bg_screen_buffers[SUB_LAYER_BG1], 0, BG_SCREEN_VISIBLE_BYTES);

    G2S_SetWnd0Position(gauge_cap_x[0], 167, 152, 176);
    G2S_SetWnd1Position(gauge_cap_x[1], 181, 152, 191);
}

/* The sub OBJ layer: upload each part's tiles (MiniMap0) and attach its cells (MiniMap1): the
 * date's digits, the inhabitants' icons and the badge, the gauges' caps and the landmarks; then
 * the three OBJ palettes. */
void MiniMap::init_sprites()
{
    int offset;
    int size;

    sprite_layer_reset();
    sprite_layer_bounds_set(-32, -32, 288, 224);

    offset = 0;
    sprite_obj_vram_offset_set(SPRITE_ENGINE_SUB, offset);
    offset +=
        sprite_obj_vram_upload((char *)gfx_table[0]->data_by_name("date_counter.knch"),
                               SPRITE_ENGINE_SUB, sprite_obj_vram_offset_get(SPRITE_ENGINE_SUB), 0);
    for (int i = MINIMAP_SPRITE_DATE; i <= MINIMAP_SPRITE_INHABITANTS - 1; i++) {
        sprites[i].attach((char *)gfx_table[1]->data_by_name("date_counter.knce"));
        sprites[i].vram_offset = sprite_obj_vram_offset_get(SPRITE_ENGINE_SUB);
    }

    sprite_obj_vram_offset_set(SPRITE_ENGINE_SUB, offset);
    offset +=
        sprite_obj_vram_upload((char *)gfx_table[0]->data_by_name("mapchara_icon.knch"),
                               SPRITE_ENGINE_SUB, sprite_obj_vram_offset_get(SPRITE_ENGINE_SUB), 0);
    for (int i = MINIMAP_SPRITE_INHABITANTS; i <= MINIMAP_SPRITE_FESTIVAL_BADGE; i++) {
        sprites[i].attach((char *)gfx_table[1]->data_by_name("mapchara_icon.knce"));
        sprites[i].vram_offset = sprite_obj_vram_offset_get(SPRITE_ENGINE_SUB);
    }

    sprite_obj_vram_offset_set(SPRITE_ENGINE_SUB, offset);
    offset +=
        sprite_obj_vram_upload((char *)gfx_table[0]->data_by_name("ps_gauge.knch"),
                               SPRITE_ENGINE_SUB, sprite_obj_vram_offset_get(SPRITE_ENGINE_SUB), 0);
    for (int i = MINIMAP_SPRITE_GAUGE_CAPS; i <= MINIMAP_SPRITE_LANDMARKS - 1; i++) {
        sprites[i].attach((char *)gfx_table[1]->data_by_name("ps_gauge.knce"));
        sprites[i].vram_offset = sprite_obj_vram_offset_get(SPRITE_ENGINE_SUB);
        sprites[i].priority = 1;
    }

    sprite_obj_vram_offset_set(SPRITE_ENGINE_SUB, offset);
    size =
        sprite_obj_vram_upload((char *)gfx_table[0]->data_by_name("house.knch"), SPRITE_ENGINE_SUB,
                               sprite_obj_vram_offset_get(SPRITE_ENGINE_SUB), 0);
    for (int i = MINIMAP_SPRITE_LANDMARKS; i <= MINIMAP_SPRITE_COUNT - 1; i++) {
        sprites[i].attach((char *)gfx_table[1]->data_by_name("house.knce"));
        sprites[i].vram_offset = sprite_obj_vram_offset_get(SPRITE_ENGINE_SUB);
    }
    sprite_obj_vram_offset_set(SPRITE_ENGINE_SUB, offset + size);

    GXS_LoadOBJPltt(gfx_table[0]->data_by_name("date_counter.kncl"), 0,
                    gfx_table[0]->size_by_name("date_counter.kncl"));
    GXS_LoadOBJPltt(gfx_table[0]->data_by_name("mapchara_icon.kncl"), 0x40,
                    gfx_table[0]->size_by_name("mapchara_icon.kncl"));
    GXS_LoadOBJPltt(gfx_table[0]->data_by_name("house.kncl"), 0x20,
                    gfx_table[0]->size_by_name("house.kncl"));
}

/* Hide the sprites in both OAM banks. */
void MiniMap::hide_sprites()
{
    MIi_CpuClearFast(OBJ_OFFSCREEN_Y, reinterpret_cast<GXOamAttr *>(HW_OAM), HW_OAM_SIZE);
    MIi_CpuClearFast(OBJ_OFFSCREEN_Y, reinterpret_cast<GXOamAttr *>(HW_DB_OAM), HW_DB_OAM_SIZE);
}

/* Flush the sub OAM shadow. */
void MiniMap::flush_sub_oam()
{
    sprite_oam_shadow_flush(SPRITE_ENGINE_SUB);
}

static inline int hud_clock_minute_tens(const Clock &clock)
{
    return clock.minute / 10;
}

/* The part of `variant` (a season, a weekday, a weather) in the group starting at `first`. */
static inline int clock_part(int first, int variant)
{
    return first + variant;
}

static inline GameDate game_date()
{
    GameDate date;
    game_date_get(&date);
    return date;
}

/* The date (season, day, weekday), the 12-hour clock with its blinking colon, AM/PM and the
 * weather, as BG1 cells and the day's digit sprites. */
#pragma push
#pragma optimization_level 2
void MiniMap::draw_clock()
{
    GameDate today;
    today = game_date();
    blit_part(bg_parts[clock_part(HUD_CLOCK_SEASONS, today.season)], 21, 20, 3, 2);

    int day = today.day + 1;
    int digits;
    if (day <= ONE_DIGIT_MAX) {
        digits = 1;
        sprites[0].init(day);
    } else {
        digits = DATE_DAY_DIGITS;
        sprites[0].init(day / 10);
        sprites[1].init(day % 10);
    }
    for (int i = 0; i < digits; i++)
        submit_sprite(digits == DATE_DAY_DIGITS ? i * 8 + 199 : i * 8 + 203, 161, &sprites[i]);

    blit_part(bg_parts[clock_part(HUD_CLOCK_WEEKDAYS, today.weekday)], 28, 20, 2, 2);

    Clock clock = *game_clock_get();
    int hour = clock.hour;
    int period;
    /* Noon shows as hour 0 with HUD_CLOCK_PM and midnight as hour 0 with HUD_CLOCK_AM; the clock
     * never shows 12. */
    if (hour <= HOURS_HALF_DAY - 1) {
        period = HUD_CLOCK_AM;
    } else {
        hour -= HOURS_HALF_DAY;
        period = HUD_CLOCK_PM;
    }
    int tens = hour / 10;
    int ones = hour % 10;
    if (tens == 0)
        tens = HUD_CLOCK_BLANK;
    blit_part(bg_parts[tens], 23, 22, 1, 2);
    blit_part(bg_parts[ones], 24, 22, 1, 2);
    int colon = clock.minute % 2 ? HUD_CLOCK_BLANK : HUD_CLOCK_COLON;
    blit_part(bg_parts[colon], 25, 22, 1, 2);
    /* Only the minutes' tens digit is drawn: the clock reads in ten-minute steps. */
    blit_part(bg_parts[hud_clock_minute_tens(clock)], 26, 22, 1, 2);
    blit_part(bg_parts[period], 20, 22, 3, 2);
    int weather_part = clock_part(HUD_CLOCK_WEATHER, weather_get(0));
    blit_part(bg_parts[weather_part], 29, 22, 3, 2);
}
#pragma pop

/* Ease the shown stamina and fullness one unit a frame toward the game's, or set them at once when
 * they are above the maximum, and draw both gauges. */
void MiniMap::tick_gauges()
{
    u16 max;

    max = (u16)(GameState::instance()->stamina_base + GameState::instance()->stamina_bonus);
    if (stamina_display > max)
        stamina_display = GameState::instance()->stamina;
    if (stamina_display < GameState::instance()->stamina)
        stamina_display++;
    else if (GameState::instance()->stamina < stamina_display)
        stamina_display--;
    draw_gauge(stamina_display, max, 0);

    max = (u16)(GameState::instance()->fullness_base + GameState::instance()->fullness_bonus);
    if (fullness_display > max)
        fullness_display = GameState::instance()->fullness;
    if (fullness_display < GameState::instance()->fullness)
        fullness_display++;
    else if (GameState::instance()->fullness < fullness_display)
        fullness_display--;
    draw_gauge(fullness_display, max, 1);
}

/* The gauges (draw_gauge): GAUGE_CELLS cells of GAUGE_CELL_PIXELS, the first (the head) filled over
 * its first GAUGE_HEAD_PIXELS. Their tiles among the HUD's BG parts: the stamina gauge's, the
 * fullness gauge's GAUGE_TILES_FULLNESS after them. */
#define GAUGE_CELLS 15
#define GAUGE_CELL_PIXELS 8
#define GAUGE_HEAD_PIXELS 5
#define GAUGE_TILE_CELL 0x26      /* a cell, plus its filled pixels (1..8) */
#define GAUGE_TILE_FULL 0x2e      /* = GAUGE_TILE_CELL + GAUGE_CELL_PIXELS */
#define GAUGE_TILE_EMPTY 0x2f     /* a cell past the fill */
#define GAUGE_TILE_HEAD 0x30      /* the head, plus its filled pixels (0..4) */
#define GAUGE_TILE_HEAD_FULL 0x35 /* = GAUGE_TILE_HEAD + GAUGE_HEAD_PIXELS */
#define GAUGE_TILES_FULLNESS 0x15

/* One gauge (0 stamina, 1 fullness), 15 cells of 8 px at 0.48 px a point: clear the
 * bar, blit each cell's tile, then place the cap sprite and record its x. */
#pragma push
#pragma optimization_level 2
void MiniMap::draw_gauge(int value, int max, u8 gauge)
{
    /* 0.48 px a point fits PLAYER_GAUGE_LIMIT (250) into the 15 cells' 120 px exactly; a larger
     * maximum would put the cap sprite and its window past the bar. */
    int fill = (int)(0.48f * (float)value);
    int max_px = (int)(0.48f * (float)max);
    int cap_y;
    int cap_sprite;
    int y;
    int i;
    int cap_frame;
    int part;

    if (gauge != 0) {
        cap_y = 181;
        y = 22;
        cap_sprite = MINIMAP_SPRITE_GAUGE_CAPS + 1;
    } else {
        cap_y = 167;
        y = 20;
        cap_sprite = MINIMAP_SPRITE_GAUGE_CAPS;
    }
    clear_block(3, y, GAUGE_CELLS, 2);
    for (i = 0; i < GAUGE_CELLS; i++) {
        part = gauge_cell_tile(i, fill, max_px, gauge);
        if (part < 0)
            break;
        blit_part(bg_parts[part], i + 3, y, 1, 2);
    }
    cap_frame = gauge_cap_frame(fill, max_px);
    sprites[cap_sprite].init(cap_frame);
    submit_sprite(max_px + 24, cap_y, sprites + (unsigned)cap_sprite);
    gauge_cap_x[gauge != 0] = max_px + 24;
}
#pragma pop

/* The filled pixels of gauge cell `cell` (1: the first cell after the head), less than 1 or more
 * than GAUGE_CELL_PIXELS when the fill ends before or after it. */
static inline int gauge_cell_pixels(int fill, int cell)
{
    return fill - GAUGE_HEAD_PIXELS - (cell - 1) * GAUGE_CELL_PIXELS;
}

/* The tile of gauge cell `cell` (8 px) for a gauge filled to `fill` of `max` px (the
 * fullness gauge's tiles follow the stamina gauge's); -1 past the gauge's end. */
int MiniMap::gauge_cell_tile(int cell, int fill, int max, u8 gauge)
{
    int tile = GAUGE_TILE_EMPTY;

    if (max / GAUGE_CELL_PIXELS < cell)
        return -1;
    if (cell == 0) {
        if (fill == 0)
            tile = GAUGE_TILE_HEAD;
        else if (fill <= GAUGE_HEAD_PIXELS - 1)
            tile = fill + GAUGE_TILE_HEAD;
        else
            tile = GAUGE_TILE_HEAD_FULL;
    } else {
        int pixels = gauge_cell_pixels(fill, cell);

        if (pixels >= GAUGE_CELL_PIXELS + 1)
            tile = GAUGE_TILE_FULL;
        else if (pixels >= 1 && pixels <= GAUGE_CELL_PIXELS)
            tile = pixels + GAUGE_TILE_CELL;
        else if (gauge_cell_pixels(fill, cell - 1) == GAUGE_CELL_PIXELS)
            tile = GAUGE_TILE_CELL; /* the cell after a full one */
    }
    return tile + (gauge != 0 ? GAUGE_TILES_FULLNESS : 0);
}

/* The gauge cap's frame: the pixels between the fill and the gauge's end, at most 4. */
int MiniMap::gauge_cap_frame(int fill, int max)
{
    int frame = max - fill;

    if (frame > 3)
        frame = 4;
    return frame;
}

/* The landmarks that are visible. */
void MiniMap::draw_landmarks()
{
    unsigned int i;

    for (i = 0; i < MINIMAP_LANDMARK_COUNT; i++) {
        if (landmark_visible[i] != 0) {
            int slot = i + MINIMAP_SPRITE_LANDMARKS;
            sprites[slot].init(slot - MINIMAP_SPRITE_LANDMARKS);
            submit_sprite(128, 96, &sprites[slot]);
        }
    }
}

/* The inhabitants' icons shown this frame, at their positions. */
void MiniMap::draw_inhabitant_icons()
{
    unsigned int i;

    for (i = 0; i < MINIMAP_INHABITANT_ICONS; i++) {
        if (inhabitant_icons[i].visible != 0) {
            int slot = i + MINIMAP_SPRITE_INHABITANTS;
            sprites[slot].init(slot - MINIMAP_SPRITE_INHABITANTS);
            submit_sprite(inhabitant_icons[i].x, inhabitant_icons[i].y, &sprites[slot]);
        }
    }
}

/* The badge, when visible. */
void MiniMap::draw_festival_badge()
{
    if (!festival_badge_visible)
        return;
    sprites[MINIMAP_SPRITE_FESTIVAL_BADGE].init(MINIMAP_FESTIVAL_BADGE_ICON);
    submit_sprite(228, 102, &sprites[MINIMAP_SPRITE_FESTIVAL_BADGE]);
}

/* Blit a HUD part into the BG1 screen at (x, y). */
void MiniMap::blit_part(u8 *cell, int x, int y, int w, int h)
{
    screen_entries_copy(cell, bg_screen_buffers[SUB_LAYER_BG1] + bg_screen_entry(x, y), w, h);
}

/* Clear a w x h block of the BG1 screen at (x, y). */
void MiniMap::clear_block(int x, int y, int w, int h)
{
    int i;

    for (i = 0; i < h; i++)
        MI_CpuFill8(&bg_screen_buffers[SUB_LAYER_BG1][bg_screen_entry(x, y) + i * BG_SCREEN_WIDTH],
                    0, w * 2);
}

/* Submit a sprite to layer 1 at (x, y). */
void MiniMap::submit_sprite(int x, int y, ObjStream *sprite)
{
    sprite_layer_submit(1, 0, x << 12, y << 12, sprite);
}

/* The minimap area of a map (MapId: the map an inhabitant stands on); -1 for MAP_OPENING. */
int MiniMap::area_of_map(int map)
{
    switch (map) {
    case MAP_MOUNTAINTOP_AREA:
        return MINIMAP_AREA_MOUNTAINTOP;
    case MAP_MOUNTAIN_AREA:
    case MAP_MINEA_ROOM:
    case MAP_MINEB_ROOM:
    case MAP_MINEC_ROOM:
    case MAP_MINED_ROOM:
    case MAP_MINEE_ROOM:
        return MINIMAP_AREA_MOUNTAIN;
    case MAP_FOREST_AREA:
    case MAP_CHURCH_ROOM:
    case MAP_WITCH_ROOM:
        return MINIMAP_AREA_FOREST;
    case MAP_WEST_TOWN_AREA:
    case MAP_INN_SMALL_ROOM:
    case MAP_INN_LARGE_ROOM:
    case MAP_INNAGUA01_ROOM:
    case MAP_INNAGUB01_ROOM:
    case MAP_INNAGUC01_ROOM:
    case MAP_INNAGUD01_ROOM:
    case MAP_CHEN_SHOP_ROOM:
    case MAP_TARO_HOUSE_ROOM:
    case MAP_CARPENTER_ROOM:
    case MAP_ANIMAL_STORE_ROOM:
        return MINIMAP_AREA_WEST_TOWN;
    case MAP_EAST_TOWN_AREA:
    case MAP_RICH01_ROOM:
    case MAP_RICH02_ROOM:
    case MAP_RICHUP_ROOM:
    case MAP_GOURMET_ROOM:
    case MAP_IDOL_ROOM:
    case MAP_DINER_ROOM:
    case MAP_CAFE_ROOM:
    case MAP_HOTEL_SMALL_ROOM:
    case MAP_HOTEL_LARGE_ROOM:
    case MAP_INNBGUA_ROOM:
    case MAP_INNBGUB_ROOM:
    case MAP_INNBGUC_ROOM:
    case MAP_INNBGUD_ROOM:
    case MAP_INNBGUE_ROOM:
        return MINIMAP_AREA_EAST_TOWN;
    case MAP_BEACH_AREA:
    case MAP_FISHER_ROOM:
        return MINIMAP_AREA_BEACH;
    case MAP_JUNGLE_AREA:
    case MAP_TENT_ROOM:
        return MINIMAP_AREA_JUNGLE;
    case MAP_MEADOW_AREA:
        return MINIMAP_AREA_MEADOW;
    case MAP_RANCH_AREA:
    case MAP_MY01_ROOM:
    case MAP_MY02_ROOM:
    case MAP_MY03_ROOM:
    case MAP_MY04_ROOM:
    case MAP_STABLE_ROOM:
    case MAP_BARN_SMALL_ROOM:
    case MAP_BARN_MEDIUM_ROOM:
    case MAP_BARN_XL_ROOM:
    case MAP_COOP_SMALL_ROOM:
    case MAP_COOP_MEDIUM_ROOM:
    case MAP_COOP_XL_ROOM:
    case MAP_MAKER_SHED_SMALL_ROOM:
    case MAP_MAKER_SHED_XL_ROOM:
    case MAP_GREENHOUSE_SMALL_ROOM:
    case MAP_GREENHOUSE_XL_ROOM:
        return MINIMAP_AREA_RANCH;
    case MAP_RICE_FIELD_AREA:
        return MINIMAP_AREA_RICE_FIELD;
    case MAP_OPENING:
        return -1;
    }
    /* No return here, which does no harm: every map has its case above, and the
     * callers sort out MAP_NONE. A map added by a mod needs a case of its own. */
}

/* The map inhabitant `id` is on: the player's for the player's own icon, else the one their day
 * plan puts them on (-1: not shown). */
int MiniMap::inhabitant_map(int id)
{
    int map = -1;

    if ((id == NPC_MARK && GameState::instance()->stat_get(STAT_PLAYER_IS_GIRL) == 0) ||
        (id == NPC_CHELSEA && GameState::instance()->stat_get(STAT_PLAYER_IS_GIRL) == 1))
        map = GameState::instance()->current_map;
    else if (GameState::instance()->inhabitant_state_get(id) == INHABITANT_PRESENT &&
             (!festival_gathering_active() || game_clock_get()->hour < DAY_START_HOUR))
        map = InhabitantManager::instance()->resident_map_get(id);
    return map;
}

/* The rows of inhabitants' icons: icons in a full row, and the pixels between icons and between
 * rows. */
#define MINIMAP_ICONS_PER_ROW 5
#define MINIMAP_ICON_PITCH 12

/* Place the inhabitants' icons: each area's inhabitants in rows, centered on the area's place on
 * the map. */
void MiniMap::place_inhabitant_icons()
{
    const NNSG2dSVec2 centers[MINIMAP_AREA_COUNT] = {
        /* MINIMAP_AREA_MOUNTAINTOP */ {64, 24},
        /* MINIMAP_AREA_MOUNTAIN */ {64, 64},
        /* MINIMAP_AREA_FOREST */ {64, 104},
        /* MINIMAP_AREA_WEST_TOWN */ {124, 104},
        /* MINIMAP_AREA_EAST_TOWN */ {192, 88},
        /* MINIMAP_AREA_BEACH */ {120, 152},
        /* MINIMAP_AREA_JUNGLE */ {192, 40},
        /* MINIMAP_AREA_MEADOW */ {234, 100},
        /* MINIMAP_AREA_RANCH */ {128, 64},
        /* MINIMAP_AREA_RICE_FIELD */ {116, 28},
    };
    NNSG2dFVec2 offset = {0, 0};
    int count;
    int placed;
    int area;
    int id;
    int map;

    MI_CpuFill8(inhabitant_icons, 0, sizeof(inhabitant_icons));
    for (area = 0; area < MINIMAP_AREA_COUNT; area++) {
        count = 0;
        placed = 0;
        for (id = NPC_MARK; id <= NPC_HARVEST_GODDESS; id++) {
            map = inhabitant_map(id);
            if (map != -1 && area_of_map(map) == area)
                count++;
        }
        for (id = NPC_MARK; id <= NPC_HARVEST_GODDESS; id++) {
            map = inhabitant_map(id);
            if (map == -1 || area_of_map(map) != area)
                continue;
            offset.x = (((placed % MINIMAP_ICONS_PER_ROW) << FX32_SHIFT) -
                        ((count < MINIMAP_ICONS_PER_ROW ? count % MINIMAP_ICONS_PER_ROW
                                                        : MINIMAP_ICONS_PER_ROW)
                         << FX32_SHIFT) /
                            2) *
                       MINIMAP_ICON_PITCH;
            offset.y = (((placed / MINIMAP_ICONS_PER_ROW) << FX32_SHIFT) -
                        (((count - 1) / MINIMAP_ICONS_PER_ROW) << FX32_SHIFT) / 2) *
                       MINIMAP_ICON_PITCH;
            inhabitant_icons[id - 1].x = centers[area].x + (offset.x >> FX32_SHIFT);
            inhabitant_icons[id - 1].y = centers[area].y - (offset.y >> FX32_SHIFT);
            inhabitant_icons[id - 1].visible = 1;
            placed++;
        }
    }
}

/* Which of the map's landmarks (MiniMapLandmark) are shown, from the game's stats. */
void MiniMap::update_landmarks()
{
    unsigned int count;

    MI_CpuFill8(landmark_visible, 0, MINIMAP_LANDMARK_COUNT);

    landmark_visible[MINIMAP_LANDMARK_RANCH_RED_ROOF] = 1;
    landmark_visible[MINIMAP_LANDMARK_RANCH_YELLOW_ROOF] = 1;
    landmark_visible[MINIMAP_LANDMARK_RANCH_BLUE_ROOF] = 1;
    landmark_visible[MINIMAP_LANDMARK_RANCH_SMALL_RED_ROOF] = 1;
    if (GameState::instance()->stat_get(STAT_COOP_BUILT) != 0)
        landmark_visible[MINIMAP_LANDMARK_COOP] = 1;
    if (GameState::instance()->stat_get(STAT_BARN_BUILT) != 0)
        landmark_visible[MINIMAP_LANDMARK_BARN] = 1;
    if (GameState::instance()->stat_get(STAT_GREENHOUSE_BUILT) != 0)
        landmark_visible[MINIMAP_LANDMARK_GREENHOUSE] = 1;
    if (GameState::instance()->stat_get(STAT_MAKER_SHED_BUILT) != 0)
        landmark_visible[MINIMAP_LANDMARK_MAKER_SHED] = 1;
    if ((unsigned int)GameState::instance()->stat_get(STAT_MIRABELLE_SHOP_STAGE) <
        DEVELOPMENT_BUILT) {
        landmark_visible[MINIMAP_LANDMARK_MIRABELLE_SHOP_UNBUILT] = 1;
    } else {
        landmark_visible[MINIMAP_LANDMARK_MIRABELLE_SHOP] = 1;
    }
    if ((unsigned int)GameState::instance()->stat_get(STAT_TARO_HOUSE_STAGE) >= DEVELOPMENT_BUILT)
        landmark_visible[MINIMAP_LANDMARK_TARO_HOUSE] = 1;
    if ((unsigned int)GameState::instance()->stat_get(STAT_INN_STAGE) >= DEVELOPMENT_BUILT)
        landmark_visible[MINIMAP_LANDMARK_INN] = 1;
    if ((unsigned int)GameState::instance()->stat_get(STAT_CHEN_STORE_STAGE) < DEVELOPMENT_BUILT) {
        landmark_visible[MINIMAP_LANDMARK_CHEN_STORE_UNBUILT] = 1;
    } else {
        landmark_visible[MINIMAP_LANDMARK_CHEN_STORE] = 1;
    }
    if ((unsigned int)GameState::instance()->stat_get(STAT_GANNON_SHOP_STAGE) < DEVELOPMENT_BUILT) {
        landmark_visible[MINIMAP_LANDMARK_GANNON_SHOP_UNBUILT] = 1;
    } else {
        landmark_visible[MINIMAP_LANDMARK_GANNON_SHOP] = 1;
    }
    if ((unsigned int)GameState::instance()->stat_get(STAT_MANSION_STAGE) >= DEVELOPMENT_BUILT)
        landmark_visible[MINIMAP_LANDMARK_MANSION] = 1;
    if ((unsigned int)GameState::instance()->stat_get(STAT_PIERRE_HOUSE_BUILT) >= 1)
        landmark_visible[MINIMAP_LANDMARK_PIERRE_HOUSE] = 1;
    if ((unsigned int)GameState::instance()->stat_get(STAT_CAFE_STAGE) < DEVELOPMENT_BUILT) {
        landmark_visible[MINIMAP_LANDMARK_CAFE_UNBUILT] = 1;
    } else {
        landmark_visible[MINIMAP_LANDMARK_CAFE] = 1;
    }
    if ((unsigned int)GameState::instance()->stat_get(STAT_DINER_STAGE) < DEVELOPMENT_BUILT) {
        landmark_visible[MINIMAP_LANDMARK_DINER_UNBUILT] = 1;
    } else {
        landmark_visible[MINIMAP_LANDMARK_DINER] = 1;
    }
    if ((unsigned int)GameState::instance()->stat_get(STAT_HOTEL_STAGE) >= DEVELOPMENT_BUILT)
        landmark_visible[MINIMAP_LANDMARK_HOTEL] = 1;
    if ((unsigned int)GameState::instance()->stat_get(STAT_LANNA_HOUSE_BUILT) >= 1)
        landmark_visible[MINIMAP_LANDMARK_LANNA_HOUSE] = 1;
    landmark_visible[MINIMAP_LANDMARK_TENT] = 1;
    if ((unsigned int)GameState::instance()->stat_get(STAT_DENNY_HOUSE_BUILT) < 1) {
        landmark_visible[MINIMAP_LANDMARK_DENNY_HOUSE_UNBUILT] = 1;
    } else {
        landmark_visible[MINIMAP_LANDMARK_DENNY_HOUSE] = 1;
    }
    if ((unsigned int)GameState::instance()->stat_get(STAT_CHURCH_STAGE) < DEVELOPMENT_BUILT) {
        landmark_visible[MINIMAP_LANDMARK_CHURCH_UNBUILT] = 1;
    } else {
        landmark_visible[MINIMAP_LANDMARK_CHURCH] = 1;
    }
    landmark_visible[MINIMAP_LANDMARK_WITCH_PRINCESS_HOUSE] = 1;
    landmark_visible[MINIMAP_LANDMARK_MINE] = 1;
    count = GameState::instance()->stat_get(STAT_BRIDGE_B_STAGE);
    if (count >= BUILD_DONE)
        landmark_visible[MINIMAP_LANDMARK_BRIDGE_B] = 1;
    count = GameState::instance()->stat_get(STAT_BRIDGE_A_STAGE);
    if (count >= BUILD_DONE)
        landmark_visible[MINIMAP_LANDMARK_BRIDGE_A] = 1;
    count = GameState::instance()->stat_get(STAT_BRIDGE_C_STAGE);
    if (count >= BUILD_DONE)
        landmark_visible[MINIMAP_LANDMARK_BRIDGE_C] = 1;
    if (GameState::instance()->stat_get(STAT_RICE_PADDY_FOUND) == 0)
        landmark_visible[MINIMAP_LANDMARK_RICE_PADDY_ROCK] = 1;
    if (GameState::instance()->inhabitant_state_get(NPC_GANNON) == INHABITANT_NOT_COME)
        landmark_visible[MINIMAP_LANDMARK_GANNON_ROCK] = 1;
    if (GameState::instance()->inhabitant_state_get(NPC_MARK) < INHABITANT_PRESENT &&
        GameState::instance()->inhabitant_state_get(NPC_CHELSEA) < INHABITANT_PRESENT) {
        return;
    }
    landmark_visible[MINIMAP_LANDMARK_BOAT] = 1;
}

/* The eight roads on the map: each one's color entry, a byte offset into the sub BG palette, and
 * the two colors it takes: [0] paved, once the road is built (BUILD_DONE), [1] dirt before. */
static const int road_palette_offsets[MINIMAP_ROAD_COUNT] = {
    /* MINIMAP_ROAD_FROM_RANCH */ 350,
    /* MINIMAP_ROAD_WEST_TOWN_MAIN */ 348,
    /* MINIMAP_ROAD_TO_BEACH */ 346,
    /* MINIMAP_ROAD_AT_REGIS */ 382,
    /* MINIMAP_ROAD_PIERRE_INN */ 380,
    /* MINIMAP_ROAD_AT_INN */ 378,
    /* MINIMAP_ROAD_CAFE_DINER */ 376,
    /* MINIMAP_ROAD_TO_MEADOW */ 374,
};
static const GXRgb road_colors[] = {/* paved */ GX_RGB(26, 22, 13), /* dirt */ GX_RGB(22, 16, 8)};

static inline void road_color_set(GameStatId stat, MiniMapRoad road)
{
    if (GameState::instance()->stat_get(stat) < BUILD_DONE)
        MIi_CpuCopy16(&road_colors[1], (GXRgb *)(HW_DB_BG_PLTT + road_palette_offsets[road]), 2);
    else
        MIi_CpuCopy16(&road_colors[0], (GXRgb *)(HW_DB_BG_PLTT + road_palette_offsets[road]), 2);
}

/* Color the eight roads (Gannon's road upgrades, STAT_ROAD_FROM_RANCH_STAGE ..) in the sub BG
 * palette, dirt or paved. */
void MiniMap::set_road_colors()
{
    road_color_set(STAT_ROAD_FROM_RANCH_STAGE, MINIMAP_ROAD_FROM_RANCH);
    road_color_set(STAT_ROAD_WEST_TOWN_MAIN_STAGE, MINIMAP_ROAD_WEST_TOWN_MAIN);
    road_color_set(STAT_ROAD_TO_BEACH_STAGE, MINIMAP_ROAD_TO_BEACH);
    road_color_set(STAT_ROAD_AT_REGIS_STAGE, MINIMAP_ROAD_AT_REGIS);
    road_color_set(STAT_ROAD_PIERRE_INN_STAGE, MINIMAP_ROAD_PIERRE_INN);
    road_color_set(STAT_ROAD_AT_INN_STAGE, MINIMAP_ROAD_AT_INN);
    road_color_set(STAT_ROAD_CAFE_DINER_STAGE, MINIMAP_ROAD_CAFE_DINER);
    road_color_set(STAT_ROAD_TO_MEADOW_STAGE, MINIMAP_ROAD_TO_MEADOW);
}

/* The badge shows from 6:00 on the day of a festival that gathers the inhabitants. */
void MiniMap::update_festival_badge()
{
    festival_badge_visible = false;
    if (!festival_gathering_active())
        return;
    if (game_clock_get()->hour >= DAY_START_HOUR)
        festival_badge_visible = true;
}

/* Name tables for the weekdays, the times of day and the weather (not read by any code;
 * game_clock.hpp's DayPhase and weather.hpp's Weather take their names). */
static const char *day_names[DAYS_PER_WEEK] = {"SUNDAY",   "MONDAY", "TUESDAY", "WEDNESDAY",
                                               "THURSDAY", "FRIDAY", "SATURDAY"};
static const char *time_names[DAY_PHASE_COUNT] = {
    /* DAY_PHASE_MORNING */ "MORNING",
    /* DAY_PHASE_DAYTIME */ "DAYTIME",
    /* DAY_PHASE_EVENING */ "EVENING",
    /* DAY_PHASE_NIGHT */ "NIGHT",
};
static const char *weather_names[WEATHER_COUNT] = {
    /* WEATHER_SUNNY */ "VERY_FINE",
    /* WEATHER_CLEAR */ "FINE",
    /* WEATHER_CLOUDY */ "CLOUDY",
    /* WEATHER_RAIN */ "RAIN",
    /* WEATHER_DRIZZLE */ "LIGHT_RAIN",
    /* WEATHER_SNOW */ "SNOW",
    /* WEATHER_TYPHOON */ "TYPHOON",
    /* WEATHER_BLIZZARD */ "HEAVY_SNOW",
};

/* Unused: no code reads these. 0.48 is draw_gauge's pixels per point. */
static const s32 s_unk_020ce5dc[] = {12, 5, 10, 8, 2, 1, 15, 3};
static const f32 s_unk_020ce5fc[] = {0.48f};
static const s32 s_unk_020ce600[] = {0x20, 0x98};
