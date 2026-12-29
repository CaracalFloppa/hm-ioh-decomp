/* RankingDisp.cpp: the ranked-list display of the Wi-Fi ranking screen. An ObjectNode that the
 * WifiGame scene creates and pages through with its active_set, is_done and column_get members
 * (game/wifi/RankingDisp.hpp). */
#include "system/filesystem/File.hpp"
#include "game/wifi/RankingDisp.hpp"

#include <string.h>
#include <nitro/mi/memory.h>
#include <nitro/os/ARM9/cache.h>

#include "common/heap.h"
#include "common/language.hpp"
#include "common/message_ids.hpp"
#include "common/object_manager.hpp"
#include "common/ranking_labels.hpp"
#include "common/sound_labels.hpp"
#include "common/types.h"

#include "game/game_state/game_state.hpp"
#include "game/game_state/records_object.hpp"
#include "game/items/item_containers.hpp"
#include "game/items/ItemDataBase.hpp"
#include "game/wifi/friend_roster.hpp"
#include "game/wifi/WifiGame.hpp"

#include "system/render/widget_list.hpp"
#include "system/sound/sound.hpp"
#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/cell.hpp"
#include "system/sprite/sprite.hpp"
#include "system/sprite/sprite_types.hpp"
#include "system/text/Font.hpp"
#include "system/text/MessageManager.hpp"
#include "system/text/Msg.hpp"
#include "system/text/sjis.hpp"

// --------------------
// DATA
// --------------------

/* The unit written after a record's value, by language and stat label row
 * (RecordsObject::stat_label_index): " G" (gold) for rows 1 and 6..11, blank for the rest. */
static const char *s_value_units[LANGUAGE_COUNT][RANKING_LABEL_COUNT] = {
    /* LANGUAGE_ENGLISH */ {"  ", " G", "  ", "  ", "  ", "  ", " G", " G", " G", " G",
                            " G", " G", "  ", "  ", "  ", "  ", "  ", "  ", "  ", "  ",
                            "  ", "  ", "  ", "  ", "  ", "  ", "  ", "  ", "  ", "  ",
                            "  ", "  ", "  ", "  ", "  ", "  ", "  "},
    /* LANGUAGE_FRENCH */ {"  ", " G", "  ", "  ", "  ", "  ", " G", " G", " G", " G",
                           " G", " G", "  ", "  ", "  ", "  ", "  ", "  ", "  ", "  ",
                           "  ", "  ", "  ", "  ", "  ", "  ", "  ", "  ", "  ", "  ",
                           "  ", "  ", "  ", "  ", "  ", "  ", "  "},
    /* LANGUAGE_GERMAN */ {"  ", " G", "  ", "  ", "  ", "  ", " G", " G", " G", " G",
                           " G", " G", "  ", "  ", "  ", "  ", "  ", "  ", "  ", "  ",
                           "  ", "  ", "  ", "  ", "  ", "  ", "  ", "  ", "  ", "  ",
                           "  ", "  ", "  ", "  ", "  ", "  ", "  "},
    /* LANGUAGE_ITALIAN */ {"  ", " G", "  ", "  ", "  ", "  ", " G", " G", " G", " G",
                            " G", " G", "  ", "  ", "  ", "  ", "  ", "  ", "  ", "  ",
                            "  ", "  ", "  ", "  ", "  ", "  ", "  ", "  ", "  ", "  ",
                            "  ", "  ", "  ", "  ", "  ", "  ", "  "},
    /* LANGUAGE_SPANISH */ {"  ", " G", "  ", "  ", "  ", "  ", " G", " G", " G", " G",
                            " G", " G", "  ", "  ", "  ", "  ", "  ", "  ", "  ", "  ",
                            "  ", "  ", "  ", "  ", "  ", "  ", "  ", "  ", "  ", "  ",
                            "  ", "  ", "  ", "  ", "  ", "  ", "  "},
};

/* The record icons' cell frame by stat label row; -1: no icon. */
static const s16 s_record_icon_frames[RANKING_LABEL_COUNT] = {
    /* RANKING_RANCHER_TITLE */ -1,   // no icon
    /* RANKING_SHIPMENT_VALUE */ -1,  // no icon
    /* RANKING_PEDOMETER_COUNT */ -1, // no icon
    /* RANKING_FESTIVAL_POINTS */ -1, // no icon
    /* RANKING_CUMULATIVE_RANK */ -1, // no icon
    /* RANKING_WORKER_OF_THE_WEEK */ 0,
    /* RANKING_BANKROLL */ 1,
    /* RANKING_STAR_SHOPPER */ 1,
    /* RANKING_SPRING_INCOME */ 2,
    /* RANKING_SUMMER_INCOME */ 3,
    /* RANKING_FALL_INCOME */ 4,
    /* RANKING_WINTER_INCOME */ 5,
    /* RANKING_KING_OF_TRAGEDY */ 6,
    /* RANKING_TOP_SHIPPER */ 7,
    /* RANKING_QUALITY */ 8,
    /* RANKING_WEEKLY_MILK_SHIPMENT */ 9,
    /* RANKING_WEEKLY_WOOL_SHIPMENT */ 10,
    /* RANKING_WEEKLY_EGG_SHIPMENT */ 11,
    /* RANKING_ANIMAL_AWARDS */ 12,
    /* RANKING_ANIMAL_AFFECTION */ 13,
    /* RANKING_ANIMAL_PETTING */ 14,
    /* RANKING_WEEKLY_FISH_SHIPMENT */ 15,
    /* RANKING_DAILY_FISH_CATCH */ 15,
    /* RANKING_TRASH_FISHING */ 16,
    /* RANKING_CAREER_FISHER */ 15,
    /* RANKING_WEEKLY_MINING_SHIPMENT */ 17,
    /* RANKING_MARATHON_MINER */ 17,
    /* RANKING_MINE_PITFALL_FINDER */ 18,
    /* RANKING_MASTER_CHEF */ 19,
    /* RANKING_LOUSY_CHEF */ 20,
    /* RANKING_WELL_FED_RANCHER */ 21,
    /* RANKING_WONDERFULS_COLLECTION */ 22,
    /* RANKING_NATTO_COLLECTOR */ 23,
    /* RANKING_WEEKLY_DISH_SHIPMENT */ 19,
    /* RANKING_POPULARITY */ 24,
    /* RANKING_FLIRT */ 25,
    /* RANKING_BIRTHDAY_GIFTER */ 26,
};
IOH_CHECK_COUNT(s_record_icon_frames, RANKING_LABEL_COUNT);

/* The touch rectangles {x, y, w, h} (WifiGame::touch_hit), one per RankingTouch key: the four tabs,
 * the five list rows, the return button, the scroll arrows and the three detail rows (none for
 * RANKING_TOUCH_UNK_15). */
