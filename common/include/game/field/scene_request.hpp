/* scene_request.hpp: the field's scene requests: which screen (menu, shop, diary, the field's own
 * HUD) the field shows, one at a time, over the map or in its place.
 *
 * SceneRequest::s_record is the request state; the field's SceneRequest node steps it once per
 * frame (update). */
#ifndef IOH_SCENE_REQUEST_H
#define IOH_SCENE_REQUEST_H

#include "common/types.h"

#include "system/objects/object_node.hpp"

struct FieldScene;

/* The field's screens, as a script or a menu requests them. Each is named after the class
 * SceneRequest::screen_create makes for it, and that class's mode. */
enum SceneId {
    SCENE_HUD = 0x00, /* the field itself: MiniMap::open */
    SCENE_CALENDAR = 0x01,
    SCENE_RUCK = 0x02,
    SCENE_INPUT_BIRTHDAY = 0x03,
    SCENE_SHISAN_MAIN = 0x04, /* mode 0: the page menu */
    /* InputScreen: "test test test", 14 characters; nothing requests it */
    SCENE_INPUT_SCREEN_TEST = 0x05,
    SCENE_COOK = 0x06,
    SCENE_DIARY = 0x07, /* DiaryScreen DIARY_SAVE_OR_LOAD (the field's diary) */
    /* The title-time diary (SceneRequest's constructor, no slot loaded yet): DIARY_NEW_GAME_FILE
     * after New Game (GameState::is_new_game), DIARY_LOAD after Continue; no script requests
     * either. */
    SCENE_DIARY_NEW_GAME_FILE = 0x08,
    SCENE_DIARY_LOAD = 0x09,
    SCENE_TOOL_BOX = 0x0A,
    SCENE_REFRIGERATOR = 0x0B,
    SCENE_CABINET = 0x0C,
    SCENE_BEAUTY_BOX = 0x0D,
    /* BoxTool, the Maker Shed's "Improver" */
    SCENE_QUALITY_IMPROVER = 0x0E,
    SCENE_BOX_SUTEKI = 0x0F,
    SCENE_SHOP_GENERAL_STORE = 0x10,
    SCENE_SHOP_ACCESSORIES = 0x11,
    SCENE_SHOP_ANIMAL_GOODS = 0x12,
    SCENE_SHOP_LUMBER_TOOLS = 0x13,
    SCENE_SHOP_BUILD_LIST = 0x14,
    SCENE_SHOP_NOODLE_RICE_MENU = 0x15,
    SCENE_SHOP_BREAD_MENU = 0x16,
    /* ShisanMain modes 1..3: the animal list held on one tab, the chosen row returned (Mirabelle's
     * animal sale, the animal festivals' entries) */
    SCENE_SHISAN_MAIN_CHICKENS = 0x17,
    SCENE_SHISAN_MAIN_COWS = 0x18,
    SCENE_SHISAN_MAIN_SHEEP = 0x19,
    /* InputScreen modes 0..4 by their captions (MSG_LABEL_NAME_CAPTION ..): the player, the
     * spouse's nickname, the child, the island, the ranch */
    SCENE_INPUT_SCREEN_NAME = 0x1A,
    SCENE_INPUT_SCREEN_NICKNAME = 0x1B,
    SCENE_INPUT_SCREEN_CHILD_NAME = 0x1C,
    SCENE_INPUT_SCREEN_ISLAND_NAME = 0x1D,
    SCENE_INPUT_SCREEN_RANCH_NAME = 0x1E,
    SCENE_INPUT_SCREEN_DOG = 0x1F,
    SCENE_INPUT_SCREEN_HORSE = 0x20,
    SCENE_INPUT_SCREEN_CHICK = 0x21,
    SCENE_INPUT_SCREEN_CHICKEN = 0x22,
    SCENE_INPUT_SCREEN_CALF = 0x23,
    SCENE_INPUT_SCREEN_COW = 0x24,
    SCENE_INPUT_SCREEN_LAMB = 0x25,
    SCENE_INPUT_SCREEN_SHEEP = 0x26,
    SCENE_SUB_EVENT = 0x27, /* a script's title card (submit's page and title) */
    /* 0x28..0x2B: screen_create has a case for each that builds nothing (s_record.screen keeps
     * the retired screen); nothing requests them */
    SCENE_UNUSED_28 = 0x28,
    SCENE_UNUSED_29 = 0x29,
    SCENE_UNUSED_2A = 0x2A,
    SCENE_UNUSED_2B = 0x2B,
    SCENE_STAFFROLL = 0x2C, /* the staff roll: EVENT_CREDITS */
    SCENE_OPENING_SCREEN = 0x2D,
    /* The tutorials SubTutorial shows: Noe's menu requests them */
    SCENE_TUTORIAL_BASIC_CONTROLS = 0x2E,
    SCENE_TUTORIAL_GROW_CROPS = 0x2F,
    SCENE_TUTORIAL_SHIPPING = 0x30,
    SCENE_TUTORIAL_GETTING_MATERIALS = 0x31,
    SCENE_TUTORIAL_ANIMAL_CARE = 0x32,
    SCENE_TUTORIAL_FISHING = 0x33,
    SCENE_EMPTY = 0x37, /* builds nothing: the old screen and the map go and the request ends */
    SCENE_NONE = 0xFF,
};

