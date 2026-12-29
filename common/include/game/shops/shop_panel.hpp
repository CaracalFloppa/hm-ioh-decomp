/* shop_panel.hpp: the shop's upper screen, ShopPanel (shop_panel.cpp): the detail panel or the
 * extension panel, whichever the selected line wants, with a fade between the two. */
#ifndef IOH_SHOP_PANEL_HPP
#define IOH_SHOP_PANEL_HPP

#include "common/message_ids.hpp"
#include "common/types.h"

#include "game/items/item_stack.hpp"

struct FieldScene;
struct SubItemDetail;
struct SubExtension;

/* What the panel shows (ShopPanel::content): fill fills the detail panel (SubItemDetail) or the
 * extension panel (SubExtension) with it. */
enum ShopPanelContent {
    SHOP_PANEL_TOOL = 0, /* a tool's stack with its Wonderful slots and effects (set_tool_stack) */
    SHOP_PANEL_ITEM = 1, /* an item's stack, or the empty panel (set_item_stack) */
    SHOP_PANEL_EXTENSION = 2, /* an ExtensionPage of the extension panel (content_id) */
    /* an UpgradesMessageId: a build or upgrade order (set_upgrade_message) */
    SHOP_PANEL_UPGRADE = 3
};

/* ShopPanel::step, update()'s steps: when the wanted kind (ShopPanelKind) changed, fade out and
 * drop the built one; fill the panel (fill, which builds the wanted kind); fade back in if it
 * changed. */
enum ShopPanelStep {
    SHOP_PANEL_START,    /* a new stack or message: fade out if the kind changes */
    SHOP_PANEL_FADE_OUT, /* until the fade is done */
    SHOP_PANEL_SWAP,     /* release the old kind */
    SHOP_PANEL_FILL,     /* fill; fade in if the kind changed */
    SHOP_PANEL_FADE_IN,  /* until the fade is done */
    SHOP_PANEL_DONE,     /* the wanted kind is the built one; update stops */
};

/* ShopPanel::built_kind / wanted_kind: the detail panel or the extension panel. */
enum ShopPanelKind {
    SHOP_PANEL_KIND_DETAIL,    /* SubItemDetail */
    SHOP_PANEL_KIND_EXTENSION, /* SubExtension (SHOP_PANEL_EXTENSION) */
};

/* The shop's upper screen. update() steps through ShopPanelStep. */
class ShopPanel
{
  public:
    ShopPanel(FieldScene *owner);
    virtual ~ShopPanel();

    void release();
    void update();
    void show_empty();
    void stack_set(int from_enlarge, int index, ItemStack *shown);
    void show_material_order(UpgradesMessageId message_id);
    bool is_idle();
    void fill();
    void content_choose(int from_enlarge, int index, int item_id);

    FieldScene *scene;       /* the scene the detail panel draws in (ctor arg) */
    SubItemDetail *detail;   /* while the detail kind is built */
    SubExtension *extension; /* while the extension kind is built */

    u8 active;                 /* 1 = update runs; is_idle() is its negation */
    ShopPanelStep step;        /* update()'s switch */
    ShopPanelKind built_kind;  /* the last one built */
    ShopPanelKind wanted_kind; /* the one fill builds */
    s32 unk_20;                /* ctor stores 0; nothing reads it */
    ItemStack stack;           /* the item stack stack_set copies */
    ShopPanelContent content;  /* fill's switch */
    /* SHOP_PANEL_EXTENSION's ExtensionPage or SHOP_PANEL_UPGRADE's UpgradesMessageId */
    s32 content_id;
};
IOH_CHECK_OFFSET(ShopPanel, scene, 0x04);
IOH_CHECK_OFFSET(ShopPanel, detail, 0x08);
IOH_CHECK_OFFSET(ShopPanel, extension, 0x0C);
IOH_CHECK_OFFSET(ShopPanel, active, 0x10);
IOH_CHECK_OFFSET(ShopPanel, step, 0x14);
IOH_CHECK_OFFSET(ShopPanel, built_kind, 0x18);
IOH_CHECK_OFFSET(ShopPanel, wanted_kind, 0x1C);
IOH_CHECK_OFFSET(ShopPanel, stack, 0x24);
IOH_CHECK_OFFSET(ShopPanel, content, 0x30);
IOH_CHECK_OFFSET(ShopPanel, content_id, 0x34);
IOH_CHECK_SIZE(ShopPanel, 0x38);

#endif
