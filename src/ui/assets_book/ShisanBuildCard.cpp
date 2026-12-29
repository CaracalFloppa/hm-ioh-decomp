/* ShisanBuildCard.cpp: the building cards of the assets book.
 *
 * The class is in ui/assets_book/ShisanBuildCard.hpp.
 */

#include "ui/assets_book/ShisanBuildCard.hpp"

#include <nnsys/g2d/fmt/g2d_Common_data.h>

#include "common/game_stat_ids.hpp"
#include "common/heap.h"
#include "common/sound_labels.hpp"
#include "common/types.h"

#include "game/development/SubExtension.hpp"
#include "game/game_state/game_state.hpp"

#include "system/filesystem/xbb_file.hpp"
#include "system/input/TouchManager.hpp"
#include "system/render/widget_list.hpp"
#include "system/sound/sound.hpp"
#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/cell.hpp"
#include "system/sprite/cell_files.hpp"
#include "system/sprite/sprite.hpp"
#include "system/sprite/sprite_types.hpp"
#include "system/text/Font.hpp"
#include "system/text/FontManager.hpp"

#include "ui/assets_book/shisan_touch_keys.hpp"
#include "ui/assets_book/ShisanBuild.hpp"

// --------------------
// FUNCTIONS
// --------------------

ShisanBuildCard::ShisanBuildCard()
{
    cursor = 0;
    plate = 0;
}

/* Keeps the icon's buffers (Cell::release 1) and deletes the card sprite. */
ShisanBuildCard::~ShisanBuildCard()
{
    Cell::release(icon, 1);
    if (plate != 0) {
        CellSprite::destroy(plate);
    }
}

/* Pick this card's building unless the cursor is already on it. */
void ShisanBuildCard::press()
{
    if (!press_gate())
        return;
    if (cursor != 0)
        return;
    sound_play(SEQ_TOUCH, SOUND_VOICE_SE);
    owner->cursor_move(this);
}

/* Queue the icon and the cursor. */
bool ShisanBuildCard::update()
{
    WidgetList *list = WidgetList::instance();
    list->add(icon);
    if (cursor != 0)
        list->add(cursor);
    return true;
}

/* Draw the card unless the cursor covers it. */
void ShisanBuildCard::render()
{
    if (!built)
        return;
    if (cursor != 0)
        return;
    BillboardDrawList::instance()->submit(plate);
}

/* The seven cards. */
ShisanBuildCard *ShisanBuildCard::array_create(ShisanBuild *owner)
{
    unsigned char i;
    ShisanBuildCard *cards = new ("ShisanBuildCard.cpp(146)") ShisanBuildCard[SHISAN_BUILD_COUNT];
    for (i = 0; i < SHISAN_BUILD_COUNT; i++) {
        cards[i].init(owner, i);
    }
    return cards;
}

/* The icon's files and the card's tiles and palette. */
static CellFiles s_icon_files = {"zouchiku_icon.NCBR", "zouchiku_icon.NCLR", "zouchiku_icon.NCER",
                                 "zouchiku_icon.NANR"};
static TileFiles s_card_files = {"zouchiku_black.NCBR", "zouchiku_00.NCLR"};

/* Set up one card: the building's icon at the kind's place and, for a built
 * kind, the black plate, the figure with its percent sign and the touch row. */
void ShisanBuildCard::init(ShisanBuild *owner, int kind)
{
    XbbTable *gfx_table;
    FontManager *fonts;
    const char *anims_name;

    this->owner = owner;
    this->kind = kind;

    gfx_table = this->owner->gfx_table_get();
    anims_name = s_icon_files.anims;
    NNSG2dBinaryFileHeader *tiles_file =
        static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(s_icon_files.tiles));
    NNSG2dBinaryFileHeader *palette_file =
        static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(s_icon_files.palette));
    NNSG2dBinaryFileHeader *cells_file =
        static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(s_icon_files.cells));
    NNSG2dBinaryFileHeader *anims_file =
        static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(anims_name));

    icon = cell_create_data_animated(tiles_file, palette_file, cells_file, anims_file,
                                     s_icon_files.tiles, s_icon_files.palette, s_icon_files.cells,
                                     anims_name, card_x(this->kind), card_y(this->kind));
    icon->set_depth(2);

    state_update();

    if (!built) {
        icon->sequence_set(SHISAN_BUILD_ICON_NOT_BUILT);
        return;
    }

    icon->sequence_set(this->kind);

    tiles_file = static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(s_card_files.tiles));
    palette_file =
        static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(s_card_files.palette));
    plate = sprite_create_screen_named(tiles_file, palette_file, (short)(card_x(this->kind) + 32),
                                       (short)(card_y(this->kind) + 64), s_card_files.tiles,
                                       s_card_files.palette, 0, 0);
    plate->rect.alpha = SHISAN_BUILD_CARD_ALPHA;
    plate->set_depth(6);

    fonts = this->owner->fonts_get();
    fonts->add_text("\x81\x93" /* the full-width percent sign */,
                    (unsigned char)(card_x(this->kind) + 29),
                    (unsigned char)(card_y(this->kind) + 49), 3, 2, FONT_MENU_WHITE);
    fonts->add_number(completion, (unsigned char)(card_x(this->kind) + 21),
                      (unsigned char)(card_y(this->kind) + 49), 3, 1, FONT_MENU_WHITE);

    this->owner->touch_get()->row_add(this, card_x(this->kind), card_y(this->kind), 50, 68,
                                      SHISAN_TOUCH_KEY_BUTTON);
}

