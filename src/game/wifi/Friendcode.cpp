/* Friendcode.cpp: the Wi-Fi mode's friend-code entry screen: a keypad of ten digits, backspace and
 * clear with OK and cancel buttons over rom/console/friendcode_Eng.bin; the twelve digits show as
 * three groups of four full-width digits in the WifiGame scene's text slots, and OK checks the code
 * against the friend roster. The class is in game/wifi/Friendcode.hpp. */
#include "system/filesystem/File.hpp"
#include "game/wifi/Friendcode.hpp"

#include "common/heap.h"
#include "common/language.hpp"
#include "common/message_ids.hpp"
#include "common/sound_labels.hpp"

#include "game/wifi/friend_roster.hpp"
#include "game/wifi/WifiGame.hpp"

#include "system/input/input.hpp"
#include "system/render/widget_list.hpp"
#include "system/sound/sound.hpp"
#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/cell.hpp"
#include "system/sprite/sprite.hpp"
#include "system/text/Font.hpp"
#include "system/text/MessageManager.hpp"
#include "system/text/sjis.hpp"

// --------------------
// CONSTANTS
// --------------------

#define FRIENDCODE_BUTTON_HOLD_FRAMES 4 /* OK or cancel shows pressed this long before it acts */
#define FRIENDCODE_KEY_FLASH_FRAMES 24  /* the pressed key's highlight and cursor */
#define FRIENDCODE_HIGHLIGHT_ALPHA 16 /* the key highlight's translucency (of CELL_ALPHA_OPAQUE) */
#define DIGIT_SPACE 10                /* groups_build's digits: the full-width space after 0..9 */

// --------------------
// DATA
// --------------------

/* Each sprite's tiles: the file's name, then the name it is cached under. */
static const char *s_sprite_tiles[FRIENDCODE_SPRITE_COUNT][2] = {
    /* FRIENDCODE_SPRITE_OK */ {"communication_code_input_ok00.NCBR", "com_code_in_ok00.NCBR"},
    /* FRIENDCODE_SPRITE_OK_PRESSED */
    {"communication_code_input_ok01.NCBR", "com_code_in_ok01.NCBR"},
    /* FRIENDCODE_SPRITE_CANCEL */
    {"communication_code_input_cancel00.NCBR", "com_code_in_can00.NCBR"},
    /* FRIENDCODE_SPRITE_CANCEL_PRESSED */
    {"communication_code_input_cancel01.NCBR", "com_code_in_can01.NCBR"},
    /* FRIENDCODE_SPRITE_CURSOR */
    {"communication_code_input_cursor00.NCBR", "com_code_in_cur00.NCBR"},
    /* FRIENDCODE_SPRITE_KEY_HIGHLIGHT */
    {"communication_code_input_cursor01.NCBR", "com_code_in_cur01.NCBR"},
    /* FRIENDCODE_SPRITE_ERROR */ {"com_code_error.NCBR", "com_code_error.NCBR"},
};
static const u8 s_sprite_pos[FRIENDCODE_SPRITE_COUNT][2] = {
    /* FRIENDCODE_SPRITE_OK */ {88, 168},
    /* FRIENDCODE_SPRITE_OK_PRESSED */ {88, 168},
    /* FRIENDCODE_SPRITE_CANCEL */ {168, 168},
    /* FRIENDCODE_SPRITE_CANCEL_PRESSED */ {168, 168},
    /* FRIENDCODE_SPRITE_CURSOR */ {121, 68},
    /* FRIENDCODE_SPRITE_KEY_HIGHLIGHT */ {128, 120},
    /* FRIENDCODE_SPRITE_ERROR */ {128, 108},
};
/* x, y, w, h: the digits 0..9, backspace, clear, OK, cancel. */
static const short s_key_rects[FRIENDCODE_KEY_COUNT][WIFI_RECT_FIELDS] = {
    /* FRIENDCODE_KEY_0 */ {80, 128, 32, 16},
    /* FRIENDCODE_KEY_0 + 1 */ {80, 112, 32, 16},
    /* FRIENDCODE_KEY_0 + 2 */ {112, 112, 32, 16},
    /* FRIENDCODE_KEY_0 + 3 */ {144, 112, 32, 16},
    /* FRIENDCODE_KEY_0 + 4 */ {80, 96, 32, 16},
    /* FRIENDCODE_KEY_0 + 5 */ {112, 96, 32, 16},
    /* FRIENDCODE_KEY_0 + 6 */ {144, 96, 32, 16},
    /* FRIENDCODE_KEY_0 + 7 */ {80, 80, 32, 16},
    /* FRIENDCODE_KEY_0 + 8 */ {112, 80, 32, 16},
    /* FRIENDCODE_KEY_9 */ {144, 80, 32, 16},
    /* FRIENDCODE_KEY_BACKSPACE */ {112, 128, 32, 16},
    /* FRIENDCODE_KEY_CLEAR */ {144, 128, 32, 16},
    /* FRIENDCODE_KEY_OK */ {60, 160, 56, 16},
    /* FRIENDCODE_KEY_CANCEL */ {140, 160, 56, 16},
};
static const char *const s_paths[LANGUAGE_COUNT] = {
    /* LANGUAGE_ENGLISH */ "rom/console/friendcode_Eng.bin",
    /* LANGUAGE_FRENCH */ "rom/console/friendcode_Fre.bin",
    /* LANGUAGE_GERMAN */ "rom/console/friendcode_Ger.bin",
    /* LANGUAGE_ITALIAN */ "rom/console/friendcode_Ita.bin",
    /* LANGUAGE_SPANISH */ "rom/console/friendcode_Spa.bin",
};

