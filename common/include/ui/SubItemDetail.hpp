/* The item detail panel: the upper screen's object beside a page, an ObjectNode that shows an
 * item, a tool or a shipped item. The rucksack, the boxes, the shops, the shipping page and the
 * recipe panel (as its base) have one (docs/systems/items-and-rucksack.md). */
#ifndef IOH_SUBITEMDETAIL_HPP
#define IOH_SUBITEMDETAIL_HPP

#include "common/object_manager.hpp"
#include "common/types.h"

#include "game/items/item_stack.hpp"

#include "system/sprite/sprite_types.hpp"
#include "system/text/SubFontManager.hpp"

#include "ui/item_detail_base.hpp"
#include "ui/sprite_screen.hpp"
#include "ui/sub_bg_scroll.hpp"

struct FieldScene;
struct Msg;
struct XbbTable;

/* SubItemDetail::pending_build (what vblank builds next) and pending_text (the text it shows). */
enum SubItemDetailKind {
    SUB_ITEM_DETAIL_NONE = -1,
    SUB_ITEM_DETAIL_ITEM,         /* an item stack */
    SUB_ITEM_DETAIL_TOOL,         /* a tool stack */
    SUB_ITEM_DETAIL_UPGRADE_COST, /* an upgrade's message and cost */
};

/* SubItemDetail::grade_bar_draw's bars, an item's three grades (item_up_pt_situ / _ryo / _sen:
 * quality, size, freshness), each ITEM_GRADE_BAR_ROWS tile rows below the one before from
 * grade_bar_row (ITEM_GRADE_BAR_TOP). A bar draws a full 2x2 cell per ITEM_GRADE_BAR_CELL_POINTS
 * points and a half cell for half of that, from tile column ITEM_GRADE_BAR_LEFT. */
enum ItemGradeBar {
    ITEM_GRADE_BAR_QUALITY,
    ITEM_GRADE_BAR_SIZE,
    ITEM_GRADE_BAR_FRESHNESS,
};
#define ITEM_GRADE_BAR_TOP 14
#define ITEM_GRADE_BAR_ROWS 3
#define ITEM_GRADE_BAR_LEFT 4
#define ITEM_GRADE_BAR_CELL_WIDTH 2
#define ITEM_GRADE_BAR_CELL_POINTS 20

/* An object node with four more bases: a SpriteScreen, an empty polymorphic base, a SubBgScroll
 * (whose update and vblank it overrides too) and a SubFontManager. */
struct SubItemDetail : ObjectNode, SpriteScreen, UnkClass_020688B0, SubBgScroll, SubFontManager {
    SubItemDetail(); /* also SubRecipe's base */
    SubItemDetail(struct FieldScene *scene);
    virtual ~SubItemDetail();
    virtual bool update();
    virtual void render();
    virtual void vblank();
    virtual void set_item_stack(ItemStack *stack);
    virtual void build_item(ItemStack *stack);
    virtual void build_shipped_item(int item_id);
    virtual void set_upgrade_message(int message_id);
    virtual void build_upgrade_cost(int message_id);
    virtual void set_tool_stack(ItemStack *stack);
    virtual void build_tool(ItemStack *stack);
    void clear_item(); /* an empty stack */
    void quality_rank_label_set(int quality_rank);
    void quality_rank_update();
    void quality_rank_palette_load();
    void grade_bar_draw(int bar, int grade);
    void axe_effects(ItemStack *stack);
    void sickle_effects(ItemStack *stack);
    void hoe_effects(ItemStack *stack);
    void watering_can_effects(ItemStack *stack);
    void hammer_effects(ItemStack *stack);
    void brush_effects(ItemStack *stack);
    void milker_effects(ItemStack *stack);
    void clipper_effects(ItemStack *stack);
    void draw_tool_effect_rows(ItemStack *stack);
    void animal_icon_init();
    void break_icon_init();
    void crops_icon_init();
    void icons_submit();

