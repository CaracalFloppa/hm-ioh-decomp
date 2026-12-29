/* title_scene.hpp: the title screen's world scene (scene 6), its page object and the pools its
 * pages come from. */
#ifndef IOH_TITLE_SCENE_HPP
#define IOH_TITLE_SCENE_HPP

#include "common/types.h"

#include "system/objects/object_node.hpp"

struct TitleScene;

/* The title's page object: it builds the requested page (one of the logo pages, the language page,
 * TitleMain or WifiInit) from its pool once the fades are done and releases the page before. */
struct TitlePageLoader : ObjectNode {
    TitlePageLoader(TitleScene *scene);
    virtual ~TitlePageLoader();
    virtual bool update();
    void page_release(); /* the current page is released */
    void page_build();   /* `new (pool)` the requested page */

    TitleScene *scene; /* the owner; the pages get it */
};
IOH_CHECK_OFFSET(TitlePageLoader, scene, 0x14);
IOH_CHECK_SIZE(TitlePageLoader, 0x18);

/* TitleScene::state. */
enum TitleSceneState {
    TITLE_SCENE_RUN,
    TITLE_SCENE_FADE_OUT, /* the menu choice made (choice_confirm): release the pages once faded */
    TITLE_SCENE_LEAVE,    /* request the chosen world scene */
};

/* The title's world scene. The constructor builds the pages' pools and the page loader; update
 * runs the pools, then the fade-out (TITLE_SCENE_FADE_OUT) and the scene request for the menu
 * choice (TITLE_SCENE_LEAVE). */
struct TitleScene : ObjectNode {
    TitleScene();
    virtual ~TitleScene();
    virtual bool update();
    virtual void render();
    virtual void vblank();
    void display_init();            /* the display set-up */
    void frame_reset();             /* the frame's draw and widget lists cleared */
    void colors_apply();            /* the 3D clear color and light */
    void choice_confirm(u8 choice); /* TitleMain's menu choice */

    u8 light_r;
    u8 light_g;
    u8 light_b;
    u8 state;  /* TitleSceneState */
    u8 choice; /* a TitleChoice */
    s8 unk_16; /* -1 from the constructor, never read */
};
IOH_CHECK_OFFSET(TitleScene, light_r, 0x11);
IOH_CHECK_OFFSET(TitleScene, state, 0x14);
IOH_CHECK_OFFSET(TitleScene, choice, 0x15);
IOH_CHECK_SIZE(TitleScene, 0x18);

/* The title's pages, named by the class TitlePageLoader::page_build builds for each. The page state
 * takes TITLE_PAGE_UNK_37 without building a page and then goes back to none; no title code
 * requests it. */
enum TitlePageId {
    TITLE_PAGE_WIFI_INIT = 0x28,
    TITLE_PAGE_MMV_LOGO = 0x29,
    TITLE_PAGE_10TH_LOGO = 0x2A,
    TITLE_PAGE_TITLE_MAIN = 0x2B,
    TITLE_PAGE_NAT_LOGO = 0x34,
    TITLE_PAGE_LICENSE_LOGO = 0x35,
    TITLE_PAGE_LANGUAGE_MAIN = 0x36,
    TITLE_PAGE_UNK_37 = 0x37,
    TITLE_PAGE_NONE = 0xFF
};

/* TitlePageState::step: a page change's steps (TitlePageLoader::update). */
enum TitlePageStep {
    TITLE_PAGE_STEP_RELEASE,      /* release the current page */
    TITLE_PAGE_STEP_TAKE_REQUEST, /* take the request */
    TITLE_PAGE_STEP_BUILD,        /* build the new page, fade it in */
    TITLE_PAGE_STEP_FADE_IN,
    /* title_page_request and title_page_request_no_release take a request only now */
    TITLE_PAGE_STEP_IDLE,
};

/* The page state of the title. */
struct TitlePageState {
    u8 fade; /* the request fades the screens */
    u8 unk_01;
    u8 step;          /* TitlePageStep */
    u8 pending_id;    /* the requested page (TitlePageId), TITLE_PAGE_NONE none */
    u8 current_id;    /* the page on screen (TitlePageId) */
    ObjectNode *page; /* the page built */
};
IOH_CHECK_OFFSET(TitlePageState, step, 0x02);
IOH_CHECK_OFFSET(TitlePageState, pending_id, 0x03);
IOH_CHECK_OFFSET(TitlePageState, current_id, 0x04);
IOH_CHECK_OFFSET(TitlePageState, page, 0x08);
IOH_CHECK_SIZE(TitlePageState, 0xC);

/* The title's page pools, one for each page, and the page object's. */
enum TitlePool {
    TITLE_POOL_MMV_LOGO,
    TITLE_POOL_10TH_LOGO,
    TITLE_POOL_TITLE_MAIN,
    TITLE_POOL_WIFI_INIT,
    TITLE_POOL_NAT_LOGO,
    TITLE_POOL_LICENSE_LOGO,
    TITLE_POOL_LANGUAGE_MAIN,
    TITLE_POOL_PAGE_LOADER,
    TITLE_POOL_COUNT,
};
extern ObjectPool *title_object_pools[TITLE_POOL_COUNT];
extern TitlePageState title_page_state;
bool title_page_request(u8 id, bool fade); /* a page change with the screens faded */
bool title_page_request_no_release(
    TitlePageId id); /* the same from a page that has faded and ends itself */

#endif