// --------------------
// FUNCTIONS
// --------------------

/* Load the console .bin, build the background, the seven sprites and the key cursor,
 * clear the code. */
Friendcode::Friendcode(WifiGame *scene)
{
    int i;

    this->scene = scene;
    {
        File file;

        file.open(s_paths[LANGUAGE_ENGLISH]);
        gfx = new ("Friendcode.cpp(210)") u8[file.length()];
        file.read(file.length(), gfx);
        file.close();
        gfx_table = new ("Friendcode.cpp(214)") XbbTable(gfx);
    }
    background =
        sprite_create_screen_named(gfx_table->data_by_name("communication_code_input00.NCBR"),
                                   gfx_table->data_by_name("communication_code_input.NCLR"), 128,
                                   128, "com_code_input00.NCBR", "com_code_in.NCLR", 0, 1);
    background->set_depth(1);
    key_cursor = cell_create_data_animated(
        gfx_table->data_by_name("com_code_input_cursor02.NCBR"),
        gfx_table->data_by_name("communication_code_input.NCLR"),
        gfx_table->data_by_name("com_code_input_cursol02.NCER"),
        gfx_table->data_by_name("com_code_input_cursol02.NANR"), "com_code_input_cursor02.NCBR",
        "com_code_in.NCLR", "com_code_input_cursol02.NCER", "com_code_input_cursol02.NANR", 0, 240);
    key_cursor->set_depth(2);
    key_cursor->sequence_set(0);
    for (i = 0; i < ARRAY_COUNT(sprites); i++) {
        sprites[i] = sprite_create_screen_named(
            gfx_table->data_by_name(s_sprite_tiles[i][0]),
            gfx_table->data_by_name("communication_code_input.NCLR"), s_sprite_pos[i][0],
            s_sprite_pos[i][1], s_sprite_tiles[i][1], "com_code_in.NCLR", 0, 1);
        sprites[i]->set_depth(2);
    }
    sprites[FRIENDCODE_SPRITE_ERROR]->set_depth(10);
    sprites[FRIENDCODE_SPRITE_KEY_HIGHLIGHT]->rect.alpha = FRIENDCODE_HIGHLIGHT_ALPHA;
    length = 0;
    sprites[FRIENDCODE_SPRITE_CURSOR]->rect.x = length * 16 + 40;
    error = FRIENDCODE_ERROR_INVALID;
    message_text = -1;
    for (i = 0; i < FRIENDCODE_DIGITS; i++)
        code[i] = 0;
    for (i = 0; i < ARRAY_COUNT(group_text); i++)
        group_text[i] = -1;
    groups_build();
    pressed[1] = 0;
    pressed[0] = 0;
    highlight_frames = 0;
    frames = 0;
    state = FRIENDCODE_STATE_START;
}

/* The sprites, the cursor, the text slots, the table and the .bin. */
Friendcode::~Friendcode()
{
    int i;

    CellSprite::destroy(background);
    Cell::release(key_cursor, 1);
    for (i = 0; i < FRIENDCODE_SPRITE_ERROR; i++)
        CellSprite::destroy(sprites[i]);
    /* BUG: the error frame's sprite is not destroyed, so each visit to this screen leaves one
     * sprite in the heap. */
    for (i = 0; i < ARRAY_COUNT(group_text); i++) {
        if (group_text[i] != -1)
            scene->text_release(group_text[i]);
    }
    if (message_text != -1)
        scene->text_release(message_text);
    delete gfx_table;
    delete[] gfx;
}

