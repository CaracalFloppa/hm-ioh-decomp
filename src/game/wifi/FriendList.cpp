/* FriendList.cpp: the Wi-Fi mode's friend list: five rows of the friend roster with their numbers,
 * scroll arrows, a delete button and a button to the friend-code screen over
 * rom/console/friendlist_Eng.bin, with SubFriendList as the upper screen. The class is in
 * game/wifi/FriendList.hpp. */
#include "system/filesystem/File.hpp"
#include "game/wifi/FriendList.hpp"

#include <string.h>

#include "common/heap.h"
#include "common/language.hpp"
#include "common/message_ids.hpp"
#include "common/object_manager.hpp"
#include "common/sound_labels.hpp"

#include "game/wifi/friend_roster.hpp"
#include "game/wifi/SubFriendList.hpp"
#include "game/wifi/WifiGame.hpp"

#include "system/render/widget_list.hpp"
#include "system/sound/sound.hpp"
#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/cell.hpp"
#include "system/sprite/sprite.hpp"
#include "system/text/Font.hpp"
#include "system/text/MessageManager.hpp"

// --------------------
// DATA
// --------------------

/* x, y, w, h, one per touch key before FRIEND_LIST_KEY_MISS. touch_hit reads one more, past the
 * table. The data there happens to be a rectangle that covers the whole screen without its left 7
 * pixels. */
static const short s_rects[FRIEND_LIST_KEY_MISS][WIFI_RECT_FIELDS] = {
    /* FRIEND_LIST_KEY_ROW_0 */ {16, 44, 160, 24},
    /* FRIEND_LIST_KEY_ROW_1 */ {16, 68, 160, 24},
    /* FRIEND_LIST_KEY_ROW_2 */ {16, 92, 160, 24},
    /* FRIEND_LIST_KEY_ROW_3 */ {16, 116, 160, 24},
    /* FRIEND_LIST_KEY_ROW_4 */ {16, 140, 160, 24},
    /* FRIEND_LIST_KEY_UP_ARROW */ {80, 24, 32, 16},
    /* FRIEND_LIST_KEY_DOWN_ARROW */ {80, 168, 32, 16},
    /* FRIEND_LIST_KEY_ADD */ {192, 48, 40, 24},
    /* FRIEND_LIST_KEY_DELETE */ {192, 96, 40, 24},
    /* FRIEND_LIST_KEY_RETURN */ {224, 172, 32, 24},
};

static const char *const s_paths[LANGUAGE_COUNT] = {
    /* LANGUAGE_ENGLISH */ "rom/console/friendlist_Eng.bin",
    /* LANGUAGE_FRENCH */ "rom/console/friendlist_Fre.bin",
    /* LANGUAGE_GERMAN */ "rom/console/friendlist_Ger.bin",
    /* LANGUAGE_ITALIAN */ "rom/console/friendlist_Ita.bin",
    /* LANGUAGE_SPANISH */ "rom/console/friendlist_Spa.bin",
};

// --------------------
// FUNCTIONS
// --------------------

/* Load the console .bin, build the sprites and cells, create the upper screen, load
 * the roster. */