static const s16 s_touch_rects[RANKING_TOUCH_UNK_15][WIFI_RECT_FIELDS] = {
    /* RANKING_TOUCH_TAB_REGULAR */ {0, 0, 86, 24},
    /* RANKING_TOUCH_TAB_LAST_WEEK */ {86, 0, 84, 24},
    /* RANKING_TOUCH_TAB_THIS_WEEK */ {170, 0, 86, 24},
    /* RANKING_TOUCH_TAB_MY_RANKS */ {0, 170, 68, 24},
    /* RANKING_TOUCH_LIST_ROW_0 */ {0, 30, 256, 24},
    /* RANKING_TOUCH_LIST_ROW_1 */ {0, 58, 256, 24},
    /* RANKING_TOUCH_LIST_ROW_2 */ {0, 86, 256, 24},
    /* RANKING_TOUCH_LIST_ROW_3 */ {0, 114, 256, 24},
    /* RANKING_TOUCH_LIST_ROW_4 */ {0, 142, 256, 24},
    /* RANKING_TOUCH_RETURN */ {224, 170, 32, 24},
    /* RANKING_TOUCH_UP_ARROW */ {112, 22, 32, 16},
    /* RANKING_TOUCH_DOWN_ARROW */ {112, 170, 32, 16},
    /* RANKING_TOUCH_DETAIL_ROW_0 */ {0, 40, 256, 44},
    /* RANKING_TOUCH_DETAIL_ROW_1 */ {0, 84, 256, 44},
    /* RANKING_TOUCH_DETAIL_ROW_2 */ {0, 128, 256, 44},
};

/* The row plates' pictures, {character data in the text file, the name it is cached under}: 0..2
 * for the rows of the three lists, one picture each (row_plates); 3 and 4 for the rows of the two
 * summaries, 5 for those of the My Ranks page (detail_plates). */
static const char *s_column_images[RANKING_PLATE_COUNT][2] = {
    /* RANKING_PLATE_REGULAR */ {"ranking_itumono.NCBR", "rnk_itumono.NCBR"},
    /* RANKING_PLATE_LAST_WEEK */ {"ranking_zensyuu.NCBR", "rnk_zensyuu.NCBR"},
    /* RANKING_PLATE_THIS_WEEK */ {"ranking_konsyuu.NCBR", "rnk_konsyuu.NCBR"},
    /* RANKING_PLATE_REGULAR_DETAIL */ {"ranking_itumono_result.NCBR", "rnk_itumono_res.NCBR"},
    /* RANKING_PLATE_LAST_WEEK_DETAIL */ {"ranking_zensyuu_result.NCBR", "rnk_zensyuu_res.NCBR"},
    /* RANKING_PLATE_MY_RANKS */ {"ranking_jibun.NCBR", "rnk_jibun.NCBR"},
};
IOH_CHECK_COUNT(s_column_images, RANKING_PLATE_COUNT);

/* The screen's picture archive, by language (only the first is loaded). */
static const char *const s_paths[LANGUAGE_COUNT] = {
    /* LANGUAGE_ENGLISH */ "rom/console/ranking_Eng.bin",
    /* LANGUAGE_FRENCH */ "rom/console/ranking_Fre.bin",
    /* LANGUAGE_GERMAN */ "rom/console/ranking_Ger.bin",
    /* LANGUAGE_ITALIAN */ "rom/console/ranking_Ita.bin",
    /* LANGUAGE_SPANISH */ "rom/console/ranking_Spa.bin",
};

// --------------------
// FUNCTIONS
// --------------------

/* Load the screen's picture archive and build its sprites and cells: the four
 * backgrounds, the four tabs, the three crowns and two scroll arrows, the plates of
 * the list rows and the summary rows, the title plate, the five record icons and the two
 * selection frames; the page starts active. */
RankingDisp::RankingDisp(WifiGame *scene)
{
    char name[32];
    int i;
    const s16 *rect;

    this->scene = scene;
    {
        File file;
        file.open(s_paths[LANGUAGE_ENGLISH]);
        gfx = new ("RankingDisp.cpp(368)") char[file.length()];
        file.read(file.length(), gfx);
        file.close();
        gfx_table = new ("RankingDisp.cpp(372)") XbbTable(gfx);
    }

    for (i = 0; i < RANKING_BG_SPRITES; i++) {
        MI_CpuCopy8("ranking_bg00.NCBR", name, sizeof "ranking_bg00.NCBR");
        name[sizeof "ranking_bg0" - 1] = '0' + i; /* the last digit */
        backgrounds[i] = sprite_create_screen_named_sized(
            gfx_table->data_by_name(name), gfx_table->data_by_name("ranking_bg.NCLR"), 128, 96, 256,
            192, name, "ranking_bg.NCLR", CELL_SPRITE_SCROLL, 1);
        backgrounds[i]->scroll_s_step = -1;
        backgrounds[i]->scroll_t_step = -1;
        backgrounds[i]->set_depth(0);
    }

    for (i = 0; i < RANKING_COLUMN_COUNT; i++) {
        rect = s_touch_rects[RANKING_TOUCH_TAB_REGULAR + i];
        tab_cell[i] = cell_create_data_animated(
            gfx_table->data_by_name("ranking01.NCBR"), gfx_table->data_by_name("ranking01.NCLR"),
            gfx_table->data_by_name("ranking01.NCER"), gfx_table->data_by_name("ranking01.NANR"),
            "ranking01.NCBR", "ranking01.NCLR", "ranking01.NCER", "ranking01.NANR",
            rect[WIFI_RECT_X], rect[WIFI_RECT_Y]);
        tab_cell[i]->set_depth(1);
        tab_cell[i]->sequence_set(i * RANKING_LOOK_COUNT);
        tab_pressed_frames[i] = 0;
    }

    for (i = 0; i < RANKING_DETAIL_ROWS; i++) {
        rect = s_touch_rects[RANKING_TOUCH_DETAIL_ROW_0 + i];
        crown_cells[i] = cell_create_data_animated(
            gfx_table->data_by_name("ranking02.NCBR"), gfx_table->data_by_name("ranking02.NCLR"),
            gfx_table->data_by_name("ranking02.NCER"), gfx_table->data_by_name("ranking02.NANR"),
            "ranking02.NCBR", "ranking02.NCLR", "ranking02.NCER", "ranking02.NANR",
            rect[WIFI_RECT_X], rect[WIFI_RECT_Y]);
        crown_cells[i]->set_depth(6);
        crown_cells[i]->sequence_set(i);
        crown_cells[i]->set_position(rect[WIFI_RECT_X], rect[WIFI_RECT_Y] + 4);
    }

    for (i = 0; i < ARRAY_COUNT(arrow_cell); i++) {
        const s16 *row = s_touch_rects[RANKING_TOUCH_UP_ARROW + i];
        arrow_cell[i] = cell_create_data_animated(
            gfx_table->data_by_name("ranking03.NCBR"), gfx_table->data_by_name("ranking03.NCLR"),
            gfx_table->data_by_name("ranking03.NCER"), gfx_table->data_by_name("ranking03.NANR"),
            "ranking03.NCBR", "ranking03.NCLR", "ranking03.NCER", "ranking03.NANR",
            row[WIFI_RECT_X], row[WIFI_RECT_Y]);
        arrow_cell[i]->set_depth(1);
        arrow_cell[i]->sequence_set(i * RANKING_LOOK_COUNT);
        arrow_pressed_frames[i] = 0;
    }

    for (i = 0; i < RANKING_ROW_PLATES; i++) {
        row_plates[i] = sprite_create_screen_named(
            gfx_table->data_by_name(s_column_images[i / RANKING_LIST_ROWS][0]),
            gfx_table->data_by_name("ranking00.NCLR"), 128,
            s_touch_rects[RANKING_TOUCH_LIST_ROW_0 + i % RANKING_LIST_ROWS][WIFI_RECT_Y] + 12,
            s_column_images[i / RANKING_LIST_ROWS][1], "ranking00.NCLR", 0, 1);
        row_plates[i]->set_depth(1);
    }

    title_plate = cell_create_data_animated(
        gfx_table->data_by_name("ranking_title_plate.NCBR"),
        gfx_table->data_by_name("ranking01.NCLR"),
        gfx_table->data_by_name("ranking_title_plate.NCER"),
        gfx_table->data_by_name("ranking_title_plate.NANR"), "ranking_titplate.NCBR",
        "ranking01.NCLR", "ranking_titplate.NCER", "ranking_titplate.NANR", 128, 96);

    for (i = 0; i < RANKING_DETAIL_PLATES; i++) {
        detail_plates[i] = sprite_create_screen_named(
            gfx_table->data_by_name(
                s_column_images[RANKING_PLATE_REGULAR_DETAIL + i / RANKING_DETAIL_ROWS][0]),
            gfx_table->data_by_name("ranking00.NCLR"), 128,
            s_touch_rects[RANKING_TOUCH_DETAIL_ROW_0 + i % RANKING_DETAIL_ROWS][WIFI_RECT_Y] + 28,
            s_column_images[RANKING_PLATE_REGULAR_DETAIL + i / RANKING_DETAIL_ROWS][1],
            "ranking00.NCLR", 0, 1);
        detail_plates[i]->set_depth(1);
    }

    /* The icons start on rect as the summary rows left it:
     * s_touch_rects[RANKING_TOUCH_DETAIL_ROW_2]. */
    for (i = 0; i < RANKING_LIST_ROWS; i++) {
        icons[i] = cell_create_data_animated(
            gfx_table->data_by_name("ranking_icon.NCBR"),
            gfx_table->data_by_name("ranking_icon.NCLR"),
            gfx_table->data_by_name("ranking_icon.NCER"),
            gfx_table->data_by_name("ranking_icon.NANR"), "ranking_icon.NCBR", "ranking_icon.NCLR",
            "ranking_icon.NCER", "ranking_icon.NANR", rect[WIFI_RECT_X], rect[WIFI_RECT_Y]);
        icons[i]->set_depth(6);
        icons[i]->sequence_set(0);
        icon_sequences[i] = -1;
    }

    cursor_cells[0] = cell_create_data_animated(
        gfx_table->data_by_name("ranking_frame_s.NCBR"), gfx_table->data_by_name("ranking00.NCLR"),
        gfx_table->data_by_name("ranking_frame_s.NCER"),
        gfx_table->data_by_name("ranking_frame_s.NANR"), "ranking_frame_s.NCBR", "ranking00.NCLR",
        "ranking_frame_s.NCER", "ranking_frame_s.NANR", 128,
        s_touch_rects[RANKING_TOUCH_LIST_ROW_0][WIFI_RECT_Y] + 12);
    cursor_cells[0]->set_depth(2);
    cursor_cells[0]->sequence_set(0);

    cursor_cells[1] = cell_create_data_animated(
        gfx_table->data_by_name("ranking_frame_l.NCBR"), gfx_table->data_by_name("ranking00.NCLR"),
        gfx_table->data_by_name("ranking_frame_l.NCER"),
        gfx_table->data_by_name("ranking_frame_l.NANR"), "ranking_frame_l.NCBR", "ranking00.NCLR",
        "ranking_frame_l.NCER", "ranking_frame_l.NANR", 128,
        s_touch_rects[RANKING_TOUCH_DETAIL_ROW_0][WIFI_RECT_Y] + 20);
    cursor_cells[1]->set_depth(2);
    cursor_cells[1]->sequence_set(0);

    active = 1;
    shown_parts = 0;
    done = 0;
    state = RANKING_STATE_LIST_OPEN;
    detail_mode = RANKING_DETAIL_NONE;
    column = RANKING_COLUMN_REGULAR;
    selected_row = -1;
    message_record = -1;
    record_id = RECORDS_STAT_NONE;
    rank_id = RECORDS_STAT_NONE;
    for (i = 0; i < RANKING_LIST_ROWS; i++)
        row_text[i] = -1;
    title_text = -1;
    rows_left = 0;
}

