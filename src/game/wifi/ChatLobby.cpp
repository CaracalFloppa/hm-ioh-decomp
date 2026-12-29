/* ChatLobby.cpp: the Wi-Fi mode's voice-chat lobby: three rows of the friends who are hosting a
 * chat room, with their numbers and a face for each member of the room, scroll arrows and the
 * Host Room button. */
#include "system/filesystem/File.hpp"
#include "game/wifi/ChatLobby.hpp"

#include <dwc.h>
#include <string.h>

#include "common/heap.h"
#include "common/language.hpp"
#include "common/message_ids.hpp"
#include "common/sound_labels.hpp"

#include "game/wifi/friend_roster.hpp"
#include "game/wifi/WifiGame.hpp"
#include "game/wifi/Wifisystem.hpp"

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

/* x, y, w, h, one per touch key before CHAT_LOBBY_KEY_MISS. */
static const short s_rects[CHAT_LOBBY_KEY_MISS][WIFI_RECT_FIELDS] = {
    /* CHAT_LOBBY_KEY_ROW_0 */ {16, 16, 224, 30},
    /* CHAT_LOBBY_KEY_ROW_1 */ {16, 56, 224, 30},
    /* CHAT_LOBBY_KEY_ROW_2 */ {16, 96, 224, 30},
    /* CHAT_LOBBY_KEY_UP_ARROW */ {120, 0, 32, 16},
    /* CHAT_LOBBY_KEY_DOWN_ARROW */ {120, 132, 32, 16},
    /* CHAT_LOBBY_KEY_HOST_ROOM */ {64, 152, 128, 32},
    /* CHAT_LOBBY_KEY_RETURN */ {224, 172, 32, 24},
};

static const char *const s_paths[LANGUAGE_COUNT] = {
    /* LANGUAGE_ENGLISH */ "rom/console/vchatlobby_Eng.bin",
    /* LANGUAGE_FRENCH */ "rom/console/vchatlobby_Fre.bin",
    /* LANGUAGE_GERMAN */ "rom/console/vchatlobby_Ger.bin",
    /* LANGUAGE_ITALIAN */ "rom/console/vchatlobby_Ita.bin",
    /* LANGUAGE_SPANISH */ "rom/console/vchatlobby_Spa.bin",
};

// --------------------
// FUNCTIONS
// --------------------

