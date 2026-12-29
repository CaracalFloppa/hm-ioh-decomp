/* SubItemDetail.cpp: the item / tool / shipped-item detail panel.
 *
 * Each table is a static of the one function that reads it, indexed by the language (0, English, in
 * this build). */
#include "system/filesystem/File.hpp"
#include "ui/SubItemDetail.hpp"

#include <nitro/gx/struct_2d.h>
#include <nitro/gx/g2.h>
#include <nitro/gx/gx_bgcnt.h>
#include <nitro/gx/gx_load.h>
#include <nitro/gx/gx_vramcnt.h>
#include <nitro/mi/memory.h>

#include "common/heap.h"
#include "common/item_ids.hpp"
#include "common/language.hpp"
#include "common/message_ids.hpp"

#include "game/animals/animal_behavior.hpp"
#include "game/animals/animal_record.hpp"
#include "game/field/Game.hpp"
#include "game/game_state/game_state.hpp"
#include "game/items/item_containers.hpp"
#include "game/items/item_stack.hpp"
#include "game/player/PlayerUser.hpp"

#include "system/debug/debug_print.hpp"
#include "system/filesystem/xbb_file.hpp"
#include "system/filesystem/xbb_table.hpp"
#include "system/render/gx_display_init.hpp"
#include "system/sprite/screen_entries_copy.hpp"
#include "system/sprite/sprite_engine.hpp"
#include "system/text/MessageManager.hpp"
#include "system/text/Msg.hpp"

#include "ui/sub_screen_base.hpp"

// --------------------
// CONSTANTS
// --------------------

/* The S-rank label's shimmer: its palettes s_rank0..5.kncl, one a step (quality_rank_update,
 * quality_rank_palette_load). The label rests on s_rank0 for 80 frames, then runs through
 * s_rank1..5 one frame each (quality_rank_frame_timers). */
enum QualityRankFrame {
    QUALITY_RANK_FRAME_STILL,     /* s_rank0.kncl */
    QUALITY_RANK_FRAME_SHIMMER_1, /* s_rank1.kncl */
    QUALITY_RANK_FRAME_SHIMMER_2, /* s_rank2.kncl */
    QUALITY_RANK_FRAME_SHIMMER_3, /* s_rank3.kncl */
    QUALITY_RANK_FRAME_SHIMMER_4, /* s_rank4.kncl */
    QUALITY_RANK_FRAME_SHIMMER_5, /* s_rank5.kncl */
    QUALITY_RANK_FRAME_COUNT
};

/* suteki_break_icon.knce's cells: what the axe or the hammer breaks, more with more Yellow
 * Wonderfuls (the axe: branches, stumps and bushes, then more; the hammer: stones, then larger
 * rocks). */
enum BreakIconCell {
    BREAK_ICON_AXE,
    BREAK_ICON_AXE_YELLOW_1, /* one or two Yellow Wonderfuls */
    BREAK_ICON_AXE_YELLOW_3, /* three or more */
    BREAK_ICON_HAMMER,
    BREAK_ICON_HAMMER_YELLOW_1,
    BREAK_ICON_HAMMER_YELLOW_2,
    BREAK_ICON_HAMMER_YELLOW_3, /* three or more */
};

/* suteki_animal_icon.knce's cells: the animals a tool works on (the brush: all three; the milker;
 * the clipper). */
enum AnimalIconCell {
    ANIMAL_ICON_BRUSH,
    ANIMAL_ICON_MILKER,
    ANIMAL_ICON_CLIPPER,
};

/* As the effect rows show them: the brush's and the clipper's love up is the Yellow Wonderfuls plus
 * GROOMING_LOVE_BASE; the brush's stress down is BRUSH_STRESS_PER_ORANGE for each Orange Wonderful
 * plus BRUSH_STRESS_BASE. */

#define GROOMING_LOVE_BASE 3
#define BRUSH_STRESS_PER_ORANGE 3
#define BRUSH_STRESS_BASE 5

/* The glyph slots build_tool leaves to the tool's message (update's create_msg draws its glyphs
 * from slot 0 on); the effect rows' glyphs follow. */
#define TOOL_MESSAGE_GLYPHS 96

// --------------------
// TYPES
// --------------------

/* A tool's Wonderful counters, the first four bytes of its ItemStack
 * (game/items/item_stack.hpp). */
struct WonderfulCounts {
    unsigned char purple_count : 6;
    unsigned char green_count : 2;
    unsigned char red_count : 4;
    unsigned char blue_count : 4;
    unsigned char yellow_count : 4;
    unsigned char orange_count : 4;
    unsigned char indigo_count : 4;
    unsigned char slots : 4;

    int swing_width() const;
};

// --------------------
// DATA
// --------------------

/* The rank label's frame times (frames per step of the S-rank shimmer, quality_rank_update). */
static const u8 quality_rank_frame_timers[QUALITY_RANK_FRAME_COUNT] = {
    /* QUALITY_RANK_FRAME_STILL */ 80,
    /* QUALITY_RANK_FRAME_SHIMMER_1 */ 1,
    /* QUALITY_RANK_FRAME_SHIMMER_2 */ 1,
    /* QUALITY_RANK_FRAME_SHIMMER_3 */ 1,
    /* QUALITY_RANK_FRAME_SHIMMER_4 */ 1,
    /* QUALITY_RANK_FRAME_SHIMMER_5 */ 1,
};
IOH_CHECK_COUNT(quality_rank_frame_timers, QUALITY_RANK_FRAME_COUNT);

// --------------------
// FUNCTIONS
// --------------------

/* A charged swing's width in squares as the effect rows show it (Blue widens the swing, Red
 * lengthens it): the target square, and one more on each side for each Blue Wonderful. */
inline int WonderfulCounts::swing_width() const
{
    return blue_count * 2 + 1;
}

/* The panel without a scene (also SubRecipe's base). Zeroes the panel's state, maps VRAM bank C to
 * LCDC and clears it, programs the three sub-BG control registers, loads the item and tool (suteki)
 * .bin files with their tables and resets both stacks. */
SubItemDetail::SubItemDetail()
{
    static const char *const item_gfx_paths[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "rom/console/SubItemDetail_Eng.bin",
        /* LANGUAGE_FRENCH */ "rom/console/SubItemDetail_Fre.bin",
        /* LANGUAGE_GERMAN */ "rom/console/SubItemDetail_Ger.bin",
        /* LANGUAGE_ITALIAN */ "rom/console/SubItemDetail_Ita.bin",
        /* LANGUAGE_SPANISH */ "rom/console/SubItemDetail_Spa.bin",
    };
    static const char *const suteki_gfx_paths[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "rom/console/SubSuteki_Eng.bin",
        /* LANGUAGE_FRENCH */ "rom/console/SubSuteki_Fre.bin",
        /* LANGUAGE_GERMAN */ "rom/console/SubSuteki_Ger.bin",
        /* LANGUAGE_ITALIAN */ "rom/console/SubSuteki_Ita.bin",
        /* LANGUAGE_SPANISH */ "rom/console/SubSuteki_Spa.bin",
    };
    const GXCharFmt16 *characters;
    const GXRgb *palette;
    const GXScrFmtText *screen;
    int res_size;

    scene = 0;
    bg3_scroll_y = 0;
    bg3_scroll_x = 0;
    quality_rank_shimmers = 0;
    has_content = 0;
    pending_build = SUB_ITEM_DETAIL_NONE;
    pending_text = SUB_ITEM_DETAIL_NONE;
    text_dirty = 0;
    animal_icon_on = 0;
    break_icon_on = 0;
    crops_icon_on = 0;
    GX_DisableBankForSubBG();
    GX_SetBankForLCDC(GX_VRAM_LCDC_C);
    MI_CpuClearFast((void *)HW_LCDC_VRAM_C, HW_VRAM_C_SIZE);
    GX_SetBankForSubBG(GX_VRAM_SUB_BG_128_C);
    gx_planes_enable_and_bg_scroll_reset(0);
    G2S_SetBG1Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x1000,
                      GX_BG_CHARBASE_0x10000, GX_BG_EXTPLTT_01);
    G2S_SetBG1Priority(1);
    G2S_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x2000,
                          GX_BG_CHARBASE_0x10000);
    G2S_SetBG2Priority(0);
    G2S_SetBG3ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x2800,
                          GX_BG_CHARBASE_0x10000);
    G2S_SetBG3Priority(2);
    message = 0;
    built = 0;
    unk_3C = 0;
    File item_loader;
    item_gfx = (u8 *)item_loader.load_all(item_gfx_paths[LANGUAGE_ENGLISH]);
    item_gfx_table = new ("SubItemDetail.cpp(121)") XbbTable(item_gfx);

    characters = static_cast<const GXCharFmt16 *>(item_gfx_table->data_by_name("menu_up01.kncg"));
    res_size = item_gfx_table->size_by_name("menu_up01.kncg");
    GXS_LoadBG1Char(characters, 0, res_size);
    palette = static_cast<const GXRgb *>(item_gfx_table->data_by_name("menu_up01.kncl"));
    res_size = item_gfx_table->size_by_name("menu_up01.kncl");
    GXS_LoadBGPltt(palette, 0, res_size);
    screen = static_cast<const GXScrFmtText *>(item_gfx_table->data_by_name("item_up_bg.knsc"));
    res_size = item_gfx_table->size_by_name("item_up_bg.knsc");
    GXS_LoadBG3Scr(screen, 0, res_size);

    debug_print_mode(1);
    grade_bar_row = ITEM_GRADE_BAR_TOP;

    File suteki_loader;
    suteki_gfx = (u8 *)suteki_loader.load_all(suteki_gfx_paths[LANGUAGE_ENGLISH]);
    suteki_gfx_table = new ("SubItemDetail.cpp(165)") XbbTable(suteki_gfx);
    item_stack.reset();
    tool_stack.reset();
}

