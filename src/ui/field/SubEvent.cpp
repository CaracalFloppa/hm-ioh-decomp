/* SubEvent.cpp: the festival title card on the upper screen: the season's picture and frame, or
 * the love, wedding or plain ones, with the festival's name. */
#include "system/filesystem/File.hpp"
#include "ui/field/SubEvent.hpp"

#include <nitro/gx/gx_load.h>
#include <nitro/mi/memory.h>
#include <nitro/gx/g2.h>
#include <nitro/gx/gx.h>
#include <nitro/gx/gx_bgcnt.h>

#include "common/heap.h"
#include "common/message_ids.hpp"

#include "game/calendar/festival_calendar.hpp"
#include "game/calendar/game_clock.hpp"
#include "game/game_state/game_state.hpp"

#include "system/debug/debug_print.hpp"
#include "system/text/MessageManager.hpp"
#include "system/text/Msg.hpp"

#include "ui/sub_screen_base.hpp"

// --------------------
// CONSTANTS
// --------------------

/* The cards: the seasons' festivals (by GameDate::season), then love, wedding and the plain
 * card. */
enum EventCard {
    EVENT_CARD_SPRING,
    EVENT_CARD_SUMMER,
    EVENT_CARD_FALL,
    EVENT_CARD_WINTER,
    EVENT_CARD_LOVE,
    EVENT_CARD_WEDDING,
    EVENT_CARD_NORMAL,
};
#define EVENT_CARDS 7       /* EVENT_CARD_NORMAL + 1 */
#define EVENT_CARD_LAYERS 2 /* each card's BG layers: the card and its frame ("waku") */

// --------------------
// DATA
// --------------------

/* The cards' resources, by card. Each card has two BG layers, hence two screens and two character
 * sets per card. */
static const char *bg_chars[EVENT_CARDS * EVENT_CARD_LAYERS] = {
    "event_up_spring_bg.kncg",   "event_up_spring_waku.kncg", "event_up_summer_bg.kncg",
    "event_up_summer_waku.kncg", "event_up_autumn_bg.kncg",   "event_up_autumn_waku.kncg",
    "event_up_winter_bg.kncg",   "event_up_winter_waku.kncg", "event_up_love_bg.kncg",
    "event_up_love_waku.kncg",   "event_up_wedding_bg.kncg",  "event_up_wedding_waku.kncg",
    "event_up_normal_bg.kncg",   "event_up_normal_waku.kncg",
};
static const char *bg_screens[EVENT_CARDS * EVENT_CARD_LAYERS] = {
    "event_up_spring_bg.knsc",   "event_up_spring_waku.knsc", "event_up_summer_bg.knsc",
    "event_up_summer_waku.knsc", "event_up_autumn_bg.knsc",   "event_up_autumn_waku.knsc",
    "event_up_winter_bg.knsc",   "event_up_winter_waku.knsc", "event_up_love_bg.knsc",
    "event_up_love_waku.knsc",   "event_up_wedding_bg.knsc",  "event_up_wedding_waku.knsc",
    "event_up_normal_bg.knsc",   "event_up_normal_waku.knsc",
};
static const char *card_palettes[EVENT_CARDS] = {
    "event_up_spring.kncl", "event_up_summer.kncl",  "event_up_autumn.kncl", "event_up_winter.kncl",
    "event_up_love.kncl",   "event_up_wedding.kncl", "event_up_normal.kncl",
};
static const char *card_paths[EVENT_CARDS] = {
    "rom/console/SubEvent_YearSpring.bin", "rom/console/SubEvent_YearSummer.bin",
    "rom/console/SubEvent_YearAutumn.bin", "rom/console/SubEvent_YearWinter.bin",
    "rom/console/SubEvent_Love.bin",       "rom/console/SubEvent_Wedding.bin",
    "rom/console/SubEvent_Normal.bin",
};

// --------------------
// FUNCTIONS
// --------------------

/* The constructor: load the title font's palette, then the card for `page` (the
 * season's festival or one of three others) and its festival name `title_msg`. */