/* The card's figure and whether it shows: the house, the stable and the supply shed always, the
 * others once they are built. */
void ShisanBuildCard::state_update()
{
    completion = building_level(kind);
    switch (kind) {
    case SHISAN_BUILD_HOUSE:
    case SHISAN_BUILD_STABLE:
    case SHISAN_BUILD_SUPPLY_SHED:
        built = true;
        break;
    case SHISAN_BUILD_COOP:
    case SHISAN_BUILD_BARN:
    case SHISAN_BUILD_MAKER_SHED:
    case SHISAN_BUILD_GREENHOUSE:
        built = (completion != 0);
        break;
    }
}

/* How complete building `kind` is, in percent: points for the building, its sizes and what
 * can be put in it. The house's kitchen is not counted. */
unsigned char ShisanBuildCard::building_level(unsigned int kind)
{
    int total = 0;
    GameState *game_state = GameState::instance();

    switch (kind) {
    case SHISAN_BUILD_HOUSE:
        total += game_state->stat_get(STAT_HOUSE_SIZE) * 5;

        if (game_state->stat_get(STAT_TOOL_BOX_OWNED) != 0) {
            total += 3;
            total += game_state->tool_box_upgrade_level() * 2;
            if (game_state->stat_get(STAT_TOOL_BOX_MATERIAL) == MATERIAL_MYTHIC_STONE) {
                total += 1;
            }
        }
        if (game_state->stat_get(STAT_REFRIGERATOR_OWNED) != 0) {
            total += 3;
            total += game_state->refrigerator_upgrade_level() * 2;
            if (game_state->stat_get(STAT_REFRIGERATOR_MATERIAL) == MATERIAL_MYTHIC_STONE) {
                total += 1;
            }
        }
        if (game_state->stat_get(STAT_CABINET_OWNED) != 0) {
            total += 3;
            total += game_state->cabinet_upgrade_level() * 2;
            if (game_state->stat_get(STAT_CABINET_MATERIAL) == MATERIAL_MYTHIC_STONE) {
                total += 1;
            }
        }
        if (game_state->stat_get(STAT_BEAUTY_BOX_OWNED) != 0) {
            total += 3;
            total += game_state->beauty_box_upgrade_level() * 2;
            if (game_state->stat_get(STAT_BEAUTY_BOX_MATERIAL) == MATERIAL_MYTHIC_STONE) {
                total += 1;
            }
        }
        if (game_state->stat_get(STAT_BATH_OWNED) != 0) {
            total += 10;
        }
        if (game_state->stat_get(STAT_RESTROOM_OWNED) != 0) {
            total += 10;
        }
        if (game_state->stat_get(STAT_SPOUSE_BED_OWNED) != 0) {
            total += 15;
        }
        if (game_state->stat_get(STAT_KIDS_BED_OWNED) != 0) {
            total += 10;
        }
        break;

    case SHISAN_BUILD_STABLE:
        total += game_state->stat_get(STAT_STABLE_DISPENSER_STAGE) * 50;
        break;

    case SHISAN_BUILD_COOP:
        if (game_state->stat_get(STAT_COOP_BUILT) == 0) {
            break;
        }
        total += 5;
        total += game_state->stat_get(STAT_COOP_SIZE) * 5;
        total += game_state->stat_get(STAT_COOP_DISPENSER_STAGE) * 5;
        total += game_state->stat_get(STAT_COOP_INCUBATOR_COUNT) * 5;
        if ((unsigned int)game_state->stat_get(STAT_COOP_FEEDER_COUNT) >= FEEDERS_BUILT) {
            total += (game_state->stat_get(STAT_COOP_FEEDER_COUNT) - FEEDERS_BUILT) * 5;
        }
        if (game_state->stat_get(STAT_COOP_BIN) != 0) {
            total += 5;
        }
        break;

    case SHISAN_BUILD_BARN:
        if (game_state->stat_get(STAT_BARN_BUILT) == 0) {
            break;
        }
        total += 5;
        total += game_state->stat_get(STAT_BARN_SIZE) * 5;
        total += game_state->stat_get(STAT_BARN_DISPENSER_STAGE) * 5;
        total += game_state->stat_get(STAT_BARN_PEN_COUNT) * 5;
        if ((unsigned int)game_state->stat_get(STAT_BARN_FEEDER_COUNT) >= FEEDERS_BUILT) {
            total += (game_state->stat_get(STAT_BARN_FEEDER_COUNT) - FEEDERS_BUILT) * 5;
        }
        total += game_state->stat_get(STAT_BARN_BIN) * 5;
        break;

    case SHISAN_BUILD_SUPPLY_SHED:
        if (game_state->stat_get(STAT_SUPPLY_SHED_ENLARGED) != 0) {
            total += 40;
        }
        switch (game_state->stat_get(STAT_STORAGES_BUILT)) {
        case STORAGES_BUILT_NONE:
            break;
        case STORAGES_BUILT_STONE:
            total += 30;
            break;
        /* BUG: the Gold Lumber storage alone scores 60, as much as both storages: built first,
         * it puts the Supply Shed's card at 100% with the Material Stone storage still missing,
         * and that storage then adds nothing. */
        case STORAGES_BUILT_GOLD:
        case STORAGES_BUILT_BOTH:
            total += 60;
            break;
        }
        break;

    case SHISAN_BUILD_MAKER_SHED:
        if (game_state->stat_get(STAT_MAKER_SHED_BUILT) == 0) {
            break;
        }
        total += 10;
        if (game_state->stat_get(STAT_MAKER_SHED_ENLARGED) != 0) {
            total += 10;
        }
        if (game_state->stat_get(STAT_MAYONNAISE_MAKER_OWNED) != 0) {
            total += 8;
        }
        if (game_state->stat_get(STAT_CHEESE_MAKER_OWNED) != 0) {
            total += 8;
        }
        if (game_state->stat_get(STAT_YOGURT_MAKER_OWNED) != 0) {
            total += 8;
        }
        if (game_state->stat_get(STAT_BUTTER_MAKER_OWNED) != 0) {
            total += 8;
        }
        if (game_state->stat_get(STAT_YARN_MAKER_OWNED) != 0) {
            total += 8;
        }
        if (game_state->stat_get(STAT_SEED_MAKER_OWNED) != 0) {
            total += 8;
        }
        if (game_state->stat_get(STAT_THRESHER_OWNED) != 0) {
            total += 8;
        }
        if (game_state->stat_get(STAT_FLOUR_MILL_OWNED) != 0) {
            total += 8;
        }
        if (game_state->stat_get(STAT_QUALITY_IMPROVER_OWNED) != 0) {
            total += 8;
        }
        if (game_state->stat_get(STAT_MAKER_SHED_BIN) != 0) {
            total += 8;
        }
        break;

    case SHISAN_BUILD_GREENHOUSE:
        if (game_state->stat_get(STAT_GREENHOUSE_BUILT) == 0) {
            break;
        }
        total += 30;
        if (game_state->stat_get(STAT_GREENHOUSE_ENLARGED) != 0) {
            total += 30;
        }
        if (game_state->stat_get(STAT_GREENHOUSE_WATER_SPIGOT_BUILT) != 0) {
            total += 20;
        }
        if (game_state->stat_get(STAT_GREENHOUSE_BIN) != 0) {
            total += 20;
        }
        break;
    }

    return total;
}