/* The panel of a field scene: as above, but the scene is kept (for its player) and the two
 * stacks are left unset. */
SubItemDetail::SubItemDetail(struct FieldScene *scene)
{
    static const char *const item_gfx_paths[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "rom/console/SubItemDetail_Eng.bin",
        /* LANGUAGE_FRENCH */ "rom/console/SubItemDetail_Fre.bin",
        /* LANGUAGE_GERMAN */ "rom/console/SubItemDetail_Ger.bin",
        /* LANGUAGE_ITALIAN */ "rom/console/SubItemDetail_Ita.bin",
        /* LANGUAGE_SPANISH */ "rom/console/SubItemDetail_Spa.bin",
    };
    static const char *const suteki_gfx_paths[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "rom/console/SubSuteki_Eng.bin",
        /* LANGUAGE_FRENCH */ "rom/console/SubSuteki_Fre.bin",
        /* LANGUAGE_GERMAN */ "rom/console/SubSuteki_Ger.bin",
        /* LANGUAGE_ITALIAN */ "rom/console/SubSuteki_Ita.bin",
        /* LANGUAGE_SPANISH */ "rom/console/SubSuteki_Spa.bin",
    };
    const GXCharFmt16 *characters;
    const GXRgb *palette;
    const GXScrFmtText *screen;
    int res_size;

    this->scene = scene;
    bg3_scroll_y = 0;
    bg3_scroll_x = 0;
    quality_rank_shimmers = 0;
    has_content = 0;
    pending_build = SUB_ITEM_DETAIL_NONE;
    pending_text = SUB_ITEM_DETAIL_NONE;
    text_dirty = 0;
    animal_icon_on = 0;
    break_icon_on = 0;
    crops_icon_on = 0;
    GX_DisableBankForSubBG();
    GX_SetBankForLCDC(GX_VRAM_LCDC_C);
    MI_CpuClearFast((void *)HW_LCDC_VRAM_C, HW_VRAM_C_SIZE);
    GX_SetBankForSubBG(GX_VRAM_SUB_BG_128_C);
    gx_planes_enable_and_bg_scroll_reset(0);
    G2S_SetBG1Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x1000,
                      GX_BG_CHARBASE_0x10000, GX_BG_EXTPLTT_01);
    G2S_SetBG1Priority(1);
    G2S_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x2000,
                          GX_BG_CHARBASE_0x10000);
    G2S_SetBG2Priority(0);
    G2S_SetBG3ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x2800,
                          GX_BG_CHARBASE_0x10000);
    G2S_SetBG3Priority(2);
    message = 0;
    built = 0;
    unk_3C = 0;
    File item_loader;
    item_gfx = (u8 *)item_loader.load_all(item_gfx_paths[LANGUAGE_ENGLISH]);
    item_gfx_table = new ("SubItemDetail.cpp(264)") XbbTable(item_gfx);

    characters = static_cast<const GXCharFmt16 *>(item_gfx_table->data_by_name("menu_up01.kncg"));
    res_size = item_gfx_table->size_by_name("menu_up01.kncg");
    GXS_LoadBG1Char(characters, 0, res_size);
    palette = static_cast<const GXRgb *>(item_gfx_table->data_by_name("menu_up01.kncl"));
    res_size = item_gfx_table->size_by_name("menu_up01.kncl");
    GXS_LoadBGPltt(palette, 0, res_size);
    screen = static_cast<const GXScrFmtText *>(item_gfx_table->data_by_name("item_up_bg.knsc"));
    res_size = item_gfx_table->size_by_name("item_up_bg.knsc");
    GXS_LoadBG3Scr(screen, 0, res_size);

    debug_print_mode(1);
    grade_bar_row = ITEM_GRADE_BAR_TOP;

    File suteki_loader;
    suteki_gfx = (u8 *)suteki_loader.load_all(suteki_gfx_paths[LANGUAGE_ENGLISH]);
    suteki_gfx_table = new ("SubItemDetail.cpp(306)") XbbTable(suteki_gfx);
}

/* Stop the BG3 scroll, free the message, both XBB tables and both .bin files, then the base
 * classes. A deleted panel goes back to its pool (ObjectNode's operator delete). */
SubItemDetail::~SubItemDetail()
{
    G2S_SetBG3Offset(0, 0);
    if (message != 0)
        delete message;
    delete item_gfx_table;
    delete[] item_gfx;
    delete suteki_gfx_table;
    delete[] suteki_gfx;
}

/* Take an item stack; vblank builds it (SUB_ITEM_DETAIL_ITEM). */
void SubItemDetail::set_item_stack(ItemStack *stack)
{
    animal_icon_on = false;
    break_icon_on = false;
    crops_icon_on = false;
    pending_build = SUB_ITEM_DETAIL_ITEM;
    item_stack = *stack;
}

/* Fill the panel from one stack.
 *
 * Releases the previous message, clears BG0 and reloads the panel's BG1 characters, palette and BG3
 * screen. An empty stack only clears the BG1 and BG2 screens; a graded item (is_graded) gets the
 * two "item_up" screens, the three grade bars and the rank label, any other item only clears them;
 * then the message window is blitted and the panel marked built (update() makes the message). */