FriendList::FriendList(WifiGame *scene)
{
    int i;
    int j;
    const short *rect;

    this->scene = scene;
    {
        File file;

        file.open(s_paths[LANGUAGE_ENGLISH]);
        gfx = new ("FriendList.cpp(80)") u8[file.length()];
        file.read(file.length(), gfx);
        file.close();
        gfx_table = new ("FriendList.cpp(84)") XbbTable(gfx);
    }
    title_plate = sprite_create_screen_named(gfx_table->data_by_name("friend_list00.NCBR"),
                                             gfx_table->data_by_name("friend_list00.NCLR"), 128, 16,
                                             "friend_list00.NCBR", "friend_list00.NCLR", 0, 1);
    title_plate->set_depth(1);
    count_plate = sprite_create_screen_named(gfx_table->data_by_name("friend_list03.NCBR"),
                                             gfx_table->data_by_name("friend_list03.NCLR"), 220, 16,
                                             "friend_list03.NCBR", "friend_list03.NCLR", 0, 1);
    count_plate->set_depth(2);
    rows_box = cell_create_data_animated(gfx_table->data_by_name("friend_list01.NCBR"),
                                         gfx_table->data_by_name("friend_list01.NCLR"),
                                         gfx_table->data_by_name("friend_list01.NCER"),
                                         gfx_table->data_by_name("friend_list01.NANR"),
                                         "friend_list01.NCBR", "friend_list01.NCLR",
                                         "friend_list01.NCER", "friend_list01.NANR", 96, 104);
    rows_box->set_depth(1);
    rows_box->sequence_set(0);
    cursor = cell_create_data_animated(gfx_table->data_by_name("friend_list06.NCBR"),
                                       gfx_table->data_by_name("friend_list01.NCLR"),
                                       gfx_table->data_by_name("friend_list06.NCER"),
                                       gfx_table->data_by_name("friend_list06.NANR"),
                                       "friend_list06.NCBR", "friend_list01.NCLR",
                                       "friend_list06.NCER", "friend_list06.NANR", 96, 220);
    cursor->set_depth(3);
    cursor->sequence_set(0);
    for (i = 0; i < FRIEND_LIST_ROWS; i++) {
        number_plates[i] = sprite_create_screen_named(gfx_table->data_by_name("friend_list05.NCBR"),
                                                      gfx_table->data_by_name("friend_list01.NCLR"),
                                                      32, i * 24 + 56, "friend_list05.NCBR",
                                                      "friend_list01.NCLR", 0, 1);
        number_plates[i]->set_depth(2);
    }
    for (i = 0; i < FRIEND_LIST_ROWS; i++) {
        short x = s_rects[i][WIFI_RECT_X] + 8;
        short y = s_rects[i][WIFI_RECT_Y];
        for (j = 0; j < FRIEND_LIST_NUMBER_DIGITS; j++) {
            row_digits[i][j] = cell_create_data_animated(
                gfx_table->data_by_name("friend_list07.NCBR"),
                gfx_table->data_by_name("friend_list07.NCLR"),
                gfx_table->data_by_name("friend_list07.NCER"),
                gfx_table->data_by_name("friend_list07.NANR"), "friend_list07.NCBR",
                "friend_list07.NCLR", "friend_list07.NCER", "friend_list07.NANR", x + j * 8, y);
            row_digits[i][j]->set_depth(3);
            row_digits[i][j]->sequence_set(0);
        }
    }
    /* the up and down arrows (buttons 0 and 1), looks 0 and 2 */
    for (int arrow = 0; arrow < FRIEND_BUTTON_ARROW_COUNT; arrow++) {
        rect = s_rects[FRIEND_LIST_KEY_UP_ARROW + arrow];
        buttons[arrow] = cell_create_data_animated(gfx_table->data_by_name("friend_list02.NCBR"),
                                                   gfx_table->data_by_name("friend_list02.NCLR"),
                                                   gfx_table->data_by_name("friend_list02.NCER"),
                                                   gfx_table->data_by_name("friend_list02.NANR"),
                                                   "friend_list02.NCBR", "friend_list02.NCLR",
                                                   "friend_list02.NCER", "friend_list02.NANR",
                                                   rect[WIFI_RECT_X], rect[WIFI_RECT_Y]);
        buttons[arrow]->set_depth(5);
        buttons[arrow]->sequence_set(arrow * FRIEND_ARROW_LOOKS);
        button_flags[arrow] = 0;
    }
    for (j = 0; j < FRIEND_BUTTON_COUNT - FRIEND_BUTTON_ARROW_COUNT; j++) {
        rect = s_rects[FRIEND_LIST_KEY_ADD + j];
        buttons[FRIEND_BUTTON_ADD + j] = cell_create_data_animated(
            gfx_table->data_by_name("friend_list04.NCBR"),
            gfx_table->data_by_name("friend_list04.NCLR"),
            gfx_table->data_by_name("friend_list04.NCER"),
            gfx_table->data_by_name("friend_list04.NANR"), "friend_list04.NCBR",
            "friend_list04.NCLR", "friend_list04.NCER", "friend_list04.NANR", rect[WIFI_RECT_X],
            rect[WIFI_RECT_Y]);
        (buttons[FRIEND_BUTTON_ADD + j])->set_depth(5);
        (buttons[FRIEND_BUTTON_ADD + j])
            ->sequence_set(j == 0 ? FRIEND_BUTTON_LOOK_DISABLED
                                  : FRIEND_BUTTON_DELETE_LOOK_SET * FRIEND_BUTTON_LOOKS +
                                        FRIEND_BUTTON_LOOK_DISABLED);
        button_flags[FRIEND_BUTTON_ADD + j] = 0;
    }
    panel = new (g_object_manager.pool[POOL_SUB_FRIEND_LIST]) SubFriendList;
    first_row = 0;
    count = 0;
    count_text = -1;
    roster_load();
    for (i = 0; i < FRIEND_LIST_ROWS; i++)
        row_text[i] = -1;
    result = FRIEND_LIST_RUNNING;
    state = FRIEND_LIST_STATE_START;
    selected_row = -1;
    selected_friend = -1;
}

