/* shop_panel.cpp: the shop's upper screen ShopPanel: builds the detail panel or the extension
 * panel, whichever the selected line wants, fading between them (game/shops/shop_panel.hpp). */
#include "game/shops/shop_panel.hpp"

#include "common/game_stat_ids.hpp"
#include "common/item_ids.hpp"
#include "common/message_ids.hpp"
#include "common/object_manager.hpp"

#include "game/development/SubExtension.hpp"
#include "game/game_state/game_state.hpp"
#include "game/items/item_containers.hpp"
#include "game/shops/shop_enlarge_row.hpp"
#include "game/shops/ShopMain.hpp"

#include "system/sprite/brightness_fade.hpp"

#include "ui/SubItemDetail.hpp"

// --------------------
// FUNCTIONS
// --------------------

ShopPanel::ShopPanel(FieldScene *owner)
    : scene(owner), detail(0), extension(0), active(0), step(SHOP_PANEL_DONE),
      built_kind(SHOP_PANEL_KIND_DETAIL), wanted_kind(SHOP_PANEL_KIND_DETAIL), unk_20(0),
      content(SHOP_PANEL_ITEM), content_id(0)
{
    detail = new (g_object_manager.pool[POOL_SUB_ITEM_DETAIL]) SubItemDetail(this->scene);
    built_kind = SHOP_PANEL_KIND_DETAIL;
}

ShopPanel::~ShopPanel()
{
    release();
}

void ShopPanel::release()
{
    if (detail != 0) {
        detail->release = 1;
        detail = 0;
    }
    if (extension != 0) {
        extension->release = 1;
        extension = 0;
    }
}

void ShopPanel::update()
{
    if (active == 0)
        return;
    switch (step) {
    case SHOP_PANEL_START:
        if (built_kind == wanted_kind) {
            step = SHOP_PANEL_FILL;
            return;
        }
        step = SHOP_PANEL_FILL;
        brightness_fade_start(BRIGHTNESS_FADE_TO_BLACK, 5, 0);
        step = SHOP_PANEL_FADE_OUT;
        return;
    case SHOP_PANEL_FADE_OUT:
        if (!brightness_fade_active(0))
            step = SHOP_PANEL_SWAP;
        return;
    case SHOP_PANEL_SWAP:
        if (built_kind != wanted_kind)
            release();
        step = SHOP_PANEL_FILL;
        return;
    case SHOP_PANEL_FILL:
        fill();
        if (built_kind == wanted_kind) {
            step = SHOP_PANEL_DONE;
            return;
        }
        step = SHOP_PANEL_DONE;
        brightness_fade_start(BRIGHTNESS_FADE_FROM_BLACK, 5, 0);
        step = SHOP_PANEL_FADE_IN;
        return;
    case SHOP_PANEL_FADE_IN:
        if (!brightness_fade_active(0))
            step = SHOP_PANEL_DONE;
        return;
    case SHOP_PANEL_DONE:
        built_kind = wanted_kind;
        active = 0;
        return;
    }
}

void ShopPanel::show_empty()
{
    stack.reset();
    stack.item_id = -1;
    wanted_kind = SHOP_PANEL_KIND_DETAIL;
    content = SHOP_PANEL_ITEM;
    step = SHOP_PANEL_START;
    active = 1;
}

void ShopPanel::stack_set(int from_enlarge, int index, ItemStack *shown)
{
    int id;

    if (shown == 0)
        id = -1;
    else
        id = shown->item_id;
    content_choose(from_enlarge, index, id);
    ShopPanelKind kind;
    switch (content) {
    default:
        kind = SHOP_PANEL_KIND_DETAIL;
        break;
    case SHOP_PANEL_EXTENSION:
        kind = SHOP_PANEL_KIND_EXTENSION;
        break;
    }
    wanted_kind = kind;
    stack.reset();
    if (id != -1) {
        stack = *shown;
        stack.count = 1;
    }
    step = SHOP_PANEL_START;
    active = 1;
}

void ShopPanel::show_material_order(UpgradesMessageId message_id)
{
    wanted_kind = SHOP_PANEL_KIND_DETAIL;
    content = SHOP_PANEL_UPGRADE;
    content_id = message_id;
    step = SHOP_PANEL_START;
    active = 1;
}