/* A building card takes the page's cursor: store it, place it at the card's label
 * position and open the card's page on the extension panel. */
void ShisanBuildCard::cursor_show(Cell *cursor_cell, SubExtension *panel)
{
    int left;

    cursor = cursor_cell;
    left = card_x(kind);
    cursor->set_position(left + 25, card_y(kind) + 34);
    panel->open(extension_page(kind));
}

/* The card gives up the cursor (ShisanBuild::cursor_move, when the cursor moves to another
 * card). */
void ShisanBuildCard::cursor_clear()
{
    cursor = 0;
}

/* A card's x. */
u8 ShisanBuildCard::card_x(int kind)
{
    return (kind % SHISAN_BUILD_COLUMNS) * SHISAN_BUILD_COLUMN_WIDTH + SHISAN_BUILD_LEFT;
}

/* A card's y. */
u8 ShisanBuildCard::card_y(int kind)
{
    return (kind / SHISAN_BUILD_COLUMNS) * SHISAN_BUILD_ROW_HEIGHT + SHISAN_BUILD_TOP;
}

/* The extension panel's ExtensionPage of card `kind`. */
ExtensionPage ShisanBuildCard::extension_page(int kind)
{
    ExtensionPage result = EXTENSION_PAGE_COOP;

    switch (kind) {
    case SHISAN_BUILD_HOUSE:
        result = EXTENSION_PAGE_HOUSE;
        break;
    case SHISAN_BUILD_STABLE:
        result = EXTENSION_PAGE_STABLE;
        break;
    case SHISAN_BUILD_COOP:
        result = EXTENSION_PAGE_COOP;
        break;
    case SHISAN_BUILD_BARN:
        result = EXTENSION_PAGE_BARN;
        break;
    case SHISAN_BUILD_SUPPLY_SHED:
        result = EXTENSION_PAGE_SUPPLY_SHED;
        break;
    case SHISAN_BUILD_MAKER_SHED:
        result = EXTENSION_PAGE_MAKER_SHED;
        break;
    case SHISAN_BUILD_GREENHOUSE:
        result = EXTENSION_PAGE_GREENHOUSE;
        break;
    }
    return result;
}