void SubItemDetail::build_item(ItemStack *stack)
{
    const GXCharFmt16 *characters;
    const GXRgb *palette;
    const GXScrFmtText *screen;
    GXScrFmtText *message_window;
    int res_size;
    int size;
    u16 *bg1_screen;

    if (built) {
        if (message != 0) {
            delete message;
            message = 0;
        }
        built = false;
    }
    MI_CpuClearFast(bg_screen_buffers[SUB_LAYER_BG0], BG_SCREEN_VISIBLE_BYTES);
    GXS_LoadBG0Scr(bg_screen_buffers[SUB_LAYER_BG0], 0, BG_SCREEN_VISIBLE_BYTES);
    characters = static_cast<const GXCharFmt16 *>(item_gfx_table->data_by_name("menu_up01.kncg"));
    res_size = item_gfx_table->size_by_name("menu_up01.kncg");
    GXS_LoadBG1Char(characters, 0, res_size);
    palette = static_cast<const GXRgb *>(item_gfx_table->data_by_name("menu_up01.kncl"));
    res_size = item_gfx_table->size_by_name("menu_up01.kncl");
    GXS_LoadBGPltt(palette, 0, res_size);
    screen = static_cast<const GXScrFmtText *>(item_gfx_table->data_by_name("item_up_bg.knsc"));
    res_size = item_gfx_table->size_by_name("item_up_bg.knsc");
    GXS_LoadBG3Scr(screen, 0, res_size);

    if (stack->is_empty()) {
        has_content = false;
        MI_CpuClearFast(bg_screen_buffers[SUB_LAYER_BG0], BG_SCREEN_VISIBLE_BYTES);
        GXS_LoadBG0Scr(bg_screen_buffers[SUB_LAYER_BG0], 0, BG_SCREEN_VISIBLE_BYTES);
        size = item_gfx_table->size_by_name("item_up00.knsc");
        MI_CpuClearFast(bg_screen_buffers[SUB_LAYER_BG1], size);
        size = item_gfx_table->size_by_name("item_up01.knsc");
        MI_CpuClearFast(bg_screen_buffers[SUB_LAYER_BG2], size);
        return;
    }
    has_content = true;
    if (stack->is_graded()) {
        size = item_gfx_table->size_by_name("item_up00.knsc");
        screen = static_cast<const GXScrFmtText *>(item_gfx_table->data_by_name("item_up00.knsc"));
        bg1_screen = bg_screen_buffers[SUB_LAYER_BG1];
        MIi_CpuCopy32(screen, bg1_screen, size);
        size = item_gfx_table->size_by_name("item_up01.knsc");
        screen = static_cast<const GXScrFmtText *>(item_gfx_table->data_by_name("item_up01.knsc"));
        MIi_CpuCopy32(screen, bg_screen_buffers[SUB_LAYER_BG2], size);
        grade_bar_draw(ITEM_GRADE_BAR_QUALITY, stack->quality);
        grade_bar_draw(ITEM_GRADE_BAR_SIZE, stack->size);
        grade_bar_draw(ITEM_GRADE_BAR_FRESHNESS, stack->freshness);
        quality_rank_label_set(stack->quality_rank());
    } else {
        MI_CpuClearFast(bg_screen_buffers[SUB_LAYER_BG0], BG_SCREEN_VISIBLE_BYTES);
        bg1_screen = bg_screen_buffers[SUB_LAYER_BG1];
        MI_CpuClearFast(bg1_screen, BG_SCREEN_VISIBLE_BYTES);
        MI_CpuClearFast(bg_screen_buffers[SUB_LAYER_BG2], BG_SCREEN_VISIBLE_BYTES);
        GXS_LoadBG0Scr(bg_screen_buffers[SUB_LAYER_BG0], 0, BG_SCREEN_VISIBLE_BYTES);
    }
    message_window =
        static_cast<GXScrFmtText *>(item_gfx_table->data_by_name("item_up_msgwin.knsc"));
    screen_entries_copy(message_window, bg1_screen, 32, 8);
    built = true;
    text_dirty = true;
    pending_text = SUB_ITEM_DETAIL_ITEM;
}

/* Fill the panel with a shipped item.
 *
 * item_id == -1 clears the BG1 and BG2 screens. Otherwise an ItemStack is built from the shipping
 * page's quality, size and freshness (GameState::shipping_best_get); a graded item gets the two
 * "item_up" screens, the three grade bars and the rank label; then the message window is blitted
 * and the item's message created. All that the shipping lists hold is graded; an ungraded item
 * would leave the last one's bars and label standing. */
void SubItemDetail::build_shipped_item(int item_id)
{
    ItemStack stack;
    unsigned char *grades;
    int size;

    if (built) {
        if (message != 0) {
            delete message;
            message = 0;
        }
        built = false;
    }

    if (item_id != -1) {
        stack.item_id = (short)item_id;
        grades = GameState::instance()->shipping_best_get(item_id);
        stack.quality = grades[ITEM_GRADE_BAR_QUALITY];
        stack.size = grades[ITEM_GRADE_BAR_SIZE];
        stack.freshness = grades[ITEM_GRADE_BAR_FRESHNESS];
        stack.count = 1;
        has_content = true;

        if (stack.is_graded()) {
            size = item_gfx_table->size_by_name("item_up00.knsc");
            MIi_CpuCopy32(item_gfx_table->data_by_name("item_up00.knsc"),
                          bg_screen_buffers[SUB_LAYER_BG1], size);
            size = item_gfx_table->size_by_name("item_up01_2.knsc");
            MIi_CpuCopy32(item_gfx_table->data_by_name("item_up01_2.knsc"),
                          bg_screen_buffers[SUB_LAYER_BG2], size);
            grade_bar_draw(ITEM_GRADE_BAR_QUALITY, stack.quality);
            grade_bar_draw(ITEM_GRADE_BAR_SIZE, stack.size);
            grade_bar_draw(ITEM_GRADE_BAR_FRESHNESS, stack.freshness);
            quality_rank_label_set(stack.quality_rank());
        }

        screen_entries_copy(item_gfx_table->data_by_name("item_up_msgwin.knsc"),
                            bg_screen_buffers[SUB_LAYER_BG1], 32, 8);
        message = MessageManager::instance()->create_msg(MSG_BANK_ITEMS, stack.item_id, 8, 8,
                                                         MSG_MODE_INSTANT, 0, 0);
        built = true;
    } else {
        has_content = false;
        MI_CpuClearFast(bg_screen_buffers[SUB_LAYER_BG1],
                        item_gfx_table->size_by_name("item_up00.knsc"));
        MI_CpuClearFast(bg_screen_buffers[SUB_LAYER_BG2],
                        item_gfx_table->size_by_name("item_up01_2.knsc"));
    }
}

/* Arm the upgrade-cost message. pending_build = SUB_ITEM_DETAIL_UPGRADE_COST selects the upgrade
 * path in vblank; the three icon flags are cleared and the message id is stored. */
void SubItemDetail::set_upgrade_message(int message_id)
{
    animal_icon_on = false;
    break_icon_on = false;
    crops_icon_on = false;
    pending_build = SUB_ITEM_DETAIL_UPGRADE_COST;
    upgrade_message_id = message_id;
}

/* Fill the panel with the upgrade cost.
 *
 * Clears the BG0, BG1 and BG2 screens, loads the upgrade graphics (menu_up01.kncg / menu_up01.kncl
 * as CHAR/PLTT and item_up_bg.knsc as the background), then either blits the message window and
 * arms the text update (SUB_ITEM_DETAIL_UPGRADE_COST) or, for id == -1, clears the content flag. */
void SubItemDetail::build_upgrade_cost(int message_id)
{
    u16 *bg1_screen;
    u16 *bg2_screen;
    int size;

    if (built) {
        if (message != 0) {
            delete message;
            message = 0;
        }
        built = false;
    }

    MI_CpuClearFast(bg_screen_buffers[SUB_LAYER_BG0], BG_SCREEN_VISIBLE_BYTES);
    GXS_LoadBG0Scr(bg_screen_buffers[SUB_LAYER_BG0], 0, BG_SCREEN_VISIBLE_BYTES);
    size = item_gfx_table->size_by_name("item_up00.knsc");
    bg1_screen = bg_screen_buffers[SUB_LAYER_BG1];
    MI_CpuClearFast(bg1_screen, size);
    size = item_gfx_table->size_by_name("item_up01.knsc");
    bg2_screen = bg_screen_buffers[SUB_LAYER_BG2];
    MI_CpuClearFast(bg2_screen, size);
    GXS_LoadBG1Char(item_gfx_table->data_by_name("menu_up01.kncg"), 0,
                    item_gfx_table->size_by_name("menu_up01.kncg"));
    GXS_LoadBGPltt(item_gfx_table->data_by_name("menu_up01.kncl"), 0,
                   item_gfx_table->size_by_name("menu_up01.kncl"));
    GXS_LoadBG3Scr(item_gfx_table->data_by_name("item_up_bg.knsc"), 0,
                   item_gfx_table->size_by_name("item_up_bg.knsc"));

    if (message_id != -1) {
        screen_entries_copy(item_gfx_table->data_by_name("item_up_msgwin.knsc"), bg1_screen, 32, 8);
        built = true;
        text_dirty = true;
        pending_text = SUB_ITEM_DETAIL_UPGRADE_COST;
    } else {
        has_content = false;
        MI_CpuClearFast(bg1_screen, item_gfx_table->size_by_name("item_up00.knsc"));
        MI_CpuClearFast(bg2_screen, item_gfx_table->size_by_name("item_up01_2.knsc"));
    }
}

/* Take a tool stack; vblank builds it (SUB_ITEM_DETAIL_TOOL). */
void SubItemDetail::set_tool_stack(ItemStack *stack)
{
    animal_icon_on = false;
    break_icon_on = false;
    crops_icon_on = false;
    pending_build = SUB_ITEM_DETAIL_TOOL;
    tool_stack = *stack;
}