/* Load the console .bin, build the sprites and cells, clear the list. */
ChatLobby::ChatLobby(WifiGame *scene)
{
    int i;
    int j;
    int k;
    int row;

    this->scene = scene;
    {
        File file;

        file.open(s_paths[LANGUAGE_ENGLISH]);
        gfx = new ("ChatLobby.cpp(77)") u8[file.length()];
        file.read(file.length(), gfx);
        file.close();
        gfx_table = new ("ChatLobby.cpp(81)") XbbTable(gfx);
    }
    background = sprite_create_screen_named_sized(
        gfx_table->data_by_name("voice_chat00.NCBR"), gfx_table->data_by_name("voice_chat00.NCLR"),
        128, 96, 256, 192, "voice_chat00.NCBR", "voice_chat00.NCLR", CELL_SPRITE_SCROLL, 1);
    background->scroll_s_step = -1;
    background->scroll_t_step = -1;
    background->set_depth(0);
    for (i = 0; i < CHAT_LOBBY_ROWS; i++) {
        rows[i] = sprite_create_screen_named(gfx_table->data_by_name("voice_chat03_blue.NCBR"),
                                             gfx_table->data_by_name("voice_chat03.NCLR"), 128,
                                             i * 40 + 32, "voice_chat03_blue.NCBR",
                                             "voice_chat03.NCLR", 0, 1);
        rows[i]->set_depth(1);
    }
    rows[CHAT_LOBBY_ROW_PRESSED] =
        sprite_create_screen_named(gfx_table->data_by_name("voice_chat03_red.NCBR"),
                                   gfx_table->data_by_name("voice_chat03.NCLR"), 128, i * 40 + 32,
                                   "voice_chat03_red.NCBR", "voice_chat03.NCLR", 0, 1);
    rows[CHAT_LOBBY_ROW_PRESSED]->set_depth(1);
    host_button[0] =
        sprite_create_screen_named(gfx_table->data_by_name("voice_chat06_blue.NCBR"),
                                   gfx_table->data_by_name("voice_chat03.NCLR"), 128, 168,
                                   "voice_chat06_blue.NCBR", "voice_chat03.NCLR", 0, 1);
    host_button[0]->set_depth(1);
    host_button[1] =
        sprite_create_screen_named(gfx_table->data_by_name("voice_chat06_red.NCBR"),
                                   gfx_table->data_by_name("voice_chat03.NCLR"), 128, 168,
                                   "voice_chat06_red.NCBR", "voice_chat03.NCLR", 0, 1);
    host_button[1]->set_depth(1);
    for (i = 0; i < ARRAY_COUNT(arrows); i++) {
        const short *rect = s_rects[CHAT_LOBBY_KEY_UP_ARROW + i];
        arrows[i] = cell_create_data_animated(
            gfx_table->data_by_name("voice_chat02.NCBR"),
            gfx_table->data_by_name("voice_chat02.NCLR"),
            gfx_table->data_by_name("voice_chat02.NCER"),
            gfx_table->data_by_name("voice_chat02.NANR"), "voice_chat02.NCBR", "voice_chat02.NCLR",
            "voice_chat02.NCER", "voice_chat02.NANR", rect[WIFI_RECT_X], rect[WIFI_RECT_Y]);
        arrows[i]->set_depth(2);
        arrows[i]->sequence_set(i * CHAT_LOBBY_ARROW_LOOKS);
        arrow_pressed_frames[i] = 0;
    }
    for (i = 0; i < CHAT_LOBBY_ROWS; i++) {
        for (j = 0; j < WIFI_PLAYERS; j++) {
            member_faces[i][j] = cell_create_data_animated(
                gfx_table->data_by_name("voice_chat05.NCBR"),
                gfx_table->data_by_name("voice_chat05.NCLR"),
                gfx_table->data_by_name("voice_chat05.NCER"),
                gfx_table->data_by_name("voice_chat05.NANR"), "voice_chat05.NCBR",
                "voice_chat05.NCLR", "voice_chat05.NCER", "voice_chat05.NANR", 216 - j * 16,
                i * 40 + 24);
            member_faces[i][j]->set_depth(2);
            member_faces[i][j]->sequence_set(0);
        }
    }
    for (i = 0; i < CHAT_LOBBY_ROWS; i++) {
        for (j = 0; j < CHAT_LOBBY_NUMBER_DIGITS; j++) {
            digits[i][j] = cell_create_data_animated(gfx_table->data_by_name("voice_chat01.NCBR"),
                                                     gfx_table->data_by_name("voice_chat01.NCLR"),
                                                     gfx_table->data_by_name("voice_chat01.NCER"),
                                                     gfx_table->data_by_name("voice_chat01.NANR"),
                                                     "voice_chat01.NCBR", "voice_chat01.NCLR",
                                                     "voice_chat01.NCER", "voice_chat01.NANR",
                                                     20 + j * 8, i * 40 + 28);
            digits[i][j]->set_depth(2);
            digits[i][j]->sequence_set(0);
        }
    }
    for (i = 0; i < CHAT_LOBBY_ROWS + 1; i++) {
        house_icons[i] = cell_create_data_animated(
            gfx_table->data_by_name("voice_chat04.NCBR"),
            gfx_table->data_by_name("voice_chat04.NCLR"),
            gfx_table->data_by_name("voice_chat04.NCER"),
            gfx_table->data_by_name("voice_chat04.NANR"), "voice_chat04.NCBR", "voice_chat04.NCLR",
            "voice_chat04.NCER", "voice_chat04.NANR", 20, i * 40 + 16);
        house_icons[i]->set_depth(2);
        house_icons[i]->sequence_set(0);
    }
    house_icons[CHAT_LOBBY_ICON_HOST_ROOM]->set_position(72, 160);
    house_icons[CHAT_LOBBY_ICON_HOST_ROOM]->sequence_set(1);
    result = CHAT_LOBBY_RUNNING;
    state = CHAT_LOBBY_STATE_OPEN;
    unk_A4 = -1;
    joined_friend = -1;
    first_row = 0;
    count = 0;
    list_flags = 0;
    poll_index = 0;
    changed = 0;
    host_pressed_frames = 0;
    for (k = 0; k < FRIEND_ROSTER_FRIENDS; k++) {
        friends[k].roster_index = -1;
        friends[k].member_count = 0;
        friends[k].pressed_frames = 0;
    }
    for (row = 0; row < CHAT_LOBBY_ROWS; row++)
        row_text[row] = -1;
}