/* Free the text slots, the cells, the sprites, the picture archive; deleting returns the
 * node to its pool. */
RankingDisp::~RankingDisp()
{
    int i;

    for (i = 0; i < RANKING_LIST_ROWS; i++) {
        if (row_text[i] != -1)
            scene->text_release(row_text[i]);
    }
    if (title_text != -1)
        scene->text_release(title_text);
    for (i = 0; i < RANKING_LIST_ROWS; i++)
        Cell::release(icons[i], 1);
    for (i = 0; i < RANKING_CROWNS; i++)
        Cell::release(crown_cells[i], 1);
    for (i = 0; i < ARRAY_COUNT(arrow_cell); i++)
        Cell::release(arrow_cell[i], 1);
    for (i = 0; i < RANKING_COLUMN_COUNT; i++)
        Cell::release(tab_cell[i], 1);
    Cell::release(title_plate, 1);
    for (i = 0; i < ARRAY_COUNT(cursor_cells); i++)
        Cell::release(cursor_cells[i], 1);
    for (i = 0; i < RANKING_DETAIL_PLATES; i++)
        CellSprite::destroy(detail_plates[i]);
    for (i = 0; i < RANKING_ROW_PLATES; i++)
        CellSprite::destroy(row_plates[i]);
    for (i = 0; i < RANKING_COLUMN_COUNT; i++)
        CellSprite::destroy(backgrounds[i]);
    delete gfx_table;
    delete[] gfx;
}

/* Draw the column's background, then the list page's five row plates or the detail page's three. */
void RankingDisp::render()
{
    int i;
    int idx;

    if (active == 0)
        return;
    frame++;
    idx = column;
    BillboardDrawList::instance()->submit(backgrounds[idx]);
    if (shown_parts & RANKING_SHOW_ROWS) {
        idx = column;
        if (idx < RANKING_COLUMN_MY_RANKS) {
            for (i = 0; i < RANKING_LIST_ROWS; i++) {
                if (row_text[i] != -1)
                    BillboardDrawList::instance()->submit(row_plates[idx * RANKING_LIST_ROWS + i]);
            }
        }
    }
    if (!(shown_parts & RANKING_SHOW_TITLE))
        return;
    idx = column;
    {
        /* the detail page's plates: the column's three, or the third set for the player's own
         * ranks */
        int row =
            (idx != RANKING_COLUMN_MY_RANKS)
                ? idx * RANKING_DETAIL_ROWS
                : (RANKING_PLATE_MY_RANKS - RANKING_PLATE_REGULAR_DETAIL) * RANKING_DETAIL_ROWS;
        for (i = 0; i < RANKING_DETAIL_ROWS; i++) {
            if (row_text[i] != -1)
                BillboardDrawList::instance()->submit(detail_plates[row + i]);
        }
    }
}

/* Nothing to upload. */
void RankingDisp::vblank()
{
}

/* 1 once the page has finished. */
int RankingDisp::is_done()
{
    return done;
}

/* The selected column (RankingColumn). */
int RankingDisp::column_get()
{
    return column;
}