/* Fill the panel with a tool stack.
 *
 * Clears the BG0, BG1 and BG2 screens and releases the message. An empty stack ends there, with the
 * text and the tool's icons off. Otherwise the tool graphics go in: menu_up07.kncg / menu_up07.kncl
 * as CHAR/PLTT, suteki_up_bg00.knsc as the background and suteki_up.knsc into the BG1 screen; the
 * text update is armed (SUB_ITEM_DETAIL_TOOL). */
void SubItemDetail::build_tool(ItemStack *stack)
{
    u16 *bg1_screen;

    glyph_cursor = TOOL_MESSAGE_GLYPHS;
    MI_CpuClearFast(bg_screen_buffers[SUB_LAYER_BG0], BG_SCREEN_VISIBLE_BYTES);
    GXS_LoadBG0Scr(bg_screen_buffers[SUB_LAYER_BG0], 0, BG_SCREEN_VISIBLE_BYTES);
    bg1_screen = bg_screen_buffers[SUB_LAYER_BG1];
    MI_CpuClearFast(bg1_screen, BG_SCREEN_VISIBLE_BYTES);
    MI_CpuClearFast(bg_screen_buffers[SUB_LAYER_BG2], BG_SCREEN_VISIBLE_BYTES);

    if (built) {
        if (message != 0) {
            delete message;
            message = 0;
        }
        built = false;
    }

    if (stack->is_empty()) {
        has_content = false;
        built = false;
        text_dirty = false;
        pending_text = SUB_ITEM_DETAIL_NONE;
        animal_icon_on = false;
        break_icon_on = false;
        crops_icon_on = false;
        return;
    }

    has_content = true;

    GXS_LoadBG1Char(suteki_gfx_table->data_by_name("menu_up07.kncg"), 0,
                    suteki_gfx_table->size_by_name("menu_up07.kncg"));
    GXS_LoadBGPltt(suteki_gfx_table->data_by_name("menu_up07.kncl"), 0x60,
                   suteki_gfx_table->size_by_name("menu_up07.kncl"));
    GXS_LoadBG3Scr(suteki_gfx_table->data_by_name("suteki_up_bg00.knsc"), 0,
                   suteki_gfx_table->size_by_name("suteki_up_bg00.knsc"));
    {
        int size = suteki_gfx_table->size_by_name("suteki_up.knsc");
        MIi_CpuCopyFast(suteki_gfx_table->data_by_name("suteki_up.knsc"), bg1_screen, size);
    }

    built = true;
    text_dirty = true;
    pending_text = SUB_ITEM_DETAIL_TOOL;
}

/* Per-frame update of the panel.
 *
 * The first half resolves the pending text (pending_text / text_dirty): an upgrade cost creates its
 * message, a tool the tool message plus that tool's effect rows, and an item the plain item message
 * plus its special cases. The tail scrolls BG3 by a pixel and advances the rank-label animation. */
bool SubItemDetail::update()
{
    static const char *const infinite_text[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "all",
        /* LANGUAGE_FRENCH */ "Inf.",
        /* LANGUAGE_GERMAN */ "Ewig",
        /* LANGUAGE_ITALIAN */ "Inf.",
        /* LANGUAGE_SPANISH */ "Inft",
    };

    if (text_dirty) {
        if (pending_text == SUB_ITEM_DETAIL_UPGRADE_COST) {
            animal_icon_on = false;
            break_icon_on = false;
            crops_icon_on = false;
            message = MessageManager::instance()->create_msg(MSG_BANK_UPGRADES, upgrade_message_id,
                                                             8, 8, MSG_MODE_INSTANT, 0, 0);
            text_dirty = false;
        } else if (pending_text == SUB_ITEM_DETAIL_TOOL) {
            if (tool_stack.item_id != -1) {
                if (tool_stack.item_id == ITEM_WATERING_CAN) {
                    if (tool_stack.orange == CAN_ORANGE_NO_DRAIN) {
                        MessageManager::instance()->slot_set(0, infinite_text[LANGUAGE_ENGLISH]);
                    } else {
                        MessageManager::instance()->slot_set_int(0, tool_stack.water);
                    }
                } else if (tool_stack.item_id == ITEM_PEDOMETER) {
                    MessageManager::instance()->slot_set_int(
                        0, GameState::instance()->pedometer_steps);
                }
                message = MessageManager::instance()->create_msg(MSG_BANK_ITEMS, tool_stack.item_id,
                                                                 8, 8, MSG_MODE_INSTANT, 0, 0);
                text_dirty = false;
                switch (tool_stack.item_id) {
                case ITEM_SICKLE:
                    sickle_effects(&tool_stack);
                    break;
                case ITEM_HOE:
                    hoe_effects(&tool_stack);
                    break;
                case ITEM_AXE:
                    axe_effects(&tool_stack);
                    break;
                case ITEM_HAMMER:
                    hammer_effects(&tool_stack);
                    break;
                case ITEM_WATERING_CAN:
                    watering_can_effects(&tool_stack);
                    break;
                case ITEM_BRUSH:
                    brush_effects(&tool_stack);
                    break;
                case ITEM_MILKER:
                    milker_effects(&tool_stack);
                    break;
                case ITEM_CLIPPER:
                    clipper_effects(&tool_stack);
                    break;
                }
                draw_tool_effect_rows(&tool_stack);
            }
        } else {
            animal_icon_on = false;
            break_icon_on = false;
            crops_icon_on = false;
            if (item_stack.item_id != -1) {
                if (item_stack.item_id == ITEM_WATERING_CAN) {
                    if (item_stack.orange == CAN_ORANGE_NO_DRAIN) {
                        MessageManager::instance()->slot_set(0, infinite_text[LANGUAGE_ENGLISH]);
                    } else {
                        MessageManager::instance()->slot_set_int(0, item_stack.water);
                    }
                } else if (item_stack.item_id == ITEM_PEDOMETER) {
                    MessageManager::instance()->slot_set_int(
                        0, GameState::instance()->pedometer_steps);
                } else if (item_stack.item_id == ITEM_DOG || item_stack.item_id == ITEM_CHICK ||
                           item_stack.item_id == ITEM_CHICKEN) {
                    /* A carried animal: its message has the animal's name in slot 0. */
                    MessageManager::instance()->slot_set(0, scene->player->animal->record->name);
                }
                message = MessageManager::instance()->create_msg(MSG_BANK_ITEMS, item_stack.item_id,
                                                                 8, 8, MSG_MODE_INSTANT, 0, 0);
                text_dirty = false;
            }
        }
        pending_text = SUB_ITEM_DETAIL_NONE;
    }

    if (!has_content) {
        animal_icon_on = false;
        break_icon_on = false;
        crops_icon_on = false;
    }
    bg3_scroll_x = bg3_scroll_x - 1;
    bg3_scroll_y = bg3_scroll_y - 1;
    quality_rank_update();
    return true;
}

/* Submit the tool's icons. */
void SubItemDetail::render()
{
    sprite_oam_shadow_clear(GX_DEFAULT_DMAID);
    sprite_screen_configure(sub_oam_shadow, ARRAY_COUNT(sub_oam_shadow), SPRITE_ENGINE_SUB);
    sprite_view_scroll_set(0, 0);
    icons_submit();
    sprite_layer_drain();
}

/* Per-frame sub-screen commit of the panel: runs the pending build (item stack, tool stack or
 * upgrade message id), uploads the BG1 and BG2 screen buffers, sets the BG3 scroll and flushes the
 * sub OAM, then loads the rank label's palette. */
void SubItemDetail::vblank()
{
    if (pending_build != SUB_ITEM_DETAIL_NONE) {
        switch (pending_build) {
        case SUB_ITEM_DETAIL_ITEM:
            build_item(&item_stack);
            break;
        case SUB_ITEM_DETAIL_TOOL:
            build_tool(&tool_stack);
            break;
        case SUB_ITEM_DETAIL_UPGRADE_COST:
            build_upgrade_cost(upgrade_message_id);
            break;
        }
        pending_build = SUB_ITEM_DETAIL_NONE;
    }
    GXS_LoadBG1Scr(bg_screen_buffers[SUB_LAYER_BG1], 0, BG_SCREEN_VISIBLE_BYTES);
    GXS_LoadBG2Scr(bg_screen_buffers[SUB_LAYER_BG2], 0, BG_SCREEN_VISIBLE_BYTES);
    G2S_SetBG3Offset(bg3_scroll_x, bg3_scroll_y);
    sprite_oam_shadow_flush(SPRITE_ENGINE_SUB);
    quality_rank_palette_load();
}