u8 *Friendcode::code_get()
{
    return code;
}

/* The background, the two buttons, the blinking length cursor, the key highlight
 * and the error frame. */
void Friendcode::render()
{
    frames++;
    BillboardDrawList::instance()->submit(background);
    BillboardDrawList::instance()->submit(sprites[pressed[0] + FRIENDCODE_SPRITE_OK]);
    BillboardDrawList::instance()->submit(sprites[pressed[1] + FRIENDCODE_SPRITE_CANCEL]);
    if (frames & FRIENDCODE_CURSOR_BLINK)
        BillboardDrawList::instance()->submit(sprites[FRIENDCODE_SPRITE_CURSOR]);
    if (highlight_frames > 0)
        BillboardDrawList::instance()->submit(sprites[FRIENDCODE_SPRITE_KEY_HIGHLIGHT]);
    if (state == FRIENDCODE_STATE_ERROR)
        BillboardDrawList::instance()->submit(sprites[FRIENDCODE_SPRITE_ERROR]);
}

void Friendcode::vblank()
{
}

bool Friendcode::update()
{
    WifiTouchPhase touch;
    int registered;

    switch (state) {
    case FRIENDCODE_STATE_START:
        state = FRIENDCODE_STATE_ENTRY;
        break;
    case FRIENDCODE_STATE_ENTRY:
        key = touch_hit();
        touch = scene->touch_phase_get(FRIENDCODE_KEY_OK);
        if (touch == WIFI_TOUCH_HELD) {
            pressed[0] = 1;
            key = WIFI_TOUCH_HIT_NONE;
        } else {
            pressed[0] = 0;
            if (touch == WIFI_TOUCH_RELEASED) {
                if (length < FRIENDCODE_DIGITS) {
                    sound_play(SEQ_WARNING, SOUND_VOICE_SE);
                    state = FRIENDCODE_STATE_ENTRY;
                    break;
                }
                key = FRIENDCODE_KEY_OK;
                pressed_frames = FRIENDCODE_BUTTON_HOLD_FRAMES;
                pressed[0] = 1;
                state = FRIENDCODE_STATE_BUTTON;
                break;
            }
        }
        touch = scene->touch_phase_get(FRIENDCODE_KEY_CANCEL);
        if (touch == WIFI_TOUCH_HELD) {
            pressed[1] = 1;
            key = WIFI_TOUCH_HIT_NONE;
        } else {
            pressed[1] = 0;
            if (touch == WIFI_TOUCH_RELEASED) {
                key = FRIENDCODE_KEY_CANCEL;
                pressed_frames = FRIENDCODE_BUTTON_HOLD_FRAMES;
                pressed[key - FRIENDCODE_KEY_OK] = 1;
                state = FRIENDCODE_STATE_BUTTON;
                break;
            }
        }
        if (key >= FRIENDCODE_KEY_0 && key < FRIENDCODE_KEY_OK) {
            if (scene->touch_phase_get(key) == WIFI_TOUCH_DOWN)
                state = FRIENDCODE_STATE_KEY;
        }
        break;
    case FRIENDCODE_STATE_KEY:
        switch (key) {
        case FRIENDCODE_KEY_BACKSPACE:
            if (length > 0)
                length--;
            code[length] = 0;
            break;
        case FRIENDCODE_KEY_CLEAR: {
            int i;
            length = 0;
            for (i = 0; i < FRIENDCODE_DIGITS; i++)
                code[i] = 0;
            break;
        }
        default:
            if (length == FRIENDCODE_DIGITS)
                length--;
            code[length] = key - FRIENDCODE_KEY_0 + '0';
            if (length < FRIENDCODE_DIGITS)
                length++;
            break;
        }
        sound_play(SEQ_TOUCH, SOUND_VOICE_SE);
        highlight_frames = FRIENDCODE_KEY_FLASH_FRAMES;
        sprites[FRIENDCODE_SPRITE_KEY_HIGHLIGHT]->rect.x = s_key_rects[key][WIFI_RECT_X] + 16;
        sprites[FRIENDCODE_SPRITE_KEY_HIGHLIGHT]->rect.y = s_key_rects[key][WIFI_RECT_Y] + 8;
        {
            int entry_digit = length;
            if (entry_digit > FRIENDCODE_DIGITS - 1)
                entry_digit = FRIENDCODE_DIGITS - 1;
            sprites[FRIENDCODE_SPRITE_CURSOR]->rect.x = entry_digit * 16 + 40;
        }
        key_cursor->sequence_set(0);
        key_cursor->start_animation();
        key_cursor->set_position((short)(s_key_rects[key][WIFI_RECT_X] - 8),
                                 (short)(s_key_rects[key][WIFI_RECT_Y] - 8));
        groups_build();
        state = FRIENDCODE_STATE_ENTRY;
        break;
    case FRIENDCODE_STATE_KEY_WAIT: /* nothing enters it */
        if (highlight_frames == 0)
            state = FRIENDCODE_STATE_ENTRY;
        break;
    case FRIENDCODE_STATE_BUTTON:
        if (--pressed_frames == 1) {
            pressed[key - FRIENDCODE_KEY_OK] = 0;
            if (key == FRIENDCODE_KEY_OK) {
                registered = FriendRoster::instance()->friend_code_check((const char *)code);
                if (registered < 0) {
                    if (registered == FRIEND_REGISTER_INVALID)
                        error = FRIENDCODE_ERROR_INVALID;
                    else if (registered == FRIEND_REGISTER_LISTED)
                        error = FRIENDCODE_ERROR_LISTED;
                    else
                        error = FRIENDCODE_ERROR_OWN_CODE;
                    message_show(error);
                    sound_play(SEQ_WARNING, SOUND_VOICE_SE);
                    state = FRIENDCODE_STATE_ERROR;
                } else {
                    sound_play(SEQ_DECIDE, SOUND_VOICE_SE);
                    state = FRIENDCODE_STATE_REGISTERED;
                }
            } else {
                sound_play(SEQ_DECIDE, SOUND_VOICE_SE);
                state = FRIENDCODE_STATE_CANCELLED;
            }
        }
        break;
    case FRIENDCODE_STATE_ERROR:
        if (g_touch_flags & TOUCH_RELEASED) {
            scene->text_release(message_text);
            message_text = -1;
            state = FRIENDCODE_STATE_ENTRY;
        }
        break;
    case FRIENDCODE_STATE_REGISTERED:
        scene->friendcode_result_set(WIFI_FRIENDCODE_ENTERED);
        break;
    case FRIENDCODE_STATE_CANCELLED:
        scene->friendcode_result_set(WIFI_FRIENDCODE_CANCELLED);
        break;
    }
    if (highlight_frames > 0) {
        highlight_frames--;
        WidgetList::instance()->add(key_cursor);
    }
    return true;
}