/* Show or hide the screen: either way the list starts over and the text slots are freed. */
void RankingDisp::active_set(bool on)
{
    int i;

    if (active == on)
        return;
    active = on;
    shown_parts = 0;
    done = 0;
    state = RANKING_STATE_LIST_OPEN;
    detail_mode = RANKING_DETAIL_NONE;
    column = RANKING_COLUMN_REGULAR;
    selected_row = -1;
    message_record = -1;
    record_id = RECORDS_STAT_NONE;
    rank_id = RECORDS_STAT_NONE;
    for (i = 0; i < RANKING_LIST_ROWS; i++) {
        if (row_text[i] != -1)
            scene->text_release(row_text[i]);
        row_text[i] = -1;
    }
    if (title_text != -1)
        scene->text_release(title_text);
    title_text = -1;
}

/* The page's state machine (state, RankingState), then the visible cells into the widget list.
 * List page: build the five rows, wait for a tab, a row or the return button; a row of the
 * this-week column shows its record's description. A row of the other two columns opens the
 * record's summary: its detail text and three rank rows. The My Ranks tab lists every record with
 * its "My Ranks" title, a row built every other frame. The return button counts the page out. */
bool RankingDisp::update()
{
    static const char *s_my_ranks[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "My Ranks",
        /* LANGUAGE_FRENCH */ "Mon rang",
        /* LANGUAGE_GERMAN */ "Eigener Rang",
        /* LANGUAGE_ITALIAN */ "Il mio grado",
        /* LANGUAGE_SPANISH */ "Mi clasificaci\xBFn",
    };
    static u8 s_row_pace;
    int i;
    int hit;
    int prev;
    char name[33];
    char text[384];

    if (active == 0)
        return true;
    hit = touch_hit();
    switch (state) {
    case RANKING_STATE_LIST_OPEN:
        if (column == RANKING_COLUMN_MY_RANKS)
            column = RANKING_COLUMN_REGULAR;
        for (i = 0; i < RANKING_COLUMN_COUNT; i++) {
            int on = (i == column);
            tab_cell[i]->sequence_set(on + i * RANKING_LOOK_COUNT);
            tab_cell[i]->set_depth(on + 1);
        }
        detail_mode = RANKING_DETAIL_NONE;
        shown_parts = RANKING_SHOW_TABS | RANKING_SHOW_ROWS;
        list_rows_reset();
        state = RANKING_STATE_LIST_BUILD;
        break;

    case RANKING_STATE_LIST:
        if (scene->touch_released(RANKING_TOUCH_RETURN)) {
            if (message_record != -1) {
                scene->panel_message_clear();
                message_record = -1;
                record_id = RECORDS_STAT_NONE;
            }
            delay = 8;
            state = RANKING_STATE_LEAVE;
            sound_play(SEQ_DECIDE, SOUND_VOICE_SE);
            break;
        }
        switch (hit) {
        case RANKING_TOUCH_TAB_REGULAR:
        case RANKING_TOUCH_TAB_LAST_WEEK:
        case RANKING_TOUCH_TAB_THIS_WEEK:
            if (column == hit)
                break;
            sound_play(SEQ_TOUCH, SOUND_VOICE_SE);
            tab_cell[column]->sequence_set(column * RANKING_LOOK_COUNT + RANKING_LOOK_NORMAL);
            tab_cell[column]->set_depth(1);
            tab_cell[hit]->sequence_set(hit * RANKING_LOOK_COUNT + RANKING_LOOK_SELECTED);
            tab_cell[hit]->set_depth(2);
            tab_pressed_frames[hit] = 4;
            column = hit;
            record_id = RECORDS_STAT_NONE;
            if (message_record != -1) {
                scene->panel_message_clear();
                message_record = -1;
            }
            list_rows_reset();
            state = RANKING_STATE_LIST_BUILD;
            break;
        case RANKING_TOUCH_TAB_MY_RANKS:
            column = RANKING_COLUMN_MY_RANKS;
            record_id = RECORDS_STAT_NONE;
            detail_mode = RANKING_DETAIL_MY_RANKS;
            state = RANKING_STATE_MY_RANKS_CLEAR;
            sound_play(SEQ_DECIDE, SOUND_VOICE_SE);
            if (message_record != -1) {
                scene->panel_message_clear();
                message_record = -1;
            }
            break;
        case RANKING_TOUCH_LIST_ROW_0:
        case RANKING_TOUCH_LIST_ROW_1:
        case RANKING_TOUCH_LIST_ROW_2:
        case RANKING_TOUCH_LIST_ROW_3:
        case RANKING_TOUCH_LIST_ROW_4:
            if (!(shown_parts & RANKING_SHOW_ROWS) ||
                row_text[hit - RANKING_TOUCH_LIST_ROW_0] == -1)
                break;
            selected_row = hit - RANKING_TOUCH_LIST_ROW_0;
            record_id = row_id[selected_row];
            if (column < RANKING_COLUMN_THIS_WEEK) {
                detail_mode = RANKING_DETAIL_SUMMARY;
                state = RANKING_STATE_SUMMARY_CLEAR;
                sound_play(SEQ_TOUCH, SOUND_VOICE_SE);
                if (message_record != -1) {
                    scene->panel_message_clear();
                    message_record = -1;
                }
            } else if (column == RANKING_COLUMN_THIS_WEEK && message_record != record_id) {
                cursor_cells[0]->set_position(128, (s16)(s_touch_rects[hit][WIFI_RECT_Y] + 0xc));
                message_record = record_id;
                state = RANKING_STATE_LIST_MESSAGE;
                sound_play(SEQ_TOUCH, SOUND_VOICE_SE);
            }
            break;
        case RANKING_TOUCH_NONE:
            if (message_record != -1) {
                scene->panel_message_clear();
                message_record = -1;
                record_id = RECORDS_STAT_NONE;
            }
            break;
        }
        break;

    case RANKING_STATE_LIST_BUILD:
        if (!list_row_build())
            state = RANKING_STATE_LIST;
        break;

    case RANKING_STATE_LIST_MESSAGE:
    case RANKING_STATE_MY_RANKS_MESSAGE: {
        int label = RecordsObject::instance()->stat_label_index(message_record);
        int item = RecordsObject::instance()->stat_item_id(message_record);
        if (item != -1) {
            const char *item_name = (ItemDataBase::instance())->record(item)->name;
            MessageManager::instance()->slot_set(0, item_name);
        }
        MessageManager::instance()->copy_text(
            MSG_BANK_WIFI_MENU, label + MSG_WIFI_RANKING_DESCRIPTIONS, text, sizeof text);
        DC_FlushRange(text, strlen(text));
        scene->panel_message_set(text);
        delay = 4;
        state = state + 1;
        break;
    }

    case RANKING_STATE_LIST_MESSAGE_DELAY:
    case RANKING_STATE_MY_RANKS_MESSAGE_DELAY:
        if (delay > 0) {
            delay--;
            break;
        }
        if (state == RANKING_STATE_LIST_MESSAGE_DELAY)
            state = RANKING_STATE_LIST;
        else
            state = RANKING_STATE_MY_RANKS;
        break;

    case RANKING_STATE_SUMMARY_CLEAR:
        for (i = 0; i < RANKING_LIST_ROWS; i++) {
            if (row_text[i] != -1) {
                scene->text_release(row_text[i]);
                row_text[i] = -1;
            }
            icon_sequences[i] = -1;
        }
        if (title_text != -1)
            scene->text_release(title_text);
        title_text = -1;
        shown_parts = 0;
        state = RANKING_STATE_SUMMARY_TITLE;
        break;

    case RANKING_STATE_SUMMARY_TITLE:
        MI_CpuFill8(name, 0, sizeof name);
        record_label(record_id, name);
        title_text = scene->text_create(name, 8, 2, 5, FONT_MENU_WHITE);
        row_icon_set(record_id, 0, -2);
        shown_parts = RANKING_SHOW_TITLE;
        state = RANKING_STATE_SUMMARY_OPEN;
        break;

    case RANKING_STATE_SUMMARY_OPEN:
        detail_text_build();
        first_record = 0;
        record_count = RANK_GRID_PLACES;
        shown_parts = RANKING_SHOW_DOWN_ARROW | RANKING_SHOW_TITLE | RANKING_SHOW_CROWNS;
        arrow_pressed_frames[0] = 0;
        arrow_pressed_frames[1] = 0;
        summary_rows_begin();
        state = RANKING_STATE_SUMMARY_BUILD;
        break;

    case RANKING_STATE_SUMMARY:
        prev = first_record;
        if (scene->touch_released(RANKING_TOUCH_RETURN)) {
            sound_play(SEQ_DECIDE, SOUND_VOICE_SE);
            state = RANKING_STATE_SUMMARY_CLOSE;
            break;
        }
        scroll_rows();
        if (first_record != prev) {
            summary_rows_begin();
            state = RANKING_STATE_SUMMARY_BUILD;
        }
        break;

    case RANKING_STATE_SUMMARY_BUILD:
        if (!summary_row_build())
            state = RANKING_STATE_SUMMARY;
        break;

    case RANKING_STATE_SUMMARY_CLOSE:
        if (title_text != -1)
            scene->text_release(title_text);
        title_text = -1;
        scene->panel_message_clear();
        for (i = 0; i < RANKING_LIST_ROWS; i++) {
            if (row_text[i] != -1) {
                scene->text_release(row_text[i]);
                row_text[i] = -1;
            }
        }
        state = RANKING_STATE_LIST_OPEN;
        break;

    case RANKING_STATE_MY_RANKS_CLEAR:
        for (i = 0; i < RANKING_LIST_ROWS; i++) {
            if (row_text[i] != -1) {
                scene->text_release(row_text[i]);
                row_text[i] = -1;
            }
            icon_sequences[i] = -1;
        }
        if (title_text != -1)
            scene->text_release(title_text);
        title_text = -1;
        shown_parts = 0;
        state = RANKING_STATE_MY_RANKS_OPEN;
        break;

    case RANKING_STATE_MY_RANKS_OPEN:
        title_text = scene->text_create(s_my_ranks[LANGUAGE_ENGLISH], 8, 2, 5, FONT_MENU_WHITE);
        first_record = 0;
        record_count = RECORDS_STAT_COUNT;
        shown_parts = RANKING_SHOW_DOWN_ARROW | RANKING_SHOW_TITLE;
        arrow_pressed_frames[0] = 0;
        arrow_pressed_frames[1] = 0;
        detail_rows_begin();
        state = RANKING_STATE_MY_RANKS_BUILD;
        break;

    case RANKING_STATE_MY_RANKS:
        prev = first_record;
        if (scene->touch_released(RANKING_TOUCH_RETURN)) {
            state = RANKING_STATE_MY_RANKS_CLOSE;
            sound_play(SEQ_DECIDE, SOUND_VOICE_SE);
            break;
        }
        scroll_rows();
        switch (hit) {
        case RANKING_TOUCH_DETAIL_ROW_0:
        case RANKING_TOUCH_DETAIL_ROW_1:
        case RANKING_TOUCH_DETAIL_ROW_2:
            rank_id = hit - RANKING_TOUCH_DETAIL_ROW_0 + first_record;
            if (message_record != rank_id) {
                cursor_cells[1]->set_position(128, (s16)(s_touch_rects[hit][WIFI_RECT_Y] + 20));
                message_record = rank_id;
                state = RANKING_STATE_MY_RANKS_MESSAGE;
                sound_play(SEQ_TOUCH, SOUND_VOICE_SE);
            }
            break;
        case RANKING_TOUCH_RETURN:
        case RANKING_TOUCH_UP_ARROW:
        case RANKING_TOUCH_DOWN_ARROW:
        case RANKING_TOUCH_NONE:
            if (message_record != -1) {
                scene->panel_message_clear();
                message_record = -1;
                rank_id = RECORDS_STAT_NONE;
            }
            break;
        }
        if (first_record != prev) {
            detail_rows_begin();
            state = RANKING_STATE_MY_RANKS_BUILD;
        }
        break;

    case RANKING_STATE_MY_RANKS_BUILD:
        if (++s_row_pace > 1) {
            s_row_pace = 0;
            break;
        }
        if (!record_row_build())
            state = RANKING_STATE_MY_RANKS;
        break;

    case RANKING_STATE_MY_RANKS_CLOSE:
        if (title_text != -1)
            scene->text_release(title_text);
        title_text = -1;
        for (i = 0; i < RANKING_LIST_ROWS; i++) {
            if (row_text[i] != -1) {
                scene->text_release(row_text[i]);
                row_text[i] = -1;
            }
        }
        state = RANKING_STATE_LIST_OPEN;
        break;

    case RANKING_STATE_LEAVE:
        if (delay > 0)
            delay--;
        else
            done = 1;
        break;
    }

    tick++;
    if (shown_parts & RANKING_SHOW_TABS) {
        for (i = 0; i < RANKING_COLUMN_COUNT; i++)
            WidgetList::instance()->add(tab_cell[i]);
    }
    if ((shown_parts & RANKING_SHOW_ROWS) && column == RANKING_COLUMN_THIS_WEEK &&
        message_record != -1)
        WidgetList::instance()->add(cursor_cells[0]);
    for (i = 0; i < ARRAY_COUNT(arrow_cell); i++) {
        if (shown_parts & (RANKING_SHOW_UP_ARROW << i)) {
            int blink = 0;
            if (arrow_pressed_frames[i] > 0) {
                blink = 1;
                arrow_pressed_frames[i]--;
            }
            arrow_cell[i]->sequence_set(blink + i * RANKING_LOOK_COUNT);
            WidgetList::instance()->add(arrow_cell[i]);
        }
    }
    if (shown_parts & RANKING_SHOW_TITLE) {
        title_plate->sequence_set(column);
        title_plate->set_depth(1);
        WidgetList::instance()->add(title_plate);
        if (message_record != -1)
            WidgetList::instance()->add(cursor_cells[1]);
    }
    if (shown_parts & RANKING_SHOW_CROWNS) {
        for (i = 0; i < RANKING_CROWNS; i++) {
            if (row_text[i] != -1) {
                RankRecord *rank_record;
                u16 place;
                u16 id = i + first_record;
                if (column == RANKING_COLUMN_REGULAR)
                    rank_record = RecordsObject::instance()->regular_rank(selected_row, id);
                else
                    rank_record = RecordsObject::instance()->weekly_rank(selected_row, id);
                place = rank_record->place;
                if (place != 0 && place < RANKING_CROWNS + 1) {
                    crown_cells[i]->sequence_set(place - 1);
                    WidgetList::instance()->add(crown_cells[i]);
                }
            }
        }
    }
    for (i = 0; i < RANKING_LIST_ROWS; i++) {
        if (icon_sequences[i] >= 0)
            WidgetList::instance()->add(icons[i]);
    }
    return true;
}