bool ShopPanel::is_idle()
{
    return (active == 0);
}

void ShopPanel::fill()
{
    if (built_kind != wanted_kind) {
        if (wanted_kind == SHOP_PANEL_KIND_DETAIL) {
            detail = new (g_object_manager.pool[POOL_SUB_ITEM_DETAIL]) SubItemDetail(scene);
        } else {
            extension = new (g_object_manager.pool[POOL_SUB_EXTENSION]) SubExtension();
        }
    }
    switch (content) {
    case SHOP_PANEL_TOOL:
        detail->set_tool_stack(&stack);
        break;
    case SHOP_PANEL_ITEM:
        detail->set_item_stack(&stack);
        break;
    case SHOP_PANEL_EXTENSION:
        extension->open(content_id);
        break;
    case SHOP_PANEL_UPGRADE:
        detail->set_upgrade_message(content_id);
        break;
    }
}

/* What the panel shows for a shop line: with `from_enlarge` clear `index` is a stock line (a
 * ShopStockIndex, `item_id` its item or -1), set a line of the enlarge table (a ShopEnlargeEntry).
 * An item line shows its item, a tool with its Wonderful slots; a build or buy order shows its
 * UpgradesMessageId; an "Upgrade <building>" line shows that building's extension page (a storage
 * piece's line the house's page); an enlarge line shows its order, a storage piece's upgrade the
 * order in the piece's current StorageMaterial. */