/* Show the rank label of a QualityRank at tile (25, 16) of BG2; rank S also starts the label's
 * shimmer (quality_rank_update). */
void SubItemDetail::quality_rank_label_set(QualityRank quality_rank)
{
    quality_rank_shimmers = false;
    switch (quality_rank) {
    case QUALITY_RANK_D:
        screen_entries_copy(item_gfx_table->data_by_name("item_up_rank_d.knsc"),
                            &bg_screen_buffers[SUB_LAYER_BG2][bg_screen_entry(25, 16)], 6, 6);
        break;
    case QUALITY_RANK_C:
        screen_entries_copy(item_gfx_table->data_by_name("item_up_rank_c.knsc"),
                            &bg_screen_buffers[SUB_LAYER_BG2][bg_screen_entry(25, 16)], 6, 6);
        break;
    case QUALITY_RANK_B:
        screen_entries_copy(item_gfx_table->data_by_name("item_up_rank_b.knsc"),
                            &bg_screen_buffers[SUB_LAYER_BG2][bg_screen_entry(25, 16)], 6, 6);
        break;
    case QUALITY_RANK_A:
        screen_entries_copy(item_gfx_table->data_by_name("item_up_rank_a.knsc"),
                            &bg_screen_buffers[SUB_LAYER_BG2][bg_screen_entry(25, 16)], 6, 6);
        break;
    case QUALITY_RANK_S:
        screen_entries_copy(item_gfx_table->data_by_name("item_up_rank_s.knsc"),
                            &bg_screen_buffers[SUB_LAYER_BG2][bg_screen_entry(25, 16)], 6, 6);
        quality_rank_shimmers = true;
        quality_rank_palette_dirty = false;
        quality_rank_frame = QUALITY_RANK_FRAME_STILL;
        quality_rank_timer = quality_rank_frame_timers[quality_rank_frame];
        break;
    }
}

/* Step the S-rank label's shimmer: count the frame's time down, then the next QualityRankFrame,
 * whose palette vblank loads. */
void SubItemDetail::quality_rank_update()
{
    if (!quality_rank_shimmers || quality_rank_timer == 0)
        return;
    if (--quality_rank_timer != 0)
        return;
    quality_rank_frame++;
    if (quality_rank_frame > QUALITY_RANK_FRAME_COUNT - 1)
        quality_rank_frame = QUALITY_RANK_FRAME_STILL;
    quality_rank_timer = quality_rank_frame_timers[quality_rank_frame];
    quality_rank_palette_dirty = true;
}

/* Load the rank label's palette when quality_rank_palette_dirty is set.
 *
 * The current frame (QualityRankFrame) selects one of the six "s_rankN.kncl", which goes to byte
 * offset 0xE0 of the sub BG palette. The dirty flag is cleared afterwards, for an out-of-range
 * frame too. */
void SubItemDetail::quality_rank_palette_load()
{
    if (!quality_rank_palette_dirty)
        return;

    switch (quality_rank_frame) {
    case QUALITY_RANK_FRAME_STILL:
        GXS_LoadBGPltt(item_gfx_table->data_by_name("s_rank0.kncl"), 0xe0,
                       item_gfx_table->size_by_name("s_rank0.kncl"));
        break;
    case QUALITY_RANK_FRAME_SHIMMER_1:
        GXS_LoadBGPltt(item_gfx_table->data_by_name("s_rank1.kncl"), 0xe0,
                       item_gfx_table->size_by_name("s_rank1.kncl"));
        break;
    case QUALITY_RANK_FRAME_SHIMMER_2:
        GXS_LoadBGPltt(item_gfx_table->data_by_name("s_rank2.kncl"), 0xe0,
                       item_gfx_table->size_by_name("s_rank2.kncl"));
        break;
    case QUALITY_RANK_FRAME_SHIMMER_3:
        GXS_LoadBGPltt(item_gfx_table->data_by_name("s_rank3.kncl"), 0xe0,
                       item_gfx_table->size_by_name("s_rank3.kncl"));
        break;
    case QUALITY_RANK_FRAME_SHIMMER_4:
        GXS_LoadBGPltt(item_gfx_table->data_by_name("s_rank4.kncl"), 0xe0,
                       item_gfx_table->size_by_name("s_rank4.kncl"));
        break;
    case QUALITY_RANK_FRAME_SHIMMER_5:
        GXS_LoadBGPltt(item_gfx_table->data_by_name("s_rank5.kncl"), 0xe0,
                       item_gfx_table->size_by_name("s_rank5.kncl"));
        break;
    }
    quality_rank_palette_dirty = false;
}

/* Draw one of the three grade bars, with a full cell per 20 points and a half cell for another
 * 10. */
void SubItemDetail::grade_bar_draw(ItemGradeBar bar, int grade)
{
    GXScrFmtText *half;
    GXScrFmtText *full;
    int full_cell_count;
    int cell;
    int column;
    int row_offset = 0;
    bool has_half;

    switch (bar) {
    case ITEM_GRADE_BAR_QUALITY:
        half = static_cast<GXScrFmtText *>(item_gfx_table->data_by_name("item_up_pt_situ.knsc"));
        full = static_cast<GXScrFmtText *>(item_gfx_table->data_by_name("item_up_pt_situ2.knsc"));
        break;
    case ITEM_GRADE_BAR_SIZE:
        half = static_cast<GXScrFmtText *>(item_gfx_table->data_by_name("item_up_pt_ryo.knsc"));
        full = static_cast<GXScrFmtText *>(item_gfx_table->data_by_name("item_up_pt_ryo2.knsc"));
        row_offset = ITEM_GRADE_BAR_SIZE * ITEM_GRADE_BAR_ROWS;
        break;
    case ITEM_GRADE_BAR_FRESHNESS:
        half = static_cast<GXScrFmtText *>(item_gfx_table->data_by_name("item_up_pt_sen.knsc"));
        full = static_cast<GXScrFmtText *>(item_gfx_table->data_by_name("item_up_pt_sen2.knsc"));
        row_offset = ITEM_GRADE_BAR_FRESHNESS * ITEM_GRADE_BAR_ROWS;
        break;
    }
    has_half = grade % ITEM_GRADE_BAR_CELL_POINTS >= ITEM_GRADE_BAR_CELL_POINTS / 2;
    full_cell_count = grade / (ITEM_GRADE_BAR_CELL_POINTS / 2) / 2; /* half cells, then full ones */
    cell = 0;
    if (full_cell_count > 0 && cell < full_cell_count) {
        column = ITEM_GRADE_BAR_LEFT;
        do {
            screen_entries_copy(full,
                                &bg_screen_buffers[SUB_LAYER_BG2][bg_screen_entry(
                                    column, grade_bar_row + row_offset)],
                                2, 2);
            ++cell;
            column += ITEM_GRADE_BAR_CELL_WIDTH;
        } while (cell < full_cell_count);
    }
    if (has_half)
        screen_entries_copy(half,
                            &bg_screen_buffers[SUB_LAYER_BG2][bg_screen_entry(
                                cell * ITEM_GRADE_BAR_CELL_WIDTH + ITEM_GRADE_BAR_LEFT,
                                grade_bar_row + row_offset)],
                            2, 2);
}

/* The axe's effect rows: the break icon (frame by the Yellow count), the material
 * multiplier and, with Purple Wonderfuls, the "Double Money" row (the G each use pays). */
