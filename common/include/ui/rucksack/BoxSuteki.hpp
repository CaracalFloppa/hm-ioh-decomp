/* BoxSuteki.hpp: the console of Charlie's Wonderful fitting. "Suteki", in the developers' file and
 * class names, is the Wonderful, the stone a tool is fitted with (ItemId's ITEM_BLUE_WONDERFUL
 * ..). */
#ifndef IOH_BOX_SUTEKI_HPP
#define IOH_BOX_SUTEKI_HPP

#include "common/types.h"

#include "ui/rucksack/BoxBase.hpp"
#include "ui/SubItemDetail.hpp"

struct FieldScene;
struct ItemCell;
struct BoxSutekiWeapon;
struct SubItemDetail;

/* BoxSuteki::state (Charlie's Wonderful console): the two trunks, the tool's view, and the messages
 * each waits on; the script reads it (SCRIPT_CMD_SUTEKI_BOX_STATE). */
enum BoxSutekiState {
    BOX_SUTEKI_CHOOSE_TOOL, /* the rucksack and equipment trunks */
    /* asks which Wonderful (MSG_CHARLIE_WHICH_WONDERFUL), then the tool's view */
    BOX_SUTEKI_TOOL_CHOSEN,
    BOX_SUTEKI_FITTING,         /* the tool's view: fit or take off Wonderfuls */
    BOX_SUTEKI_NOT_A_WONDERFUL, /* the refusal, then back to fitting */
    /* asks for anything else (MSG_CHARLIE_NEED_ANYTHING_ELSE), then the trunks */
    BOX_SUTEKI_ANYTHING_ELSE,
    BOX_SUTEKI_FIT_PROMPT,    /* yes / no: fit the held Wonderful */
    BOX_SUTEKI_REMOVE_PROMPT, /* yes / no: take the Wonderful off */
    BOX_SUTEKI_LEAVING,
};

/* BoxSuteki::step, the steps of a switch between the trunks and the tool's view (to_weapon,
 * from_weapon): both screens fade out, the new boxes are built and left three frames
 * (settle_timer), both screens fade back in. */
enum BoxSutekiStep {
    BOX_SUTEKI_STEP_NONE, /* no switch running */
    BOX_SUTEKI_STEP_FADE_OUT,
    BOX_SUTEKI_STEP_SETTLE,
    BOX_SUTEKI_STEP_FADE_IN,
};

/* The tool_page of a tool in the toolbar, not on a rucksack page. */
#define TOOL_PAGE_TOOLBAR 0xff

/* BoxSuteki: a BoxBase. The rucksack trunk and the equipment trunk, switched to the tool's view
 * and back by two phases (to_weapon, from_weapon) that update() runs through `phase`. */
struct BoxSuteki : BoxBase {
    BoxSuteki(struct FieldScene *scene);
    virtual ~BoxSuteki();
    virtual bool update();
    virtual void render();
    virtual void back();
    virtual void detail_show(ItemCell *cell);
    virtual void detail_clear();
    virtual bool message_done();
    virtual void handle_keys();

    void to_weapon();   /* phase */
    void from_weapon(); /* phase */
    void tool_set(int page, int slot);
    void charlie_message_show(CharlieMessageId id);
    BoxSutekiWeapon *weapon_get();
    u8 tool_page_get();
    u8 tool_slot_get();
    SubItemDetail *detail_get();
    u8 state_get();
    void state_set(u8 state);

    u8 state; /* BoxSutekiState */
    u8 step;  /* the running phase's step: a BoxSutekiStep */
    u8 settle_timer;
    u8 tool_page; /* the rucksack page, or TOOL_PAGE_TOOLBAR */
    u8 tool_slot;
    BoxSutekiWeapon *weapon;
    SubItemDetail *detail;
    void (BoxSuteki::*phase)(); /* to_weapon or from_weapon; null when idle */
    bool anything_else_pending; /* Charlie's "Do you need anything else?" is on its way */
    s8 anything_else_timer;
};

IOH_CHECK_OFFSET(BoxSuteki, state, 0x4C);
IOH_CHECK_OFFSET(BoxSuteki, step, 0x4D);
IOH_CHECK_OFFSET(BoxSuteki, settle_timer, 0x4E);
IOH_CHECK_OFFSET(BoxSuteki, tool_page, 0x4F);
IOH_CHECK_OFFSET(BoxSuteki, tool_slot, 0x50);
IOH_CHECK_OFFSET(BoxSuteki, weapon, 0x54);
IOH_CHECK_OFFSET(BoxSuteki, detail, 0x58);
IOH_CHECK_OFFSET(BoxSuteki, phase, 0x5C);
IOH_CHECK_OFFSET(BoxSuteki, anything_else_pending, 0x64);
IOH_CHECK_OFFSET(BoxSuteki, anything_else_timer, 0x65);
IOH_CHECK_SIZE(BoxSuteki, 0x68);

#endif