/* The text slots, the cells, the sprites, the table and the .bin. */
ChatLobby::~ChatLobby()
{
    int i;
    int j;
    int k;
    int digit;

    for (i = 0; i < CHAT_LOBBY_ROWS; i++) {
        if (row_text[i] != -1)
            scene->text_release(row_text[i]);
    }
    Cell::release(arrows[0], 1);
    Cell::release(arrows[1], 1);
    for (j = 0; j < CHAT_LOBBY_ROWS; j++) {
        for (k = 0; k < WIFI_PLAYERS; k++)
            Cell::release(member_faces[j][k], 1);
        for (digit = 0; digit < CHAT_LOBBY_NUMBER_DIGITS; digit++)
            Cell::release(digits[j][digit], 1);
    }
    for (i = 0; i < CHAT_LOBBY_ROWS + 1; i++)
        Cell::release(house_icons[i], 1);
    for (i = 0; i < CHAT_LOBBY_ROWS + 1; i++)
        CellSprite::destroy(rows[i]);
    for (i = 0; i < ARRAY_COUNT(host_button); i++)
        CellSprite::destroy(host_button[i]);
    CellSprite::destroy(background);
    delete gfx_table;
    delete[] gfx;
}

/* The rows (a touched row's red picture) and the Host Room button. */
void ChatLobby::render()
{
    int i;
    int pressed;

    BillboardDrawList::instance()->submit(background);
    if ((list_flags & CHAT_LOBBY_LIST_SHOWN) == 0)
        return;
    for (i = 0; i < CHAT_LOBBY_ROWS; i++) {
        int slot = i + first_row;

        if (friends[slot].roster_index != -1) {
            if (friends[slot].pressed_frames == 0) {
                BillboardDrawList::instance()->submit(rows[i]);
            } else {
                friends[slot].pressed_frames--;
                rows[CHAT_LOBBY_ROW_PRESSED]->set_position(128, i * 40 + 32);
                BillboardDrawList::instance()->submit(rows[CHAT_LOBBY_ROW_PRESSED]);
            }
        }
    }
    pressed = 0;
    if (host_pressed_frames > 0) {
        host_pressed_frames--;
        pressed = 1;
    }
    BillboardDrawList::instance()->submit(host_button[pressed]);
}

void ChatLobby::vblank()
{
}

ChatLobbyResult ChatLobby::result_get()
{
    return result;
}

int ChatLobby::joined_friend_get()
{
    return joined_friend;
}