void SubItemDetail::axe_effects(ItemStack *stack)
{
    static BgTilePos strip_pos = {0, 14};
    static const char *const material_text[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "Material Multiplier:",
        /* LANGUAGE_FRENCH */ "Nb mat\xa3riau ramass\xa3",
        /* LANGUAGE_GERMAN */ "Material pro Einsatz",
        /* LANGUAGE_ITALIAN */ "N\x81\x8b mater. raccolti",
        /* LANGUAGE_SPANISH */ "Material recogido",
    };
    static const char *const money_text[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "Double Money",
        /* LANGUAGE_FRENCH */ "Argent augment\xa3",
        /* LANGUAGE_GERMAN */ "Geld vermehren",
        /* LANGUAGE_ITALIAN */ "Raddoppia denaro",
        /* LANGUAGE_SPANISH */ "Duplicar dinero",
    };
    WonderfulCounts *counts = (WonderfulCounts *)stack;
    SubFontManager &font = *this;
    int screen_entry;

    break_icon_init();
    if (counts->yellow_count >= 3)
        break_icon.init(BREAK_ICON_AXE_YELLOW_3);
    else if (counts->yellow_count >= 1)
        break_icon.init(BREAK_ICON_AXE_YELLOW_1);
    else
        break_icon.init(BREAK_ICON_AXE);
    break_icon_on = true;
    screen_entry = strip_pos.screen_entry();
    screen_entries_copy(suteki_gfx_table->data_by_name("suteki_kowaseru.knsc"),
                        &bg_screen_buffers[SUB_LAYER_BG1][screen_entry], 32, 3);
    font.draw_text(material_text[LANGUAGE_ENGLISH], 1, 17, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT,
                   1);
    font.draw_value(counts->orange_count + 1, 26, 17, 0, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT);
    font.draw_text("x", 29, 17, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT, 1);
    if (counts->purple_count == 0)
        return;
    font.draw_text(money_text[LANGUAGE_ENGLISH], 1, 19, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT, 1);
    font.draw_value(counts->purple_count * PURPLE_WONDERFUL_PAY, 26, 19, 0, SUB_FONT_MENU_YELLOW,
                    SUB_FONT_ROW_TEXT);
    font.draw_text(" G", 29, 19, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT, 1);
}

/* The sickle's effect rows: the crops icon, the crop multiplier and, with Purple
 * Wonderfuls, the "Double Money" row (the G each use pays). */
void SubItemDetail::sickle_effects(ItemStack *stack)
{
    static BgTilePos strip_pos = {0, 14};
    static const char *crop_text[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "Crop Multiplier:",
        /* LANGUAGE_FRENCH */
        "R\xa3"
        "colte ramass\xa3"
        "e",
        /* LANGUAGE_GERMAN */ "Ernte pro Einsatz",
        /* LANGUAGE_ITALIAN */ "Raccogli le colture",
        /* LANGUAGE_SPANISH */ "N\x81\x8b de productos rec:",
    };
    static const char *money_text[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "Double Money",
        /* LANGUAGE_FRENCH */ "Argent augment\xa3",
        /* LANGUAGE_GERMAN */ "Geld vermehren",
        /* LANGUAGE_ITALIAN */ "Raddoppia denaro",
        /* LANGUAGE_SPANISH */ "Duplicar dinero",
    };
    WonderfulCounts *counts = (WonderfulCounts *)stack;
    SubFontManager &font = *this;
    int screen_entry;

    crops_icon_init();
    crops_icon.init(counts->yellow_count);
    crops_icon_on = true;
    screen_entry = strip_pos.screen_entry();
    screen_entries_copy(suteki_gfx_table->data_by_name("suteki_karitoreru.knsc"),
                        &bg_screen_buffers[SUB_LAYER_BG1][screen_entry], 32, 3);
    font.draw_text(crop_text[LANGUAGE_ENGLISH], 1, 17, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT, 1);
    font.draw_value(counts->orange_count + 1, 26, 17, 0, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT);
    font.draw_text("x", 29, 17, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT, 1);
    if (counts->purple_count == 0)
        return;
    font.draw_text(money_text[LANGUAGE_ENGLISH], 1, 19, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT, 1);
    font.draw_value(counts->purple_count * PURPLE_WONDERFUL_PAY, 26, 19, 0, SUB_FONT_MENU_YELLOW,
                    SUB_FONT_ROW_TEXT);
    font.draw_text(" G", 29, 19, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT, 1);
}

/* The hoe's effect pictures: tilling, and the paddy when the hoe has a Yellow Wonderful. */
void SubItemDetail::hoe_effects(ItemStack *stack)
{
    static BgTilePos till_pos = {0, 14};
    static BgTilePos paddy_pos = {25, 14};
    WonderfulCounts *counts = (WonderfulCounts *)stack;
    int screen_entry;

    screen_entry = till_pos.screen_entry();
    screen_entries_copy(suteki_gfx_table->data_by_name("suteki_tagayaseru.knsc"),
                        &bg_screen_buffers[SUB_LAYER_BG1][screen_entry], 32, 3);
    if (counts->yellow_count == 0)
        return;
    screen_entry = paddy_pos.screen_entry();
    screen_entries_copy(suteki_gfx_table->data_by_name("suteki_suiden.knsc"),
                        &bg_screen_buffers[SUB_LAYER_BG1][screen_entry], 7, 3);
}

/* The watering can's effect rows: water per square, the capacity (the infinity sign with five
 * Orange Wonderfuls) and, with Purple Wonderfuls, the "Double Money" row (the G each use pays). */
void SubItemDetail::watering_can_effects(ItemStack *stack)
{
    static const char *water_text[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "Water for 1 Square:",
        /* LANGUAGE_FRENCH */ "Litre par arrosage",
        /* LANGUAGE_GERMAN */ "Liter pro Einsatz",
        /* LANGUAGE_ITALIAN */ "Acqua per 1 quad.",
        /* LANGUAGE_SPANISH */ "Agua para 1 espacio:",
    };
    static const char *capacity_text[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "Water Capacity:",
        /* LANGUAGE_FRENCH */
        "Eau stock\xa3"
        "e",
        /* LANGUAGE_GERMAN */
        "Fassungsverm\xb6"
        "gen",
        /* LANGUAGE_ITALIAN */ "Acqua raccolta",
        /* LANGUAGE_SPANISH */ "Agua para almacenar:",
    };
    static BgTilePos infinity_pos = {25, 16};
    static const char *const unit_text[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "",
        /* LANGUAGE_FRENCH */ "L",
        /* LANGUAGE_GERMAN */ "",
        /* LANGUAGE_ITALIAN */ "quad.",
        /* LANGUAGE_SPANISH */ "Esp",
    };
    static const char *const money_text[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "Double Money",
        /* LANGUAGE_FRENCH */ "Argent augment\xa3",
        /* LANGUAGE_GERMAN */ "Geld vermehren",
        /* LANGUAGE_ITALIAN */ "Raddoppia denaro",
        /* LANGUAGE_SPANISH */ "Duplicar dinero",
    };
    WonderfulCounts *counts = (WonderfulCounts *)stack;
    SubFontManager &font = *this;
    int screen_entry;

    font.draw_text(water_text[LANGUAGE_ENGLISH], 1, 14, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT, 1);
    font.draw_value(counts->yellow_count + 1, 26, 14, 0, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT);
    font.draw_text(capacity_text[LANGUAGE_ENGLISH], 1, 16, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT,
                   1);
    if (counts->orange_count < CAN_ORANGE_NO_DRAIN) {
        font.draw_value((counts->orange_count + 1) * CAN_WATER_PER_ORANGE, 26, 16, 0,
                        SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT);
        font.draw_text(unit_text[LANGUAGE_ENGLISH], 27, 16, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT,
                       1);
    } else {
        screen_entry = infinity_pos.screen_entry();
        screen_entries_copy(suteki_gfx_table->data_by_name("suteki_infinity.knsc"),
                            &bg_screen_buffers[SUB_LAYER_BG1][screen_entry], 3, 2);
    }
    if (counts->purple_count == 0)
        return;
    font.draw_text(money_text[LANGUAGE_ENGLISH], 1, 18, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT, 1);
    font.draw_value(counts->purple_count * PURPLE_WONDERFUL_PAY, 26, 18, 0, SUB_FONT_MENU_YELLOW,
                    SUB_FONT_ROW_TEXT);
    font.draw_text(" G", 29, 18, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT, 1);
}

/* The hammer's effect rows: the break icon (frame by the Yellow count), the
 * material multiplier and, with Purple Wonderfuls, the "Double Money" row (the G each use pays). */