/* SceneRequest::update's phases, one a frame (SceneRequestRecord::state). */
enum SceneRequestState {
    SCENE_STATE_RETIRE, /* retire the old screen */
    /* release the map (its id kept in saved_type) unless the requested screen keeps it
     * (keeps_world) */
    SCENE_STATE_DETACH_WORLD,
    /* build the map again when a screen that keeps it follows one that did not */
    SCENE_STATE_REBUILD_WORLD,
    SCENE_STATE_BUILD, /* build the new screen */
    SCENE_STATE_FADE_IN,
    SCENE_STATE_SETTLE,
    SCENE_STATE_READY /* no request runs */
};

struct SceneRequestRecord {
    u8 fade;           /* fade both displays out on request (begin) and in after the build */
    u8 built_scene;    /* the scene the last request built */
    u8 committed_page; /* sub_event_page, as of the last commit */
    /* The SubEvent title card's page and festival title (SubEvent(page, title)): submit stores them
     * for SCENE_SUB_EVENT, the build hands them to the card, and a world-keeping rebuild reads the
     * title's map variant (festival_decoration_get). */
    u8 sub_event_page;
    u8 state;           /* SceneRequestState */
    u8 requested_scene; /* a SceneId, SCENE_NONE = none */
    u16 sub_event_title;
    u16 committed_title; /* sub_event_title, as of the last commit */
    ObjectNode *screen;  /* what the request built (screen_retire releases it) */
};

class SceneRequest : public ObjectNode
{
  public:
    SceneRequest(FieldScene *scene);
    virtual ~SceneRequest();
    virtual bool update();

    static bool begin(int scene_id, bool fade);
    static bool submit(SceneId scene_id, int page, int title, bool fade);
    static u8 built_scene();
    static ObjectNode *screen();
    static bool ready();
    static void commit();
    static int committed_page();
    static int committed_title();
    static bool keeps_world(int scene_id);

    void screen_retire();
    void screen_create();

    static SceneRequestRecord s_record;

    FieldScene *scene;
    s16 saved_type; /* the detached map (a MapId), MAP_NONE = none */
};

IOH_CHECK_OFFSET(SceneRequestRecord, fade, 0x00);
IOH_CHECK_OFFSET(SceneRequestRecord, built_scene, 0x01);
IOH_CHECK_OFFSET(SceneRequestRecord, state, 0x04);
IOH_CHECK_OFFSET(SceneRequestRecord, requested_scene, 0x05);
IOH_CHECK_OFFSET(SceneRequestRecord, screen, 0x0C);
IOH_CHECK_SIZE(SceneRequestRecord, 0x10);
IOH_CHECK_OFFSET(SceneRequest, scene, 0x14);
IOH_CHECK_OFFSET(SceneRequest, saved_type, 0x18);
IOH_CHECK_SIZE(SceneRequest, 0x1C);

#endif