/* The text slots, the cells, the sprites, the upper screen, the table and the
 * .bin. */
FriendList::~FriendList()
{
    int i;
    int j;
    int k;

    for (i = 0; i < FRIEND_LIST_ROWS; i++) {
        if (row_text[i] != -1)
            scene->text_release(row_text[i]);
    }
    scene->text_release(count_text);
    Cell::release(rows_box, 1);
    Cell::release(cursor, 1);
    for (i = 0; i < FRIEND_BUTTON_COUNT; i++)
        Cell::release(buttons[i], 1);
    for (j = 0; j < FRIEND_LIST_ROWS; j++) {
        for (k = 0; k < FRIEND_LIST_NUMBER_DIGITS; k++)
            Cell::release(row_digits[j][k], 1);
    }
    CellSprite::destroy(title_plate);
    CellSprite::destroy(count_plate);
    for (i = 0; i < FRIEND_LIST_ROWS; i++)
        CellSprite::destroy(number_plates[i]);
    delete panel;
    delete gfx_table;
    delete[] gfx;
}

void FriendList::render()
{
    int i;

    BillboardDrawList::instance()->submit(title_plate);
    BillboardDrawList::instance()->submit(count_plate);
    for (i = 0; i < FRIEND_LIST_ROWS; i++)
        BillboardDrawList::instance()->submit(number_plates[i]);
}

void FriendList::vblank()
{
}

FriendListResult FriendList::result_get()
{
    return result;
}