    u8 grade_bar_row; /* the first bar's tile row: ITEM_GRADE_BAR_TOP, or SubRecipe's own */
    u32 unk_3C;       /* cleared by the constructors, never read */
    bool built;       /* 1 = the panel is drawn; its message may still be to come (text_dirty) */
    u8 unk_41[7];
    Msg *message;             /* MessageManager::create_msg result */
    struct FieldScene *scene; /* the field scene, for its player; 0 in SubRecipe */
    u8 *item_gfx;             /* SubItemDetail_<lang>.bin, File::load_all */
    u8 *suteki_gfx;           /* SubSuteki_<lang>.bin, File::load_all */
    XbbTable *item_gfx_table; /* the table over item_gfx */
    XbbTable *suteki_gfx_table;
    u16 bg3_scroll_y;           /* cleared by the ctors, decremented per update */
    u16 bg3_scroll_x;           /* the same, for x */
    bool quality_rank_shimmers; /* the rank label shimmers (rank S) */
    u8 quality_rank_frame;      /* QualityRankFrame */
    u8 quality_rank_timer;      /* reloaded from quality_rank_frame_timers[quality_rank_frame] */
    bool quality_rank_palette_dirty; /* 1 = load the rank label's palette */
    bool has_content;                /* 1 = stack non-empty */
    s32 pending_build;               /* SubItemDetailKind */
    s32 pending_text;                /* SubItemDetailKind */
    ItemStack item_stack;
    ItemStack tool_stack;
    s32 upgrade_message_id; /* an UpgradesMessageId (MSG_BANK_UPGRADES) */
    bool text_dirty;        /* 1 = create the message on the next update */
    ObjStream animal_icon;
    ObjStream break_icon;
    ObjStream crops_icon;
    bool animal_icon_on;
    bool break_icon_on;
    bool crops_icon_on;
    u8 unk_13F;
    u8 unk_140[0x18]; /* never used */
};

IOH_CHECK_OFFSET(SubItemDetail, grade_bar_row, 0x038);
IOH_CHECK_OFFSET(SubItemDetail, unk_3C, 0x03C);
IOH_CHECK_OFFSET(SubItemDetail, built, 0x040);
IOH_CHECK_OFFSET(SubItemDetail, message, 0x048);
IOH_CHECK_OFFSET(SubItemDetail, scene, 0x04C);
IOH_CHECK_OFFSET(SubItemDetail, item_gfx, 0x050);
IOH_CHECK_OFFSET(SubItemDetail, suteki_gfx, 0x054);
IOH_CHECK_OFFSET(SubItemDetail, item_gfx_table, 0x058);
IOH_CHECK_OFFSET(SubItemDetail, suteki_gfx_table, 0x05C);
IOH_CHECK_OFFSET(SubItemDetail, bg3_scroll_y, 0x060);
IOH_CHECK_OFFSET(SubItemDetail, bg3_scroll_x, 0x062);
IOH_CHECK_OFFSET(SubItemDetail, quality_rank_shimmers, 0x064);
IOH_CHECK_OFFSET(SubItemDetail, quality_rank_frame, 0x065);
IOH_CHECK_OFFSET(SubItemDetail, quality_rank_timer, 0x066);
IOH_CHECK_OFFSET(SubItemDetail, quality_rank_palette_dirty, 0x067);
IOH_CHECK_OFFSET(SubItemDetail, has_content, 0x068);
IOH_CHECK_OFFSET(SubItemDetail, pending_build, 0x06C);
IOH_CHECK_OFFSET(SubItemDetail, pending_text, 0x070);
IOH_CHECK_OFFSET(SubItemDetail, item_stack, 0x074);
IOH_CHECK_OFFSET(SubItemDetail, tool_stack, 0x080);
IOH_CHECK_OFFSET(SubItemDetail, upgrade_message_id, 0x08C);
IOH_CHECK_OFFSET(SubItemDetail, text_dirty, 0x090);
IOH_CHECK_OFFSET(SubItemDetail, animal_icon, 0x094);
IOH_CHECK_OFFSET(SubItemDetail, break_icon, 0x0CC);
IOH_CHECK_OFFSET(SubItemDetail, crops_icon, 0x104);
IOH_CHECK_OFFSET(SubItemDetail, animal_icon_on, 0x13C);
IOH_CHECK_OFFSET(SubItemDetail, break_icon_on, 0x13D);
IOH_CHECK_OFFSET(SubItemDetail, crops_icon_on, 0x13E);
IOH_CHECK_OFFSET(SubItemDetail, unk_140, 0x140);
IOH_CHECK_SIZE(SubItemDetail, 0x158);

#endif
