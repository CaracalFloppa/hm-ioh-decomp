/* SubEvent.hpp: SubEvent (SubEvent.cpp), the festival title card on the upper screen
 * (SCENE_SUB_EVENT). */
#ifndef IOH_SUB_EVENT_H
#define IOH_SUB_EVENT_H

#include "common/object_manager.hpp"
#include "common/types.h"

#include "system/filesystem/xbb_file.hpp"
#include "system/objects/object_node.hpp"
#include "system/text/Msg.hpp"
#include "system/text/SubFontManager.hpp"

#include "ui/sub_screen_base.hpp"

struct GameState;

/* The title card's pages (SubEvent's `page`, the scene request's sub_event_page from the script):
 * the season's festival card, then the love, wedding and plain cards. */
enum SubEventPage {
    SUB_EVENT_PAGE_SEASON,
    SUB_EVENT_PAGE_LOVE,
    SUB_EVENT_PAGE_WEDDING,
    SUB_EVENT_PAGE_NORMAL,
};

/* The title card. An object node with two more bases: a SubScreenBase and a SubFontManager. */
struct SubEvent : ObjectNode, SubScreenBase, SubFontManager {
    SubEvent(u8 page, u16 title_msg); /* SceneRequest::screen_create */
    virtual ~SubEvent();
    virtual bool update(); /* returns 1 */
    virtual void render(); /* empty */
    virtual void vblank();

    struct GameState *game_state; /* GameState::instance() */
    u8 unk_34[4];
    u8 *card_gfx;             /* the card's .bin, freed at the constructor's end */
    XbbTable *card_gfx_table; /* its table, the same */
    Msg *message;             /* the festival name (MessageManager::create_msg) */
    u8 page;                  /* a SubEventPage */
    u16 title_msg;            /* the festival's name, a message of MSG_BANK_EVENT_TITLES */
};

IOH_CHECK_OFFSET(SubEvent, game_state, 0x30);
IOH_CHECK_OFFSET(SubEvent, card_gfx, 0x38);
IOH_CHECK_OFFSET(SubEvent, card_gfx_table, 0x3C);
IOH_CHECK_OFFSET(SubEvent, message, 0x40);
IOH_CHECK_OFFSET(SubEvent, page, 0x44);
IOH_CHECK_OFFSET(SubEvent, title_msg, 0x46);
IOH_CHECK_SIZE(SubEvent, 0x48);

#endif /* IOH_SUB_EVENT_H */