bool FriendList::update()
{
    int hit;
    int old_selected_row = selected_row;
    int old_top = first_row;
    WifiTouchPhase touch;
    int i;
    int j;

    switch (state) {
    case FRIEND_LIST_STATE_START:
        button_flags[FRIEND_BUTTON_UP_ARROW] = button_flags[FRIEND_BUTTON_DOWN_ARROW] =
            FRIEND_LIST_BUTTON_ENABLED;
        button_flags[FRIEND_BUTTON_ADD] =
            count < FRIEND_ROSTER_FRIENDS ? FRIEND_LIST_BUTTON_ENABLED : 0;
        if (first_row == 0)
            button_flags[FRIEND_BUTTON_UP_ARROW] = 0;
        else
            button_flags[FRIEND_BUTTON_UP_ARROW] |= FRIEND_LIST_BUTTON_ENABLED;
        if (first_row + FRIEND_LIST_ROWS >= count)
            button_flags[FRIEND_BUTTON_DOWN_ARROW] = 0;
        else
            button_flags[FRIEND_BUTTON_DOWN_ARROW] |= FRIEND_LIST_BUTTON_ENABLED;
        rows_refresh();
        state = FRIEND_LIST_STATE_ROW_NAMES;
        break;
    case FRIEND_LIST_STATE_INPUT:
        hit = touch_hit();
        if (scene->touch_released(FRIEND_LIST_KEY_RETURN)) {
            state = FRIEND_LIST_STATE_BACK;
            sound_play(SEQ_DECIDE, SOUND_VOICE_SE);
            break;
        }
        touch = scene->touch_phase_get(FRIEND_LIST_KEY_ADD);
        if (touch == WIFI_TOUCH_HELD) {
            hit = WIFI_TOUCH_HIT_NONE;
            if (button_flags[FRIEND_BUTTON_ADD] & FRIEND_LIST_BUTTON_ENABLED)
                button_flags[FRIEND_BUTTON_ADD] |= FRIEND_LIST_BUTTON_HELD_FRAMES;
        } else {
            button_flags[FRIEND_BUTTON_ADD] &= (u16)~FRIEND_LIST_BUTTON_PRESS_FRAMES;
            if (touch == WIFI_TOUCH_RELEASED) {
                if (button_flags[FRIEND_BUTTON_ADD] & FRIEND_LIST_BUTTON_ENABLED) {
                    sound_play(SEQ_DECIDE, SOUND_VOICE_SE);
                    state = FRIEND_LIST_STATE_ADD;
                } else {
                    sound_play(SEQ_WARNING, SOUND_VOICE_SE);
                }
            }
        }
        touch = scene->touch_phase_get(FRIEND_LIST_KEY_DELETE);
        if (touch == WIFI_TOUCH_HELD) {
            hit = WIFI_TOUCH_HIT_NONE;
            if (button_flags[FRIEND_BUTTON_DELETE] & FRIEND_LIST_BUTTON_ENABLED)
                button_flags[FRIEND_BUTTON_DELETE] |= FRIEND_LIST_BUTTON_HELD_FRAMES;
        } else {
            button_flags[FRIEND_BUTTON_DELETE] &= (u16)~FRIEND_LIST_BUTTON_PRESS_FRAMES;
            if (touch == WIFI_TOUCH_RELEASED) {
                if (button_flags[FRIEND_BUTTON_DELETE] & FRIEND_LIST_BUTTON_ENABLED) {
                    button_flags[FRIEND_BUTTON_DELETE] |= FRIEND_LIST_BUTTON_HELD_FRAMES;
                    state = FRIEND_LIST_STATE_DELETE_PROMPT;
                    sound_play(SEQ_DECIDE, SOUND_VOICE_SE);
                } else {
                    sound_play(SEQ_WARNING, SOUND_VOICE_SE);
                }
            }
        }
        scroll_update();
        switch (hit) {
        case FRIEND_LIST_KEY_ROW_0:
        case FRIEND_LIST_KEY_ROW_1:
        case FRIEND_LIST_KEY_ROW_2:
        case FRIEND_LIST_KEY_ROW_3:
        case FRIEND_LIST_KEY_ROW_4:
            if (selected_row != hit) {
                selected_row = hit;
                selected_friend = friends[first_row + selected_row];
                sound_play(SEQ_TOUCH, SOUND_VOICE_SE);
            }
            break;
        case FRIEND_LIST_KEY_MISS:
            if (selected_row != -1) {
                selected_friend = -1;
                selected_row = -1;
                cursor->set_position(96, 220);
            }
            break;
        }
        if (old_top != first_row) {
            if (first_row == 0)
                button_flags[FRIEND_BUTTON_UP_ARROW] = 0;
            else
                button_flags[FRIEND_BUTTON_UP_ARROW] |= FRIEND_LIST_BUTTON_ENABLED;
            if (first_row + FRIEND_LIST_ROWS >= count)
                button_flags[FRIEND_BUTTON_DOWN_ARROW] = 0;
            else
                button_flags[FRIEND_BUTTON_DOWN_ARROW] |= FRIEND_LIST_BUTTON_ENABLED;
        }
        if (old_selected_row != selected_row) {
            button_flags[FRIEND_BUTTON_DELETE] = 0;
            if (selected_row != -1) {
                if (friends[selected_row] != -1)
                    button_flags[FRIEND_BUTTON_DELETE] = FRIEND_LIST_BUTTON_ENABLED;
                cursor->set_position(96, selected_row * 24 + 56);
            } else {
                cursor->set_position(96, 220);
            }
            panel->friend_show(selected_friend);
        }
        if (old_selected_row != selected_row || old_top != first_row) {
            rows_refresh();
            state = FRIEND_LIST_STATE_ROW_NAMES;
        }
        break;
    case FRIEND_LIST_STATE_ROW_NAMES:
        if (!row_text_build())
            state = FRIEND_LIST_STATE_INPUT;
        break;
    case FRIEND_LIST_STATE_DELETE_PROMPT: {
        char prompt[72];

        MessageManager::instance()->slot_set(
            0, FriendRoster::instance()->friend_name_at(selected_friend));
        MessageManager::instance()->slot_set(
            1, FriendRoster::instance()->friend_ranch_name_at(selected_friend));
        MessageManager::instance()->copy_text(MSG_BANK_LABELS, MSG_LABEL_DELETE_FRIEND_PROMPT,
                                              prompt, 70);
        scene->window_text_set(prompt, 8, 8, 20, FONT_WINDOW);
        scene->choice_open(0);
        state = FRIEND_LIST_STATE_DELETE_PROMPT_WAIT;
        break;
    }
    case FRIEND_LIST_STATE_DELETE_PROMPT_WAIT: {
        int choice = scene->choice_update();
        if (choice < 0)
            break;
        scene->window_text_clear();
        scene->choice_hide();
        if (choice == WIFI_KEY_YES) {
            FriendRoster::instance()->friend_clear(selected_friend);
            scene->save_needed_set();
            roster_load();
            rows_refresh();
            first_row = 0;
            if (first_row == 0)
                button_flags[FRIEND_BUTTON_UP_ARROW] = 0;
            else
                button_flags[FRIEND_BUTTON_UP_ARROW] |= FRIEND_LIST_BUTTON_ENABLED;
            if (first_row + FRIEND_LIST_ROWS >= count)
                button_flags[FRIEND_BUTTON_DOWN_ARROW] = 0;
            else
                button_flags[FRIEND_BUTTON_DOWN_ARROW] |= FRIEND_LIST_BUTTON_ENABLED;
            selected_friend = -1;
            selected_row = -1;
            button_flags[FRIEND_BUTTON_DELETE] = 0;
            cursor->set_position(96, 220);
            panel->friend_show(selected_friend);
            state = FRIEND_LIST_STATE_ROW_NAMES;
        } else {
            state = FRIEND_LIST_STATE_INPUT;
        }
        break;
    }
    case FRIEND_LIST_STATE_ADD:
        result = FRIEND_LIST_ADD;
        break;
    case FRIEND_LIST_STATE_BACK:
        result = FRIEND_LIST_BACK;
        break;
    }
    for (i = 0; i < FRIEND_BUTTON_COUNT; i++) {
        if (i < FRIEND_BUTTON_ARROW_COUNT) {
            if (button_flags[i] != 0) {
                int pressed = 0;
                if (button_flags[i] > FRIEND_LIST_BUTTON_ENABLED) {
                    button_flags[i]--;
                    pressed = 1;
                }
                buttons[i]->sequence_set(pressed + i * FRIEND_ARROW_LOOKS);
                WidgetList::instance()->add(buttons[i]);
            }
        } else {
            int color = 0;
            int touched = i - FRIEND_BUTTON_ADD;
            if (button_flags[i] == 0) {
                color = FRIEND_BUTTON_LOOK_DISABLED;
            } else if (button_flags[i] > FRIEND_LIST_BUTTON_ENABLED) {
                button_flags[i]--;
                color = FRIEND_BUTTON_LOOK_PRESSED;
            }
            if (touched == 1)
                touched = FRIEND_BUTTON_DELETE_LOOK_SET;
            buttons[i]->sequence_set(color + touched * FRIEND_BUTTON_LOOKS);
            WidgetList::instance()->add(buttons[i]);
        }
    }
    WidgetList::instance()->add(rows_box);
    WidgetList::instance()->add(cursor);
    for (j = 0; j < FRIEND_LIST_ROWS; j++) {
        int row_number = first_row + j + 1;
        row_digits[j][0]->sequence_set(row_number / 10);
        row_digits[j][1]->sequence_set(row_number % 10);
        for (i = 0; i < FRIEND_LIST_NUMBER_DIGITS; i++)
            WidgetList::instance()->add(row_digits[j][i]);
    }
    return true;
}