void SubItemDetail::hammer_effects(ItemStack *stack)
{
    static BgTilePos strip_pos = {0, 14};
    static const char *material_text[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "Material Multiplier:",
        /* LANGUAGE_FRENCH */ "Nb mat./min. ramass\xa3",
        /* LANGUAGE_GERMAN */ "Mat./Erz pro Einsatz",
        /* LANGUAGE_ITALIAN */ "N\x81\x8b mat/min raccolti",
        /* LANGUAGE_SPANISH */ "mat/mineral recogido",
    };
    static const char *const money_text[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "Double Money",
        /* LANGUAGE_FRENCH */ "Argent augment\xa3",
        /* LANGUAGE_GERMAN */ "Geld vermehren",
        /* LANGUAGE_ITALIAN */ "Raddoppia denaro",
        /* LANGUAGE_SPANISH */ "Duplicar dinero",
    };
    WonderfulCounts *counts = (WonderfulCounts *)stack;
    SubFontManager &font = *this;
    int screen_entry;

    break_icon_init();
    if (counts->yellow_count >= 3)
        break_icon.init(BREAK_ICON_HAMMER_YELLOW_3);
    else if (counts->yellow_count >= 2)
        break_icon.init(BREAK_ICON_HAMMER_YELLOW_2);
    else if (counts->yellow_count >= 1)
        break_icon.init(BREAK_ICON_HAMMER_YELLOW_1);
    else
        break_icon.init(BREAK_ICON_HAMMER);
    break_icon_on = true;
    screen_entry = strip_pos.screen_entry();
    screen_entries_copy(suteki_gfx_table->data_by_name("suteki_kowaseru.knsc"),
                        &bg_screen_buffers[SUB_LAYER_BG1][screen_entry], 32, 3);
    font.draw_text(material_text[LANGUAGE_ENGLISH], 1, 17, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT,
                   1);
    font.draw_value(counts->orange_count + 1, 26, 17, 0, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT);
    font.draw_text("x", 29, 17, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT, 1);
    if (counts->purple_count == 0)
        return;
    font.draw_text(money_text[LANGUAGE_ENGLISH], 1, 19, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT, 1);
    font.draw_value(counts->purple_count * PURPLE_WONDERFUL_PAY, 26, 19, 0, SUB_FONT_MENU_YELLOW,
                    SUB_FONT_ROW_TEXT);
    font.draw_text(" G", 29, 19, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT, 1);
}

/* The brush's effect rows: the animal icon, love up, stress down and, with
 * Purple Wonderfuls, the "Double Money" row (the G each use pays). */
void SubItemDetail::brush_effects(ItemStack *stack)
{
    static BgTilePos strip_pos = {0, 14};
    static const char *const love_text[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "Love up",
        /* LANGUAGE_FRENCH */ "Amour augment\xa3",
        /* LANGUAGE_GERMAN */ "Zuneigung rauf",
        /* LANGUAGE_ITALIAN */ "Aumento amore",
        /* LANGUAGE_SPANISH */ "M\xbds cari\xc1o",
    };
    static const char *const stress_text[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "Stress down",
        /* LANGUAGE_FRENCH */ "Stress diminu\xa3",
        /* LANGUAGE_GERMAN */ "Stress runter",
        /* LANGUAGE_ITALIAN */ "Riduzione stress",
        /* LANGUAGE_SPANISH */ "Menos estr\xa3s",
    };
    static const char *const money_text[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "Double Money",
        /* LANGUAGE_FRENCH */ "Argent augment\xa3",
        /* LANGUAGE_GERMAN */ "Geld vermehren",
        /* LANGUAGE_ITALIAN */ "Raddoppia denaro",
        /* LANGUAGE_SPANISH */ "Duplicar dinero",
    };
    WonderfulCounts *counts = (WonderfulCounts *)stack;
    SubFontManager &font = *this;
    int screen_entry;

    animal_icon_init();
    animal_icon.init(ANIMAL_ICON_BRUSH);
    animal_icon_on = true;
    screen_entry = strip_pos.screen_entry();
    screen_entries_copy(suteki_gfx_table->data_by_name("suteki_burasikake.knsc"),
                        &bg_screen_buffers[SUB_LAYER_BG1][screen_entry], 32, 3);
    font.draw_text(love_text[LANGUAGE_ENGLISH], 1, 17, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT, 1);
    font.draw_text("+", 22, 17, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT, 1);
    font.draw_value(counts->yellow_count + GROOMING_LOVE_BASE, 26, 17, 0, SUB_FONT_MENU_YELLOW,
                    SUB_FONT_ROW_TEXT);
    font.draw_text(stress_text[LANGUAGE_ENGLISH], 1, 19, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT,
                   1);
    font.draw_text("-", 22, 19, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT, 1);
    font.draw_value(counts->orange_count * BRUSH_STRESS_PER_ORANGE + BRUSH_STRESS_BASE, 26, 19, 0,
                    SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT);
    if (counts->purple_count == 0)
        return;
    font.draw_text(money_text[LANGUAGE_ENGLISH], 1, 21, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT, 1);
    font.draw_value(counts->purple_count * PURPLE_WONDERFUL_PAY, 26, 21, 0, SUB_FONT_MENU_YELLOW,
                    SUB_FONT_ROW_TEXT);
    font.draw_text(" G", 29, 21, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT, 1);
}

/* The milker's effect rows: the animal icon, love up, the milk multiplier and,
 * with Purple Wonderfuls, the "Double Money" row (the G each use pays). */
void SubItemDetail::milker_effects(ItemStack *stack)
{
    static BgTilePos strip_pos = {0, 14};
    static const char *const love_text[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "Love up",
        /* LANGUAGE_FRENCH */ "Amour augment\xa3",
        /* LANGUAGE_GERMAN */ "Zuneigung rauf",
        /* LANGUAGE_ITALIAN */ "Aumento amore",
        /* LANGUAGE_SPANISH */ "M\xbds cari\xc1o",
    };
    static const char *milk_text[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "Milk Multiplier:",
        /* LANGUAGE_FRENCH */ "Nb vaches traites",
        /* LANGUAGE_GERMAN */ "Milch pro Einsatz",
        /* LANGUAGE_ITALIAN */ "N\x81\x8b di mucche munte",
        /* LANGUAGE_SPANISH */
        "N\xdf orde\xc1"
        "adas",
    };
    static const char *const money_text[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "Double Money",
        /* LANGUAGE_FRENCH */ "Argent augment\xa3",
        /* LANGUAGE_GERMAN */ "Geld vermehren",
        /* LANGUAGE_ITALIAN */ "Raddoppia denaro",
        /* LANGUAGE_SPANISH */ "Duplicar dinero",
    };
    WonderfulCounts *counts = (WonderfulCounts *)stack;
    SubFontManager &font = *this;
    int screen_entry;

    animal_icon_init();
    animal_icon.init(ANIMAL_ICON_MILKER);
    animal_icon_on = true;
    screen_entry = strip_pos.screen_entry();
    screen_entries_copy(suteki_gfx_table->data_by_name("suteki_titisibori.knsc"),
                        &bg_screen_buffers[SUB_LAYER_BG1][screen_entry], 32, 3);
    font.draw_text(love_text[LANGUAGE_ENGLISH], 1, 17, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT, 1);
    font.draw_text("+", 22, 17, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT, 1);
    font.draw_value(counts->yellow_count + 1, 26, 17, 0, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT);
    font.draw_text(milk_text[LANGUAGE_ENGLISH], 1, 19, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT, 1);
    font.draw_value(counts->orange_count + 1, 26, 19, 0, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT);
    font.draw_text("x", 29, 19, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT, 1);
    if (counts->purple_count == 0)
        return;
    font.draw_text(money_text[LANGUAGE_ENGLISH], 1, 21, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT, 1);
    font.draw_value(counts->purple_count * PURPLE_WONDERFUL_PAY, 26, 21, 0, SUB_FONT_MENU_YELLOW,
                    SUB_FONT_ROW_TEXT);
    font.draw_text(" G", 29, 21, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT, 1);
}

/* The clipper's effect rows: the animal icon, love up, the wool multiplier and,
 * with Purple Wonderfuls, the "Double Money" row (the G each use pays). */