int Friendcode::touch_hit()
{
    return scene->touch_hit(s_key_rects[0], FRIENDCODE_KEY_0, FRIENDCODE_KEY_COUNT);
}

/* The code as three groups of four full-width digits (a full-width space for a digit
 * not entered), each put in a fresh text slot of the scene. */
void Friendcode::groups_build()
{
    char digits[] =
        "\x82\x4f\x82\x50\x82\x51\x82\x52\x82\x53\x82\x54\x82\x55\x82\x56\x82\x57\x82\x58\x81\x40";
    int i;
    int j;

    for (i = 0; i < ARRAY_COUNT(group_text); i++) {
        for (j = 0; j < FRIENDCODE_GROUP_DIGITS; j++) {
            int character = code[i * FRIENDCODE_GROUP_DIGITS + j];
            int index = character != 0 ? character - '0' : DIGIT_SPACE;
            groups[i][j * SJIS_CHAR_BYTES] = digits[index * SJIS_CHAR_BYTES];
            groups[i][j * SJIS_CHAR_BYTES + 1] = digits[index * SJIS_CHAR_BYTES + 1];
        }
        groups[i][FRIENDCODE_GROUP_DIGITS * SJIS_CHAR_BYTES] = 0;
        scene->text_release(group_text[i]);
        group_text[i] = scene->text_create(groups[i], i * 64 + 32, 48, 10, FONT_MENU_WHITE);
    }
}

/* The error message for `error`. */
void Friendcode::message_show(FriendcodeError error)
{
    char text[32];

    MessageManager::instance()->copy_text(MSG_BANK_LABELS, error + MSG_LABEL_FRIEND_CODE_NOTES,
                                          text, 32);
    message_text = scene->text_create(text, 16, 92, 20, FONT_MENU_WHITE);
}