SubEvent::SubEvent(u8 page, u16 title_msg) : SubScreenBase(SUB_SCREEN_BG1)
{
    int layer;
    int card;

    game_state = GameState::instance();
    this->page = page;
    this->title_msg = title_msg;
    GXS_SetVisiblePlane(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2);
    debug_print_mode(1);
    G2S_SetBG0Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x0800,
                      GX_BG_CHARBASE_0x08000, GX_BG_EXTPLTT_01);
    G2S_SetBG0Priority(0);
    {
        u8 *data;
        XbbTable *gfx_table;
        File file;

        data = (u8 *)file.load_all("rom/console/UpperFontPlt.bin");
        gfx_table = new ("SubEvent.cpp(100)") XbbTable(data);
        GXS_LoadBGPltt(gfx_table->data_by_name("font_event_title.kncl"), 0,
                       gfx_table->size_by_name("font_event_title.kncl"));
        delete[] data;
        delete gfx_table;
    }
    G2S_SetBG1Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x1000,
                      GX_BG_CHARBASE_0x10000, GX_BG_EXTPLTT_01);
    G2S_SetBG1Priority(2);
    G2S_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x2000,
                          GX_BG_CHARBASE_0x10000);
    G2S_SetBG2Priority(1);
    File file;
    layer = 0;
    card = 0;
    switch (this->page) {
    case SUB_EVENT_PAGE_SEASON: {
        GameDate date;

        game_date_get(&date);
        layer = (u8)(date.season * EVENT_CARD_LAYERS);
        card = (u8)date.season;
        card_gfx = (u8 *)file.load_all(card_paths[date.season]);
        break;
    }
    case SUB_EVENT_PAGE_LOVE:
        layer = EVENT_CARD_LOVE * EVENT_CARD_LAYERS;
        card = EVENT_CARD_LOVE;
        card_gfx = (u8 *)file.load_all(card_paths[EVENT_CARD_LOVE]);
        break;
    case SUB_EVENT_PAGE_WEDDING:
        layer = EVENT_CARD_WEDDING * EVENT_CARD_LAYERS;
        card = EVENT_CARD_WEDDING;
        card_gfx = (u8 *)file.load_all(card_paths[EVENT_CARD_WEDDING]);
        break;
    case SUB_EVENT_PAGE_NORMAL:
        layer = EVENT_CARD_NORMAL * EVENT_CARD_LAYERS;
        card = EVENT_CARD_NORMAL;
        card_gfx = (u8 *)file.load_all(card_paths[EVENT_CARD_NORMAL]);
        break;
    }
    card_gfx_table = new ("SubEvent.cpp(157)") XbbTable(card_gfx);
    message = 0;
    GXS_LoadBGPltt(card_gfx_table->data_by_name(card_palettes[card]), 0x40,
                   card_gfx_table->size_by_name(card_palettes[card]));
    GXS_LoadBG1Char(card_gfx_table->data_by_name(bg_chars[layer]), 0x2800,
                    card_gfx_table->size_by_name(bg_chars[layer]));
    MI_CpuCopy32(card_gfx_table->data_by_name(bg_screens[layer]), bg_screen_buffers[SUB_LAYER_BG1],
                 card_gfx_table->size_by_name(bg_screens[layer]));
    layer++; /* the frame */
    GXS_LoadBG1Char(card_gfx_table->data_by_name(bg_chars[layer]), 0x6c00,
                    card_gfx_table->size_by_name(bg_chars[layer]));
    GXS_LoadBG2Scr(card_gfx_table->data_by_name(bg_screens[layer]), 0,
                   card_gfx_table->size_by_name(bg_screens[layer]));
    message = MessageManager::instance()->create_msg(MSG_BANK_EVENT_TITLES, this->title_msg, 8, 95,
                                                     MSG_MODE_INSTANT, 0, 0);
    /* Center the name: move it right by half a glyph (4 pixels) for each of the row's 32 columns
     * it leaves free. */
    {
        int scroll_sign = -1;

        G2S_SetBG0Offset((32 - message->glyph_count_get()) * 4 * scroll_sign + 8, -5);
    }
    delete[] card_gfx;
    card_gfx = 0;
    delete card_gfx_table;
    card_gfx_table = 0;
}

/* The message, the card's table and .bin, BG0's and BG2's offsets, then the base classes; delete
 * returns the object to its pool (ObjectNode's operator delete). */
SubEvent::~SubEvent()
{
    delete message;
    delete card_gfx_table;
    if (card_gfx != 0)
        delete card_gfx;
    G2S_SetBG0Offset(0, 0);
    G2S_SetBG2Offset(0, 0);
}

/* Nothing to update. */
bool SubEvent::update()
{
    return true;
}

/* Nothing to render. */
void SubEvent::render()
{
}

/* Upload the panel's own BG layers and set BG2's offset (the wedding card's frame sits 16 lines
 * higher). */
void SubEvent::vblank()
{
    if (bg_mask & SUB_SCREEN_BG0)
        GXS_LoadBG0Scr(bg_screen_buffers[SUB_LAYER_BG0], 0, BG_SCREEN_VISIBLE_BYTES);
    if (bg_mask & SUB_SCREEN_BG1)
        GXS_LoadBG1Scr(bg_screen_buffers[SUB_LAYER_BG1], 0, BG_SCREEN_VISIBLE_BYTES);
    if (bg_mask & SUB_SCREEN_BG2)
        GXS_LoadBG2Scr(bg_screen_buffers[SUB_LAYER_BG2], 0, BG_SCREEN_VISIBLE_BYTES);
    if (bg_mask & SUB_SCREEN_BG3)
        GXS_LoadBG3Scr(bg_screen_buffers[SUB_LAYER_BG3], 0, BG_SCREEN_VISIBLE_BYTES);
    if (page == SUB_EVENT_PAGE_WEDDING)
        G2S_SetBG2Offset(0, -30);
    else
        G2S_SetBG2Offset(0, -46);
}