/* The scroll arrows: a tap on the up or down arrow, or holding it past the repeat delay, moves the
 * row window one record and shows the arrow pressed; the opposite arrow comes back once the window
 * has room to move that way. */
void RankingDisp::scroll_rows()
{
    scroll_dir = RANKING_TOUCH_NONE;
    if (shown_parts & RANKING_SHOW_UP_ARROW) {
        switch (scene->touch_phase_get(RANKING_TOUCH_UP_ARROW)) {
        case WIFI_TOUCH_HELD:
            if (scroll_repeat > 0) {
                scroll_repeat--;
                break;
            }
        case WIFI_TOUCH_DOWN:
            scroll_repeat = RANKING_SCROLL_REPEAT_FRAMES;
            scroll_dir = RANKING_TOUCH_UP_ARROW;
            arrow_pressed_frames[0] = RANKING_ARROW_PRESSED_FRAMES;
            break;
        default:
            arrow_pressed_frames[0] = 0;
            break;
        }
    }
    if (shown_parts & RANKING_SHOW_DOWN_ARROW) {
        switch (scene->touch_phase_get(RANKING_TOUCH_DOWN_ARROW)) {
        case WIFI_TOUCH_HELD:
            if (scroll_repeat > 0) {
                scroll_repeat--;
                break;
            }
        case WIFI_TOUCH_DOWN:
            scroll_repeat = RANKING_SCROLL_REPEAT_FRAMES;
            scroll_dir = RANKING_TOUCH_DOWN_ARROW;
            arrow_pressed_frames[1] = RANKING_ARROW_PRESSED_FRAMES;
            break;
        default:
            arrow_pressed_frames[1] = 0;
            break;
        }
    }
    switch (scroll_dir) {
    case RANKING_TOUCH_UP_ARROW:
        if (first_record > 0)
            first_record--;
        if (first_record == 0) {
            shown_parts &= ~RANKING_SHOW_UP_ARROW;
            arrow_pressed_frames[0] = 0;
        } else {
            shown_parts |= RANKING_SHOW_DOWN_ARROW;
        }
        sound_play(SEQ_CURSOR_MOVE, SOUND_VOICE_SE);
        break;
    case RANKING_TOUCH_DOWN_ARROW:
        if (first_record + RANKING_DETAIL_ROWS < record_count)
            first_record++;
        if (first_record + RANKING_DETAIL_ROWS == record_count) {
            shown_parts &= ~RANKING_SHOW_DOWN_ARROW;
            arrow_pressed_frames[1] = 0;
        } else {
            shown_parts |= RANKING_SHOW_UP_ARROW;
        }
        sound_play(SEQ_CURSOR_MOVE, SOUND_VOICE_SE);
        break;
    }
}

