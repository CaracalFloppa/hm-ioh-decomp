/* SubDiary.hpp: the SubDiary screen, the upper screen of the save/load diary (DiaryScreen's
 * constructor creates it with `new (g_object_manager.pool[POOL_SUB_DIARY]) SubDiary` and keeps it
 * at DiaryScreen::sub_diary). It draws a slot's SaveSlotSummary (system/save/save_data.hpp): the
 * spouse, child, dog and horse rows, the money, the counts, the island's development score and the
 * island name. */
#ifndef IOH_SUBDIARY_HPP
#define IOH_SUBDIARY_HPP

#include "common/object_manager.hpp"
#include "common/types.h"

#include "system/filesystem/xbb_file.hpp"
#include "system/objects/object_node.hpp"
#include "system/save/save_data.hpp"
#include "system/sprite/sprite_types.hpp"
#include "system/text/SubFontManager.hpp"

#include "ui/sprite_screen.hpp"
#include "ui/sub_screen_base.hpp"

/* SubDiary::displayed_slot past the save slots: none shown, the live save. */
#define DIARY_SLOT_NONE SAVE_SLOT_COUNT
#define DIARY_SLOT_LIVE (SAVE_SLOT_COUNT + 1)

/* The panel: an object node with three more bases, a SubScreenBase (mask 0xE), a SpriteScreen and a
 * SubFontManager. */
struct SubDiary : ObjectNode, SubScreenBase, SpriteScreen, SubFontManager {
    SubDiary();
    virtual ~SubDiary();
    virtual bool update(); /* always 1 */
    virtual void render(); /* the spouse's and the child's icons */
    virtual void vblank(); /* the BG uploads */
    /* What the diary calls. */
    void draw(int slot, const SaveSlotSummary *summary);
    void draw_live_save(); /* the live game's summary, under its own slot */
    void clear();          /* show no slot */
    static bool summary_check(const SaveSlotSummary *summary);
    /* The drawing helpers. */
    void build_family_icons(const SaveSlotSummary *summary);
    void submit_family_icons();
    void draw_spouse_row(const SaveSlotSummary *summary);
    void draw_child_row(const SaveSlotSummary *summary);
    void draw_dog_row(const SaveSlotSummary *summary);
    void draw_horse_row(const SaveSlotSummary *summary);
    void heart_row_draw(int count, int x, int y, bool green);

    u8 *gfx;               /* SubDiary_<lang>.bin, loaded whole */
    XbbTable *gfx_table;   /* the .bin's XBB table */
    ObjStream spouse_icon; /* diary_chara_man/woman.knch/.knce */
    ObjStream child_icon;  /* diary_chara_children.knch/.knce */
    u16 first_digit;       /* index of diary_num_0.knsc in gfx_table */
    u8 spouse_frame;       /* spouse_icon's cell, 0xFF hidden */
    u8 child_frame;        /* child_icon's cell, 0xFF hidden */
    s8 displayed_slot;     /* the slot drawn, or DIARY_SLOT_NONE / _LIVE */
};

IOH_CHECK_OFFSET(SubDiary, gfx, 0x34);
IOH_CHECK_OFFSET(SubDiary, gfx_table, 0x38);
IOH_CHECK_OFFSET(SubDiary, spouse_icon, 0x3C);
IOH_CHECK_OFFSET(SubDiary, child_icon, 0x74);
IOH_CHECK_OFFSET(SubDiary, first_digit, 0xAC);
IOH_CHECK_OFFSET(SubDiary, spouse_frame, 0xAE);
IOH_CHECK_OFFSET(SubDiary, child_frame, 0xAF);
IOH_CHECK_OFFSET(SubDiary, displayed_slot, 0xB0);
IOH_CHECK_SIZE(SubDiary, 0xB4);

#endif