/* The scroll arrows: a tap scrolls once, holding repeats every 9 frames. */
void FriendList::scroll_update()
{
    scroll = FRIEND_LIST_KEY_NONE;
    if (button_flags[FRIEND_BUTTON_UP_ARROW] != 0) {
        switch (scene->touch_phase_get(FRIEND_LIST_KEY_UP_ARROW)) {
        case WIFI_TOUCH_HELD:
            if (repeat_frames > 0) {
                repeat_frames--;
                break;
            }
        case WIFI_TOUCH_DOWN:
            repeat_frames = FRIEND_LIST_SCROLL_REPEAT;
            scroll = FRIEND_LIST_KEY_UP_ARROW;
            button_flags[FRIEND_BUTTON_UP_ARROW] |= FRIEND_LIST_BUTTON_ARROW_FRAMES;
            break;
        default:
            button_flags[FRIEND_BUTTON_UP_ARROW] &= FRIEND_LIST_BUTTON_ENABLED;
            break;
        }
    }
    if (button_flags[FRIEND_BUTTON_DOWN_ARROW] != 0) {
        switch (scene->touch_phase_get(FRIEND_LIST_KEY_DOWN_ARROW)) {
        case WIFI_TOUCH_HELD:
            if (repeat_frames > 0) {
                repeat_frames--;
                break;
            }
        case WIFI_TOUCH_DOWN:
            repeat_frames = FRIEND_LIST_SCROLL_REPEAT;
            scroll = FRIEND_LIST_KEY_DOWN_ARROW;
            button_flags[FRIEND_BUTTON_DOWN_ARROW] |= FRIEND_LIST_BUTTON_ARROW_FRAMES;
            break;
        default:
            button_flags[FRIEND_BUTTON_DOWN_ARROW] &= FRIEND_LIST_BUTTON_ENABLED;
            break;
        }
    }
    switch (scroll) {
    case FRIEND_LIST_KEY_UP_ARROW:
        if (first_row > 0) {
            first_row--;
            selected_friend = -1;
            selected_row = -1;
            sound_play(SEQ_CURSOR_MOVE, SOUND_VOICE_SE);
        }
        break;
    case FRIEND_LIST_KEY_DOWN_ARROW:
        if (first_row < count - FRIEND_LIST_ROWS) {
            first_row++;
            selected_friend = -1;
            selected_row = -1;
            sound_play(SEQ_CURSOR_MOVE, SOUND_VOICE_SE);
        }
        break;
    }
}