/* Free the five list rows' text slots and hide their icons; five rows to build. */
void RankingDisp::list_rows_reset()
{
    int i;

    for (i = 0; i < RANKING_LIST_ROWS; i++) {
        if (row_text[i] != -1) {
            scene->text_release(row_text[i]);
            row_text[i] = -1;
        }
        icon_sequences[i] = -1;
    }
    rows_left = RANKING_LIST_ROWS;
}

/* Build the next of the five list rows: the row's record ids for the column (regular:
 * ids 0..4; last week: the ranked week's; this week: the rank week's), then the record's name as
 * the row's text and its icon; a column without records frees the row. 0 when every row is
 * built. */
bool RankingDisp::list_row_build()
{
    int slot;
    int i;
    int fill_result;
    s32 *ids;
    char label[33];

    if (rows_left == 0)
        return false;
    slot = RANKING_LIST_ROWS - rows_left;
    ids = row_id;
    fill_result = 0;
    switch (column) {
    case RANKING_COLUMN_REGULAR:
        for (i = 0; i < RANK_GRID_STATS; i++)
            ids[i] = i;
        break;
    case RANKING_COLUMN_LAST_WEEK:
        fill_result = RecordsObject::instance()->last_week_stats_fill(ids);
        break;
    case RANKING_COLUMN_THIS_WEEK:
        fill_result = RecordsObject::instance()->rank_week_stats_fill(ids);
        break;
    }
    if (fill_result == -1) {
        if (row_text[slot] != -1) {
            scene->text_release(row_text[slot]);
            row_text[slot] = -1;
        }
        icon_sequences[slot] = -1;
    } else {
        int y;
        shown_parts = shown_parts | RANKING_SHOW_ROWS;
        MI_CpuFill8(label, 0, sizeof(label));
        record_label(ids[slot], label);
        DC_FlushRange(label, strlen(label) + 1);
        if (row_text[slot] != -1)
            scene->text_release(row_text[slot]);
        y = s_touch_rects[RANKING_TOUCH_LIST_ROW_0 + slot][WIFI_RECT_Y];
        row_text[slot] = scene->text_create(label, 8, (short)(y + 4), 5, FONT_MENU_WHITE);
        row_icon_set(ids[slot], slot, y);
    }
    rows_left--;
    return true;
}

/* Three summary rows to build. */
void RankingDisp::summary_rows_begin()
{
    rows_left = RANKING_DETAIL_ROWS;
}

/* Build the next of the summary's three rows: the row's rank (" --" for an empty one), its
 * player's name and, for a filled row, the record's value (the title, a grade cell for the
 * quality stats, else ten digits) and its unit. 0 when every row is built. */
bool RankingDisp::summary_row_build()
{
    int slot;
    int len;
    int label;
    int base;
    RankRecord *rank_record;
    char value_text[31];
    char row[129];

    if (rows_left == 0)
        return false;
    slot = RANKING_DETAIL_ROWS - rows_left;
    label = RecordsObject::instance()->stat_label_index(record_id);
    MI_CpuFill8(row, 0, sizeof row);
    base = first_record;
    if (column == RANKING_COLUMN_REGULAR)
        rank_record = RecordsObject::instance()->regular_rank(selected_row, base + slot);
    else
        rank_record = RecordsObject::instance()->weekly_rank(selected_row, base + slot);
    if (rank_record->place != 0)
        format_number(row, rank_record->place, RANKING_PLACE_WIDTH, 0);
    else
        strcpy(row, " --");
    strcpy(row + RANKING_PLACE_WIDTH, "   ");
    strcpy(row + RANKING_SUMMARY_NAME_COLUMN, rank_record->name);
    len = strlen(rank_record->name) + RANKING_SUMMARY_NAME_COLUMN;
    strcpy(&row[len], "@n                              ");
    if (rank_record->place != 0) {
        int stat = record_id;
        if (stat == 0) {
            int value_len;
            GameState::instance()->rancher_title_format(rank_record->score, value_text,
                                                        rank_record->title_prefix);
            value_len = strlen(value_text);
            MI_CpuCopy8(value_text, &row[(len + 4) + (30 - value_len)], value_len);
        } else if (stat >= RECORDS_STAT_QUALITY_FIRST && stat <= RECORDS_STAT_QUALITY_LAST) {
            quality_cell_format(
                rank_record->score,
                &row[len + (RANKING_SUMMARY_UNITS_COLUMN - RANKING_QUALITY_CELL_SIZE)]);
            strcpy(&row[len + RANKING_SUMMARY_UNITS_COLUMN],
                   s_value_units[LANGUAGE_ENGLISH][label]);
        } else {
            format_number(&row[len + (RANKING_SUMMARY_UNITS_COLUMN - RANKING_SCORE_WIDTH)],
                          rank_record->score, RANKING_SCORE_WIDTH, 0);
            strcpy(&row[len + RANKING_SUMMARY_UNITS_COLUMN],
                   s_value_units[LANGUAGE_ENGLISH][label]);
        }
    }
    DC_FlushRange(row, strlen(row) + 1);
    if (row_text[slot] != -1)
        scene->text_release(row_text[slot]);
    {
        int y = s_touch_rects[RANKING_TOUCH_DETAIL_ROW_0 + slot][WIFI_RECT_Y];
        row_text[slot] = scene->text_create(row, 0, y + 4, 5, FONT_MENU_WHITE);
    }
    rows_left--;
    return true;
}

