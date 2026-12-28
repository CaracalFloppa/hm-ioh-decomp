/* Friendcode.hpp: the Wi-Fi mode's friend-code entry screen.
 *
 * The WifiGame scene creates it and reads the entered code back through code_get. A keypad of
 * ten digits, backspace and clear with OK and cancel buttons; the twelve digits show as three
 * groups of four full-width digits, each group a text slot of the scene. OK checks the code
 * (FriendRoster::friend_code_check) and shows its error message, or ends the screen with
 * WIFI_FRIENDCODE_ENTERED: WifiGame asks for the friend's names and adds the friend. Cancel ends
 * it with WIFI_FRIENDCODE_CANCELLED. */
#ifndef IOH_FRIENDCODE_H
#define IOH_FRIENDCODE_H

#include "common/types.h"

#include "system/filesystem/xbb_file.hpp"
#include "system/objects/object_node.hpp"
#include "system/sprite/cell.hpp"
#include "system/sprite/sprite_types.hpp"

/* The frame counter bit the length cursor shows on: 4 frames on, 4 off. */
#define FRIENDCODE_CURSOR_BLINK 0x04

/* A friend code: twelve digits, shown as three groups of four (full-width Shift-JIS digits). */
#define FRIENDCODE_DIGITS 12
#define FRIENDCODE_GROUPS 3
#define FRIENDCODE_GROUP_DIGITS 4

/* Friendcode::sprites. */
enum FriendcodeSprite {
    FRIENDCODE_SPRITE_OK,
    FRIENDCODE_SPRITE_OK_PRESSED,
    FRIENDCODE_SPRITE_CANCEL,
    FRIENDCODE_SPRITE_CANCEL_PRESSED,
    FRIENDCODE_SPRITE_CURSOR,        /* the length cursor, after the last digit */
    FRIENDCODE_SPRITE_KEY_HIGHLIGHT, /* over the key just pressed */
    FRIENDCODE_SPRITE_ERROR,         /* the error message's frame */
    FRIENDCODE_SPRITE_COUNT,
};

struct WifiGame;

/* Friendcode's touch keys (s_key_rects, WifiGame::touch_hit): a digit key's number is its digit. */
enum FriendcodeKey {
    FRIENDCODE_KEY_0,
    FRIENDCODE_KEY_9 = 9,
    FRIENDCODE_KEY_BACKSPACE,
    FRIENDCODE_KEY_CLEAR,
    FRIENDCODE_KEY_OK,
    FRIENDCODE_KEY_CANCEL,
    FRIENDCODE_KEY_COUNT,
};

/* Friendcode::state: update's state machine. */
enum FriendcodeState {
    FRIENDCODE_STATE_START,
    FRIENDCODE_STATE_ENTRY,    /* the keys and the two buttons */
    FRIENDCODE_STATE_KEY,      /* the pressed key's digit, backspace or clear */
    FRIENDCODE_STATE_KEY_WAIT, /* wait for the key's highlight to go; nothing enters it */
    FRIENDCODE_STATE_BUTTON, /* OK or cancel, shown pressed for a few frames: OK checks the code */
    FRIENDCODE_STATE_ERROR,  /* the check's error message, until a tap */
    FRIENDCODE_STATE_REGISTERED, /* end: WIFI_FRIENDCODE_ENTERED */
    FRIENDCODE_STATE_CANCELLED,  /* end: WIFI_FRIENDCODE_CANCELLED */
};

/* Friendcode::error: the check's error message (MSG_LABEL_FRIEND_CODE_NOTES + error). */
enum FriendcodeError {
    FRIENDCODE_ERROR_INVALID,  /* FRIEND_REGISTER_INVALID */
    FRIENDCODE_ERROR_LISTED,   /* FRIEND_REGISTER_LISTED */
    FRIENDCODE_ERROR_OWN_CODE, /* FRIEND_REGISTER_OWN_CODE */
};

struct Friendcode : ObjectNode {
    Friendcode(WifiGame *scene);
    virtual ~Friendcode();
    virtual bool update();
    virtual void render();
    virtual void vblank(); /* none */

    u8 *code_get();  /* the entered digits (WifiGame copies them) */
    int touch_hit(); /* the key under the stylus, -1 none */
    void groups_build();
    void message_show(FriendcodeError error);

    int state;                         /* FriendcodeState */
    int frames;                        /* render counter: the length cursor blinks */
    int length;                        /* digits entered, 0..12 */
    int highlight_frames;              /* frames the pressed-key highlight stays */
    int pressed_frames;                /* frames until a pressed button acts */
    int pressed[2];                    /* OK, cancel shown pressed */
    int key;                           /* FriendcodeKey touched, WIFI_TOUCH_HIT_NONE none */
    char groups[FRIENDCODE_GROUPS][9]; /* four full-width digits each */
    u8 code[FRIENDCODE_DIGITS + 1];    /* '0'..'9', 0 = not entered */
    FriendcodeError error;
    int group_text[FRIENDCODE_GROUPS]; /* the scene's text slots of the groups, -1 none */
    int message_text;                  /* the error message's text slot, -1 none */
    WifiGame *scene;
    XbbTable *gfx_table; /* the pictures in gfx, by name */
    u8 *gfx;             /* rom/console/friendcode_Eng.bin */
    CellSprite *background;
    CellSprite *sprites[FRIENDCODE_SPRITE_COUNT]; /* FriendcodeSprite */
    Cell *key_cursor;                             /* the animated cursor over a pressed key */
    u32 unk_A0;                                   /* no code touches it */
};

IOH_CHECK_OFFSET(Friendcode, state, 0x14);
IOH_CHECK_OFFSET(Friendcode, key, 0x30);
IOH_CHECK_OFFSET(Friendcode, groups, 0x34);
IOH_CHECK_OFFSET(Friendcode, code, 0x4F);
IOH_CHECK_OFFSET(Friendcode, error, 0x5C);
IOH_CHECK_OFFSET(Friendcode, scene, 0x70);
IOH_CHECK_OFFSET(Friendcode, sprites, 0x80);
IOH_CHECK_OFFSET(Friendcode, key_cursor, 0x9C);
IOH_CHECK_SIZE(Friendcode, 0xA4);

#endif /* IOH_FRIENDCODE_H */