/* The row, arrow or button under the stylus (FriendListKey); a touch beside them is
 * FRIEND_LIST_KEY_MISS. */
int FriendList::touch_hit()
{
    int row = scene->touch_hit(s_rects[0], FRIEND_LIST_KEY_ROW_0, FRIEND_LIST_KEY_MISS + 1);
    /* Only the screen's left 7 pixels: any other touch beside the keys is FRIEND_LIST_KEY_MISS. */
    if (row == WIFI_TOUCH_HIT_MISS)
        return FRIEND_LIST_KEY_NONE;
    return row;
}

void FriendList::rows_refresh()
{
    rows_left = FRIEND_LIST_ROWS;
}

/* Rebuild one row's name text (a blank line for an empty row); 0 once all are done. */
bool FriendList::row_text_build()
{
    char name[25];
    int row;
    int i;

    if (rows_left == 0)
        return false;
    row = FRIEND_LIST_ROWS - rows_left;
    for (i = 0; i < (int)sizeof(name); i++)
        name[i] = 0;
    if (friends[first_row + row] != -1) {
        char *shown_name = FriendRoster::instance()->friend_name_at(friends[first_row + row]);
        __memcpy(name, shown_name, strlen(shown_name));
    } else {
        __memcpy(name, "            ", FRIEND_ROSTER_NAME_SIZE);
    }
    scene->text_release(row_text[row]);
    row_text[row] = scene->text_create(name, 56, row * 24 + 48, 5, FONT_MENU_WHITE);
    rows_left--;
    return true;
}

/* The roster's valid friends in list order, their count and its text. */
void FriendList::roster_load()
{
    char digits[4];
    int i;

    FriendRoster::instance()->renumber(-1, FALSE);
    count = 0;
    for (i = 0; i < FRIEND_ROSTER_FRIENDS; i++)
        friends[i] = -1;
    for (i = 0; i < FRIEND_ROSTER_FRIENDS; i++) {
        if (DWC_IsValidFriendData(FriendRoster::instance()->friend_data_at(i)) != 0) {
            friends[FriendRoster::instance()->friend_number_get(i) - 1] = i;
            count++;
        }
    }
    button_flags[FRIEND_BUTTON_ADD] =
        count < FRIEND_ROSTER_FRIENDS ? FRIEND_LIST_BUTTON_ENABLED : 0;
    digits[0] = count / 10 + '0';
    digits[1] = count % 10 + '0';
    digits[FRIEND_LIST_NUMBER_DIGITS] = 0;
    if (count_text != -1)
        scene->text_release(count_text);
    count_text = scene->text_create(digits, 208, 4, 10, FONT_MENU_WHITE);
}