/* One 16-byte ranked-row cell (RankingQualityCell): the blank template, the grade for the
 * value (S from 590, A 500, B 400, C 300, else D), the "Rank " label and the value. */
void RankingDisp::quality_cell_format(unsigned int quality, char *text)
{
    const char *grades[QUALITY_RANK_COUNT] = {
        /* QUALITY_RANK_D */ "D ",
        /* QUALITY_RANK_C */ "C ",
        /* QUALITY_RANK_B */ "B ",
        /* QUALITY_RANK_A */ "A ",
        /* QUALITY_RANK_S */ "S ",
    };
    static const char *const labels[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "Rank ",
        /* LANGUAGE_FRENCH */ "Rang ",
        /* LANGUAGE_GERMAN */ "Rang ",
        /* LANGUAGE_ITALIAN */ "Grd ",
        /* LANGUAGE_SPANISH */ "clasific. ",
    };
    QualityRank tier = QUALITY_RANK_D;
    int len;

    if (quality >= QUALITY_RANK_S_MIN)
        tier = QUALITY_RANK_S;
    else if (quality >= QUALITY_RANK_A_MIN)
        tier = QUALITY_RANK_A;
    else if (quality >= QUALITY_RANK_B_MIN)
        tier = QUALITY_RANK_B;
    else if (quality >= QUALITY_RANK_C_MIN)
        tier = QUALITY_RANK_C;

    MI_CpuCopy8("                ", text, RANKING_QUALITY_CELL_SIZE);
    MI_CpuCopy8(grades[tier], text, RANKING_QUALITY_TEXT_SIZE);
    len = strlen(labels[LANGUAGE_ENGLISH]);
    MI_CpuCopy8(labels[LANGUAGE_ENGLISH], text + RANKING_QUALITY_TEXT_SIZE, len);
    format_number(text + (RANKING_QUALITY_CELL_SIZE - RANKING_QUALITY_WIDTH), quality,
                  RANKING_QUALITY_WIDTH, 0);
}

/* The grade, the rank label and the value without padding; returns the length. */
int RankingDisp::format_rank_cell(int quality, char *text)
{
    const char *grades[QUALITY_RANK_COUNT] = {
        /* QUALITY_RANK_D */ "D ",
        /* QUALITY_RANK_C */ "C ",
        /* QUALITY_RANK_B */ "B ",
        /* QUALITY_RANK_A */ "A ",
        /* QUALITY_RANK_S */ "S ",
    };
    static const char *const labels[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "Rank ",
        /* LANGUAGE_FRENCH */ "Rang ",
        /* LANGUAGE_GERMAN */ "Rang ",
        /* LANGUAGE_ITALIAN */ "Grd ",
        /* LANGUAGE_SPANISH */ "clasific. ",
    };
    QualityRank tier = QUALITY_RANK_D;
    int len;
    int digits;
    int rest;

    if (quality >= QUALITY_RANK_S_MIN)
        tier = QUALITY_RANK_S;
    else if (quality >= QUALITY_RANK_A_MIN)
        tier = QUALITY_RANK_A;
    else if (quality >= QUALITY_RANK_B_MIN)
        tier = QUALITY_RANK_B;
    else if (quality >= QUALITY_RANK_C_MIN)
        tier = QUALITY_RANK_C;

    MI_CpuCopy8(grades[tier], text, RANKING_QUALITY_TEXT_SIZE);
    len = strlen(labels[LANGUAGE_ENGLISH]);
    MI_CpuCopy8(labels[LANGUAGE_ENGLISH], text + RANKING_QUALITY_TEXT_SIZE, len);

    rest = quality;
    digits = 0;
    do {
        rest /= 10;
        digits++;
    } while (digits < RANKING_QUALITY_WIDTH && rest != 0);
    format_number(text + RANKING_QUALITY_TEXT_SIZE + len, quality, digits, 0);
    return len + RANKING_QUALITY_TEXT_SIZE + digits;
}

/* The summary's message line: the player's name and, for a record sent to the server, the
 * player's rank ("Rank:" and up to five digits) and the record's value (the title, a grade cell
 * for the quality stats, else digits) with its unit. */
void RankingDisp::detail_text_build()
{
    int label;
    int stat;
    int len = 0;
    StatEntry *stat_entry;
    char value_text[31];
    char row[129];
    char *own;
    int digits;
    int rest;

    stat = record_id;
    stat_entry = RecordsObject::instance()->stat_entry(stat);
    label = RecordsObject::instance()->stat_label_index(stat);
    MI_CpuFill8(row, 0, sizeof row);
    own = FriendRoster::instance()->own_name_get();
    strcpy(row, own);
    len += strlen(own);
    strcpy(&row[len], "@n                              ");
    if (stat_entry->place != 0) {
        strcpy(&row[len + 2], "Rank:");
        len += 7;
        digits = 0;
        /* BUG: the "-----" of a record without a rank is not counted in the length, so the next
         * line overwrites it and the row reads "Rank:" alone. */
        if (stat_entry->place > STAT_PLACE_MAX) {
            MI_CpuCopy8("-----", &row[len], 5);
        } else {
            rest = stat_entry->place;
            do {
                rest /= 10;
                digits++;
            } while (digits < RANKING_RANK_WIDTH && rest != 0);
            format_number(&row[len], stat_entry->place, digits, 0);
        }
        len += digits;
        strcpy(&row[len], "@n                              ");
        if (stat_entry->place != 0) {
            if (stat == 0) {
                strcpy(&row[len + 2], "Title:");
                GameState::instance()->rancher_title_format(stat_entry->score, value_text, -1);
                MI_CpuCopy8(value_text, &row[len + 8], strlen(value_text));
            } else if (stat >= RECORDS_STAT_QUALITY_FIRST && stat <= RECORDS_STAT_QUALITY_LAST) {
                strcpy(&row[len + 2], "Score:");
                len += 8;
                len += format_rank_cell(stat_entry->score, &row[len]) + 1;
                strcpy(&row[len], s_value_units[LANGUAGE_ENGLISH][label]);
            } else {
                strcpy(&row[len + 2], "Score:");
                len += 8;
                rest = stat_entry->score;
                digits = 0;
                do {
                    rest /= 10;
                    digits++;
                } while (digits < RANKING_SCORE_WIDTH && rest != 0);
                format_number(&row[len], stat_entry->score, digits, 0);
                len += digits;
                strcpy(&row[len], s_value_units[LANGUAGE_ENGLISH][label]);
            }
        } else {
            /* BUG: never reached, as the block around it already asks for a place other than 0: a
             * record whose place is 0 shows the player's name alone and not its "? ? ?". */
            if (stat == 0)
                strcpy(&row[len + 2], "Title:");
            else
                strcpy(&row[len + 2], "Score:");
            strcpy(&row[len + 8], "? ? ? ? ? ? ? ? ? ? ? ");
        }
    }
    DC_FlushRange(row, strlen(row) + 1);
    scene->panel_message_set(row);
}