bool ChatLobby::update()
{
    int old_top;
    WifiTouchPhase touch;
    int i;
    int slot;
    u16 full;
    int j;
    int row_number;
    int k;

    switch (state) {
    case CHAT_LOBBY_STATE_OPEN:
        poll_index = 0;
        changed = 0;
        list_flags = 0;
        unk_A4 = -1;
        joined_friend = -1;
        first_row = 0;
        count = 0;
        host_pressed_frames = 0;
        state = CHAT_LOBBY_STATE_FIRST_POLL;
        break;
    case CHAT_LOBBY_STATE_FIRST_POLL:
        if (friend_poll(poll_index))
            changed = 1;
        poll_index++;
        /* One poll too many: the list state stops at the last friend. */
        if (poll_index > FRIEND_ROSTER_FRIENDS) {
            poll_index = 0;
            changed = 0;
            list_flags |= CHAT_LOBBY_LIST_SHOWN;
            rows_refresh();
            scene->return_button_visible_set(1);
            state = CHAT_LOBBY_STATE_ROWS_BUILD;
        }
        break;
    case CHAT_LOBBY_STATE_LIST:
        if (friend_poll(poll_index))
            changed = 1;
        poll_index++;
        if (poll_index >= FRIEND_ROSTER_FRIENDS)
            poll_index = 0;
        if (changed) {
            rows_refresh();
            state = CHAT_LOBBY_STATE_ROWS_BUILD;
            changed = 0;
            break;
        }
        if (count >= CHAT_LOBBY_ROWS) {
            list_flags &= ~(CHAT_LOBBY_UP_ARROW | CHAT_LOBBY_DOWN_ARROW);
            if (first_row != 0)
                list_flags |= CHAT_LOBBY_UP_ARROW;
            if (first_row + CHAT_LOBBY_ROWS < count)
                list_flags |= CHAT_LOBBY_DOWN_ARROW;
        }
        old_top = first_row;
        touch_hit();
        if (scene->touch_released(CHAT_LOBBY_KEY_RETURN)) {
            state = CHAT_LOBBY_STATE_QUIT_PROMPT;
            sound_play(SEQ_DECIDE, SOUND_VOICE_SE);
            break;
        }
        scroll_update();
        if (list_flags & CHAT_LOBBY_LIST_SHOWN) {
            touch = scene->touch_phase_get(CHAT_LOBBY_KEY_HOST_ROOM);
            if (touch == WIFI_TOUCH_HELD) {
                host_pressed_frames = CHAT_LOBBY_PRESSED_FRAMES;
            } else {
                host_pressed_frames = 0;
                if (touch == WIFI_TOUCH_RELEASED) {
                    state = CHAT_LOBBY_STATE_HOST;
                    sound_play(SEQ_DECIDE, SOUND_VOICE_SE);
                    break;
                }
            }
        }
        if (list_flags & CHAT_LOBBY_LIST_SHOWN) {
            for (i = 0; i < CHAT_LOBBY_ROWS; i++) {
                int slot = i + first_row;

                touch = scene->touch_phase_get(i);
                if (touch == WIFI_TOUCH_HELD) {
                    if (friends[slot].roster_index != -1)
                        friends[slot].pressed_frames = CHAT_LOBBY_PRESSED_FRAMES;
                    break;
                }
                friends[slot].pressed_frames = 0;
                if (touch == WIFI_TOUCH_RELEASED) {
                    if (friends[slot].roster_index != -1) {
                        if (friends[slot].member_count < WIFI_PLAYERS) { /* room left */
                            joined_friend = friends[slot].roster_index;
                            state = CHAT_LOBBY_STATE_JOIN;
                            sound_play(SEQ_DECIDE, SOUND_VOICE_SE);
                        } else {
                            sound_play(SEQ_WARNING, SOUND_VOICE_SE);
                        }
                    }
                    break;
                }
            }
        }
        if (old_top != first_row) {
            rows_refresh();
            state = CHAT_LOBBY_STATE_ROWS_BUILD;
        }
        break;
    case CHAT_LOBBY_STATE_ROWS_BUILD:
        if (!row_text_build())
            state = CHAT_LOBBY_STATE_LIST;
        break;
    case CHAT_LOBBY_STATE_QUIT_PROMPT:
        list_flags = 0;
        first_row = 0;
        unk_A4 = -1;
        joined_friend = -1;
        for (i = 0; i < CHAT_LOBBY_ROWS; i++) {
            if (row_text[i] != -1)
                scene->text_release(row_text[i]);
        }
        scene->message_create(MSG_BANK_WFC, MSG_WFC_DISCONNECT_PROMPT, 8, 8, 10, FONT_WINDOW);
        scene->choice_open(0);
        state = CHAT_LOBBY_STATE_QUIT_PROMPT_WAIT;
        break;
    case CHAT_LOBBY_STATE_QUIT_PROMPT_WAIT: {
        int choice = scene->choice_update();

        if (choice < 0)
            break;
        scene->window_text_clear();
        scene->choice_hide();
        scene->return_button_visible_set(0);
        if (choice == WIFI_KEY_YES)
            state = CHAT_LOBBY_STATE_QUIT;
        else
            state = CHAT_LOBBY_STATE_OPEN;
        break;
    }
    case CHAT_LOBBY_STATE_JOIN: {
        char text[52];

        MessageManager::instance()->copy_text(MSG_BANK_LABELS, MSG_LABEL_CONNECTING, text, 52);
        scene->window_text_set(text, 8, 8, 20, FONT_WINDOW);
        wifi_room_join_begin((u8)joined_friend_get());
        list_flags = 0;
        scene->return_button_visible_set(0);
        for (i = 0; i < CHAT_LOBBY_ROWS; i++) {
            if (row_text[i] != -1)
                scene->text_release(row_text[i]);
        }
        state = CHAT_LOBBY_STATE_JOIN_WAIT;
        break;
    }
    case CHAT_LOBBY_STATE_JOIN_WAIT: {
        WifiState status = wifi_state_get();

        if (status == WIFI_STATE_MATCHED) {
            scene->window_text_clear();
            state = CHAT_LOBBY_STATE_MATCHED;
        } else if (status == WIFI_STATE_LOGGED_IN) {
            scene->window_text_clear();
            state = CHAT_LOBBY_STATE_NO_RESPONSE;
        }
        break;
    }
    case CHAT_LOBBY_STATE_NO_RESPONSE: {
        char text[70];

        MessageManager::instance()->copy_text(MSG_BANK_LABELS, MSG_LABEL_NO_RESPONSE, text, 70);
        scene->window_text_set(text, 8, 8, 20, FONT_WINDOW);
        scene->choice_open(1);
        state = CHAT_LOBBY_STATE_NO_RESPONSE_WAIT;
        break;
    }
    case CHAT_LOBBY_STATE_NO_RESPONSE_WAIT:
        if (scene->choice_update() < 0)
            break;
        scene->window_text_clear();
        scene->choice_hide();
        scene->return_button_visible_set(1);
        state = CHAT_LOBBY_STATE_OPEN;
        break;
    case CHAT_LOBBY_STATE_MATCHED:
        result = CHAT_LOBBY_MATCHED;
        break;
    case CHAT_LOBBY_STATE_HOST:
        wifi_room_host_begin();
        state = CHAT_LOBBY_STATE_HOST_DONE;
        break;
    case CHAT_LOBBY_STATE_HOST_DONE:
        result = CHAT_LOBBY_HOSTING;
        break;
    case CHAT_LOBBY_STATE_QUIT:
        result = CHAT_LOBBY_QUIT;
        break;
    case CHAT_LOBBY_STATE_ERROR:
        result = CHAT_LOBBY_ERROR;
        break;
    }
    if (wifi_state_get() == WIFI_STATE_ERROR) {
        scene->window_text_clear();
        scene->choice_hide();
        state = CHAT_LOBBY_STATE_ERROR;
    }
    if (list_flags & CHAT_LOBBY_UP_ARROW) {
        int pressed = 0;

        if (arrow_pressed_frames[0] > 0) {
            arrow_pressed_frames[0]--;
            pressed = 1;
        }
        arrows[0]->sequence_set(pressed);
        WidgetList::instance()->add(arrows[0]);
    }
    if (list_flags & CHAT_LOBBY_DOWN_ARROW) {
        int pressed = 0;

        if (arrow_pressed_frames[1] > 0) {
            arrow_pressed_frames[1]--;
            pressed = 1;
        }
        arrows[1]->sequence_set(pressed + CHAT_LOBBY_ARROW_LOOKS);
        WidgetList::instance()->add(arrows[1]);
    }
    if (list_flags & CHAT_LOBBY_LIST_SHOWN) {
        for (k = 0; k < CHAT_LOBBY_ROWS; k++) {
            slot = first_row + k;
            if (friends[slot].roster_index != -1) {
                full = 0;
                if (friends[slot].member_count == WIFI_PLAYERS)
                    full = 1;
                for (j = 0; j < friends[slot].member_count; j++) {
                    member_faces[k][j]->sequence_set(full);
                    WidgetList::instance()->add(member_faces[k][j]);
                }
                row_number = slot + 1;
                digits[k][0]->sequence_set(row_number / 10);
                digits[k][1]->sequence_set(row_number % 10);
                for (j = 0; j < CHAT_LOBBY_NUMBER_DIGITS; j++)
                    WidgetList::instance()->add(digits[k][j]);
                WidgetList::instance()->add(house_icons[k]);
            }
        }
        WidgetList::instance()->add(house_icons[CHAT_LOBBY_ICON_HOST_ROOM]);
    }
    return true;
}

