/* SubRecipe.cpp: the recipe panel of the cooking screens, and show_recipe. */
#include "game/cooking/SubRecipe.hpp"

#include <nitro/gx/struct_2d.h>
#include <nitro/gx/g2.h>
#include <nitro/gx/gx.h>
#include <nitro/os/common/interrupt.h>
#include <nitro/gx/gx_load.h>
#include <nitro/mi/memory.h>
#include <nitro/os/ARM9/cache.h>
#include <nnsys/g2d/load/g2d_NCG_load.h>
#include <nnsys/g2d/load/g2d_NCL_load.h>

#include "common/heap.h"
#include "common/item_ids.hpp"
#include "common/message_ids.hpp"
#include "common/types.h"

#include "game/cooking/CookUtil.hpp"
#include "game/game_state/game_state.hpp"
#include "game/items/item_containers.hpp"
#include "game/items/item_helpers.hpp"

#include "system/filesystem/resource_bank.hpp"
#include "system/sprite/bitmap_to_tiles.hpp"
#include "system/sprite/screen_entries_copy.hpp"
#include "system/sprite/sprite.hpp"
#include "system/text/MessageManager.hpp"
#include "system/text/Msg.hpp"

// --------------------
// CONSTANTS
// --------------------

/* The recipe panel's grade bars: a row below the item panel's. */
#define RECIPE_GRADE_BAR_TOP (ITEM_GRADE_BAR_TOP + 1)

/* An ingredient slot's label (show_recipe), with the name of its picture: an empty slot, an
 * ingredient the recipe needs, one it may add. */
enum RecipeSlotKind {
    RECIPE_SLOT_EMPTY = -1, /* recipe_up_lose */
    RECIPE_SLOT_NEEDED,     /* recipe_up_need */
    RECIPE_SLOT_ARRANGE,    /* recipe_up_arrange */
};

// --------------------
// TYPES
// --------------------

/* The panel's layout on the 32-tile BG screens (tile rows and columns). */
struct RecipeLayout {
    int icon_rows[4]; /* the four rows of an ingredient's icon */
    int label_row;    /* its kind label */
    int plus_row;     /* the plus signs between ingredients */
    int banner_x;     /* the best-dish banner */
    int banner_y;
};

// --------------------
// FUNCTIONS
// --------------------

/* The HBlank handler the constructor arms (IRQ 2); empty. */
void sub_recipe_hblank_handler(void)
{
}

/* The item panel (its default constructor), the grade bars a row lower than its own
 * (RECIPE_GRADE_BAR_TOP), then HBlank IRQ 2 with the empty handler. */
SubRecipe::SubRecipe() : SubScreenBase(0)
{
    grade_bar_row = RECIPE_GRADE_BAR_TOP;
    OS_SetIrqFunction(OS_IE_H_BLANK, sub_recipe_hblank_handler);
    OS_EnableIrqMask(OS_IE_H_BLANK);
    GX_HBlankIntr(TRUE);
}

/* HBlank off and the sub BG0 scroll cleared, then the base classes; deleting returns the object to
 * its pool (ObjectNode's operator delete). */
SubRecipe::~SubRecipe()
{
    GX_HBlankIntr(FALSE);
    G2S_SetBG0Offset(0, 0);
}

/* Back to the item panel's bar rows with HBlank off, then the item panel takes the stack. */
void SubRecipe::set_item_stack(ItemStack *stack)
{
    grade_bar_row = ITEM_GRADE_BAR_TOP;
    GX_HBlankIntr(FALSE);
    SubItemDetail::set_item_stack(stack);
}

static inline int screen_index(int x, int y)
{
    BgTilePos tile = {x, y};

    return tile.screen_entry();
}

static RecipeLayout s_layout = {{8, 9, 10, 11}, 8, 9, 1, 12};

/* An ingredient's 32 x 32 icon: RECIPE_ICON_TILES tiles, four rows of four; row r's icon takes BG
 * palette RECIPE_ICON_FIRST_PALETTE + r. */
#define RECIPE_ICON_TILES 16
#define RECIPE_ICON_FIRST_PALETTE 10

/* Draw recipe `recipe` (a dish's item id; -1 clears the panel): the ingredients' icons with
 * their labels, from the recipe's slots and the journal, the best dish's grades and the dish's
 * text. */