/* Three detail rows to build. */
void RankingDisp::detail_rows_begin()
{
    rows_left = RANKING_DETAIL_ROWS;
}

/* Build the next of the record list's three rows: the record's label, the player's place ("-----"
 * past STAT_PLACE_MAX) and the title, a grade cell or the value in digits, then the unit; an empty
 * record shows "?????" and full-width question marks. 0 when every row is built. */
bool RankingDisp::record_row_build()
{
    int slot;
    int label;
    int stat;
    int len;
    int y;
    StatEntry *stat_entry;
    char value_text[31];
    char row[129];

    if (rows_left == 0)
        return false;
    slot = RANKING_DETAIL_ROWS - rows_left;
    stat = first_record + slot;
    stat_entry = RecordsObject::instance()->stat_entry(stat);
    label = RecordsObject::instance()->stat_label_index(stat);
    MI_CpuFill8(row, 0, sizeof row);
    record_label(stat, row);
    len = strlen(row);
    *(row + len) = '@';
    *(row + len + 1) = 'n';
    if (stat_entry->place != 0) {
        if (stat_entry->place > STAT_PLACE_MAX)
            MI_CpuCopy8("-----", &row[len + 2], 5);
        else
            format_number(&row[len + TEXT_CONTROL_BYTES], stat_entry->place, RANKING_RANK_WIDTH, 0);
        if (stat == 0) {
            int value_len;
            strcpy(&row[len + 7], "                         ");
            GameState::instance()->rancher_title_format(stat_entry->score, value_text, -1);
            value_len = strlen(value_text);
            MI_CpuCopy8(value_text, &row[len + 7 + (25 - value_len)], value_len);
        } else if (stat >= RECORDS_STAT_QUALITY_FIRST && stat <= RECORDS_STAT_QUALITY_LAST) {
            strcpy(&row[len + 7], "       ");
            quality_cell_format(
                stat_entry->score,
                &row[len + (RANKING_DETAIL_UNITS_COLUMN - RANKING_QUALITY_CELL_SIZE)]);
            strcpy(&row[len + RANKING_DETAIL_UNITS_COLUMN], s_value_units[LANGUAGE_ENGLISH][label]);
        } else {
            strcpy(&row[len + 7], "             ");
            format_number(&row[len + (RANKING_DETAIL_UNITS_COLUMN - RANKING_SCORE_WIDTH)],
                          stat_entry->score, RANKING_SCORE_WIDTH, 0);
            strcpy(&row[len + RANKING_DETAIL_UNITS_COLUMN], s_value_units[LANGUAGE_ENGLISH][label]);
        }
    } else {
        strcpy(&row[len + 2],
               "?????   "
               "\x81\x48\x81\x48\x81\x48\x81\x48\x81\x48\x81\x48\x81\x48\x81\x48\x81\x48\x81\x48");
        strcpy(&row[len + RANKING_DETAIL_UNITS_COLUMN], s_value_units[LANGUAGE_ENGLISH][label]);
    }
    DC_FlushRange(row, strlen(row) + 1);
    if (row_text[slot] != -1)
        scene->text_release(row_text[slot]);
    y = s_touch_rects[RANKING_TOUCH_DETAIL_ROW_0 + slot][WIFI_RECT_Y];
    row_text[slot] = scene->text_create(row, 8, y + 4, 5, FONT_MENU_WHITE);
    row_icon_set(stat, slot, y);
    rows_left--;
    return true;
}

/* Write value as `digits` digits (capped at 10^9), blank-padded unless the style has
 * RANKING_NUMBER_ZERO_PAD; RANKING_NUMBER_FULL_WIDTH selects the two-byte (full-width) digits and
 * blank. */
void RankingDisp::format_number(char *text, unsigned int number, unsigned short digits,
                                unsigned char style)
{
    unsigned int rest = number;
    unsigned int divisor = 1;
    int started = 0;
    int full_width;
    int i, divisor_digits;

    if (rest > GAME_COUNTER_MAX)
        rest = GAME_COUNTER_MAX;

    if (digits == 1 || (style & RANKING_NUMBER_ZERO_PAD))
        started = 1;
    if (digits > 1) {
        divisor_digits = digits - 1;
        for (i = 0; i < divisor_digits; i++)
            divisor *= 10;
    }
    if (digits == 0)
        return;

    full_width = style & RANKING_NUMBER_FULL_WIDTH;
    do {
        unsigned int digit = rest / divisor;
        rest -= digit * divisor;
        if (digit == 0 && started == 0) {
            if (full_width) {
                *text = SJIS_LEAD(SJIS_IDEOGRAPHIC_SPACE);
                text[1] = SJIS_TRAIL(SJIS_IDEOGRAPHIC_SPACE);
                text += SJIS_CHAR_BYTES;
            } else {
                *text++ = ' ';
            }
        } else {
            started = 1;
            if (full_width) {
                *text = SJIS_LEAD(SJIS_DIGIT_ZERO);
                text[1] = digit + SJIS_TRAIL(SJIS_DIGIT_ZERO);
                text += SJIS_CHAR_BYTES;
            } else {
                *text++ = digit + '0';
            }
        }
        digits--;
        if (digits == 1)
            started = 1;
        divisor /= 10;
    } while (digits != 0);
}

/* The touched key (RankingTouch): the list page tests the tabs to the return button, the
 * detail pages the return button to the detail rows; a touch on none is RANKING_TOUCH_NONE. */
int RankingDisp::touch_hit()
{
    int hit;
    RankingTouch key_first =
        (detail_mode == RANKING_DETAIL_NONE) ? RANKING_TOUCH_TAB_REGULAR : RANKING_TOUCH_RETURN;
    int key_end = (detail_mode == RANKING_DETAIL_NONE) ? RANKING_TOUCH_RETURN + 1
                                                       : RANKING_TOUCH_DETAIL_ROW_2 + 1;
    hit = scene->touch_hit(s_touch_rects[key_first], key_first, key_end);
    if (hit == WIFI_TOUCH_HIT_MISS)
        hit = RANKING_TOUCH_NONE;
    return hit;
}

/* A full-width blank before the stats after the regular five, then the record's label. */
void RankingDisp::record_label(int id, char *label)
{
    if (id >= RANK_GRID_STATS) {
        *label++ = SJIS_LEAD(SJIS_IDEOGRAPHIC_SPACE);
        *label++ = SJIS_TRAIL(SJIS_IDEOGRAPHIC_SPACE);
    }
    scene->record_label_load(id, label);
}

/* Show the record's icon in the row's icon cell (-1: none). */
void RankingDisp::row_icon_set(int id, int slot, int y)
{
    int sequence = s_record_icon_frames[RecordsObject::instance()->stat_label_index(id)];
    icon_sequences[slot] = sequence;
    if (sequence == -1)
        return;
    icons[slot]->sequence_set((unsigned short)sequence);
    icons[slot]->set_position(8, y + 4);
}

/* Never used. Many files have such a word: docs/architecture.md, "Memory". */
static u32 s_unk_0216bd18;
