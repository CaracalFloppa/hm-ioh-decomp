/* ConsoleBase.hpp: the base class of the menu consoles. */
#ifndef IOH_CONSOLEBASE_HPP
#define IOH_CONSOLEBASE_HPP

#include "common/types.h"

#include "system/objects/object_node.hpp"
#include "system/text/MsgTalk.hpp"
#include "ui/rucksack/console_kind.hpp"

struct Cell;
class FieldScene;
struct ConsoleBackground;
struct ConsoleReturnButton;
struct ConsoleReturnButtonDesc;
struct ConsoleTrunk;
struct ItemCell;
struct TouchManager;
struct XbbArcManager;

/* ConsoleBase: an ObjectNode, the abstract base of the item consoles (detail_show and detail_clear
 * are pure virtual). A console owns the background, the return button, two trunks of item pages
 * (ConsoleTrunk), the held and dragged item cells, the touch manager, the archive of item pictures
 * and the text box; BoxBase (BoxBase.hpp) and the rucksack console (ruck.hpp) derive from it. */
struct ConsoleBase : ObjectNode {
    ConsoleBase(FieldScene *scene, ConsoleKind kind);
    virtual ~ConsoleBase();
    virtual bool update();
    virtual void render();
    virtual void back();                          /* leave when ready */
    virtual void detail_show(ItemCell *cell) = 0; /* show a cell's item in the detail panel */
    virtual void detail_clear() = 0;              /* empty the detail panel */
    virtual ItemCell *make_drag(ItemCell *cell);  /* none */
    virtual void input_enabled_set(int enabled);
    virtual bool message_done();

    void hold_one(ItemCell *cell);
    void hold_all(ItemCell *cell, bool force, bool update_detail);
    bool drop_held(bool force, bool update_detail); /* 1 when dropped */
    void drag_begin(ItemCell *cell);                /* make_drag */
    void drag_end();
    void message_run();        /* the text box; ready again when done */
    void message_show(int id); /* message `id` of MSG_BANK_FIELD; the console waits */
    void rebuild();            /* end the drag, delete both trunks */
    void leave();              /* to the HUD, or back to the title card */
    u8 kind_get();
    ConsoleTrunk *trunk_get();
    void trunk_set(ConsoleTrunk *trunk); /* deletes the old one */
    ConsoleTrunk *partner_trunk_get();
    void partner_trunk_set(ConsoleTrunk *trunk);
    bool ready_get();
    void ready_set(bool ready);
    FieldScene *scene_get();
    TouchManager *touch_get();
    XbbArcManager *item_gfx_get();
    ItemCell *held_get();
    ItemCell *drag_get();
    MsgTalk *text_box_get();
    void return_button_create(ConsoleBase *owner, const ConsoleReturnButtonDesc *desc);

    u8 kind;    /* a ConsoleKind */
    bool ready; /* 0 while a message shows */
    ConsoleBackground *background;
    ConsoleReturnButton *return_button; /* return_button_create */
    ConsoleTrunk *trunk;
    ConsoleTrunk *partner_trunk;
    ItemCell *held;
    ItemCell *drag; /* make_drag */
    TouchManager *touch;
    XbbArcManager *item_gfx; /* the item pictures */
    MsgTalk *text_box;       /* the consoles' text box */
    FieldScene *scene;
    Cell *hold_circle; /* the circle around the held cell */
    Cell *count_digit; /* never shown: the cells and the detail panel make their own */
};

IOH_CHECK_OFFSET(ConsoleBase, kind, 0x11);
IOH_CHECK_OFFSET(ConsoleBase, ready, 0x12);
IOH_CHECK_OFFSET(ConsoleBase, background, 0x14);
IOH_CHECK_OFFSET(ConsoleBase, return_button, 0x18);
IOH_CHECK_OFFSET(ConsoleBase, trunk, 0x1C);
IOH_CHECK_OFFSET(ConsoleBase, partner_trunk, 0x20);
IOH_CHECK_OFFSET(ConsoleBase, held, 0x24);
IOH_CHECK_OFFSET(ConsoleBase, drag, 0x28);
IOH_CHECK_OFFSET(ConsoleBase, touch, 0x2C);
IOH_CHECK_OFFSET(ConsoleBase, item_gfx, 0x30);
IOH_CHECK_OFFSET(ConsoleBase, text_box, 0x34);
IOH_CHECK_OFFSET(ConsoleBase, scene, 0x38);
IOH_CHECK_OFFSET(ConsoleBase, hold_circle, 0x3C);
IOH_CHECK_OFFSET(ConsoleBase, count_digit, 0x40);
IOH_CHECK_SIZE(ConsoleBase, 0x44);

#endif