/* Rebuild the three row names, one a frame. */
void ChatLobby::rows_refresh()
{
    rows_left = CHAT_LOBBY_ROWS;
}

/* Rebuild the next row name; 0 when none was left. */
bool ChatLobby::row_text_build()
{
    int row;
    int slot;

    if (rows_left == 0)
        return false;
    row = CHAT_LOBBY_ROWS - rows_left;
    if (row_text[row] != -1)
        scene->text_release(row_text[row]);
    slot = row + first_row;
    if (friends[slot].roster_index != -1)
        row_text[row] =
            scene->text_create(FriendRoster::instance()->friend_name_at(friends[slot].roster_index),
                               48, row * 40 + 24, 2, FONT_MENU_WHITE);
    rows_left--;
    return true;
}

/* The scroll arrows (held: repeat every 9 frames). */
void ChatLobby::scroll_update()
{
    scroll = CHAT_LOBBY_KEY_NONE;
    if (list_flags & CHAT_LOBBY_UP_ARROW) {
        switch (scene->touch_phase_get(CHAT_LOBBY_KEY_UP_ARROW)) {
        case WIFI_TOUCH_HELD:
            if (repeat_frames > 0) {
                repeat_frames--;
                break;
            }
        case WIFI_TOUCH_DOWN:
            repeat_frames = CHAT_LOBBY_SCROLL_REPEAT;
            scroll = CHAT_LOBBY_KEY_UP_ARROW;
            arrow_pressed_frames[0] = CHAT_LOBBY_ARROW_PRESSED_FRAMES;
            break;
        default:
            arrow_pressed_frames[0] = 0;
            break;
        }
    }
    if (list_flags & CHAT_LOBBY_DOWN_ARROW) {
        switch (scene->touch_phase_get(CHAT_LOBBY_KEY_DOWN_ARROW)) {
        case WIFI_TOUCH_HELD:
            if (repeat_frames > 0) {
                repeat_frames--;
                break;
            }
        case WIFI_TOUCH_DOWN:
            repeat_frames = CHAT_LOBBY_SCROLL_REPEAT;
            scroll = CHAT_LOBBY_KEY_DOWN_ARROW;
            arrow_pressed_frames[1] = CHAT_LOBBY_ARROW_PRESSED_FRAMES;
            break;
        default:
            arrow_pressed_frames[1] = 0;
            break;
        }
    }
    switch (scroll) {
    case CHAT_LOBBY_KEY_UP_ARROW:
        if (first_row > 0)
            first_row--;
        sound_play(SEQ_CURSOR_MOVE, SOUND_VOICE_SE);
        break;
    case CHAT_LOBBY_KEY_DOWN_ARROW:
        if (first_row + CHAT_LOBBY_ROWS < count)
            first_row++;
        sound_play(SEQ_CURSOR_MOVE, SOUND_VOICE_SE);
        break;
    }
}

