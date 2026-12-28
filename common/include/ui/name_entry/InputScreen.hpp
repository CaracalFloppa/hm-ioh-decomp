/* InputScreen.hpp: the name / text entry screen. */
#ifndef IOH_INPUTSCREEN_HPP
#define IOH_INPUTSCREEN_HPP

#include "common/types.h"

#include "system/filesystem/xbb_file.hpp"
#include "system/input/TouchManager.hpp"
#include "system/objects/object_node.hpp"

struct Font; /* system/text/Font.hpp defines it with virtual functions; a pointer is enough here. */
struct InputScreenBg;
struct InputScreenOk;
struct InputScreenDisp;
struct InputScreenKeyboard;
struct SubNameBirth;

/* InputScreen::state. */
enum InputScreenState {
    INPUT_SCREEN_ENTRY,      /* taking keys */
    INPUT_SCREEN_DONE,       /* the entry is accepted (is_done) */
    INPUT_SCREEN_CONFIRMING, /* released on OK: a wait of INPUT_SCREEN_CONFIRM_FRAMES */
};
#define INPUT_SCREEN_CONFIRM_FRAMES 10

/* InputScreen's modes (InputScreen::mode): what is named, by the caption InputScreenDisp shows
 * (MSG_LABEL_NAME_CAPTION ..). The first five and the Wi-Fi friend's two show the player's
 * portrait, the animals' modes the animal's (SubNameBirth). SceneRequest::screen_create opens modes
 * 0..12 and the test; WifiGame the player's name and a new friend's two names. */
enum InputScreenMode {
    INPUT_MODE_NAME,
    INPUT_MODE_NICKNAME, /* the spouse's name for the player */
    INPUT_MODE_CHILD_NAME,
    INPUT_MODE_ISLAND_NAME,
    INPUT_MODE_RANCH_NAME,
    INPUT_MODE_DOG_NAME,
    INPUT_MODE_HORSE_NAME,
    INPUT_MODE_CHICK_NAME,
    INPUT_MODE_CHICKEN_NAME,
    INPUT_MODE_CALF_NAME,
    INPUT_MODE_COW_NAME,
    INPUT_MODE_LAMB_NAME,
    INPUT_MODE_SHEEP_NAME,
    INPUT_MODE_FRIEND_NAME,       /* WifiGame: a friend added by code */
    INPUT_MODE_FRIEND_RANCH_NAME, /* and the friend's ranch */
    INPUT_MODE_TEST,              /* "test test test", 14 characters */
};

/* The name / text entry screen: an ObjectNode.
 * SceneRequest::screen_create builds it in a pool block with what it asks for (InputScreenMode).
 *
 * Per-frame: update() advances the TouchManager, the display and the keyboard, updates the OK
 * button, then counts the wait after OK down. */
struct InputScreen : ObjectNode {
    InputScreen(u8 mode); /* `new (pool)` by SceneRequest::screen_create */
    virtual ~InputScreen();
    virtual bool update(); /* returns 1 */
    virtual void render();
    void confirm(); /* the OK button */
    void restart(); /* back to entry */
    char *name_get();
    TouchManager *touch_get();
    bool is_done();
    u8 mode_get();
    struct InputScreenDisp *display_get();
    struct Font *font_get();
    XbbTable *gfx_table_get();

    u8 mode;          /* InputScreenMode */
    u8 state;         /* an InputScreenState */
    u8 confirm_timer; /* confirm countdown (INPUT_SCREEN_CONFIRM_FRAMES) */
    InputScreenBg *bg;
    struct InputScreenDisp *display;
    InputScreenKeyboard *keyboard;
    InputScreenOk *ok;
    TouchManager *touch;
    XbbTable *gfx_table; /* InputScreen_US.bin's table */
    struct Font *font;
    u8 *gfx; /* InputScreen_US.bin */
    struct SubNameBirth
        *sub_name_birth; /* the upper screen, pool g_object_manager.pool[POOL_SUB_NAME_BIRTH] */
};

IOH_CHECK_OFFSET(InputScreen, mode, 0x11);
IOH_CHECK_OFFSET(InputScreen, state, 0x12);
IOH_CHECK_OFFSET(InputScreen, confirm_timer, 0x13);
IOH_CHECK_OFFSET(InputScreen, bg, 0x14);
IOH_CHECK_OFFSET(InputScreen, display, 0x18);
IOH_CHECK_OFFSET(InputScreen, keyboard, 0x1C);
IOH_CHECK_OFFSET(InputScreen, ok, 0x20);
IOH_CHECK_OFFSET(InputScreen, touch, 0x24);
IOH_CHECK_OFFSET(InputScreen, gfx_table, 0x28);
IOH_CHECK_OFFSET(InputScreen, font, 0x2C);
IOH_CHECK_OFFSET(InputScreen, gfx, 0x30);
IOH_CHECK_OFFSET(InputScreen, sub_name_birth, 0x34);
IOH_CHECK_SIZE(InputScreen, 0x38);

#endif