void ShopPanel::content_choose(int from_enlarge, int index, int item_id)
{
    ShopPanelContent content;
    int id = 0;
    int material;

    if (index == SHOP_STOCK_WATER) {
        content = SHOP_PANEL_UPGRADE;
        id = MSG_UPGRADE_WATER;
    } else if (from_enlarge == 0 && item_id != -1) {
        switch (item_id) {
        case ITEM_SICKLE:
        case ITEM_HOE:
        case ITEM_AXE:
        case ITEM_HAMMER:
        case ITEM_WATERING_CAN:
        case ITEM_BRUSH:
        case ITEM_MILKER:
        case ITEM_CLIPPER:
            content = SHOP_PANEL_TOOL;
            break;
        case ITEM_FISHING_ROD:
        case ITEM_BELL:
        default:
            content = SHOP_PANEL_ITEM;
            id = 0;
            break;
        }
    } else if (from_enlarge == 0) {
        switch (index) {
        case SHOP_STOCK_MEDIUM_RUCKSACK:
            content = SHOP_PANEL_UPGRADE;
            id = MSG_UPGRADE_MEDIUM_RUCKSACK;
            break;
        case SHOP_STOCK_BIG_RUCKSACK:
            content = SHOP_PANEL_UPGRADE;
            id = MSG_UPGRADE_BIG_RUCKSACK;
            break;
        case SHOP_STOCK_TOOL_BOX:
            content = SHOP_PANEL_UPGRADE;
            id = MSG_UPGRADE_TOOL_BOX;
            break;
        case SHOP_STOCK_BEAUTY_BOX:
            content = SHOP_PANEL_UPGRADE;
            id = MSG_UPGRADE_BEAUTY_BOX;
            break;
        case SHOP_STOCK_REFRIGERATOR:
            content = SHOP_PANEL_UPGRADE;
            id = MSG_UPGRADE_REFRIGERATOR;
            break;
        case SHOP_STOCK_CABINET:
            content = SHOP_PANEL_UPGRADE;
            id = MSG_UPGRADE_CABINET;
            break;
        case SHOP_STOCK_KITCHEN:
            content = SHOP_PANEL_UPGRADE;
            id = MSG_UPGRADE_KITCHEN;
            break;
        case SHOP_STOCK_WIFES_BED:
            content = SHOP_PANEL_UPGRADE;
            id = MSG_UPGRADE_WIFES_BED;
            break;
        case SHOP_STOCK_HUSBANDS_BED:
            content = SHOP_PANEL_UPGRADE;
            id = MSG_UPGRADE_HUSBANDS_BED;
            break;
        case SHOP_STOCK_KIDS_BED:
            content = SHOP_PANEL_UPGRADE;
            id = MSG_UPGRADE_CHILDS_BED;
            break;
        case SHOP_STOCK_BUY_CHICKEN:
            content = SHOP_PANEL_UPGRADE;
            id = MSG_UPGRADE_BUY_CHICKEN;
            break;
        case SHOP_STOCK_SELL_CHICKEN:
            content = SHOP_PANEL_UPGRADE;
            id = MSG_UPGRADE_SELL_CHICKEN;
            break;
        case SHOP_STOCK_BUY_COW:
            content = SHOP_PANEL_UPGRADE;
            id = MSG_UPGRADE_BUY_COW;
            break;
        case SHOP_STOCK_SELL_COW:
            content = SHOP_PANEL_UPGRADE;
            id = MSG_UPGRADE_SELL_COW;
            break;
        case SHOP_STOCK_BUY_SHEEP:
            content = SHOP_PANEL_UPGRADE;
            id = MSG_UPGRADE_BUY_SHEEP;
            break;
        case SHOP_STOCK_SELL_SHEEP:
            content = SHOP_PANEL_UPGRADE;
            id = MSG_UPGRADE_SELL_SHEEP;
            break;
        case SHOP_STOCK_BUILD_COOP:
            content = SHOP_PANEL_UPGRADE;
            id = MSG_UPGRADE_COOP_BUILD;
            break;
        case SHOP_STOCK_BUILD_BARN:
            content = SHOP_PANEL_UPGRADE;
            id = MSG_UPGRADE_BARN_BUILD;
            break;
        case SHOP_STOCK_BUILD_MAKER_SHED:
            content = SHOP_PANEL_UPGRADE;
            id = MSG_UPGRADE_MAKER_SHED_BUILD;
            break;
        case SHOP_STOCK_BUILD_GREENHOUSE:
            content = SHOP_PANEL_UPGRADE;
            id = MSG_UPGRADE_GREENHOUSE_BUILD;
            break;
        case SHOP_STOCK_BRIDGE_FOREST:
            content = SHOP_PANEL_UPGRADE;
            id = MSG_UPGRADE_BRIDGE_FOREST;
            break;
        case SHOP_STOCK_BRIDGE_MEADOW:
            content = SHOP_PANEL_UPGRADE;
            id = MSG_UPGRADE_BRIDGE_MEADOW;
            break;
        case SHOP_STOCK_BRIDGE_JUNGLE:
            content = SHOP_PANEL_UPGRADE;
            id = MSG_UPGRADE_BRIDGE_JUNGLE;
            break;
        case SHOP_STOCK_ROAD_RANCH:
            content = SHOP_PANEL_UPGRADE;
            id = MSG_UPGRADE_ROAD_RANCH;
            break;
        case SHOP_STOCK_ROAD_WEST_TOWN:
            content = SHOP_PANEL_UPGRADE;
            id = MSG_UPGRADE_ROAD_WEST_TOWN;
            break;
        case SHOP_STOCK_ROAD_BEACH:
            content = SHOP_PANEL_UPGRADE;
            id = MSG_UPGRADE_ROAD_BEACH;
            break;
        case SHOP_STOCK_ROAD_REGIS:
            content = SHOP_PANEL_UPGRADE;
            id = MSG_UPGRADE_ROAD_REGIS;
            break;
        case SHOP_STOCK_ROAD_PIERRE_INN:
            content = SHOP_PANEL_UPGRADE;
            id = MSG_UPGRADE_ROAD_PIERRE_INN;
            break;
        case SHOP_STOCK_ROAD_INN:
            content = SHOP_PANEL_UPGRADE;
            id = MSG_UPGRADE_ROAD_INN;
            break;
        case SHOP_STOCK_ROAD_CAFE_DINER:
            content = SHOP_PANEL_UPGRADE;
            id = MSG_UPGRADE_ROAD_CAFE_DINER;
            break;
        case SHOP_STOCK_ROAD_MEADOW:
            content = SHOP_PANEL_UPGRADE;
            id = MSG_UPGRADE_ROAD_MEADOW;
            break;
        case SHOP_STOCK_MAYONNAISE_MAKER:
            content = SHOP_PANEL_UPGRADE;
            id = MSG_UPGRADE_MAYONNAISE_MAKER;
            break;
        case SHOP_STOCK_CHEESE_MAKER:
            content = SHOP_PANEL_UPGRADE;
            id = MSG_UPGRADE_CHEESE_MAKER;
            break;
        case SHOP_STOCK_YOGURT_MAKER:
            content = SHOP_PANEL_UPGRADE;
            id = MSG_UPGRADE_YOGURT_MAKER;
            break;
        case SHOP_STOCK_BUTTER_MAKER:
            content = SHOP_PANEL_UPGRADE;
            id = MSG_UPGRADE_BUTTER_MAKER;
            break;
        case SHOP_STOCK_YARN_MAKER:
            content = SHOP_PANEL_UPGRADE;
            id = MSG_UPGRADE_YARN_MAKER;
            break;
        case SHOP_STOCK_SEED_MAKER:
            content = SHOP_PANEL_UPGRADE;
            id = MSG_UPGRADE_SEED_MAKER;
            break;
        case SHOP_STOCK_THRESHER:
            content = SHOP_PANEL_UPGRADE;
            id = MSG_UPGRADE_THRESHER;
            break;
        case SHOP_STOCK_FLOUR_MILL:
            content = SHOP_PANEL_UPGRADE;
            id = MSG_UPGRADE_FLOUR_MILL;
            break;
        case SHOP_STOCK_QUALITY_IMPROVER:
            content = SHOP_PANEL_UPGRADE;
            id = MSG_UPGRADE_QUALITY_IMPROVER;
            break;
        case SHOP_STOCK_UPGRADE_HOUSE:
            content = SHOP_PANEL_EXTENSION;
            id = EXTENSION_PAGE_HOUSE;
            break;
        case SHOP_STOCK_UPGRADE_COOP:
            content = SHOP_PANEL_EXTENSION;
            id = EXTENSION_PAGE_COOP;
            break;
        case SHOP_STOCK_UPGRADE_BARN:
            content = SHOP_PANEL_EXTENSION;
            id = EXTENSION_PAGE_BARN;
            break;
        case SHOP_STOCK_UPGRADE_STABLE:
            content = SHOP_PANEL_EXTENSION;
            id = EXTENSION_PAGE_STABLE;
            break;
        case SHOP_STOCK_UPGRADE_SUPPLY_SHED:
            content = SHOP_PANEL_EXTENSION;
            id = EXTENSION_PAGE_SUPPLY_SHED;
            break;
        case SHOP_STOCK_UPGRADE_MAKER_SHED:
            content = SHOP_PANEL_EXTENSION;
            id = EXTENSION_PAGE_MAKER_SHED;
            break;
        case SHOP_STOCK_UPGRADE_GREENHOUSE:
            content = SHOP_PANEL_EXTENSION;
            id = EXTENSION_PAGE_GREENHOUSE;
            break;
        case SHOP_STOCK_UPGRADE_TOOL_BOX:
            content = SHOP_PANEL_EXTENSION;
            id = EXTENSION_PAGE_HOUSE;
            break;
        case SHOP_STOCK_UPGRADE_REFRIGERATOR:
            content = SHOP_PANEL_EXTENSION;
            id = EXTENSION_PAGE_HOUSE;
            break;
        case SHOP_STOCK_UPGRADE_CABINET:
            content = SHOP_PANEL_EXTENSION;
            id = EXTENSION_PAGE_HOUSE;
            break;
        case SHOP_STOCK_UPGRADE_BEAUTY_BOX:
            content = SHOP_PANEL_EXTENSION;
            id = EXTENSION_PAGE_HOUSE;
            break;
        }
    } else {
        content = SHOP_PANEL_UPGRADE;
        switch (index) {
        case SHOP_ENLARGE_HOUSE_1:
            id = MSG_UPGRADE_HOUSE_1;
            break;
        case SHOP_ENLARGE_HOUSE_2:
            id = MSG_UPGRADE_HOUSE_2;
            break;
        case SHOP_ENLARGE_HOUSE_3:
            id = MSG_UPGRADE_HOUSE_3;
            break;
        case SHOP_ENLARGE_HOUSE_BATH:
            id = MSG_UPGRADE_BATH;
            break;
        case SHOP_ENLARGE_HOUSE_RESTROOM:
            id = MSG_UPGRADE_RESTROOM;
            break;
        case SHOP_ENLARGE_COOP_1:
            id = MSG_UPGRADE_COOP_1;
            break;
        case SHOP_ENLARGE_COOP_2:
            id = MSG_UPGRADE_COOP_2;
            break;
        case SHOP_ENLARGE_COOP_FEEDER:
            id = MSG_UPGRADE_COOP_FEEDER;
            break;
        case SHOP_ENLARGE_COOP_INCUBATOR:
            id = MSG_UPGRADE_COOP_INCUBATOR;
            break;
        case SHOP_ENLARGE_COOP_DISPENSER_1:
            id = MSG_UPGRADE_COOP_DISPENSER_1;
            break;
        case SHOP_ENLARGE_COOP_DISPENSER_2:
            id = MSG_UPGRADE_COOP_DISPENSER_2;
            break;
        case SHOP_ENLARGE_COOP_SHIPPING_BIN:
            id = MSG_UPGRADE_COOP_SHIPPING_BIN;
            break;
        case SHOP_ENLARGE_BARN_1:
            id = MSG_UPGRADE_BARN_1;
            break;
        case SHOP_ENLARGE_BARN_2:
            id = MSG_UPGRADE_BARN_2;
            break;
        case SHOP_ENLARGE_BARN_FEEDER:
            id = MSG_UPGRADE_BARN_FEEDER;
            break;
        case SHOP_ENLARGE_BARN_BIRTHING_PEN:
            id = MSG_UPGRADE_BARN_BIRTHING_PEN;
            break;
        case SHOP_ENLARGE_BARN_DISPENSER_1:
            id = MSG_UPGRADE_BARN_DISPENSER_1;
            break;
        case SHOP_ENLARGE_BARN_DISPENSER_2:
            id = MSG_UPGRADE_BARN_DISPENSER_2;
            break;
        case SHOP_ENLARGE_BARN_SHIPPING_BIN:
            id = MSG_UPGRADE_BARN_SHIPPING_BIN;
            break;
        case SHOP_ENLARGE_STABLE_DISPENSER_1:
            id = MSG_UPGRADE_STABLE_DISPENSER_1;
            break;
        case SHOP_ENLARGE_STABLE_DISPENSER_2:
            id = MSG_UPGRADE_STABLE_DISPENSER_2;
            break;
        case SHOP_ENLARGE_SUPPLY_SHED_CAPACITY:
            id = MSG_UPGRADE_SUPPLY_SHED_CAPACITY;
            break;
        case SHOP_ENLARGE_SUPPLY_SHED_MATERIAL_STONE:
            id = MSG_UPGRADE_SUPPLY_SHED_MATERIAL_STONE;
            break;
        case SHOP_ENLARGE_SUPPLY_SHED_GOLD_LUMBER:
            id = MSG_UPGRADE_SUPPLY_SHED_GOLD_LUMBER;
            break;
        case SHOP_ENLARGE_MAKER_SHED_1:
            id = MSG_UPGRADE_MAKER_SHED_1;
            break;
        case SHOP_ENLARGE_MAKER_SHED_SHIPPING_BIN:
            id = MSG_UPGRADE_MAKER_SHED_SHIPPING_BIN;
            break;
        case SHOP_ENLARGE_GREENHOUSE_1:
            id = MSG_UPGRADE_GREENHOUSE_1;
            break;
        case SHOP_ENLARGE_GREENHOUSE_SHIPPING_BIN:
            id = MSG_UPGRADE_GREENHOUSE_SHIPPING_BIN;
            break;
        case SHOP_ENLARGE_GREENHOUSE_WATER_SPIGOT:
            id = MSG_UPGRADE_GREENHOUSE_WATER_SPIGOT;
            break;
        case SHOP_ENLARGE_TOOL_BOX_1:
        case SHOP_ENLARGE_REFRIGERATOR_1:
        case SHOP_ENLARGE_CABINET_1:
        case SHOP_ENLARGE_BEAUTY_BOX_1:
            if (index == SHOP_ENLARGE_TOOL_BOX_1)
                material = GameState::instance()->stat_get(STAT_TOOL_BOX_MATERIAL);
            else if (index == SHOP_ENLARGE_REFRIGERATOR_1)
                material = GameState::instance()->stat_get(STAT_REFRIGERATOR_MATERIAL);
            else if (index == SHOP_ENLARGE_CABINET_1)
                material = GameState::instance()->stat_get(STAT_CABINET_MATERIAL);
            else
                material = GameState::instance()->stat_get(STAT_BEAUTY_BOX_MATERIAL);
            switch (material) {
            case MATERIAL_LUMBER:
                id = MSG_UPGRADE_STORAGE_1_LUMBER;
                break;
            case MATERIAL_STONE:
                id = MSG_UPGRADE_STORAGE_1_MATERIAL_STONE;
                break;
            case MATERIAL_GOLD:
                id = MSG_UPGRADE_STORAGE_1_GOLD_LUMBER;
                break;
            case MATERIAL_MYTHIC_STONE:
                id = MSG_UPGRADE_STORAGE_1_MYTHIC_STONE;
                break;
            }
            break;
        case SHOP_ENLARGE_TOOL_BOX_2:
        case SHOP_ENLARGE_REFRIGERATOR_2:
        case SHOP_ENLARGE_CABINET_2:
        case SHOP_ENLARGE_BEAUTY_BOX_2:
            if (index == SHOP_ENLARGE_TOOL_BOX_2)
                material = GameState::instance()->stat_get(STAT_TOOL_BOX_MATERIAL);
            else if (index == SHOP_ENLARGE_REFRIGERATOR_2)
                material = GameState::instance()->stat_get(STAT_REFRIGERATOR_MATERIAL);
            else if (index == SHOP_ENLARGE_CABINET_2)
                material = GameState::instance()->stat_get(STAT_CABINET_MATERIAL);
            else
                material = GameState::instance()->stat_get(STAT_BEAUTY_BOX_MATERIAL);
            switch (material) {
            case MATERIAL_LUMBER:
                id = MSG_UPGRADE_STORAGE_2_LUMBER;
                break;
            case MATERIAL_STONE:
                id = MSG_UPGRADE_STORAGE_2_MATERIAL_STONE;
                break;
            case MATERIAL_GOLD:
                id = MSG_UPGRADE_STORAGE_2_GOLD_LUMBER;
                break;
            case MATERIAL_MYTHIC_STONE:
                id = MSG_UPGRADE_STORAGE_2_MYTHIC_STONE;
                break;
            }
            break;
        case SHOP_ENLARGE_TOOL_BOX_3:
        case SHOP_ENLARGE_REFRIGERATOR_3:
        case SHOP_ENLARGE_CABINET_3:
        case SHOP_ENLARGE_BEAUTY_BOX_3:
            if (index == SHOP_ENLARGE_TOOL_BOX_3)
                material = GameState::instance()->stat_get(STAT_TOOL_BOX_MATERIAL);
            else if (index == SHOP_ENLARGE_REFRIGERATOR_3)
                material = GameState::instance()->stat_get(STAT_REFRIGERATOR_MATERIAL);
            else if (index == SHOP_ENLARGE_CABINET_3)
                material = GameState::instance()->stat_get(STAT_CABINET_MATERIAL);
            else
                material = GameState::instance()->stat_get(STAT_BEAUTY_BOX_MATERIAL);
            switch (material) {
            case MATERIAL_LUMBER:
                id = MSG_UPGRADE_STORAGE_3_LUMBER;
                break;
            case MATERIAL_STONE:
                id = MSG_UPGRADE_STORAGE_3_MATERIAL_STONE;
                break;
            case MATERIAL_GOLD:
                id = MSG_UPGRADE_STORAGE_3_GOLD_LUMBER;
                break;
            case MATERIAL_MYTHIC_STONE:
                id = MSG_UPGRADE_STORAGE_3_MYTHIC_STONE;
                break;
            }
            break;
        case SHOP_ENLARGE_TOOL_BOX_MATERIAL:
            id = MSG_UPGRADE_CHANGE_MATERIAL;
            break;
        case SHOP_ENLARGE_REFRIGERATOR_MATERIAL:
            id = MSG_UPGRADE_CHANGE_MATERIAL;
            break;
        case SHOP_ENLARGE_CABINET_MATERIAL:
            id = MSG_UPGRADE_CHANGE_MATERIAL;
            break;
        case SHOP_ENLARGE_BEAUTY_BOX_MATERIAL:
            id = MSG_UPGRADE_CHANGE_MATERIAL;
            break;
        }
    }
    this->content = content;
    content_id = id;
}
