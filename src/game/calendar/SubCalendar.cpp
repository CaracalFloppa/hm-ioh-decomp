/* SubCalendar.cpp: the calendar's upper screen, with the festival, birthday and anniversary texts
 * it shows for a day. */
#include "system/filesystem/File.hpp"
#include "game/calendar/SubCalendar.hpp"

#include <nitro/gx/struct_2d.h>
#include <nitro/gx/gx_load.h>
#include <nitro/mi/memory.h>
#include <nitro/gx/gx_bgcnt.h>

#include "common/game_stat_ids.hpp"
#include "common/heap.h"
#include "common/message_ids.hpp"
#include "common/npc_ids.hpp"

#include "game/calendar/birthday.hpp"
#include "game/calendar/festival_calendar.hpp"
#include "game/calendar/game_clock.hpp"
#include "game/game_state/game_state.hpp"
#include "game/npcs/npc_model.hpp"

#include "system/filesystem/xbb_file.hpp"
#include "system/text/MessageManager.hpp"
#include "system/text/Msg.hpp"

#include "ui/sub_screen_base.hpp"

// --------------------
// CONSTANTS
// --------------------

/* The first glyph of the day text when a family text stands above it: that one has the glyphs
 * before. */
#define DAY_TEXT_FIRST_GLYPH 128

// --------------------
// FUNCTIONS
// --------------------

/* Sub BG1 control, the panel's .bin with its characters, palette and screen. */
SubCalendar::SubCalendar() : SubScreenBase(SUB_SCREEN_BG1)
{
    XbbTable *table;
    int size;

    game_state = GameState::instance();

    G2S_SetBG1Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x2000,
                      GX_BG_CHARBASE_0x10000, GX_BG_EXTPLTT_01);
    G2S_SetBG1Priority(1);

    File file;

    gfx = static_cast<u8 *>(file.load_all("rom/console/SubCalendar.bin"));

    table = new ("SubCalendar.cpp(37)") XbbTable(gfx);
    gfx_table = table;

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

    day_text_visible = 0;
    family_text_visible = 0;
    day_text = 0;
    family_text = 0;
}

/* The two texts, the table and the .bin, then the base classes; deleting returns the object to its
 * pool (ObjectNode's operator delete). */
SubCalendar::~SubCalendar()
{
    delete day_text;
    delete family_text;
    delete gfx_table;
    delete gfx;
}

/* Show a date: drop the previous texts, make the family text (the player's or the child's birthday,
 * the wedding anniversary), then the day text: the festival, else a birthday. Without any of them,
 * a line says that nothing is on. */