/* The touched key (CHAT_LOBBY_KEY_MISS: a touch on none). */
int ChatLobby::touch_hit()
{
    int hit = scene->touch_hit(s_rects[0], CHAT_LOBBY_KEY_ROW_0, CHAT_LOBBY_KEY_MISS + 1);

    if (hit == WIFI_TOUCH_HIT_MISS)
        return CHAT_LOBBY_KEY_MISS;
    return hit;
}

/* Read roster index `index`'s online status into the list; 1 when the list changed. */
bool ChatLobby::friend_poll(int index)
{
    bool changed = false;
    char *name = new ("ChatLobby.cpp(1042)") char[DWC_GS_STATUS_STRING_LEN];
    int found;
    int i;
    int j;

    if (DWC_IsValidFriendData(FriendRoster::instance()->friend_data_at(index)) != 0) {
        const WifiFriendStatus *status = wifi_friend_status(index, name);

        found = -1;
        for (i = 0; i < FRIEND_ROSTER_FRIENDS; i++) {
            if (index == friends[i].roster_index)
                found = i;
        }
        if (status->status == DWC_STATUS_MATCH_SC_SV) { /* hosting a room */
            if (found == -1) {
                for (j = 0; j < FRIEND_ROSTER_FRIENDS; j++) {
                    if (friends[j].roster_index == -1) {
                        found = j;
                        changed = true;
                        break;
                    }
                }
            }
            friends[found].roster_index = index;
            if (status->num_entry != friends[found].member_count) {
                friends[found].member_count = status->num_entry;
                changed = true;
            }
        } else if (found != -1) {
            friends[found].roster_index = -1;
            friends[found].member_count = 0;
            friends[found].pressed_frames = 0;
            for (i = found; i < FRIEND_ROSTER_FRIENDS - 1; i++) {
                friends[i].roster_index = friends[i + 1].roster_index;
                friends[i].member_count = friends[i + 1].member_count;
                friends[i].pressed_frames = 0;
                friends[i + 1].roster_index = -1;
                friends[i + 1].member_count = 0;
                friends[i + 1].pressed_frames = 0;
            }
            changed = true;
        }
        if (strlen(name) == WIFI_STATUS_TEXT_LEN) {
            FriendFace sex = FRIEND_FACE_UNKNOWN;

            if (name[0] == 'm' && name[1] == 'a')
                sex = FRIEND_FACE_MALE;
            if (name[0] == 'f' && name[1] == 'e')
                sex = FRIEND_FACE_FEMALE;
            FriendRoster::instance()->friend_face_set(index, sex);
        }
    }
    if (changed) {
        int k;

        count = 0;
        for (k = 0; k < FRIEND_ROSTER_FRIENDS; k++) {
            if (friends[k].roster_index != -1)
                count++;
        }
        {
            int poll_count = count > CHAT_LOBBY_ROWS ? count : CHAT_LOBBY_ROWS;

            if (first_row + CHAT_LOBBY_ROWS >= count)
                first_row = poll_count - CHAT_LOBBY_ROWS;
        }
    }
    delete[] name;
    return changed;
}