void SubItemDetail::clipper_effects(ItemStack *stack)
{
    static BgTilePos strip_pos = {0, 14};
    static const char *const love_text[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "Love up",
        /* LANGUAGE_FRENCH */ "Amour augment\xa3",
        /* LANGUAGE_GERMAN */ "Zuneigung rauf",
        /* LANGUAGE_ITALIAN */ "Aumento amore",
        /* LANGUAGE_SPANISH */ "M\xbds cari\xc1o",
    };
    static const char *wool_text[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "Wool Multiplier:",
        /* LANGUAGE_FRENCH */ "Nb moutons tondus",
        /* LANGUAGE_GERMAN */ "Wolle pro Einsatz",
        /* LANGUAGE_ITALIAN */ "N\x81\x8b di pecore tosate",
        /* LANGUAGE_SPANISH */ "N\xdf esquiladas",
    };
    static const char *money_text[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "Double Money",
        /* LANGUAGE_FRENCH */ "Argent augment\xa3",
        /* LANGUAGE_GERMAN */ "Geld vermehren",
        /* LANGUAGE_ITALIAN */ "Raddoppia denaro",
        /* LANGUAGE_SPANISH */ "Duplicar dinero",
    };
    WonderfulCounts *counts = (WonderfulCounts *)stack;
    SubFontManager &font = *this;
    int screen_entry;

    animal_icon_init();
    animal_icon.init(ANIMAL_ICON_CLIPPER);
    animal_icon_on = true;
    screen_entry = strip_pos.screen_entry();
    screen_entries_copy(suteki_gfx_table->data_by_name("suteki_kegari.knsc"),
                        &bg_screen_buffers[SUB_LAYER_BG1][screen_entry], 32, 3);
    font.draw_text(love_text[LANGUAGE_ENGLISH], 1, 17, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT, 1);
    font.draw_text("+", 22, 17, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT, 1);
    font.draw_value(counts->yellow_count + GROOMING_LOVE_BASE, 26, 17, 0, SUB_FONT_MENU_YELLOW,
                    SUB_FONT_ROW_TEXT);
    font.draw_text(wool_text[LANGUAGE_ENGLISH], 1, 19, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT, 1);
    font.draw_value(counts->orange_count + 1, 26, 19, 0, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT);
    font.draw_text("x", 29, 19, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT, 1);
    if (counts->purple_count == 0)
        return;
    font.draw_text(money_text[LANGUAGE_ENGLISH], 1, 21, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT, 1);
    font.draw_value(counts->purple_count * PURPLE_WONDERFUL_PAY, 26, 21, 0, SUB_FONT_MENU_YELLOW,
                    SUB_FONT_ROW_TEXT);
    font.draw_text(" G", 29, 21, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT, 1);
}

/* What every tool shows: its Wonderful slots and, beside them, the Wonderfuls fitted; the
 * swing's width (swing_width) and length (Red + 1), their columns shifted by the language; the
 * player's Stamina cost per use, STAMINA_COST_TOOL without a player. */
void SubItemDetail::draw_tool_effect_rows(ItemStack *stack)
{
    WonderfulCounts *counts = (WonderfulCounts *)stack;
    struct FieldScene *scene;
    struct Player *player;
    SubFontManager &font = *this;

    font.draw_value(counts->indigo_count * WONDERFUL_SLOTS_PER_INDIGO + counts->slots, 30, 1, 0,
                    SUB_FONT_WINDOW, SUB_FONT_ROW_WINDOW);
    font.draw_value(counts->red_count + counts->blue_count + counts->yellow_count +
                        counts->orange_count + counts->indigo_count + counts->green_count +
                        counts->purple_count,
                    26, 1, 0, SUB_FONT_WINDOW, SUB_FONT_ROW_WINDOW);

    s8 blue_shift[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ 1,
        /* LANGUAGE_FRENCH */ 3,
        /* LANGUAGE_GERMAN */ 4,
        /* LANGUAGE_ITALIAN */ -3,
        /* LANGUAGE_SPANISH */ 2,
    };
    s8 red_shift[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ -3,
        /* LANGUAGE_FRENCH */ 1,
        /* LANGUAGE_GERMAN */ -2,
        /* LANGUAGE_ITALIAN */ -3,
        /* LANGUAGE_SPANISH */ -1,
    };

    font.draw_value(counts->swing_width(), blue_shift[LANGUAGE_ENGLISH] + 16, 9, 0,
                    SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT);
    font.draw_value(counts->red_count + 1, red_shift[LANGUAGE_ENGLISH] + 26, 9, 0,
                    SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT);

    scene = this->scene;
    if (scene != 0 && (player = scene->player) != 0) {
        font.draw_value(player->tool_stamina_cost(stack), 17, 11, 0, SUB_FONT_MENU_YELLOW,
                        SUB_FONT_ROW_TEXT);
        return;
    }
    font.draw_value(STAMINA_COST_TOOL, 17, 11, 0, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT);
}

/* Load the animal icon (suteki_animal_icon) into the sub OBJ layer. */
void SubItemDetail::animal_icon_init()
{
    int off = 0;

    sprite_obj_vram_offset_set(SPRITE_ENGINE_SUB, off);
    off +=
        sprite_obj_vram_upload((char *)suteki_gfx_table->data_by_name("suteki_animal_icon.knch"),
                               SPRITE_ENGINE_SUB, sprite_obj_vram_offset_get(SPRITE_ENGINE_SUB), 0);
    animal_icon.attach((char *)suteki_gfx_table->data_by_name("suteki_animal_icon.knce"));
    animal_icon.vram_offset = sprite_obj_vram_offset_get(SPRITE_ENGINE_SUB);
    animal_icon.priority = 0;
    sprite_obj_vram_offset_set(SPRITE_ENGINE_SUB, off);
    GXS_LoadOBJPltt(suteki_gfx_table->data_by_name("suteki_animal_icon.kncl"), 0x60,
                    (int)suteki_gfx_table->size_by_name("suteki_animal_icon.kncl"));
}

/* Load the break icon (suteki_break_icon) into the sub OBJ layer. */
void SubItemDetail::break_icon_init()
{
    int off = 0;

    sprite_obj_vram_offset_set(SPRITE_ENGINE_SUB, off);
    off +=
        sprite_obj_vram_upload((char *)suteki_gfx_table->data_by_name("suteki_break_icon.knch"),
                               SPRITE_ENGINE_SUB, sprite_obj_vram_offset_get(SPRITE_ENGINE_SUB), 0);
    break_icon.attach((char *)suteki_gfx_table->data_by_name("suteki_break_icon.knce"));
    break_icon.vram_offset = sprite_obj_vram_offset_get(SPRITE_ENGINE_SUB);
    break_icon.priority = 0;
    sprite_obj_vram_offset_set(SPRITE_ENGINE_SUB, off);
    GXS_LoadOBJPltt(suteki_gfx_table->data_by_name("suteki_break_icon.kncl"), 0x60,
                    (int)suteki_gfx_table->size_by_name("suteki_break_icon.kncl"));
}

/* Load the crops icon (suteki_crops_icon) into the sub OBJ layer. */
void SubItemDetail::crops_icon_init()
{
    int off = 0;

    sprite_obj_vram_offset_set(SPRITE_ENGINE_SUB, off);
    off +=
        sprite_obj_vram_upload((char *)suteki_gfx_table->data_by_name("suteki_crops_icon.knch"),
                               SPRITE_ENGINE_SUB, sprite_obj_vram_offset_get(SPRITE_ENGINE_SUB), 0);
    crops_icon.attach((char *)suteki_gfx_table->data_by_name("suteki_crops_icon.knce"));
    crops_icon.vram_offset = sprite_obj_vram_offset_get(SPRITE_ENGINE_SUB);
    crops_icon.priority = 0;
    sprite_obj_vram_offset_set(SPRITE_ENGINE_SUB, off);
    GXS_LoadOBJPltt(suteki_gfx_table->data_by_name("suteki_crops_icon.kncl"), 0x60,
                    (int)suteki_gfx_table->size_by_name("suteki_crops_icon.kncl"));
}

/* Submit the tool's icons that are on: animal, break, crops. */
void SubItemDetail::icons_submit()
{
    if (animal_icon_on)
        sprite_layer_submit(1, 0, FX32_CONST(128), FX32_CONST(96), &animal_icon);
    if (break_icon_on)
        sprite_layer_submit(1, 0, FX32_CONST(128), FX32_CONST(96), &break_icon);
    if (crops_icon_on)
        sprite_layer_submit(1, 0, FX32_CONST(128), FX32_CONST(96), &crops_icon);
}

/* Empty the panel: an empty stack through set_item_stack, which the vblank then builds. */
void SubItemDetail::clear_item()
{
    ItemStack stack;

    stack.reset();
    set_item_stack(&stack);
}