void SubCalendar::date_show(GameDate *date)
{
    char crop_name[16];
    int who;
    FestivalId festival;
    Season index;
    int crop;
    CalendarMessageId id;
    GameState *game_state;
    int day_text_y;
    const char *name;

    if (day_text_visible) {
        if (day_text != 0) {
            delete day_text;
            day_text = 0;
        }
        day_text_visible = false;
    }

    if (family_text_visible) {
        if (family_text != 0) {
            delete family_text;
            family_text = 0;
        }
        family_text_visible = false;
    }

    game_state = GameState::instance();

    if (is_player_birthday(date)) {
        MessageManager::instance()->slot_set(1, (const char *)game_state->player_name);
        family_text = MessageManager::instance()->create_msg(
            MSG_BANK_CALENDAR, MSG_CALENDAR_FAMILY_BIRTHDAY, 8, 8, MSG_MODE_FAST, 0, 0);
        family_text_visible = true;
    } else if (is_child_birthday(date)) {
        name = npc_name_format(NPC_CHILD_A);
        MessageManager::instance()->slot_set(1, name);
        family_text = MessageManager::instance()->create_msg(
            MSG_BANK_CALENDAR, MSG_CALENDAR_FAMILY_BIRTHDAY, 8, 8, MSG_MODE_FAST, 0, 0);
        family_text_visible = true;
    } else if (game_state->stat_get(STAT_MARRIED) != 0 &&
               game_state->stat_get(STAT_WEDDING_SEASON) == date->season &&
               game_state->stat_get(STAT_WEDDING_DAY) == date->day) {
        id = game_state->stat_get(STAT_PLAYER_IS_GIRL) == 0 ? MSG_CALENDAR_ANNIVERSARY_M
                                                            : MSG_CALENDAR_ANNIVERSARY_W;
        name = npc_name_format(game_state->stat_get(STAT_SPOUSE));
        MessageManager::instance()->slot_set(1, name);
        family_text = MessageManager::instance()->create_msg(MSG_BANK_CALENDAR, id, 8, 8,
                                                             MSG_MODE_FAST, 0, 0);
        family_text_visible = true;
    }

    day_text_y = family_text_visible == true ? 56 : 8;
    festival = festival_resolve(date);
    if (festival != FESTIVAL_NONE) {
        if (festival == FESTIVAL_SPRING_CROP || festival == FESTIVAL_SUMMER_CROP ||
            festival == FESTIVAL_FALL_CROP) {
            index = SEASON_SPRING;
            switch (festival) {
            case FESTIVAL_SPRING_CROP:
                crop = GameState::instance()->stat_get(STAT_SPRING_CROP_OF_YEAR);
                break;
            case FESTIVAL_SUMMER_CROP:
                index = SEASON_SUMMER;
                crop = GameState::instance()->stat_get(STAT_SUMMER_CROP_OF_YEAR);
                break;
            case FESTIVAL_FALL_CROP:
                index = SEASON_FALL;
                crop = GameState::instance()->stat_get(STAT_FALL_CROP_OF_YEAR);
                break;
            }
            MessageManager::instance()->copy_text(
                MSG_BANK_LABELS, index * CROP_OF_YEAR_CHOICES + MSG_LABEL_CROPS + crop, crop_name,
                16);
            MessageManager::instance()->slot_set(0, crop_name);
        }
        day_text = MessageManager::instance()->create_msg(MSG_BANK_CALENDAR, festival, 8,
                                                          day_text_y, MSG_MODE_FAST, 0, 0);
        if (family_text_visible)
            day_text->count = DAY_TEXT_FIRST_GLYPH;
        day_text_visible = true;
    }

    if (!day_text_visible && (who = birthday_inhabitant_get(date)) != NPC_NONE &&
        game_state->inhabitant_state_get(who) != INHABITANT_NOT_COME &&
        (who != NPC_MARK || game_state->stat_get(STAT_PLAYER_IS_GIRL) != 0) &&
        (who != NPC_CHELSEA || game_state->stat_get(STAT_PLAYER_IS_GIRL) == 0)) {
        name = npc_name_format(who);
        MessageManager::instance()->slot_set(0, name);
        day_text = MessageManager::instance()->create_msg(MSG_BANK_CALENDAR,
                                                          MSG_CALENDAR_INHABITANT_BIRTHDAY, 8,
                                                          day_text_y, MSG_MODE_FAST, 0, 0);
        if (family_text_visible)
            day_text->count = DAY_TEXT_FIRST_GLYPH;
        day_text_visible = true;
    }

    if (!day_text_visible && !family_text_visible) {
        day_text = MessageManager::instance()->create_msg(MSG_BANK_CALENDAR, MSG_CALENDAR_NO_EVENTS,
                                                          8, day_text_y, MSG_MODE_FAST, 0, 0);
        day_text_visible = true;
    }
}

/* Nothing to update; the node stays alive. */
bool SubCalendar::update()
{
    return true;
}

/* The panel draws nothing itself. */
void SubCalendar::render()
{
}

/* Send the BG screen buffers the sub screen base selects. */
void SubCalendar::vblank()
{
    if ((bg_mask & SUB_SCREEN_BG0) != 0)
        GXS_LoadBG0Scr(bg_screen_buffers[SUB_LAYER_BG0], 0, BG_SCREEN_VISIBLE_BYTES);
    if ((bg_mask & SUB_SCREEN_BG1) != 0)
        GXS_LoadBG1Scr(bg_screen_buffers[SUB_LAYER_BG1], 0, BG_SCREEN_VISIBLE_BYTES);
    if ((bg_mask & SUB_SCREEN_BG2) != 0)
        GXS_LoadBG2Scr(bg_screen_buffers[SUB_LAYER_BG2], 0, BG_SCREEN_VISIBLE_BYTES);
    if ((bg_mask & SUB_SCREEN_BG3) != 0)
        GXS_LoadBG3Scr(bg_screen_buffers[SUB_LAYER_BG3], 0, BG_SCREEN_VISIBLE_BYTES);
}