void SubRecipe::show_recipe(int recipe)
{
    int i;
    s8 *next_kind;
    int char_size;
    int first_tile;
    GXScrFmtText *label;
    int char_offset;
    int palette_size;
    s8 kinds[COOK_POT_ITEMS];
    NNSG2dPaletteData *palette;
    NNSG2dCharacterData *character;
    s16 items[COOK_POT_ITEMS];
    ItemStack stack;

    GX_HBlankIntr(TRUE);
    if (built) {
        if (message) {
            delete message;
            message = 0;
        }
        built = false;
    }

    if (recipe == -1) {
        has_content = false;
        MIi_CpuClearFast(0, bg_screen_buffers[SUB_LAYER_BG1],
                         item_gfx_table->size_by_name("item_up00_2.knsc"));
        MIi_CpuClearFast(0, bg_screen_buffers[SUB_LAYER_BG2],
                         item_gfx_table->size_by_name("item_up01_3.knsc"));
        return;
    }

    has_content = true;
    int size = item_gfx_table->size_by_name("item_up00_2.knsc");
    MIi_CpuCopy32(item_gfx_table->data_by_name("item_up00_2.knsc"),
                  bg_screen_buffers[SUB_LAYER_BG1], size);
    size = item_gfx_table->size_by_name("item_up01_3.knsc");
    MIi_CpuCopy32(item_gfx_table->data_by_name("item_up01_3.knsc"),
                  bg_screen_buffers[SUB_LAYER_BG2], size);

    ResourceBank *bank = new ("SubRecipe.cpp(174)") ResourceBank("rom/pics/item/item.bin");
    cook_recipe_slots_read(items, recipe);

    int used = 0;
    next_kind = kinds;
    for (i = 0; i < ARRAY_COUNT(items); ++i, ++next_kind) {
        if (items[i] != -1) {
            *next_kind = RECIPE_SLOT_NEEDED;
            ++used;
        } else {
            *next_kind = RECIPE_SLOT_EMPTY;
        }
    }

    GameState *state = GameState::instance();
    next_kind = kinds + used;
    for (int ingredient = 0; ingredient < RECIPE_INGREDIENTS; ++ingredient) {
        int item = state->recipe_ingredient_get(recipe, ingredient);
        if (item == -1)
            break;
        items[used] = item;
        *next_kind++ = RECIPE_SLOT_ARRANGE;
        ++used;
    }

    next_kind = kinds;
    s32 slot = 0;
    char_offset = TILE_BYTES; /* past character 0: row r's icon starts at character r * 16 + 1 */
    s32 x = 8;
    for (; slot < ARRAY_COUNT(items); ++slot) {
        if (items[slot] != -1) {
            int segment;
            if (items[slot] != ITEM_ALEXANDRITE || game_state_map_is_indoor())
                segment = items[slot] * ITEM_ICON_SEGMENTS;
            else
                segment = (items[slot] + 1) * ITEM_ICON_SEGMENTS;

            int size = bank->size(segment);
            char_size = bank->size(segment);
            palette_size = bank->size(segment + 1);
            u8 *char_file = new ("SubRecipe.cpp(234)") u8[size];
            u8 *palette_file = new ("SubRecipe.cpp(235)") u8[palette_size];
            bank->read(segment, size, char_file);
            bank->read(segment + 1, palette_size, palette_file);

            NNS_G2dGetUnpackedCharacterData(char_file, &character);
            NNS_G2dGetUnpackedPaletteData(palette_file, &palette);
            icon_tiles = new ("SubRecipe.cpp(246)") u8[size];
            icon_pixels = static_cast<u8 *>(character->pRawData);
            icon_palette = static_cast<u16 *>(palette->pRawData);
            bitmap_inset_to_tiles(icon_pixels, icon_tiles, 32, 32);

            first_tile = static_cast<unsigned int>(slot) << 4;
            u16 *tiles = new ("SubRecipe.cpp(260)") u16[RECIPE_ICON_TILES];
            for (unsigned j = 0; j < RECIPE_ICON_TILES; ++j)
                tiles[j] = ((slot + RECIPE_ICON_FIRST_PALETTE) << 12) |
                           ((first_tile + 1) + static_cast<int>(j));
            DC_FlushRange(tiles, 32);
            DC_FlushRange(icon_palette, 32);
            DC_FlushRange(icon_tiles, char_size);
            GXS_LoadBG0Char(icon_tiles, char_offset, char_size);
            int offset = screen_index(x, s_layout.icon_rows[0]);
            GXS_LoadBG0Scr(tiles, offset * 2, 8);
            offset = screen_index(x, s_layout.icon_rows[1]);
            GXS_LoadBG0Scr(tiles + 4, offset * 2, 8);
            offset = screen_index(x, s_layout.icon_rows[2]);
            GXS_LoadBG0Scr(tiles + 8, offset * 2, 8);
            offset = screen_index(x, s_layout.icon_rows[3]);
            GXS_LoadBG0Scr(tiles + 12, offset * 2, 8);
            GXS_LoadBGPltt(icon_palette, (slot + RECIPE_ICON_FIRST_PALETTE) * 32, 32);

            delete[] char_file;
            delete[] palette_file;
            delete[] tiles;
            delete[] icon_tiles;
        }

        switch (*next_kind) {
        case RECIPE_SLOT_NEEDED:
            label =
                static_cast<GXScrFmtText *>(item_gfx_table->data_by_name("recipe_up_need.knsc"));
            break;
        case RECIPE_SLOT_ARRANGE:
            label =
                static_cast<GXScrFmtText *>(item_gfx_table->data_by_name("recipe_up_arrange.knsc"));
            break;
        case RECIPE_SLOT_EMPTY:
            label =
                static_cast<GXScrFmtText *>(item_gfx_table->data_by_name("recipe_up_lose.knsc"));
            break;
        }
        screen_entries_copy(
            label, bg_screen_buffers[SUB_LAYER_BG1] + screen_index(x, s_layout.label_row), 3, 3);
        char_offset += RECIPE_ICON_TILES * TILE_BYTES;
        x += 4;
        ++next_kind;
    }

    for (int icon = 0, plus_x = 11; icon < COOK_POT_ITEMS - 1; ++icon) {
        int offset = screen_index(plus_x, s_layout.plus_row);
        GXScrFmtText *plus =
            static_cast<GXScrFmtText *>(item_gfx_table->data_by_name("recipe_up_plus.knsc"));
        screen_entries_copy(plus, bg_screen_buffers[SUB_LAYER_BG1] + offset, 1, 1);
        plus_x += 4;
    }

    delete bank;

    grade_bar_row = RECIPE_GRADE_BAR_TOP;
    stack.reset();
    DishGrades *best = GameState::instance()->recipe_best_get(recipe);
    int quality = best->quality;
    stack.quality = quality;
    stack.size = best->size;
    stack.freshness = best->freshness;
    SubItemDetail &detail = *this;
    detail.grade_bar_draw(ITEM_GRADE_BAR_QUALITY, quality);
    detail.grade_bar_draw(ITEM_GRADE_BAR_SIZE, stack.size);
    detail.grade_bar_draw(ITEM_GRADE_BAR_FRESHNESS, stack.freshness);
    QualityRank quality_rank = stack.quality_rank();
    detail.quality_rank_label_set(quality_rank);

    int offset = screen_index(s_layout.banner_x, s_layout.banner_y);
    screen_entries_copy(item_gfx_table->data_by_name("recipe_up_best.knsc"),
                        bg_screen_buffers[SUB_LAYER_BG2] + offset, 22, 2);
    screen_entries_copy(item_gfx_table->data_by_name("item_up_msgwin.knsc"),
                        bg_screen_buffers[SUB_LAYER_BG1], 32, 8);

    message =
        MessageManager::instance()->create_msg(MSG_BANK_ITEMS, recipe, 8, 8, MSG_MODE_FAST, 0, 0);
    message->count = 64; /* its glyphs take the character slots past the ingredients' icons */
    built = true;
}

/* The item panel's update; always 1. */
bool SubRecipe::update()
{
    SubItemDetail::update();
    return true;
}

/* The item panel's render. */
void SubRecipe::render()
{
    SubItemDetail::render();
}

/* The item panel's vblank. */
void SubRecipe::vblank()
{
    SubItemDetail::vblank();
}
