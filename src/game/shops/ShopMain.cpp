/* ShopMain.cpp: the shop screen ShopMain (game/shops/ShopMain.hpp): the item rows, the upper
 * screen's panel, the enlarge rows, the quantity dialog, the button results and the scene build.
 *
 * The text children (Msg) are retired through their ObjectNode release byte. */
#include "game/shops/ShopMain.hpp"

#include <nitro/mi/memory.h>
#include <string.h>
#include <extras.h>

#include "common/animal_types.hpp"
#include "common/game_stat_ids.hpp"
#include "common/heap.h"
#include "common/item_ids.hpp"
#include "common/language.hpp"
#include "common/message_ids.hpp"
#include "common/npc_ids.hpp"
#include "common/object_manager.hpp"
#include "common/sound_labels.hpp"

#include "game/calendar/game_clock.hpp"
#include "game/game_state/game_state.hpp"
#include "game/items/item_containers.hpp"
#include "game/items/item_stack.hpp"
#include "game/shops/shop_arrow_widget.hpp"
#include "game/shops/shop_button_widget.hpp"
#include "game/shops/shop_enlarge_row.hpp"
#include "game/shops/shop_panel.hpp"
#include "game/shops/ShopMainMenu.hpp"

#include "system/filesystem/File.hpp"
#include "system/filesystem/xbb_file.hpp"
#include "system/filesystem/XbbArcManager.hpp"
#include "system/input/TouchManager.hpp"
#include "system/render/widget_list.hpp"
#include "system/sound/sound.hpp"
#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/cell.hpp"
#include "system/sprite/fade_overlay.hpp"
#include "system/sprite/sprite.hpp"
#include "system/text/Font.hpp"
#include "system/text/MessageManager.hpp"
#include "system/text/Msg.hpp"

// --------------------
// CONSTANTS
// --------------------

/* stock_accessories_build: an accessory's next size (M after S, L after M) goes on sale once
 * STAT_<accessory>_<size>_MADE reaches this. The stat is no count of those made: it is set to 1
 * when the first is made and grows by 1 each night (game_stats_daily_refresh), so the next size
 * comes 7 nights later. */
#define ACCESSORY_NEXT_SIZE_MADE 8
/* the black tint's alpha (of 31) over the screen behind the enlarge rows
 * (ShopMain::background_dim_set) */
#define SHOP_ENLARGE_DIM_ALPHA 15
#define SHOP_TOOL_MAX 5   /* a tool is sold while fewer than this are owned */
#define DIGIT_TEXT_SIZE 2 /* quantity_display_update's text: one digit and the final NUL */
/* STAT_MEDIUM_RUCKSACK_NIGHTS is 1 on the day the Medium Rucksack is bought and grows by 1 each
 * night; the Big Rucksack joins Chen's list at this count, the sixth morning after. */
#define BIG_RUCKSACK_NIGHTS_MIN 7

/* The lumber and tool shop's (SHOP_KIND_LUMBER) rows, in table order (row_append's index). */
enum ShopLumberEntry {
    SHOP_LUMBER_LUMBER,
    SHOP_LUMBER_MATERIAL_STONE,
    SHOP_LUMBER_GOLD_LUMBER,
    SHOP_LUMBER_HOE,
    SHOP_LUMBER_SICKLE,
    SHOP_LUMBER_AXE,
    SHOP_LUMBER_HAMMER,
    SHOP_LUMBER_WATERING_CAN,
    SHOP_LUMBER_COUNT,
};

/* The accessory shop's (SHOP_KIND_ACCESSORIES) rows, in table order (row_append's index). */
enum ShopAccessoriesEntry {
    SHOP_ACCESSORIES_HARVEST_GODDESS_EARRINGS_S,
    SHOP_ACCESSORIES_HARVEST_GODDESS_EARRINGS_M,
    SHOP_ACCESSORIES_HARVEST_GODDESS_EARRINGS_L,
    SHOP_ACCESSORIES_KAPPA_EARRINGS_S,
    SHOP_ACCESSORIES_KAPPA_EARRINGS_M,
    SHOP_ACCESSORIES_KAPPA_EARRINGS_L,
    SHOP_ACCESSORIES_WITCH_PRINCESS_EARRINGS_S,
    SHOP_ACCESSORIES_WITCH_PRINCESS_EARRINGS_M,
    SHOP_ACCESSORIES_WITCH_PRINCESS_EARRINGS_L,
    SHOP_ACCESSORIES_FRIENDSHIP_PENDANT_S,
    SHOP_ACCESSORIES_FRIENDSHIP_PENDANT_M,
    SHOP_ACCESSORIES_FRIENDSHIP_PENDANT_L,
    SHOP_ACCESSORIES_TURBO_SHOES,
    SHOP_ACCESSORIES_TIME_SLOWING_RING,
    SHOP_ACCESSORIES_TIME_QUICKENING_RING,
    SHOP_ACCESSORIES_HARVEST_GODDESS_PENDANT_S,
    SHOP_ACCESSORIES_HARVEST_GODDESS_PENDANT_M,
    SHOP_ACCESSORIES_HARVEST_GODDESS_PENDANT_L,
    SHOP_ACCESSORIES_KAPPA_PENDANT_S,
    SHOP_ACCESSORIES_KAPPA_PENDANT_M,
    SHOP_ACCESSORIES_KAPPA_PENDANT_L,
    SHOP_ACCESSORIES_WITCH_PRINCESS_PENDANT_S,
    SHOP_ACCESSORIES_WITCH_PRINCESS_PENDANT_M,
    SHOP_ACCESSORIES_WITCH_PRINCESS_PENDANT_L,
    SHOP_ACCESSORIES_PEDOMETER,
    SHOP_ACCESSORIES_GODHAND,
    SHOP_ACCESSORIES_COUNT,
};

/* The build list's (SHOP_KIND_BUILDINGS) rows, in table order (row_append's index). */
enum ShopBuildingsEntry {
    SHOP_BUILDINGS_UPGRADE_HOUSE,
    SHOP_BUILDINGS_BUILD_A_CHICKEN_COOP,
    SHOP_BUILDINGS_UPGRADE_CHICKEN_COOP,
    SHOP_BUILDINGS_BUILD_AN_ANIMAL_BARN,
    SHOP_BUILDINGS_UPGRADE_ANIMAL_BARN,
    SHOP_BUILDINGS_UPGRADE_STABLE,
    SHOP_BUILDINGS_UPGRADE_SUPPLY_SHED,
    SHOP_BUILDINGS_BUILD_A_MAKER_SHED,
    SHOP_BUILDINGS_UPGRADE_MAKER_SHED,
    SHOP_BUILDINGS_BUILD_A_GREENHOUSE,
    SHOP_BUILDINGS_UPGRADE_GREENHOUSE,
    SHOP_BUILDINGS_UPGRADE_TOOL_BOX,
    SHOP_BUILDINGS_UPGRADE_REFRIGERATOR,
    SHOP_BUILDINGS_UPGRADE_CABINET,
    SHOP_BUILDINGS_UPGRADE_BEAUTY_BOX,
    SHOP_BUILDINGS_MAYONNAISE_MAKER,
    SHOP_BUILDINGS_CHEESE_MAKER,
    SHOP_BUILDINGS_YOGURT_MAKER,
    SHOP_BUILDINGS_BUTTER_MAKER,
    SHOP_BUILDINGS_YARN_MAKER,
    SHOP_BUILDINGS_SEED_MAKER,
    SHOP_BUILDINGS_THRESHER,
    SHOP_BUILDINGS_FLOUR_MILL,
    SHOP_BUILDINGS_QUALITY_IMPROVER,
    SHOP_BUILDINGS_BRIDGE_W_TOWN_TO_FOREST,
    SHOP_BUILDINGS_BRIDGE_E_TOWN_TO_MEADOW,
    SHOP_BUILDINGS_BRIDGE_E_TOWN_TO_JUNGLE,
    SHOP_BUILDINGS_UPGRADE_ROAD_FROM_RANCH,
    SHOP_BUILDINGS_UPGRADE_W_TOWN_MAIN_ROAD,
    SHOP_BUILDINGS_UPGRADE_ROAD_TO_BEACH,
    SHOP_BUILDINGS_UPGRADE_ROAD_AT_REGIS,
    SHOP_BUILDINGS_UPGRADE_ROAD_PIERRES_INN,
    SHOP_BUILDINGS_UPGRADE_ROAD_AT_INN,
    SHOP_BUILDINGS_UPGRADE_ROAD_CAFE_DINER,
    SHOP_BUILDINGS_UPGRADE_ROAD_TO_MEADOW,
    SHOP_BUILDINGS_COUNT,
};

/* The animal shop's (SHOP_KIND_ANIMAL_GOODS) rows, in table order (row_append's index). */
enum ShopAnimalGoodsEntry {
    SHOP_ANIMAL_GOODS_BIRD_FEED,
    SHOP_ANIMAL_GOODS_FODDER,
    SHOP_ANIMAL_GOODS_PET_FOOD,
    SHOP_ANIMAL_GOODS_ANIMAL_MEDICINE,
    SHOP_ANIMAL_GOODS_COW_MIRACLE_POTION,
    SHOP_ANIMAL_GOODS_SHEEP_MIRACLE_POTION,
    SHOP_ANIMAL_GOODS_BELL,
    SHOP_ANIMAL_GOODS_BRUSH,
    SHOP_ANIMAL_GOODS_MILKER,
    SHOP_ANIMAL_GOODS_CLIPPER,
    SHOP_ANIMAL_GOODS_BUY_A_CHICKEN,
    SHOP_ANIMAL_GOODS_SELL_A_CHICKEN,
    SHOP_ANIMAL_GOODS_BUY_A_COW,
    SHOP_ANIMAL_GOODS_SELL_A_COW,
    SHOP_ANIMAL_GOODS_BUY_A_SHEEP,
    SHOP_ANIMAL_GOODS_SELL_A_SHEEP,
    SHOP_ANIMAL_GOODS_COUNT,
};

/* The Diner's (SHOP_KIND_DINER) rows, in table order (row_append's index). */
enum ShopDinerEntry {
    SHOP_DINER_WATER,
    SHOP_DINER_NOODLES,
    SHOP_DINER_CURRY_NOODLES,
    SHOP_DINER_TEMPURA_NOODLES,
    SHOP_DINER_FRIED_THICK_NOODLES,
    SHOP_DINER_BUCKWHEAT_NOODLES,
    SHOP_DINER_TEMPURA_SOBA,
    SHOP_DINER_FRIED_NOODLES,
    SHOP_DINER_TEMPURA_RICE,
    SHOP_DINER_FRIED_EGG_OVER_RICE,
    SHOP_DINER_MUSHROOM_RICE,
    SHOP_DINER_MATSUTAKE_RICE,
    SHOP_DINER_CURRY_RICE,
    SHOP_DINER_DRY_CURRY,
    SHOP_DINER_COUNT,
};

/* The general store's (SHOP_KIND_GENERAL_STORE) rows, in table order (row_append's index). */
enum ShopGeneralStoreEntry {
    SHOP_GENERAL_STORE_TURNIP_SEEDS,
    SHOP_GENERAL_STORE_POTATO_SEEDS,
    SHOP_GENERAL_STORE_CUCUMBER_SEEDS,
    SHOP_GENERAL_STORE_STRAWBERRY_SEEDS,
    SHOP_GENERAL_STORE_CABBAGE_SEEDS,
    SHOP_GENERAL_STORE_TOMATO_SEEDS,
    SHOP_GENERAL_STORE_CORN_SEEDS,
    SHOP_GENERAL_STORE_ONION_SEEDS,
    SHOP_GENERAL_STORE_PUMPKIN_SEEDS,
    SHOP_GENERAL_STORE_PINEAPPLE_SEEDS,
    SHOP_GENERAL_STORE_EGGPLANT_SEEDS,
    SHOP_GENERAL_STORE_CARROT_SEEDS,
    SHOP_GENERAL_STORE_YAM_SEEDS,
    SHOP_GENERAL_STORE_SPINACH_SEEDS,
    SHOP_GENERAL_STORE_BELL_PEPPER_SEEDS,
    SHOP_GENERAL_STORE_GRASS_SEEDS,
    SHOP_GENERAL_STORE_PEACH_SEEDS,
    SHOP_GENERAL_STORE_BANANA_SEEDS,
    SHOP_GENERAL_STORE_ORANGE_SEEDS,
    SHOP_GENERAL_STORE_APPLE_SEEDS,
    SHOP_GENERAL_STORE_GRAPE_SEEDS,
    SHOP_GENERAL_STORE_SHIITAKE_SEEDS,
    SHOP_GENERAL_STORE_TOADSTOOL_SEEDS,
    SHOP_GENERAL_STORE_MATSUTAKE_SEEDS,
    SHOP_GENERAL_STORE_RICE_SEEDS,
    SHOP_GENERAL_STORE_WHEAT_SEEDS,
    SHOP_GENERAL_STORE_SOYBEAN_SEEDS,
    SHOP_GENERAL_STORE_BUCKWHEAT_SEEDS,
    SHOP_GENERAL_STORE_OIL,
    SHOP_GENERAL_STORE_CURRY_POWDER,
    SHOP_GENERAL_STORE_CHOCOLATE,
    SHOP_GENERAL_STORE_10000G_TICKET,
    SHOP_GENERAL_STORE_1000000G_TICKET,
    SHOP_GENERAL_STORE_BLUE_FEATHER,
    SHOP_GENERAL_STORE_THE_SPRING_SUN,
    SHOP_GENERAL_STORE_THE_SUMMER_SUN,
    SHOP_GENERAL_STORE_THE_FALL_SUN,
    SHOP_GENERAL_STORE_THE_WINTER_SUN,
    SHOP_GENERAL_STORE_TELEPORT_STONE,
    SHOP_GENERAL_STORE_MEDIUM_RUCKSACK,
    SHOP_GENERAL_STORE_BIG_RUCKSACK,
    SHOP_GENERAL_STORE_RED_WONDERFUL,
    SHOP_GENERAL_STORE_BLUE_WONDERFUL,
    SHOP_GENERAL_STORE_GREEN_WONDERFUL,
    SHOP_GENERAL_STORE_YELLOW_WONDERFUL,
    SHOP_GENERAL_STORE_ORANGE_WONDERFUL,
    SHOP_GENERAL_STORE_PURPLE_WONDERFUL,
    SHOP_GENERAL_STORE_INDIGO_WONDERFUL,
    SHOP_GENERAL_STORE_TOOL_BOX,
    SHOP_GENERAL_STORE_BEAUTY_BOX,
    SHOP_GENERAL_STORE_REFRIGERATOR,
    SHOP_GENERAL_STORE_CABINET,
    SHOP_GENERAL_STORE_KITCHEN,
    SHOP_GENERAL_STORE_WIFES_BED,
    SHOP_GENERAL_STORE_HUSBANDS_BED,
    SHOP_GENERAL_STORE_KIDS_BED,
    SHOP_GENERAL_STORE_SELL_ITEM_IM_HOLDING,
    SHOP_GENERAL_STORE_COUNT,
};

/* The Cafe's (SHOP_KIND_CAFE) rows, in table order (row_append's index). */
enum ShopCafeEntry {
    SHOP_CAFE_WATER,
    SHOP_CAFE_SANDWICH,
    SHOP_CAFE_FRUIT_SANDWICH,
    SHOP_CAFE_TOAST,
    SHOP_CAFE_FRENCH_TOAST,
    SHOP_CAFE_JAM_BREAD,
    SHOP_CAFE_DINNER_ROLL,
    SHOP_CAFE_RAISIN_BREAD,
    SHOP_CAFE_CURRY_BREAD,
    SHOP_CAFE_STEAMED_BREAD,
    SHOP_CAFE_SALAD,
    SHOP_CAFE_SPAGHETTI,
    SHOP_CAFE_BOILED_EGG,
    SHOP_CAFE_FRIED_EGG,
    SHOP_CAFE_OMELET,
    SHOP_CAFE_OMELET_RICE,
    SHOP_CAFE_PEACH_JUICE,
    SHOP_CAFE_BANANA_JUICE,
    SHOP_CAFE_ORANGE_JUICE,
    SHOP_CAFE_APPLE_JUICE,
    SHOP_CAFE_GRAPE_JUICE,
    SHOP_CAFE_TOMATO_JUICE,
    SHOP_CAFE_PINEAPPLE_JUICE,
    SHOP_CAFE_FRUIT_JUICE,
    SHOP_CAFE_VEGETABLE_JUICE,
    SHOP_CAFE_MIXED_JUICE,
    SHOP_CAFE_FRUIT_SMOOTHIE,
    SHOP_CAFE_VEGETABLE_SMOOTHIE,
    SHOP_CAFE_MIXED_SMOOTHIE,
    SHOP_CAFE_CAKE,
    SHOP_CAFE_CHOCOLATE_CAKE,
    SHOP_CAFE_SPONGE_CAKE,
    SHOP_CAFE_COOKIE,
    SHOP_CAFE_CHOCOLATE_COOKIE,
    SHOP_CAFE_ICE_CREAM,
    SHOP_CAFE_COUNT,
};

// --------------------
// DATA
// --------------------

/* The shops' entries, by shop: the stock line each row shows (a ShopStockIndex) and the id it
 * carries. */
static ShopEntry shop_entries_lumber[SHOP_LUMBER_COUNT] = {
    /* SHOP_LUMBER_LUMBER */ {SHOP_STOCK_LUMBER, ITEM_LUMBER},
    /* SHOP_LUMBER_MATERIAL_STONE */ {SHOP_STOCK_STONE, ITEM_MATERIAL_STONE},
    /* SHOP_LUMBER_GOLD_LUMBER */ {SHOP_STOCK_GOLD_LUMBER, ITEM_GOLD_LUMBER},
    /* SHOP_LUMBER_HOE */ {SHOP_STOCK_HOE, ITEM_HOE},
    /* SHOP_LUMBER_SICKLE */ {SHOP_STOCK_SICKLE, ITEM_SICKLE},
    /* SHOP_LUMBER_AXE */ {SHOP_STOCK_AXE, ITEM_AXE},
    /* SHOP_LUMBER_HAMMER */ {SHOP_STOCK_HAMMER, ITEM_HAMMER},
    /* SHOP_LUMBER_WATERING_CAN */ {SHOP_STOCK_WATERING_CAN, ITEM_WATERING_CAN},
};
static ShopEntry shop_entries_accessories[SHOP_ACCESSORIES_COUNT] = {
    /* SHOP_ACCESSORIES_HARVEST_GODDESS_EARRINGS_S */ {SHOP_STOCK_HARVEST_GODDESS_EARRINGS_S,
                                                       ITEM_HARVEST_GODDESS_EARRINGS_S},
    /* SHOP_ACCESSORIES_HARVEST_GODDESS_EARRINGS_M */
    {SHOP_STOCK_HARVEST_GODDESS_EARRINGS_M, ITEM_HARVEST_GODDESS_EARRINGS_M},
    /* SHOP_ACCESSORIES_HARVEST_GODDESS_EARRINGS_L */
    {SHOP_STOCK_HARVEST_GODDESS_EARRINGS_L, ITEM_HARVEST_GODDESS_EARRINGS_L},
    /* SHOP_ACCESSORIES_KAPPA_EARRINGS_S */ {SHOP_STOCK_KAPPA_EARRINGS_S, ITEM_KAPPA_EARRINGS_S},
    /* SHOP_ACCESSORIES_KAPPA_EARRINGS_M */ {SHOP_STOCK_KAPPA_EARRINGS_M, ITEM_KAPPA_EARRINGS_M},
    /* SHOP_ACCESSORIES_KAPPA_EARRINGS_L */ {SHOP_STOCK_KAPPA_EARRINGS_L, ITEM_KAPPA_EARRINGS_L},
    /* SHOP_ACCESSORIES_WITCH_PRINCESS_EARRINGS_S */
    {SHOP_STOCK_WITCH_PRINCESS_EARRINGS_S, ITEM_WITCH_PRINCESS_EARRINGS_S},
    /* SHOP_ACCESSORIES_WITCH_PRINCESS_EARRINGS_M */
    {SHOP_STOCK_WITCH_PRINCESS_EARRINGS_M, ITEM_WITCH_PRINCESS_EARRINGS_M},
    /* SHOP_ACCESSORIES_WITCH_PRINCESS_EARRINGS_L */
    {SHOP_STOCK_WITCH_PRINCESS_EARRINGS_L, ITEM_WITCH_PRINCESS_EARRINGS_L},
    /* SHOP_ACCESSORIES_FRIENDSHIP_PENDANT_S */
    {SHOP_STOCK_FRIENDSHIP_PENDANT_S, ITEM_FRIENDSHIP_PENDANT_S},
    /* SHOP_ACCESSORIES_FRIENDSHIP_PENDANT_M */
    {SHOP_STOCK_FRIENDSHIP_PENDANT_M, ITEM_FRIENDSHIP_PENDANT_M},
    /* SHOP_ACCESSORIES_FRIENDSHIP_PENDANT_L */
    {SHOP_STOCK_FRIENDSHIP_PENDANT_L, ITEM_FRIENDSHIP_PENDANT_L},
    /* SHOP_ACCESSORIES_TURBO_SHOES */ {SHOP_STOCK_TURBO_SHOES, ITEM_TURBO_SHOES},
    /* SHOP_ACCESSORIES_TIME_SLOWING_RING */ {SHOP_STOCK_TIME_SLOWING_RING, ITEM_TIME_SLOWING_RING},
    /* SHOP_ACCESSORIES_TIME_QUICKENING_RING */
    {SHOP_STOCK_TIME_QUICKENING_RING, ITEM_TIME_QUICKENING_RING},
    /* SHOP_ACCESSORIES_HARVEST_GODDESS_PENDANT_S */
    {SHOP_STOCK_HARVEST_GODDESS_PENDANT_S, ITEM_HARVEST_GODDESS_PENDANT_S},
    /* SHOP_ACCESSORIES_HARVEST_GODDESS_PENDANT_M */
    {SHOP_STOCK_HARVEST_GODDESS_PENDANT_M, ITEM_HARVEST_GODDESS_PENDANT_M},
    /* SHOP_ACCESSORIES_HARVEST_GODDESS_PENDANT_L */
    {SHOP_STOCK_HARVEST_GODDESS_PENDANT_L, ITEM_HARVEST_GODDESS_PENDANT_L},
    /* SHOP_ACCESSORIES_KAPPA_PENDANT_S */ {SHOP_STOCK_KAPPA_PENDANT_S, ITEM_KAPPA_PENDANT_S},
    /* SHOP_ACCESSORIES_KAPPA_PENDANT_M */ {SHOP_STOCK_KAPPA_PENDANT_M, ITEM_KAPPA_PENDANT_M},
    /* SHOP_ACCESSORIES_KAPPA_PENDANT_L */ {SHOP_STOCK_KAPPA_PENDANT_L, ITEM_KAPPA_PENDANT_L},
    /* SHOP_ACCESSORIES_WITCH_PRINCESS_PENDANT_S */
    {SHOP_STOCK_WITCH_PRINCESS_PENDANT_S, ITEM_WITCH_PRINCESS_PENDANT_S},
    /* SHOP_ACCESSORIES_WITCH_PRINCESS_PENDANT_M */
    {SHOP_STOCK_WITCH_PRINCESS_PENDANT_M, ITEM_WITCH_PRINCESS_PENDANT_M},
    /* SHOP_ACCESSORIES_WITCH_PRINCESS_PENDANT_L */
    {SHOP_STOCK_WITCH_PRINCESS_PENDANT_L, ITEM_WITCH_PRINCESS_PENDANT_L},
    /* SHOP_ACCESSORIES_PEDOMETER */ {SHOP_STOCK_PEDOMETER, ITEM_PEDOMETER},
    /* SHOP_ACCESSORIES_GODHAND */ {SHOP_STOCK_GODHAND, ITEM_GODHAND},
};
static ShopEntry shop_entries_buildings[SHOP_BUILDINGS_COUNT] = {
    /* SHOP_BUILDINGS_UPGRADE_HOUSE */ {SHOP_STOCK_UPGRADE_HOUSE, -1},
    /* SHOP_BUILDINGS_BUILD_A_CHICKEN_COOP */ {SHOP_STOCK_BUILD_COOP, -1},
    /* SHOP_BUILDINGS_UPGRADE_CHICKEN_COOP */ {SHOP_STOCK_UPGRADE_COOP, -1},
    /* SHOP_BUILDINGS_BUILD_AN_ANIMAL_BARN */ {SHOP_STOCK_BUILD_BARN, -1},
    /* SHOP_BUILDINGS_UPGRADE_ANIMAL_BARN */ {SHOP_STOCK_UPGRADE_BARN, -1},
    /* SHOP_BUILDINGS_UPGRADE_STABLE */ {SHOP_STOCK_UPGRADE_STABLE, -1},
    /* SHOP_BUILDINGS_UPGRADE_SUPPLY_SHED */ {SHOP_STOCK_UPGRADE_SUPPLY_SHED, -1},
    /* SHOP_BUILDINGS_BUILD_A_MAKER_SHED */ {SHOP_STOCK_BUILD_MAKER_SHED, -1},
    /* SHOP_BUILDINGS_UPGRADE_MAKER_SHED */ {SHOP_STOCK_UPGRADE_MAKER_SHED, -1},
    /* SHOP_BUILDINGS_BUILD_A_GREENHOUSE */ {SHOP_STOCK_BUILD_GREENHOUSE, -1},
    /* SHOP_BUILDINGS_UPGRADE_GREENHOUSE */ {SHOP_STOCK_UPGRADE_GREENHOUSE, -1},
    /* SHOP_BUILDINGS_UPGRADE_TOOL_BOX */ {SHOP_STOCK_UPGRADE_TOOL_BOX, -1},
    /* SHOP_BUILDINGS_UPGRADE_REFRIGERATOR */ {SHOP_STOCK_UPGRADE_REFRIGERATOR, -1},
    /* SHOP_BUILDINGS_UPGRADE_CABINET */ {SHOP_STOCK_UPGRADE_CABINET, -1},
    /* SHOP_BUILDINGS_UPGRADE_BEAUTY_BOX */ {SHOP_STOCK_UPGRADE_BEAUTY_BOX, -1},
    /* SHOP_BUILDINGS_MAYONNAISE_MAKER */ {SHOP_STOCK_MAYONNAISE_MAKER, -1},
    /* SHOP_BUILDINGS_CHEESE_MAKER */ {SHOP_STOCK_CHEESE_MAKER, -1},
    /* SHOP_BUILDINGS_YOGURT_MAKER */ {SHOP_STOCK_YOGURT_MAKER, -1},
    /* SHOP_BUILDINGS_BUTTER_MAKER */ {SHOP_STOCK_BUTTER_MAKER, -1},
    /* SHOP_BUILDINGS_YARN_MAKER */ {SHOP_STOCK_YARN_MAKER, -1},
    /* SHOP_BUILDINGS_SEED_MAKER */ {SHOP_STOCK_SEED_MAKER, -1},
    /* SHOP_BUILDINGS_THRESHER */ {SHOP_STOCK_THRESHER, -1},
    /* SHOP_BUILDINGS_FLOUR_MILL */ {SHOP_STOCK_FLOUR_MILL, -1},
    /* SHOP_BUILDINGS_QUALITY_IMPROVER */ {SHOP_STOCK_QUALITY_IMPROVER, -1},
    /* SHOP_BUILDINGS_BRIDGE_W_TOWN_TO_FOREST */ {SHOP_STOCK_BRIDGE_FOREST, -1},
    /* SHOP_BUILDINGS_BRIDGE_E_TOWN_TO_MEADOW */ {SHOP_STOCK_BRIDGE_MEADOW, -1},
    /* SHOP_BUILDINGS_BRIDGE_E_TOWN_TO_JUNGLE */ {SHOP_STOCK_BRIDGE_JUNGLE, -1},
    /* SHOP_BUILDINGS_UPGRADE_ROAD_FROM_RANCH */ {SHOP_STOCK_ROAD_RANCH, -1},
    /* SHOP_BUILDINGS_UPGRADE_W_TOWN_MAIN_ROAD */ {SHOP_STOCK_ROAD_WEST_TOWN, -1},
    /* SHOP_BUILDINGS_UPGRADE_ROAD_TO_BEACH */ {SHOP_STOCK_ROAD_BEACH, -1},
    /* SHOP_BUILDINGS_UPGRADE_ROAD_AT_REGIS */ {SHOP_STOCK_ROAD_REGIS, -1},
    /* SHOP_BUILDINGS_UPGRADE_ROAD_PIERRES_INN */ {SHOP_STOCK_ROAD_PIERRE_INN, -1},
    /* SHOP_BUILDINGS_UPGRADE_ROAD_AT_INN */ {SHOP_STOCK_ROAD_INN, -1},
    /* SHOP_BUILDINGS_UPGRADE_ROAD_CAFE_DINER */ {SHOP_STOCK_ROAD_CAFE_DINER, -1},
    /* SHOP_BUILDINGS_UPGRADE_ROAD_TO_MEADOW */ {SHOP_STOCK_ROAD_MEADOW, -1},
};
static ShopEntry shop_entries_animal_goods[SHOP_ANIMAL_GOODS_COUNT] = {
    /* SHOP_ANIMAL_GOODS_BIRD_FEED */ {SHOP_STOCK_BIRD_FEED, ITEM_BIRD_FEED},
    /* SHOP_ANIMAL_GOODS_FODDER */ {SHOP_STOCK_FODDER, ITEM_FODDER},
    /* SHOP_ANIMAL_GOODS_PET_FOOD */ {SHOP_STOCK_PET_FOOD, ITEM_PET_FOOD},
    /* SHOP_ANIMAL_GOODS_ANIMAL_MEDICINE */ {SHOP_STOCK_ANIMAL_MEDICINE, ITEM_ANIMAL_MEDICINE},
    /* SHOP_ANIMAL_GOODS_COW_MIRACLE_POTION */
    {SHOP_STOCK_COW_MIRACLE_POTION, ITEM_COW_MIRACLE_POTION},
    /* SHOP_ANIMAL_GOODS_SHEEP_MIRACLE_POTION */
    {SHOP_STOCK_SHEEP_MIRACLE_POTION, ITEM_SHEEP_MIRACLE_POTION},
    /* SHOP_ANIMAL_GOODS_BELL */ {SHOP_STOCK_BELL, ITEM_BELL},
    /* SHOP_ANIMAL_GOODS_BRUSH */ {SHOP_STOCK_BRUSH, ITEM_BRUSH},
    /* SHOP_ANIMAL_GOODS_MILKER */ {SHOP_STOCK_MILKER, ITEM_MILKER},
    /* SHOP_ANIMAL_GOODS_CLIPPER */ {SHOP_STOCK_CLIPPER, ITEM_CLIPPER},
    /* SHOP_ANIMAL_GOODS_BUY_A_CHICKEN */ {SHOP_STOCK_BUY_CHICKEN, -1},
    /* SHOP_ANIMAL_GOODS_SELL_A_CHICKEN */ {SHOP_STOCK_SELL_CHICKEN, -1},
    /* SHOP_ANIMAL_GOODS_BUY_A_COW */ {SHOP_STOCK_BUY_COW, -1},
    /* SHOP_ANIMAL_GOODS_SELL_A_COW */ {SHOP_STOCK_SELL_COW, -1},
    /* SHOP_ANIMAL_GOODS_BUY_A_SHEEP */ {SHOP_STOCK_BUY_SHEEP, -1},
    /* SHOP_ANIMAL_GOODS_SELL_A_SHEEP */ {SHOP_STOCK_SELL_SHEEP, -1},
};
/* A scroll's steps, in pixels: together one row (SHOP_ROW_HEIGHT). */
static const u8 shop_list_scroll_step_ramp[] = {9, 7, 4, 2};
/* The Diner's menu (SHOP_KIND_DINER): the noodles and rice. Its first row, the free Water, is item
 * 127, whose item-table name is Lassi (the Cafe's first row is the same). */
static ShopEntry shop_entries_diner[SHOP_DINER_COUNT] = {
    /* SHOP_DINER_WATER */ {SHOP_STOCK_WATER, ITEM_LASSI},
    /* SHOP_DINER_NOODLES */ {SHOP_STOCK_NOODLES, ITEM_NOODLES},
    /* SHOP_DINER_CURRY_NOODLES */ {SHOP_STOCK_CURRY_NOODLES, ITEM_CURRY_NOODLES},
    /* SHOP_DINER_TEMPURA_NOODLES */ {SHOP_STOCK_TEMPURA_NOODLES, ITEM_TEMPURA_NOODLES},
    /* SHOP_DINER_FRIED_THICK_NOODLES */ {SHOP_STOCK_FRIED_THICK_NOODLES, ITEM_FRIED_THICK_NOODLES},
    /* SHOP_DINER_BUCKWHEAT_NOODLES */ {SHOP_STOCK_BUCKWHEAT_NOODLES, ITEM_BUCKWHEAT_NOODLES},
    /* SHOP_DINER_TEMPURA_SOBA */ {SHOP_STOCK_TEMPURA_SOBA, ITEM_TEMPURA_SOBA},
    /* SHOP_DINER_FRIED_NOODLES */ {SHOP_STOCK_FRIED_NOODLES, ITEM_FRIED_NOODLES},
    /* SHOP_DINER_TEMPURA_RICE */ {SHOP_STOCK_TEMPURA_RICE, ITEM_TEMPURA_RICE},
    /* SHOP_DINER_FRIED_EGG_OVER_RICE */ {SHOP_STOCK_FRIED_EGG_OVER_RICE, ITEM_FRIED_EGG_OVER_RICE},
    /* SHOP_DINER_MUSHROOM_RICE */ {SHOP_STOCK_MUSHROOM_RICE, ITEM_MUSHROOM_RICE},
    /* SHOP_DINER_MATSUTAKE_RICE */ {SHOP_STOCK_MATSUTAKE_RICE, ITEM_MATSUTAKE_RICE},
    /* SHOP_DINER_CURRY_RICE */ {SHOP_STOCK_CURRY_RICE, ITEM_CURRY_RICE},
    /* SHOP_DINER_DRY_CURRY */ {SHOP_STOCK_DRY_CURRY, ITEM_DRY_CURRY},
};
static ShopEntry shop_entries_general_store[SHOP_GENERAL_STORE_COUNT] = {
    /* SHOP_GENERAL_STORE_TURNIP_SEEDS */ {SHOP_STOCK_TURNIP_SEEDS, ITEM_TURNIP_SEEDS},
    /* SHOP_GENERAL_STORE_POTATO_SEEDS */ {SHOP_STOCK_POTATO_SEEDS, ITEM_POTATO_SEEDS},
    /* SHOP_GENERAL_STORE_CUCUMBER_SEEDS */ {SHOP_STOCK_CUCUMBER_SEEDS, ITEM_CUCUMBER_SEEDS},
    /* SHOP_GENERAL_STORE_STRAWBERRY_SEEDS */ {SHOP_STOCK_STRAWBERRY_SEEDS, ITEM_STRAWBERRY_SEEDS},
    /* SHOP_GENERAL_STORE_CABBAGE_SEEDS */ {SHOP_STOCK_CABBAGE_SEEDS, ITEM_CABBAGE_SEEDS},
    /* SHOP_GENERAL_STORE_TOMATO_SEEDS */ {SHOP_STOCK_TOMATO_SEEDS, ITEM_TOMATO_SEEDS},
    /* SHOP_GENERAL_STORE_CORN_SEEDS */ {SHOP_STOCK_CORN_SEEDS, ITEM_CORN_SEEDS},
    /* SHOP_GENERAL_STORE_ONION_SEEDS */ {SHOP_STOCK_ONION_SEEDS, ITEM_ONION_SEEDS},
    /* SHOP_GENERAL_STORE_PUMPKIN_SEEDS */ {SHOP_STOCK_PUMPKIN_SEEDS, ITEM_PUMPKIN_SEEDS},
    /* SHOP_GENERAL_STORE_PINEAPPLE_SEEDS */ {SHOP_STOCK_PINEAPPLE_SEEDS, ITEM_PINEAPPLE_SEEDS},
    /* SHOP_GENERAL_STORE_EGGPLANT_SEEDS */ {SHOP_STOCK_EGGPLANT_SEEDS, ITEM_EGGPLANT_SEEDS},
    /* SHOP_GENERAL_STORE_CARROT_SEEDS */ {SHOP_STOCK_CARROT_SEEDS, ITEM_CARROT_SEEDS},
    /* SHOP_GENERAL_STORE_YAM_SEEDS */ {SHOP_STOCK_YAM_SEEDS, ITEM_YAM_SEEDS},
    /* SHOP_GENERAL_STORE_SPINACH_SEEDS */ {SHOP_STOCK_SPINACH_SEEDS, ITEM_SPINACH_SEEDS},
    /* SHOP_GENERAL_STORE_BELL_PEPPER_SEEDS */
    {SHOP_STOCK_BELL_PEPPER_SEEDS, ITEM_BELL_PEPPER_SEEDS},
    /* SHOP_GENERAL_STORE_GRASS_SEEDS */ {SHOP_STOCK_GRASS_SEEDS, ITEM_GRASS_SEEDS},
    /* SHOP_GENERAL_STORE_PEACH_SEEDS */ {SHOP_STOCK_PEACH_SEEDS, ITEM_PEACH_SEEDS},
    /* SHOP_GENERAL_STORE_BANANA_SEEDS */ {SHOP_STOCK_BANANA_SEEDS, ITEM_BANANA_SEEDS},
    /* SHOP_GENERAL_STORE_ORANGE_SEEDS */ {SHOP_STOCK_ORANGE_SEEDS, ITEM_ORANGE_SEEDS},
    /* SHOP_GENERAL_STORE_APPLE_SEEDS */ {SHOP_STOCK_APPLE_SEEDS, ITEM_APPLE_SEEDS},
    /* SHOP_GENERAL_STORE_GRAPE_SEEDS */ {SHOP_STOCK_GRAPE_SEEDS, ITEM_GRAPE_SEEDS},
    /* SHOP_GENERAL_STORE_SHIITAKE_SEEDS */ {SHOP_STOCK_SHIITAKE_SEEDS, ITEM_SHIITAKE_SEEDS},
    /* SHOP_GENERAL_STORE_TOADSTOOL_SEEDS */ {SHOP_STOCK_TOADSTOOL_SEEDS, ITEM_TOADSTOOL_SEEDS},
    /* SHOP_GENERAL_STORE_MATSUTAKE_SEEDS */ {SHOP_STOCK_MATSUTAKE_SEEDS, ITEM_MATSUTAKE_SEEDS},
    /* SHOP_GENERAL_STORE_RICE_SEEDS */ {SHOP_STOCK_RICE_SEEDS, ITEM_RICE_SEEDS},
    /* SHOP_GENERAL_STORE_WHEAT_SEEDS */ {SHOP_STOCK_WHEAT_SEEDS, ITEM_WHEAT_SEEDS},
    /* SHOP_GENERAL_STORE_SOYBEAN_SEEDS */ {SHOP_STOCK_SOYBEAN_SEEDS, ITEM_SOYBEAN_SEEDS},
    /* SHOP_GENERAL_STORE_BUCKWHEAT_SEEDS */ {SHOP_STOCK_BUCKWHEAT_SEEDS, ITEM_BUCKWHEAT_SEEDS},
    /* SHOP_GENERAL_STORE_OIL */ {SHOP_STOCK_OIL, ITEM_OIL},
    /* SHOP_GENERAL_STORE_CURRY_POWDER */ {SHOP_STOCK_CURRY_POWDER, ITEM_CURRY_POWDER},
    /* SHOP_GENERAL_STORE_CHOCOLATE */ {SHOP_STOCK_CHOCOLATE, ITEM_CHOCOLATE},
    /* SHOP_GENERAL_STORE_10000G_TICKET */ {SHOP_STOCK_10000G_TICKET, ITEM_10000G_TICKET},
    /* SHOP_GENERAL_STORE_1000000G_TICKET */ {SHOP_STOCK_1000000G_TICKET, ITEM_1000000G_TICKET},
    /* SHOP_GENERAL_STORE_BLUE_FEATHER */ {SHOP_STOCK_BLUE_FEATHER, ITEM_BLUE_FEATHER},
    /* SHOP_GENERAL_STORE_THE_SPRING_SUN */ {SHOP_STOCK_THE_SPRING_SUN, ITEM_THE_SPRING_SUN},
    /* SHOP_GENERAL_STORE_THE_SUMMER_SUN */ {SHOP_STOCK_THE_SUMMER_SUN, ITEM_THE_SUMMER_SUN},
    /* SHOP_GENERAL_STORE_THE_FALL_SUN */ {SHOP_STOCK_THE_FALL_SUN, ITEM_THE_FALL_SUN},
    /* SHOP_GENERAL_STORE_THE_WINTER_SUN */ {SHOP_STOCK_THE_WINTER_SUN, ITEM_THE_WINTER_SUN},
    /* SHOP_GENERAL_STORE_TELEPORT_STONE */ {SHOP_STOCK_TELEPORT_STONE, ITEM_TELEPORT_STONE},
    /* SHOP_GENERAL_STORE_MEDIUM_RUCKSACK */ {SHOP_STOCK_MEDIUM_RUCKSACK, -1},
    /* SHOP_GENERAL_STORE_BIG_RUCKSACK */ {SHOP_STOCK_BIG_RUCKSACK, -1},
    /* SHOP_GENERAL_STORE_RED_WONDERFUL */ {SHOP_STOCK_RED_WONDERFUL, ITEM_RED_WONDERFUL},
    /* SHOP_GENERAL_STORE_BLUE_WONDERFUL */ {SHOP_STOCK_BLUE_WONDERFUL, ITEM_BLUE_WONDERFUL},
    /* SHOP_GENERAL_STORE_GREEN_WONDERFUL */ {SHOP_STOCK_GREEN_WONDERFUL, ITEM_GREEN_WONDERFUL},
    /* SHOP_GENERAL_STORE_YELLOW_WONDERFUL */ {SHOP_STOCK_YELLOW_WONDERFUL, ITEM_YELLOW_WONDERFUL},
    /* SHOP_GENERAL_STORE_ORANGE_WONDERFUL */ {SHOP_STOCK_ORANGE_WONDERFUL, ITEM_ORANGE_WONDERFUL},
    /* SHOP_GENERAL_STORE_PURPLE_WONDERFUL */ {SHOP_STOCK_PURPLE_WONDERFUL, ITEM_PURPLE_WONDERFUL},
    /* SHOP_GENERAL_STORE_INDIGO_WONDERFUL */ {SHOP_STOCK_INDIGO_WONDERFUL, ITEM_INDIGO_WONDERFUL},
    /* SHOP_GENERAL_STORE_TOOL_BOX */ {SHOP_STOCK_TOOL_BOX, -1},
    /* SHOP_GENERAL_STORE_BEAUTY_BOX */ {SHOP_STOCK_BEAUTY_BOX, -1},
    /* SHOP_GENERAL_STORE_REFRIGERATOR */ {SHOP_STOCK_REFRIGERATOR, -1},
    /* SHOP_GENERAL_STORE_CABINET */ {SHOP_STOCK_CABINET, -1},
    /* SHOP_GENERAL_STORE_KITCHEN */ {SHOP_STOCK_KITCHEN, -1},
    /* SHOP_GENERAL_STORE_WIFES_BED */ {SHOP_STOCK_WIFES_BED, -1},
    /* SHOP_GENERAL_STORE_HUSBANDS_BED */ {SHOP_STOCK_HUSBANDS_BED, -1},
    /* SHOP_GENERAL_STORE_KIDS_BED */ {SHOP_STOCK_KIDS_BED, -1},
    /* SHOP_GENERAL_STORE_SELL_ITEM_IM_HOLDING */ {SHOP_STOCK_SELL_HELD_ITEM, -1},
};
/* The Cafe's menu (SHOP_KIND_CAFE): it holds all the drinks. */
static ShopEntry shop_entries_cafe[SHOP_CAFE_COUNT] = {
    /* SHOP_CAFE_WATER */ {SHOP_STOCK_WATER, ITEM_LASSI},
    /* SHOP_CAFE_SANDWICH */ {SHOP_STOCK_SANDWICH, ITEM_SANDWICH},
    /* SHOP_CAFE_FRUIT_SANDWICH */ {SHOP_STOCK_FRUIT_SANDWICH, ITEM_FRUIT_SANDWICH},
    /* SHOP_CAFE_TOAST */ {SHOP_STOCK_TOAST, ITEM_TOAST},
    /* SHOP_CAFE_FRENCH_TOAST */ {SHOP_STOCK_FRENCH_TOAST, ITEM_FRENCH_TOAST},
    /* SHOP_CAFE_JAM_BREAD */ {SHOP_STOCK_JAM_BREAD, ITEM_JAM_BREAD},
    /* SHOP_CAFE_DINNER_ROLL */ {SHOP_STOCK_DINNER_ROLL, ITEM_DINNER_ROLL},
    /* SHOP_CAFE_RAISIN_BREAD */ {SHOP_STOCK_RAISIN_BREAD, ITEM_RAISIN_BREAD},
    /* SHOP_CAFE_CURRY_BREAD */ {SHOP_STOCK_CURRY_BREAD, ITEM_CURRY_BREAD},
    /* SHOP_CAFE_STEAMED_BREAD */ {SHOP_STOCK_STEAMED_BREAD, ITEM_STEAMED_BREAD},
    /* SHOP_CAFE_SALAD */ {SHOP_STOCK_SALAD, ITEM_SALAD},
    /* SHOP_CAFE_SPAGHETTI */ {SHOP_STOCK_SPAGHETTI, ITEM_SPAGHETTI},
    /* SHOP_CAFE_BOILED_EGG */ {SHOP_STOCK_BOILED_EGG, ITEM_BOILED_EGG},
    /* SHOP_CAFE_FRIED_EGG */ {SHOP_STOCK_FRIED_EGG, ITEM_FRIED_EGG},
    /* SHOP_CAFE_OMELET */ {SHOP_STOCK_OMELET, ITEM_OMELET},
    /* SHOP_CAFE_OMELET_RICE */ {SHOP_STOCK_OMELET_RICE, ITEM_OMELET_RICE},
    /* SHOP_CAFE_PEACH_JUICE */ {SHOP_STOCK_PEACH_JUICE, ITEM_PEACH_JUICE},
    /* SHOP_CAFE_BANANA_JUICE */ {SHOP_STOCK_BANANA_JUICE, ITEM_BANANA_JUICE},
    /* SHOP_CAFE_ORANGE_JUICE */ {SHOP_STOCK_ORANGE_JUICE, ITEM_ORANGE_JUICE},
    /* SHOP_CAFE_APPLE_JUICE */ {SHOP_STOCK_APPLE_JUICE, ITEM_APPLE_JUICE},
    /* SHOP_CAFE_GRAPE_JUICE */ {SHOP_STOCK_GRAPE_JUICE, ITEM_GRAPE_JUICE},
    /* SHOP_CAFE_TOMATO_JUICE */ {SHOP_STOCK_TOMATO_JUICE, ITEM_TOMATO_JUICE},
    /* SHOP_CAFE_PINEAPPLE_JUICE */ {SHOP_STOCK_PINEAPPLE_JUICE, ITEM_PINEAPPLE_JUICE},
    /* SHOP_CAFE_FRUIT_JUICE */ {SHOP_STOCK_FRUIT_JUICE, ITEM_FRUIT_JUICE},
    /* SHOP_CAFE_VEGETABLE_JUICE */ {SHOP_STOCK_VEGETABLE_JUICE, ITEM_VEGETABLE_JUICE},
    /* SHOP_CAFE_MIXED_JUICE */ {SHOP_STOCK_MIXED_JUICE, ITEM_MIXED_JUICE},
    /* SHOP_CAFE_FRUIT_SMOOTHIE */ {SHOP_STOCK_FRUIT_SMOOTHIE, ITEM_FRUIT_SMOOTHIE},
    /* SHOP_CAFE_VEGETABLE_SMOOTHIE */ {SHOP_STOCK_VEGETABLE_SMOOTHIE, ITEM_VEGETABLE_SMOOTHIE},
    /* SHOP_CAFE_MIXED_SMOOTHIE */ {SHOP_STOCK_MIXED_SMOOTHIE, ITEM_MIXED_SMOOTHIE},
    /* SHOP_CAFE_CAKE */ {SHOP_STOCK_CAKE, ITEM_CAKE},
    /* SHOP_CAFE_CHOCOLATE_CAKE */ {SHOP_STOCK_CHOCOLATE_CAKE, ITEM_CHOCOLATE_CAKE},
    /* SHOP_CAFE_SPONGE_CAKE */ {SHOP_STOCK_SPONGE_CAKE, ITEM_SPONGE_CAKE},
    /* SHOP_CAFE_COOKIE */ {SHOP_STOCK_COOKIE, ITEM_COOKIE},
    /* SHOP_CAFE_CHOCOLATE_COOKIE */ {SHOP_STOCK_CHOCOLATE_COOKIE, ITEM_CHOCOLATE_COOKIE},
    /* SHOP_CAFE_ICE_CREAM */ {SHOP_STOCK_ICE_CREAM, ITEM_ICE_CREAM},
};
/* The files the constructor reads, by language; only the English ones are opened. */
static const char *shop_console_files[LANGUAGE_COUNT] = {
    /* LANGUAGE_ENGLISH */ "rom/console/Shop_Eng.bin",
    /* LANGUAGE_FRENCH */ "rom/console/Shop_Fre.bin",
    /* LANGUAGE_GERMAN */ "rom/console/Shop_Ger.bin",
    /* LANGUAGE_ITALIAN */ "rom/console/Shop_Ita.bin",
    /* LANGUAGE_SPANISH */ "rom/console/Shop_Spa.bin",
};
static const char *shop_main_menu_files[LANGUAGE_COUNT] = {
    /* LANGUAGE_ENGLISH */ "rom/shop/ShopMainMenuU.bin",
    /* LANGUAGE_FRENCH */ "rom/shop/ShopMainMenuF.bin",
    /* LANGUAGE_GERMAN */ "rom/shop/ShopMainMenuG.bin",
    /* LANGUAGE_ITALIAN */ "rom/shop/ShopMainMenuI.bin",
    /* LANGUAGE_SPANISH */ "rom/shop/ShopMainMenuS.bin",
};
static const char *shop_enlarge_menu_files[LANGUAGE_COUNT] = {
    /* LANGUAGE_ENGLISH */ "rom/shop/ShopEnlargeMenuU.bin",
    /* LANGUAGE_FRENCH */ "rom/shop/ShopEnlargeMenuF.bin",
    /* LANGUAGE_GERMAN */ "rom/shop/ShopEnlargeMenuG.bin",
    /* LANGUAGE_ITALIAN */ "rom/shop/ShopEnlargeMenuI.bin",
    /* LANGUAGE_SPANISH */ "rom/shop/ShopEnlargeMenuS.bin",
};

// --------------------
// FUNCTIONS
// --------------------

/* Construct a shop screen: records the scene and shop kind, makes the touch manager, then reads
 * the three ROM tables: the console graphics, the stock lines and the enlarge records. It builds
 * the widgets and the money display, picks the kind's entry table and its count, creates the
 * upper screen's panel, then enters SHOP_MAIN_MODE_DONE (no touches until the script picks a
 * mode) and marks the screen live (SHOP_MAIN_LIVE). */
ShopMain::ShopMain(FieldScene *scene, ShopKind kind)
    : scene(scene), kind(kind), gfx(0), gfx_table(0), stock(0), enlarge(0), screen_flags(0),
      panel(0)
{
    int count;

    File file;

    count = 0;
    touch = new ("ShopMain.cpp(98)") TouchManager;

    /* Clear the list's members, the quantity dialog's and the enlarge rows'. */
    MI_CpuFill8(&background, 0,
                offsetof(ShopMain, quantity_window) - offsetof(ShopMain, background));
    MI_CpuFill8(&quantity_window, 0,
                offsetof(ShopMain, enlarge_window) - offsetof(ShopMain, quantity_window));
    MI_CpuFill8(&enlarge_window, 0,
                offsetof(ShopMain, list_result) - offsetof(ShopMain, enlarge_window));

    file.open(shop_console_files[LANGUAGE_ENGLISH]);
    gfx = new ("ShopMain.cpp(120)") unsigned char[file.length()];
    file.read(file.length(), gfx);
    file.close();

    gfx_table = new ("ShopMain.cpp(125)") XbbTable(gfx);

    file.open(shop_main_menu_files[LANGUAGE_ENGLISH]);
    file.read(sizeof(count), &count);
    stock = new ("ShopMain.cpp(156)") ShopStockEntry[count];
    file.read(count * sizeof(ShopStockEntry), stock);
    file.close();

    file.open(shop_enlarge_menu_files[LANGUAGE_ENGLISH]);
    file.read(sizeof(count), &count);
    enlarge = new ("ShopMain.cpp(188)") ShopEnlargeRecord[count];
    file.read(count * sizeof(ShopEnlargeRecord), enlarge);
    file.close();

    widgets_create();
    money_display_update();

    switch (this->kind) {
    case SHOP_KIND_GENERAL_STORE:
        entry_table = shop_entries_general_store;
        entry_count = SHOP_GENERAL_STORE_COUNT;
        break;
    case SHOP_KIND_ACCESSORIES:
        entry_table = shop_entries_accessories;
        entry_count = ARRAY_COUNT(shop_entries_accessories);
        break;
    case SHOP_KIND_ANIMAL_GOODS:
        entry_table = shop_entries_animal_goods;
        entry_count = SHOP_ANIMAL_GOODS_COUNT;
        break;
    case SHOP_KIND_LUMBER:
        entry_table = shop_entries_lumber;
        entry_count = SHOP_LUMBER_COUNT;
        break;
    case SHOP_KIND_BUILDINGS:
        entry_table = shop_entries_buildings;
        entry_count = SHOP_BUILDINGS_COUNT;
        break;
    case SHOP_KIND_DINER:
        entry_table = shop_entries_diner;
        entry_count = SHOP_DINER_COUNT;
        break;
    case SHOP_KIND_CAFE:
        entry_table = shop_entries_cafe;
        entry_count = SHOP_CAFE_COUNT;
        break;
    }

    panel = new ("ShopMain.cpp(230)") ShopPanel(this->scene);

    mode_set(SHOP_MAIN_MODE_DONE);
    screen_flags = SHOP_MAIN_LIVE;
}

/* The children, then the pool node. */
ShopMain::~ShopMain()
{
    release_children();
}

/* Tear down the shop screen: every child sprite and widget is retired, the row pool freed, the
 * touch manager reset and deleted, then `screen_flags` is cleared so a second call does nothing. */
void ShopMain::release_children()
{
    int i;

    if (screen_flags == 0)
        return;

    CellSprite::destroy(background);
    CellSprite::destroy(top_bar);
    CellSprite::destroy(bottom_bar);

    delete return_button;
    delete up_arrow;
    delete down_arrow;

    money_text->release = 1;

    delete gfx_table;

    delete[] gfx;
    delete[] stock;
    delete[] enlarge;

    money_unit_text->release = 1;

    delete panel;

    CellSprite::destroy(quantity_window);

    if (name_text != 0)
        name_text->release = 1;
    if (quantity_tens_text != 0)
        quantity_tens_text->release = 1;
    if (quantity_ones_text != 0)
        quantity_ones_text->release = 1;
    if (total_text != 0)
        total_text->release = 1;

    delete tens_up_arrow;
    delete tens_down_arrow;
    delete ones_up_arrow;
    delete ones_down_arrow;
    delete buy_button;
    delete cancel_button;

    if (icon_sprite != 0)
        CellSprite::destroy(icon_sprite);

    delete item_gfx;

    Cell::release(enlarge_window, 1);

    delete enlarge_cancel_button;

    if (enlarge_title != 0)
        enlarge_title->release = 1;

    enlarge_rows_release();

    Cell::release(enlarge_row_art, 1);

    for (i = 0; i < (s32)row_pool_count; i++) {
        row_pool[i]->release();
        delete row_pool[i];
        row_pool[i] = 0;
    }
    row_pool_count = 0;

    touch->reset();

    delete touch;

    screen_flags = 0;
}

/* The frame's update. Until the page is built (SHOP_MAIN_BUILT) it makes up to 16 rows every other
 * frame (ShopMain::row_pool_build_step) and, once the whole entry table is in, calls
 * ShopMain::rows_build and marks the page ready. Afterwards it runs the mode (ShopMainMode) and
 * updates the listed rows, the two arrows and the return button, plus the quantity buttons with
 * SHOP_MAIN_QUANTITY_SHOWN and the enlarge rows with SHOP_MAIN_ENLARGE_SHOWN. */
bool ShopMain::update()
{
    int i;

    if (!(screen_flags & SHOP_MAIN_BUILT)) {
        if (row_pool_build_step()) {
            rows_build();
            screen_flags |= SHOP_MAIN_BUILT;
        }
        return true;
    }

    switch (mode) {
    case SHOP_MAIN_MODE_LIST:
        list_mode_update();
        break;
    case SHOP_MAIN_MODE_QUANTITY:
        quantity_mode_update();
        break;
    case SHOP_MAIN_MODE_ENLARGE:
        enlarge_mode_update();
        break;
    case SHOP_MAIN_MODE_PANEL:
        panel_mode_update();
        break;
    case SHOP_MAIN_MODE_DONE:
        break;
    }

    for (i = 0; i < (s32)row_count; i++)
        rows[i]->update();

    up_arrow->update();
    down_arrow->update();
    return_button->update();

    if (screen_flags & SHOP_MAIN_QUANTITY_SHOWN) {
        buy_button->update();
        cancel_button->update();
        tens_up_arrow->update();
        tens_down_arrow->update();
        ones_up_arrow->update();
        ones_down_arrow->update();
    }

    if (screen_flags & SHOP_MAIN_ENLARGE_SHOWN) {
        for (i = 0; i < (s32)enlarge_row_count; i++)
            enlarge_rows[i]->update();
        enlarge_cancel_button->update();
    }

    return true;
}

/* Once the page is built (SHOP_MAIN_BUILT), the three frame sprites; the rows unless
 * SHOP_MAIN_ROWS_HIDDEN hides them; with the quantity dialog (SHOP_MAIN_QUANTITY_SHOWN) its sprite
 * and the item icon; with the enlarge pane (SHOP_MAIN_ENLARGE_SHOWN) its window and rows. The
 * buttons, the arrows and the rows' cursor are drawn by their update: ShopButtonWidget::render is
 * empty. */
void ShopMain::render()
{
    if ((screen_flags & SHOP_MAIN_BUILT) == 0) {
        return;
    }

    BillboardDrawList::instance()->submit(background);
    BillboardDrawList::instance()->submit(top_bar);
    BillboardDrawList::instance()->submit(bottom_bar);

    if ((screen_flags & SHOP_MAIN_ROWS_HIDDEN) == 0) {
        for (int i = 0; i < row_count; i++) {
            rows[i]->render();
        }
    }

    if ((screen_flags & SHOP_MAIN_QUANTITY_SHOWN) != 0) {
        BillboardDrawList::instance()->submit(quantity_window);
        if (icon_sprite != 0) {
            BillboardDrawList::instance()->submit(icon_sprite);
        }
        buy_button->render();
        cancel_button->render();
    }

    if ((screen_flags & SHOP_MAIN_ENLARGE_SHOWN) == 0) {
        return;
    }

    WidgetList::instance()->add(enlarge_window);
    for (int i = 0; i < enlarge_row_count; i++) {
        enlarge_rows[i]->render();
    }
    enlarge_cancel_button->render();
}

/* List the shop kind's rows again and set the two scroll arrows for the count. */
void ShopMain::rows_build()
{
    rows_clear();
    switch (kind) {
    case SHOP_KIND_GENERAL_STORE:
        stock_general_store_build();
        break;
    case SHOP_KIND_ACCESSORIES:
        stock_accessories_build();
        break;
    case SHOP_KIND_ANIMAL_GOODS:
        stock_animal_goods_build();
        break;
    case SHOP_KIND_LUMBER:
        stock_lumber_build();
        break;
    case SHOP_KIND_BUILDINGS:
        stock_buildings_build();
        break;
    case SHOP_KIND_DINER:
        stock_diner_build();
        break;
    case SHOP_KIND_CAFE:
        stock_cafe_build();
        break;
    }
    rows_visibility_apply();
    up_arrow->visible_set(0);
    up_arrow->enabled_set(0);
    down_arrow->visible_set(row_count > SHOP_LIST_ROWS);
    down_arrow->enabled_set(row_count > SHOP_LIST_ROWS);
}

/* Build the enlarge rows of stock line `stock_index`, a SHOP_STOCK_UPGRADE_ line, under the line's
 * name. The other lines have none. */
void ShopMain::enlarge_page_build(int stock_index)
{
    Msg *text;
    unsigned int width;

    enlarge_rows_release();

    if (enlarge_title != 0)
        enlarge_title->release = 1;

    text = MessageManager::instance()->create_text(stock[stock_index].name, 0, 0, MSG_MODE_INSTANT,
                                                   FONT_BLUE02, 1);
    enlarge_title = text;
    width = text->text_width();
    enlarge_title->set_position(120 - (width >> 1), 24);
    enlarge_title->set_depth(6);

    switch (stock_index) {
    case SHOP_STOCK_UPGRADE_HOUSE:
        enlarge_page_house_build();
        return;
    case SHOP_STOCK_UPGRADE_COOP:
        enlarge_page_coop_build();
        return;
    case SHOP_STOCK_UPGRADE_BARN:
        enlarge_page_barn_build();
        return;
    case SHOP_STOCK_UPGRADE_STABLE:
        enlarge_page_stable_build();
        return;
    case SHOP_STOCK_UPGRADE_SUPPLY_SHED:
        enlarge_page_supply_shed_build();
        return;
    case SHOP_STOCK_UPGRADE_MAKER_SHED:
        enlarge_page_maker_shed_build();
        return;
    case SHOP_STOCK_UPGRADE_GREENHOUSE:
        enlarge_page_greenhouse_build();
        return;
    case SHOP_STOCK_UPGRADE_TOOL_BOX:
        enlarge_page_tool_box_build();
        return;
    case SHOP_STOCK_UPGRADE_REFRIGERATOR:
        enlarge_page_refrigerator_build();
        return;
    case SHOP_STOCK_UPGRADE_CABINET:
        enlarge_page_cabinet_build();
        return;
    case SHOP_STOCK_UPGRADE_BEAUTY_BOX:
        enlarge_page_beauty_box_build();
        return;
    }
}

/* True once the page was built (SHOP_MAIN_BUILT). */
bool ShopMain::is_ready()
{
    return (screen_flags & SHOP_MAIN_BUILT) != 0;
}

void ShopMain::mode_set(int mode)
{
    input_disable();

    switch (mode) {
    case SHOP_MAIN_MODE_LIST: {
        int i;
        for (i = 0; i < row_count; i++) {
            rows[i]->enabled_set(0); /* list_mode_update enables the rows on screen */
        }
        up_arrow->enabled_set(up_arrow->is_visible());
        down_arrow->enabled_set(down_arrow->is_visible());
        return_button->enabled_set(1);
        break;
    }
    case SHOP_MAIN_MODE_QUANTITY:
        buy_button->enabled_set(1);
        cancel_button->enabled_set(1);
        tens_up_arrow->enabled_set(1);
        tens_down_arrow->enabled_set(1);
        ones_up_arrow->enabled_set(1);
        ones_down_arrow->enabled_set(1);
        break;
    case SHOP_MAIN_MODE_ENLARGE: {
        int i;
        for (i = 0; i < enlarge_row_count; i++) {
            enlarge_rows[i]->enabled_set(1);
        }
        enlarge_cancel_button->enabled_set(1);
        break;
    }
    }

    this->mode = mode;
}

void ShopMain::list_result_set(int result)
{
    list_result = result;
}

void ShopMain::quantity_result_set(int result)
{
    quantity_result = result;
}

void ShopMain::enlarge_result_set(int result)
{
    enlarge_result = result;
}

/* Show or hide the quantity window and its four texts: the item's name, the quantity's two digits
 * and the total. SCRIPT_CMD_SHOP_SET_QUANTITY_VISIBLE. */
void ShopMain::quantity_visible_set(int visible)
{
    if (name_text != 0)
        name_text->set_visible(visible);
    if (quantity_tens_text != 0)
        quantity_tens_text->set_visible(visible);
    if (quantity_ones_text != 0)
        quantity_ones_text->set_visible(visible);
    if (total_text != 0)
        total_text->set_visible(visible);
    if (visible != 0)
        screen_flags |= SHOP_MAIN_QUANTITY_SHOWN;
    else
        screen_flags &= ~SHOP_MAIN_QUANTITY_SHOWN;
}

/* Show or hide the enlarge rows and their title. SCRIPT_CMD_SHOP_SET_ENLARGE_VISIBLE. */
void ShopMain::enlarge_visible_set(int visible)
{
    int i;

    if (enlarge_title != 0)
        enlarge_title->set_visible(visible);
    for (i = 0; i < enlarge_row_count; i++)
        enlarge_rows[i]->visible_set(visible);
    if (visible != 0)
        screen_flags |= SHOP_MAIN_ENLARGE_SHOWN;
    else
        screen_flags &= ~SHOP_MAIN_ENLARGE_SHOWN;
}

/* Dim the screen behind the enlarge rows with the FadeOverlay's black tint (SHOP_ENLARGE_DIM_ALPHA)
 * at depth 4, or stop the fade. SCRIPT_CMD_SHOP_SET_BACKGROUND_DIM. */
void ShopMain::background_dim_set(int visible)
{
    if (visible != 0) {
        FadeOverlay::instance()->show_tint(0, 0, 0, SHOP_ENLARGE_DIM_ALPHA);
        FadeOverlay::instance()->set_depth(4);
    } else {
        FadeOverlay::instance()->stop_fade();
    }
}

/* No row, arrow or button takes a touch: each is disabled, none is hidden. ShopMain::mode_set calls
 * it first, then enables the new mode's. */
void ShopMain::input_disable()
{
    int i;

    for (i = 0; i < row_count; i++)
        rows[i]->enabled_set(0);
    up_arrow->enabled_set(0);
    down_arrow->enabled_set(0);
    return_button->enabled_set(0);
    buy_button->enabled_set(0);
    cancel_button->enabled_set(0);
    tens_up_arrow->enabled_set(0);
    tens_down_arrow->enabled_set(0);
    ones_up_arrow->enabled_set(0);
    ones_down_arrow->enabled_set(0);
    for (i = 0; i < enlarge_row_count; i++)
        enlarge_rows[i]->enabled_set(0);
    enlarge_cancel_button->enabled_set(0);
}

/* Put row `first` at the top of the six shown (0 when the list is shorter than six, at most the
 * count - 6): place every row and set the rows' visibility and the two arrows'.
 * SCRIPT_CMD_SHOP_SET_FIRST_ROW. */
void ShopMain::first_row_set(int first)
{
    int i;

    if (row_count < SHOP_LIST_ROWS)
        first = 0;
    else if (first > row_count - SHOP_LIST_ROWS)
        first = row_count - SHOP_LIST_ROWS;
    for (i = 0; i < row_count; i++)
        rows[i]->position_set(128, (i - first) * SHOP_ROW_HEIGHT + SHOP_LIST_FIRST_ROW_Y);
    rows_visibility_apply();
    up_arrow->visible_set(first > 0);
    up_arrow->enabled_set(up_arrow->is_visible());
    down_arrow->visible_set(row_count - first > SHOP_LIST_ROWS);
    down_arrow->enabled_set(down_arrow->is_visible());
    first_row = first;
}

/* Show the item rows or hide them (SHOP_MAIN_ROWS_HIDDEN). SCRIPT_CMD_SHOP_SET_ROWS_VISIBLE. */
void ShopMain::rows_visible_set(int visible)
{
    if (visible != 0)
        screen_flags &= ~SHOP_MAIN_ROWS_HIDDEN;
    else
        screen_flags |= SHOP_MAIN_ROWS_HIDDEN;
}

int ShopMain::mode_get()
{
    return mode;
}

int ShopMain::list_result_get()
{
    return list_result;
}

int ShopMain::quantity_result_get()
{
    return quantity_result;
}

int ShopMain::enlarge_result_get()
{
    return enlarge_result;
}

/* The selected row's stock line (a ShopStockIndex). SCRIPT_CMD_SHOP_SELECTED_STOCK_INDEX. */
int ShopMain::selected_row_stock_index()
{
    return selected_row->index_get();
}

/* The selected row's name. */
char *ShopMain::selected_row_name()
{
    return selected_row->name_get();
}

/* The selected row's item id, -1 for a line that is no item. */
int ShopMain::selected_row_item_id()
{
    return selected_row->item_id_get();
}

/* The selected row's item's quality. */
u8 ShopMain::selected_row_quality()
{
    return selected_row->grade_get().quality;
}

/* The selected row's item's size. */
u8 ShopMain::selected_row_size()
{
    return selected_row->grade_get().size;
}

/* The selected row's item's freshness. */
u8 ShopMain::selected_row_freshness()
{
    return selected_row->grade_get().freshness;
}

/* The selected tool row's Wonderful slots today, 0 for any other row. */
u8 ShopMain::selected_row_wonderful_slots()
{
    return selected_row->wonderful_slots_get();
}

/* One cost of the selected row, by ShopRowColumn. SCRIPT_CMD_SHOP_SELECTED_VALUE. */
int ShopMain::selected_row_value(ShopRowColumn column)
{
    return selected_row->column_get(column);
}

/* The selected enlarge row's line in the enlarge table. SCRIPT_CMD_SHOP_ENLARGE_INDEX. */
int ShopMain::enlarge_row_index()
{
    return selected_enlarge_row->index_get();
}

int ShopMain::stock_price_get(int i)
{
    return stock[i].price;
}

unsigned char ShopMain::stock_category_get(int i)
{
    return stock[i].category;
}

int ShopMain::quantity_get()
{
    return quantity;
}

int ShopMain::total_price_get()
{
    return total_price;
}

char ShopMain::first_row_get()
{
    return first_row;
}

/* How much material the selected enlarge row takes. SCRIPT_CMD_SHOP_ENLARGE_MATERIAL_COUNT. */
int ShopMain::enlarge_row_material_count()
{
    return selected_enlarge_row->material_count_get();
}

/* One of the selected enlarge row's prices (ShopEnlargeRow::column_get).
 * SCRIPT_CMD_SHOP_ENLARGE_VALUE. */
int ShopMain::enlarge_row_value(ShopEnlargeColumn column)
{
    return selected_enlarge_row->column_get(column);
}

/* Draw the player's money at the top right, in a new text; the old one is retired. */
void ShopMain::money_display_update()
{
    s32 money = GameState::instance()->money;
    char text[UINT_TEXT_SIZE] = {0};
    int len;

    if (money_text != 0)
        money_text->release = 1;
    itoa(money, text, 10);
    len = strlen(text);
    money_text = MessageManager::instance()->create_text(text, 0xE0 - ((len - 1) << 3), 4,
                                                         MSG_MODE_INSTANT, FONT_MENU_YELLOW, 1);
    money_text->set_depth(3);
}

/* Drop the selected row, if there is one: it goes back to its idle look, the upper screen's panel
 * shows nothing, and the screen enters SHOP_MAIN_MODE_PANEL until the panel is done.
 * SCRIPT_CMD_SHOP_SELECTION_CANCEL. */
void ShopMain::selection_cancel()
{
    if (selected_row == 0)
        return;
    selected_row->focus_set(0);
    selected_row = 0;
    panel->show_empty();
    saved_mode = mode;
    mode_set(SHOP_MAIN_MODE_PANEL);
}

/* Show the quantity dialog's Buy, Cancel and four arrow buttons unpressed.
 * SCRIPT_CMD_SHOP_QUANTITY_BUTTONS_RELEASE. */
void ShopMain::quantity_buttons_release()
{
    buy_button->pressed_set(false);
    cancel_button->pressed_set(false);
    tens_up_arrow->pressed_set(0);
    tens_down_arrow->pressed_set(0);
    ones_up_arrow->pressed_set(0);
    ones_down_arrow->pressed_set(0);
}

/* Drop the selected enlarge row, if there is one, and show the enlarge rows' cancel button
 * unpressed. SCRIPT_CMD_SHOP_ENLARGE_SELECTION_CANCEL. */
void ShopMain::enlarge_selection_cancel()
{
    if (selected_enlarge_row != 0) {
        selected_enlarge_row->focus_set(0);
        selected_enlarge_row = 0;
    }
    enlarge_cancel_button->pressed_set(false);
}

/* Open the quantity dialog for stock line `index`: the most that can be bought (what the money pays
 * for, `limit` at most), the line's name, the picture of `item_id`, quantity 1 and its total
 * price. */
void ShopMain::quantity_dialog_open(int index, int item_id, int limit)
{
    s32 max;
    s32 money;
    s32 price;

    selected_stock_index = index;
    dialog_item_id = item_id;
    money = GameState::instance()->money;
    price = stock_price_get(index);
    /* The stock line's base price: a tool row shows its price times its Wonderful slots
     * (ShopMainMenu). A line priced 0 would divide by zero here (the menus' Water is 0 G). */
    max = money / price;
    max_quantity = max < limit ? max : limit;

    if (name_text != 0)
        name_text->release = 1;

    name_text = MessageManager::instance()->create_text(stock[index].name, 42, 36, MSG_MODE_INSTANT,
                                                        FONT_MENU_YELLOW, 1);
    name_text->set_depth(6);

    if (icon_sprite != 0)
        CellSprite::destroy(icon_sprite);

    icon_sprite =
        item_icon_sprite_create(item_id, item_gfx->segment(item_id * ITEM_ICON_SEGMENTS),
                                item_gfx->segment(item_id * ITEM_ICON_SEGMENTS + 1), 32, 42, 0, 0);
    icon_sprite->set_depth(6);

    quantity = 1;
    quantity_display_update(1);
    total_price = quantity * stock[index].price;
    total_price_display_update(total_price);
}

/* Show a storage piece's Change Material line in the upper screen's panel, by the material wanted
 * and the piece's upgrade level, then enter SHOP_MAIN_MODE_PANEL.
 * SCRIPT_CMD_SHOP_SHOW_MATERIAL_ORDER. */
void ShopMain::material_order_show(int material, int level)
{
    UpgradesMessageId ids[] = {
        MSG_UPGRADE_CHANGE_MATERIAL_LEVEL_0_LUMBER,
        MSG_UPGRADE_CHANGE_MATERIAL_LEVEL_0_MATERIAL_STONE,
        MSG_UPGRADE_CHANGE_MATERIAL_LEVEL_0_GOLD_LUMBER,
        MSG_UPGRADE_CHANGE_MATERIAL_LEVEL_0_MYTHIC_STONE,
        MSG_UPGRADE_CHANGE_MATERIAL_LEVEL_1_LUMBER,
        MSG_UPGRADE_CHANGE_MATERIAL_LEVEL_1_MATERIAL_STONE,
        MSG_UPGRADE_CHANGE_MATERIAL_LEVEL_1_GOLD_LUMBER,
        MSG_UPGRADE_CHANGE_MATERIAL_LEVEL_1_MYTHIC_STONE,
        MSG_UPGRADE_CHANGE_MATERIAL_LEVEL_2_LUMBER,
        MSG_UPGRADE_CHANGE_MATERIAL_LEVEL_2_MATERIAL_STONE,
        MSG_UPGRADE_CHANGE_MATERIAL_LEVEL_2_GOLD_LUMBER,
        MSG_UPGRADE_CHANGE_MATERIAL_LEVEL_2_MYTHIC_STONE,
        MSG_UPGRADE_CHANGE_MATERIAL_LEVEL_3_LUMBER,
        MSG_UPGRADE_CHANGE_MATERIAL_LEVEL_3_MATERIAL_STONE,
        MSG_UPGRADE_CHANGE_MATERIAL_LEVEL_3_GOLD_LUMBER,
        MSG_UPGRADE_CHANGE_MATERIAL_LEVEL_3_MYTHIC_STONE,
    };

    panel->show_material_order(ids[material + level * MATERIAL_COUNT]);
    saved_mode = mode;
    mode_set(SHOP_MAIN_MODE_PANEL);
}

TouchManager *ShopMain::touch_get()
{
    return touch;
}

/* A button was pressed and released: the list's return button gives list_result
 * SHOP_MAIN_RESULT_BACK, the quantity dialog's Buy and Cancel give quantity_result ACCEPT and BACK,
 * the enlarge rows' cancel button gives enlarge_result BACK. SHOP_MAIN_MODE_DONE follows. */
void ShopMain::button_choose(ShopButtonWidget *button)
{
    if (mode == SHOP_MAIN_MODE_LIST) {
        if (button == return_button) {
            sound_play(SEQ_CANCEL, SOUND_VOICE_SE);
            list_result = SHOP_MAIN_RESULT_BACK;
        }
    } else if (mode == SHOP_MAIN_MODE_QUANTITY) {
        if (button == buy_button) {
            sound_play(SEQ_DECIDE, SOUND_VOICE_SE);
            quantity_result = SHOP_MAIN_RESULT_ACCEPT;
        } else if (button == cancel_button) {
            sound_play(SEQ_CANCEL, SOUND_VOICE_SE);
            quantity_result = SHOP_MAIN_RESULT_BACK;
        }
    } else if (mode == SHOP_MAIN_MODE_ENLARGE) {
        if (button == enlarge_cancel_button) {
            sound_play(SEQ_CANCEL, SOUND_VOICE_SE);
            enlarge_result = SHOP_MAIN_RESULT_BACK;
        }
    }
    mode_set(SHOP_MAIN_MODE_DONE);
}

/* A row was tapped. Another row than the selected one becomes the selection and shows its item in
 * the upper screen's panel: an ItemStack made from the row's id, grades and Wonderful slots, or,
 * for "Sell Item I'm Holding", a copy of the held toolbar stack (nothing when none is held); the
 * mode is saved and SHOP_MAIN_MODE_PANEL entered. The selected row again is the choice: list_result
 * SHOP_MAIN_RESULT_ACCEPT and SHOP_MAIN_MODE_DONE. */
void ShopMain::row_choose(ShopMainMenu *row)
{
    sound_play(SEQ_DECIDE, SOUND_VOICE_SE);
    if (selected_row == 0 || selected_row->index_get() != row->index_get()) {
        if (selected_row != 0)
            selected_row->focus_set(0);
        if (row->index_get() != SHOP_STOCK_SELL_HELD_ITEM) {
            ItemStack stack;
            stack.reset();
            stack.item_id = row->item_id_get();
            stack.quality = row->grade_get().quality;
            stack.size = row->grade_get().size;
            stack.freshness = row->grade_get().freshness;
            stack.wonderful_slots = row->wonderful_slots_get();
            panel->stack_set(0, row->index_get(), &stack);
        } else {
            if (GameState::instance()->toolbar_slot_selected() == TOOLBAR_SLOT_NONE) {
                panel->show_empty();
            } else {
                GameState *game_state = GameState::instance();
                ItemStack *held = game_state->toolbar_slot(game_state->toolbar_slot_selected());
                ItemStack copy;
                copy = *held;
                panel->stack_set(0, row->index_get(), &copy);
            }
        }
        saved_mode = mode;
        mode_set(SHOP_MAIN_MODE_PANEL);
    } else {
        selected_row = row;
        list_result = SHOP_MAIN_RESULT_ACCEPT;
        mode_set(SHOP_MAIN_MODE_DONE);
    }
    selected_row = row;
}

void ShopMain::enlarge_row_choose(ShopEnlargeRow *row)
{
    sound_play(SEQ_DECIDE, SOUND_VOICE_SE);
    if (selected_enlarge_row == 0 || selected_enlarge_row->index_get() != row->index_get()) {
        if (selected_enlarge_row != 0)
            selected_enlarge_row->focus_set(0);
        panel->stack_set(1, row->index_get(), 0);
        saved_mode = mode;
        mode_set(SHOP_MAIN_MODE_PANEL);
    } else {
        enlarge_result = SHOP_MAIN_RESULT_ACCEPT;
        mode_set(SHOP_MAIN_MODE_DONE);
    }
    selected_enlarge_row = row;
}

/* An arrow button was pressed.
 *
 * In the quantity mode the four arrows change the quantity by one or by SHOP_QUANTITY_STEP. A step
 * up past max_quantity stops at it, one from max_quantity goes back to 1; a step down stops at 1,
 * one from 1 goes to max_quantity. The two displays follow.
 *
 * In any other mode the two list arrows scroll the rows by one, over four frames
 * (list_mode_update). */
void ShopMain::arrow_press(ShopArrowWidget *button)
{
    int old_quantity;
    int new_quantity;
    int new_first_row;

    if (mode == SHOP_MAIN_MODE_QUANTITY) {
        sound_play(SEQ_TOUCH, SOUND_VOICE_SE);
        if (button == tens_up_arrow || button == ones_up_arrow) {
            old_quantity = quantity;
            if (old_quantity >= ITEM_STACK_MAX) {
                quantity = 1;
            } else if (button == tens_up_arrow) {

                if (max_quantity >= old_quantity + SHOP_QUANTITY_STEP)
                    quantity = old_quantity + SHOP_QUANTITY_STEP;
                else if (max_quantity >= old_quantity + 1)
                    quantity = max_quantity;
                else
                    quantity = 1;
            } else if (button == ones_up_arrow) {
                if (max_quantity >= old_quantity + 1)
                    quantity = old_quantity + 1;
                else
                    quantity = 1;
            }
        } else {
            old_quantity = quantity;
            if (old_quantity <= 1) {
                new_quantity = max_quantity;
                quantity = new_quantity;
                if (new_quantity > max_quantity)
                    quantity = max_quantity;
            } else {
                if (button == tens_down_arrow) {
                    if (old_quantity > SHOP_QUANTITY_STEP)
                        quantity = old_quantity - SHOP_QUANTITY_STEP;
                    else
                        quantity = 1;
                } else if (button == ones_down_arrow) {
                    quantity = old_quantity - 1;
                }
            }
        }
        total_price = quantity * stock[selected_stock_index].price;
        quantity_display_update(quantity);
        total_price_display_update(total_price);
        return;
    }

    sound_play(SEQ_CURSOR_MOVE, SOUND_VOICE_SE);
    if (button->kind_get() == SHOP_ARROW_UP) {
        scroll_step = 1;
        scroll_frames = ARRAY_COUNT(shop_list_scroll_step_ramp);
        new_first_row = first_row - 1;
    } else {
        scroll_step = -1;
        scroll_frames = ARRAY_COUNT(shop_list_scroll_step_ramp);
        new_first_row = first_row + 1;
    }
    first_row = new_first_row;

    up_arrow->visible_set(first_row > 0);
    up_arrow->enabled_set(first_row > 0);
    down_arrow->visible_set((int)row_count - first_row > SHOP_LIST_ROWS);
    down_arrow->enabled_set((int)row_count - first_row > SHOP_LIST_ROWS);
}

/* A block of POOL_SHOP_MAIN. */
void *ShopMain::operator new(size_t size)
{
    return ObjectNode::operator new(size, g_object_manager.pool[POOL_SHOP_MAIN]);
}

/* Create the screen's sprites, texts, arrows and buttons. */
void ShopMain::widgets_create()
{
    /* The return button's cell, cell bank and animation files per game language. */
    static const struct {
        const char *tiles[LANGUAGE_COUNT];
        const char *cells[LANGUAGE_COUNT];
        const char *anims[LANGUAGE_COUNT];
    } shop_return_button_files = {
        {"rom/pics/console/bin/return_button_Eng.NCBR",
         "rom/pics/console/bin/return_button_Fre.NCBR",
         "rom/pics/console/bin/return_button_Ger.NCBR",
         "rom/pics/console/bin/return_button_Ita.NCBR",
         "rom/pics/console/bin/return_button_Spa.NCBR"},
        {"rom/pics/console/bin/return_button_Eng.NCER",
         "rom/pics/console/bin/return_button_Fre.NCER",
         "rom/pics/console/bin/return_button_Ger.NCER",
         "rom/pics/console/bin/return_button_Ita.NCER",
         "rom/pics/console/bin/return_button_Spa.NCER"},
        {"rom/pics/console/bin/return_button_Eng.NANR",
         "rom/pics/console/bin/return_button_Fre.NANR",
         "rom/pics/console/bin/return_button_Ger.NANR",
         "rom/pics/console/bin/return_button_Ita.NANR",
         "rom/pics/console/bin/return_button_Spa.NANR"},
    };

    CellSprite *bar;

    background = sprite_create_screen_sized("rom/pics/console/bin/bg00.NCBR",
                                            "rom/pics/console/bin/bg00.NCLR", 128, 96, 256, 192,
                                            CELL_SPRITE_SCROLL);
    background->scroll_s_step = -1;
    background->scroll_t_step = -1;
    background->set_depth(0);

    bar = sprite_create_screen_named(gfx_table->data_by_name("shop_menu01.NCBR"),
                                     gfx_table->data_by_name("shop_menu00.NCLR"), 128, 16,
                                     "shop_menu01.NCBR", "shop_menu00.NCLR", 0, 0);
    top_bar = bar;
    bar->set_depth(2);

    bar = sprite_create_screen_named_sized(gfx_table->data_by_name("shop_menu00.NCBR"),
                                           gfx_table->data_by_name("shop_menu00.NCLR"), 128, 180,
                                           256, 24, "shop_menu00.NCBR", "shop_menu00.NCLR", 0, 0);
    bottom_bar = bar;
    bar->set_depth(2);

    money_unit_text = MessageManager::instance()->create_text(" G", 232, 4, MSG_MODE_INSTANT,
                                                              FONT_MENU_YELLOW, 1);
    money_unit_text->set_depth(3);

    up_arrow = new ("ShopMain.cpp(1303)") ShopArrowWidget(
        "rom/pics/console/bin/page_skip_tate.NCBR", "rom/pics/console/bin/page_skip_tate.NCLR",
        "rom/pics/console/bin/page_skip_tate.NCER", "rom/pics/console/bin/page_skip_tate.NANR",
        this, SHOP_ARROW_UP, 128, 14, -8, -8, 16, 16, 3);

    down_arrow = new ("ShopMain.cpp(1314)") ShopArrowWidget(
        "rom/pics/console/bin/page_skip_tate.NCBR", "rom/pics/console/bin/page_skip_tate.NCLR",
        "rom/pics/console/bin/page_skip_tate.NCER", "rom/pics/console/bin/page_skip_tate.NANR",
        this, SHOP_ARROW_DOWN, 128, 176, -8, -8, 16, 16, 3);

    return_button = new ("ShopMain.cpp(1481)") ShopButtonWidget(
        shop_return_button_files.tiles[LANGUAGE_ENGLISH], "rom/pics/console/bin/return_button.NCLR",
        shop_return_button_files.cells[LANGUAGE_ENGLISH],
        shop_return_button_files.anims[LANGUAGE_ENGLISH], this, SHOP_BUTTON_RETURN, 256, 191, -32,
        -24, 32, 24, 3);

    quantity_window = sprite_create_screen_named(gfx_table->data_by_name("shop_menu03.NCBR"),
                                                 gfx_table->data_by_name("shop_menu03.NCLR"), 128,
                                                 152, "shop_menu03.NCBR", "shop_menu03.NCLR", 0, 0);
    quantity_window->set_depth(5);

    buy_button = new ("ShopMain.cpp(1524)")
        ShopButtonWidget(gfx_table->data_by_name("shop_menu04_buy.NCBR"),
                         gfx_table->data_by_name("shop_menu04.NCLR"),
                         gfx_table->data_by_name("shop_menu04_buy.NCER"),
                         gfx_table->data_by_name("shop_menu04_buy.NANR"), "shop_menu04_buy.NCBR",
                         "shop_menu04.NCLR", "shop_menu04_buy.NCER", "shop_menu04_buy.NANR", this,
                         SHOP_BUTTON_BUY, 80, 140, -32, -8, 64, 16, 6);

    cancel_button = new ("ShopMain.cpp(1541)") ShopButtonWidget(
        gfx_table->data_by_name("shop_menu04_cancel.NCBR"),
        gfx_table->data_by_name("shop_menu04.NCLR"),
        gfx_table->data_by_name("shop_menu04_cancel.NCER"),
        gfx_table->data_by_name("shop_menu04_cancel.NANR"), "shop_menu04_cancel.NCBR",
        "shop_menu04.NCLR", "shop_menu04_cancel.NCER", "shop_menu04_cancel.NANR", this,
        SHOP_BUTTON_CANCEL, 178, 140, -32, -8, 64, 16, 6);

    tens_up_arrow = new ("ShopMain.cpp(1561)")
        ShopArrowWidget(gfx_table->data_by_name("shop_yajirushi.NCBR"),
                        gfx_table->data_by_name("shop_yajirushi.NCLR"),
                        gfx_table->data_by_name("shop_yajirushi.NCER"),
                        gfx_table->data_by_name("shop_yajirushi.NANR"), "shop_yajirushi.NCBR",
                        "shop_yajirushi.NCLR", "shop_yajirushi.NCER", "shop_yajirushi.NANR", this,
                        SHOP_ARROW_UP, 189, 62, -8, -8, 16, 16, 6);

    tens_down_arrow = new ("ShopMain.cpp(1576)")
        ShopArrowWidget(gfx_table->data_by_name("shop_yajirushi.NCBR"),
                        gfx_table->data_by_name("shop_yajirushi.NCLR"),
                        gfx_table->data_by_name("shop_yajirushi.NCER"),
                        gfx_table->data_by_name("shop_yajirushi.NANR"), "shop_yajirushi.NCBR",
                        "shop_yajirushi.NCLR", "shop_yajirushi.NCER", "shop_yajirushi.NANR", this,
                        SHOP_ARROW_DOWN, 189, 98, -8, -8, 16, 16, 6);

    ones_up_arrow = new ("ShopMain.cpp(1591)")
        ShopArrowWidget(gfx_table->data_by_name("shop_yajirushi.NCBR"),
                        gfx_table->data_by_name("shop_yajirushi.NCLR"),
                        gfx_table->data_by_name("shop_yajirushi.NCER"),
                        gfx_table->data_by_name("shop_yajirushi.NANR"), "shop_yajirushi.NCBR",
                        "shop_yajirushi.NCLR", "shop_yajirushi.NCER", "shop_yajirushi.NANR", this,
                        SHOP_ARROW_UP, 205, 62, -8, -8, 16, 16, 6);

    ones_down_arrow = new ("ShopMain.cpp(1606)")
        ShopArrowWidget(gfx_table->data_by_name("shop_yajirushi.NCBR"),
                        gfx_table->data_by_name("shop_yajirushi.NCLR"),
                        gfx_table->data_by_name("shop_yajirushi.NCER"),
                        gfx_table->data_by_name("shop_yajirushi.NANR"), "shop_yajirushi.NCBR",
                        "shop_yajirushi.NCLR", "shop_yajirushi.NCER", "shop_yajirushi.NANR", this,
                        SHOP_ARROW_DOWN, 205, 98, -8, -8, 16, 16, 6);

    item_gfx = new ("ShopMain.cpp(1622)") XbbArcManager("rom/pics/item/item.bin");

    enlarge_window = cell_create_data(
        gfx_table->data_by_name("shop_menu05.NCBR"), gfx_table->data_by_name("shop_menu05.NCLR"),
        gfx_table->data_by_name("shop_menu05.NCER"), "shop_menu05.NCBR", "shop_menu05.NCLR",
        "shop_menu05.NCER", 128, 96);
    enlarge_window->set_depth(5);

    enlarge_cancel_button = new ("ShopMain.cpp(1657)") ShopButtonWidget(
        gfx_table->data_by_name("shop_menu04_cancel.NCBR"),
        gfx_table->data_by_name("shop_menu04.NCLR"),
        gfx_table->data_by_name("shop_menu04_cancel.NCER"),
        gfx_table->data_by_name("shop_menu04_cancel.NANR"), "shop_menu04_cancel.NCBR",
        "shop_menu04.NCLR", "shop_menu04_cancel.NCER", "shop_menu04_cancel.NANR", this,
        SHOP_BUTTON_CANCEL, 210, 172, -32, -8, 64, 16, 6);

    enlarge_row_art = cell_create_data_animated(
        gfx_table->data_by_name("shop_menu06.NCBR"), gfx_table->data_by_name("shop_menu05.NCLR"),
        gfx_table->data_by_name("shop_menu06.NCER"), gfx_table->data_by_name("shop_menu06.NANR"),
        "shop_menu06.NCBR", "shop_menu05.NCLR", "shop_menu06.NCER", "shop_menu06.NANR", 0, 0);
}

/* row_pool_build_step builds at most this many rows a call, then skips a call. */
#define SHOP_ROWS_PER_BUILD_STEP 16

bool ShopMain::row_pool_build_step()
{
    bool done = false;

    if (build_wait != 0) {
        build_wait = build_wait - 1;
    } else {
        int i = 0;

        while (entries_built < entry_count && i < SHOP_ROWS_PER_BUILD_STEP) {
            row_create(entry_table[entries_built].stock_index, entry_table[entries_built].item_id);
            entries_built += 1;
            i++;
        }
        if (entries_built >= entry_count) {
            done = true;
        }
        build_wait = 1;
    }
    return done;
}

/* Make one row for stock line `index`, hidden and disabled, in the row pool. */
void ShopMain::row_create(ShopStockIndex index, int item_id)
{
    row_pool[row_pool_count] = new ("ShopMain.cpp(1725)")
        ShopMainMenu(this, gfx_table, index, item_id, stock[index], 128, 96, 1);
    row_pool[row_pool_count]->visible_set(0);
    row_pool[row_pool_count]->enabled_set(0);
    row_pool_count += 1;
}

/* List the pool's row `index` (an entry of the kind's table) below the rows already listed. */
void ShopMain::row_append(int index)
{
    rows[row_count] = row_pool[index];
    rows[row_count]->position_set(128, (short)row_count * SHOP_ROW_HEIGHT + SHOP_LIST_FIRST_ROW_Y);
    row_count++;
}

/* Build the row of enlarge line `index` and add it below the enlarge rows already there. */
void ShopMain::enlarge_row_create(ShopEnlargeEntry index)
{
    ShopEnlargeRow *row = new ("ShopMain.cpp(1758)") ShopEnlargeRow(
        this, gfx_table, index, enlarge[index], 128, enlarge_row_count * SHOP_ROW_HEIGHT + 52, 6);

    enlarge_rows[enlarge_row_count] = row;
    enlarge_row_count++;
}

/* Every listed row hidden and disabled, then the list emptied. */
void ShopMain::rows_clear()
{
    int i;

    for (i = 0; i < row_count; i++) {
        rows[i]->visible_set(0);
        rows[i]->enabled_set(0);
    }
    row_count = 0;
}

/* Every enlarge row freed; none is selected. */
bool ShopMain::enlarge_rows_release()
{
    int i;

    for (i = 0; i < enlarge_row_count; i++) {
        enlarge_rows[i]->release();
        delete enlarge_rows[i];
        enlarge_rows[i] = 0;
    }
    enlarge_row_count = 0;
    selected_enlarge_row = 0;
    return false;
}

/* The quantity's two digits, each in a new text; the old ones are retired. */
void ShopMain::quantity_display_update(int quantity)
{
    char text[DIGIT_TEXT_SIZE] = {0};

    text[0] = quantity / 10 + '0';
    if (quantity_tens_text != 0)
        quantity_tens_text->release = 1;
    quantity_tens_text = MessageManager::instance()->create_text(text, 184, 72, MSG_MODE_INSTANT,
                                                                 FONT_MENU_WHITE, 1);
    quantity_tens_text->set_depth(6);
    text[0] = quantity % 10 + '0';
    if (quantity_ones_text != 0)
        quantity_ones_text->release = 1;
    quantity_ones_text = MessageManager::instance()->create_text(text, 200, 72, MSG_MODE_INSTANT,
                                                                 FONT_MENU_WHITE, 1);
    quantity_ones_text->set_depth(6);
}

/* The total price, right-aligned, in a new text; the old one is retired. */
void ShopMain::total_price_display_update(int total)
{
    char text[INT_TEXT_SIZE] = {0};
    int len;

    itoa(total, text, 10);
    if (total_text != 0)
        total_text->release = 1;
    len = strlen(text);
    total_text = MessageManager::instance()->create_text(text, 200 - ((len - 1) << 3), 104,
                                                         MSG_MODE_INSTANT, FONT_MENU_YELLOW, 1);
    total_text->set_depth(6);
}

/* SHOP_MAIN_MODE_LIST's frame: while a scroll runs every row moves by the frame's step of
 * shop_list_scroll_step_ramp, up or down by scroll_step, else the touch manager runs; then the
 * rows' visibility is set again and the selection dropped once no row is focused. */
void ShopMain::list_mode_update()
{
    bool found;
    int i;

    if (scroll_frames > 0) {
        for (i = 0; i < row_count; i++) {
            rows[i]->move(0,
                          scroll_step *
                              shop_list_scroll_step_ramp[ARRAY_COUNT(shop_list_scroll_step_ramp) -
                                                         scroll_frames]);
        }
        scroll_frames = scroll_frames - 1;
        if (scroll_frames <= 0)
            scroll_frames = 0;
    } else {
        touch->update();
    }
    rows_visibility_apply();
    found = false;
    for (i = 0; i < row_count; i++) {
        if (rows[i]->is_focused()) {
            found = true;
            break;
        }
    }
    if (!found)
        selected_row = 0;
}

/* SHOP_MAIN_MODE_QUANTITY's frame: the touch manager. */
void ShopMain::quantity_mode_update()
{
    touch->update();
}

/* SHOP_MAIN_MODE_ENLARGE's frame: the touch manager, then the selection dropped once no enlarge row
 * is focused. */
void ShopMain::enlarge_mode_update()
{
    bool found;
    int i;

    touch->update();
    found = false;
    for (i = 0; i < enlarge_row_count; i++) {
        if (enlarge_rows[i]->is_focused()) {
            found = true;
            break;
        }
    }
    if (!found)
        selected_enlarge_row = 0;
}

/* SHOP_MAIN_MODE_PANEL's frame: the upper screen's panel; once it is idle, back to the mode saved
 * when this one was entered. */
void ShopMain::panel_mode_update()
{
    panel->update();
    if (panel->is_idle())
        mode_set(saved_mode);
}

/* Hide and disable the rows outside the list's band (SHOP_LIST_TOP_Y..SHOP_LIST_BOTTOM_Y), show
 * and enable those inside it. */
void ShopMain::rows_visibility_apply()
{
    int i;

    for (i = 0; i < row_count; i++) {
        if (rows[i]->y_get() < SHOP_LIST_TOP_Y || rows[i]->y_get() > SHOP_LIST_BOTTOM_Y) {
            rows[i]->visible_set(0);
            rows[i]->enabled_set(0);
        } else {
            rows[i]->visible_set(1);
            rows[i]->enabled_set(1);
        }
    }
}

/* The general store's stock list (SHOP_KIND_GENERAL_STORE), Chen's store: the
 * ShopGeneralStoreEntry rows in table order, each behind what brings it in: the season, who has
 * come to the island, what was shipped, what is owned. */
void ShopMain::stock_general_store_build()
{
    GameDate today;
    GameDate date;

    game_date_get(&date);
    u8 page = 0;
    u8 slot = 0;
    int inhabitant_count = 0;
    int farmer_count = 0;
    bool orange_heart = false;
    int i;
    today = date;
    /* today counts from 1, the game's date from 0: each season's seeds go on sale on the last day
     * of the season before (Winter 30 for Spring's). */
    today.year++;
    today.day++;

    for (i = NPC_MARK; i < NPC_BROOK + 1; i++) {
        if (GameState::instance()->inhabitant_state_get(i) != INHABITANT_NOT_COME) {
            inhabitant_count++;
        }
    }
    for (i = NPC_MEGAN; i <= NPC_REBECCA; i++) {
        if (GameState::instance()->inhabitant_state_get(i) != INHABITANT_NOT_COME) {
            farmer_count++;
        }
    }

    if (GameState::instance()->stat_get(STAT_PLAYER_IS_GIRL) == 0) {
        if (GameState::instance()->inhabitant_friendship_get(NPC_CHELSEA) >=
                HEART_ORANGE_FRIENDSHIP ||
            GameState::instance()->inhabitant_friendship_get(NPC_JULIA) >=
                HEART_ORANGE_FRIENDSHIP ||
            GameState::instance()->inhabitant_friendship_get(NPC_NATALIE) >=
                HEART_ORANGE_FRIENDSHIP ||
            GameState::instance()->inhabitant_friendship_get(NPC_LANNA) >=
                HEART_ORANGE_FRIENDSHIP ||
            GameState::instance()->inhabitant_friendship_get(NPC_SABRINA) >=
                HEART_ORANGE_FRIENDSHIP ||
            GameState::instance()->inhabitant_friendship_get(NPC_WITCH_PRINCESS) >=
                HEART_ORANGE_FRIENDSHIP) {
            orange_heart = true;
        }
    } else {
        if (GameState::instance()->inhabitant_friendship_get(NPC_MARK) >= HEART_ORANGE_FRIENDSHIP ||
            GameState::instance()->inhabitant_friendship_get(NPC_VAUGHN) >=
                HEART_ORANGE_FRIENDSHIP ||
            GameState::instance()->inhabitant_friendship_get(NPC_ELLIOT) >=
                HEART_ORANGE_FRIENDSHIP ||
            GameState::instance()->inhabitant_friendship_get(NPC_DENNY) >=
                HEART_ORANGE_FRIENDSHIP ||
            GameState::instance()->inhabitant_friendship_get(NPC_SHEA) >= HEART_ORANGE_FRIENDSHIP ||
            GameState::instance()->inhabitant_friendship_get(NPC_PIERRE) >=
                HEART_ORANGE_FRIENDSHIP) {
            orange_heart = true;
        }
    }

    if ((today.season == SEASON_WINTER && today.day >= SEASON_DAY_COUNT) ||
        (today.season == SEASON_SPRING && today.day <= SEASON_DAY_COUNT)) {
        row_append(SHOP_GENERAL_STORE_TURNIP_SEEDS);
        row_append(SHOP_GENERAL_STORE_POTATO_SEEDS);
        if (GameState::instance()->inhabitant_state_get(NPC_MEGAN) != INHABITANT_NOT_COME) {
            row_append(SHOP_GENERAL_STORE_CUCUMBER_SEEDS);
        }
        if (farmer_count >= 2) {
            row_append(SHOP_GENERAL_STORE_STRAWBERRY_SEEDS);
        }
    }
    if (GameState::instance()->shipping_count_get(ITEM_WHEAT) >= SHOP_SEEDS_SHIPPED_MIN) {
        row_append(SHOP_GENERAL_STORE_CABBAGE_SEEDS);
    }
    if ((today.season == SEASON_SPRING && today.day >= SEASON_DAY_COUNT) ||
        (today.season == SEASON_SUMMER && today.day <= SEASON_DAY_COUNT)) {
        row_append(SHOP_GENERAL_STORE_TOMATO_SEEDS);
        row_append(SHOP_GENERAL_STORE_CORN_SEEDS);
        if (GameState::instance()->inhabitant_state_get(NPC_TINA) != INHABITANT_NOT_COME) {
            row_append(SHOP_GENERAL_STORE_ONION_SEEDS);
        }
        if (farmer_count >= 2) {
            row_append(SHOP_GENERAL_STORE_PUMPKIN_SEEDS);
        }
    }
    if (GameState::instance()->shipping_count_get(ITEM_SOYBEAN) >= SHOP_SEEDS_SHIPPED_MIN) {
        row_append(SHOP_GENERAL_STORE_PINEAPPLE_SEEDS);
    }
    if ((today.season == SEASON_SUMMER && today.day >= SEASON_DAY_COUNT) ||
        (today.season == SEASON_FALL && today.day <= SEASON_DAY_COUNT)) {
        row_append(SHOP_GENERAL_STORE_EGGPLANT_SEEDS);
        row_append(SHOP_GENERAL_STORE_CARROT_SEEDS);
        if (GameState::instance()->inhabitant_state_get(NPC_RAQUEL) != INHABITANT_NOT_COME) {
            row_append(SHOP_GENERAL_STORE_YAM_SEEDS);
        }
        if (farmer_count >= 2) {
            row_append(SHOP_GENERAL_STORE_SPINACH_SEEDS);
        }
    }
    if (GameState::instance()->shipping_count_get(ITEM_BUCKWHEAT) >= SHOP_SEEDS_SHIPPED_MIN) {
        row_append(SHOP_GENERAL_STORE_BELL_PEPPER_SEEDS);
    }
    row_append(SHOP_GENERAL_STORE_GRASS_SEEDS);

    if (today.year >= SHOP_TREE_SEEDS_YEAR) {
        row_append(SHOP_GENERAL_STORE_PEACH_SEEDS);
        if (GameState::instance()->inhabitant_state_get(NPC_SACHI) != INHABITANT_NOT_COME) {
            row_append(SHOP_GENERAL_STORE_BANANA_SEEDS);
        }
        if (GameState::instance()->inhabitant_state_get(NPC_AMY) != INHABITANT_NOT_COME) {
            row_append(SHOP_GENERAL_STORE_ORANGE_SEEDS);
        }
        row_append(SHOP_GENERAL_STORE_APPLE_SEEDS);
        if (GameState::instance()->inhabitant_state_get(NPC_AMY) != INHABITANT_NOT_COME) {
            row_append(SHOP_GENERAL_STORE_GRAPE_SEEDS);
        }
        if (farmer_count >= 3) {
            row_append(SHOP_GENERAL_STORE_SHIITAKE_SEEDS);
        }
        if (GameState::instance()->shipping_count_get(ITEM_SHIITAKE) >= SHOP_SEEDS_SHIPPED_MIN) {
            row_append(SHOP_GENERAL_STORE_TOADSTOOL_SEEDS);
        }
    }
    if (farmer_count >= 7) {
        row_append(SHOP_GENERAL_STORE_MATSUTAKE_SEEDS);
    }
    if (GameState::instance()->stat_get(STAT_RICE_PADDY_FOUND) != 0) {
        row_append(SHOP_GENERAL_STORE_RICE_SEEDS);
    }
    if (GameState::instance()->shipping_count_get(ITEM_TURNIP) >= SHOP_SEEDS_SHIPPED_MIN &&
        GameState::instance()->shipping_count_get(ITEM_POTATO) >= SHOP_SEEDS_SHIPPED_MIN &&
        GameState::instance()->shipping_count_get(ITEM_CUCUMBER) >= SHOP_SEEDS_SHIPPED_MIN &&
        GameState::instance()->shipping_count_get(ITEM_STRAWBERRY) >= SHOP_SEEDS_SHIPPED_MIN) {
        row_append(SHOP_GENERAL_STORE_WHEAT_SEEDS);
    }
    if (GameState::instance()->shipping_count_get(ITEM_TOMATO) >= SHOP_SEEDS_SHIPPED_MIN &&
        GameState::instance()->shipping_count_get(ITEM_CORN) >= SHOP_SEEDS_SHIPPED_MIN &&
        GameState::instance()->shipping_count_get(ITEM_ONION) >= SHOP_SEEDS_SHIPPED_MIN &&
        GameState::instance()->shipping_count_get(ITEM_PUMPKIN) >= SHOP_SEEDS_SHIPPED_MIN) {
        row_append(SHOP_GENERAL_STORE_SOYBEAN_SEEDS);
    }
    if (GameState::instance()->shipping_count_get(ITEM_EGGPLANT) >= SHOP_SEEDS_SHIPPED_MIN &&
        GameState::instance()->shipping_count_get(ITEM_CARROT) >= SHOP_SEEDS_SHIPPED_MIN &&
        GameState::instance()->shipping_count_get(ITEM_YAM) >= SHOP_SEEDS_SHIPPED_MIN &&
        GameState::instance()->shipping_count_get(ITEM_SPINACH) >= SHOP_SEEDS_SHIPPED_MIN) {
        row_append(SHOP_GENERAL_STORE_BUCKWHEAT_SEEDS);
    }
    row_append(SHOP_GENERAL_STORE_OIL);
    row_append(SHOP_GENERAL_STORE_CURRY_POWDER);
    row_append(SHOP_GENERAL_STORE_CHOCOLATE);
    row_append(SHOP_GENERAL_STORE_10000G_TICKET);
    row_append(SHOP_GENERAL_STORE_1000000G_TICKET);

    if (orange_heart) {
        /* BUG: the player may own one Blue Feather, but the Quality Improver is not searched: with
         * the feather in there the store sells another, and the second can be given to somebody
         * else after the wedding. */
        if (GameState::instance()->stat_get(STAT_FIANCE) == NPC_NONE &&
            GameState::instance()->stat_get(STAT_MARRIED) == 0 &&
            !item_find_in_toolbar(ITEM_BLUE_FEATHER, &slot, true) &&
            !item_find_in_rucksack(ITEM_BLUE_FEATHER, &page, &slot, true)) {
            if (GameState::instance()->stat_get(STAT_CABINET_OWNED) == 0 ||
                !item_find_in_cabinet(ITEM_BLUE_FEATHER, &page, &slot, true)) {
                row_append(SHOP_GENERAL_STORE_BLUE_FEATHER);
            }
        }
    }
    if (GameState::instance()->stat_get(STAT_GREENHOUSE_ORDER) == BUILD_DONE) {
        row_append(SHOP_GENERAL_STORE_THE_SPRING_SUN);
        row_append(SHOP_GENERAL_STORE_THE_SUMMER_SUN);
        row_append(SHOP_GENERAL_STORE_THE_FALL_SUN);
        row_append(SHOP_GENERAL_STORE_THE_WINTER_SUN);
    }
    /* The Teleport Stone: 30 inhabitants, the rice paddy found, the six area Harvest Sprites
     * met, and none in the toolbar, the rucksack or, once owned, the Tool Box. */
    if (inhabitant_count >= SHOP_TELEPORT_STONE_INHABITANTS_MIN &&
        GameState::instance()->stat_get(STAT_RICE_PADDY_FOUND) != 0 &&
        GameState::instance()->stat_get(STAT_BEN_MET) != 0 &&
        GameState::instance()->stat_get(STAT_KALEN_MET) != 0 &&
        GameState::instance()->stat_get(STAT_MANFRED_MET) != 0 &&
        GameState::instance()->stat_get(STAT_NEIL_MET) != 0 &&
        GameState::instance()->stat_get(STAT_EARL_MET) != 0 &&
        GameState::instance()->stat_get(STAT_ROCK_MET) != 0 &&
        !item_find_in_toolbar(ITEM_TELEPORT_STONE, &slot, true) &&
        !item_find_in_rucksack(ITEM_TELEPORT_STONE, &page, &slot, true)) {
        if (GameState::instance()->stat_get(STAT_TOOL_BOX_OWNED) == 0 ||
            !item_find_in_tool_box(ITEM_TELEPORT_STONE, &page, &slot, true)) {
            row_append(SHOP_GENERAL_STORE_TELEPORT_STONE);
        }
    }
    if (GameState::instance()->stat_get(STAT_RUCKSACK_PAGES) < RUCKSACK_PAGE_MAX - 1) {
        row_append(SHOP_GENERAL_STORE_MEDIUM_RUCKSACK);
    }
    if (GameState::instance()->stat_get(STAT_MEDIUM_RUCKSACK_NIGHTS) >= BIG_RUCKSACK_NIGHTS_MIN &&
        GameState::instance()->stat_get(STAT_RUCKSACK_PAGES) < RUCKSACK_PAGE_MAX) {
        row_append(SHOP_GENERAL_STORE_BIG_RUCKSACK);
    }
    if (GameState::instance()->stat_get(STAT_WONDERFUL_BOUGHT_TODAY) == 0) {
        switch (GameState::instance()->stat_get(STAT_CHEN_WINTER_WONDERFUL)) {
        case CHEN_WONDERFUL_RED:
            row_append(SHOP_GENERAL_STORE_RED_WONDERFUL);
            break;
        case CHEN_WONDERFUL_BLUE:
            row_append(SHOP_GENERAL_STORE_BLUE_WONDERFUL);
            break;
        case CHEN_WONDERFUL_GREEN:
            row_append(SHOP_GENERAL_STORE_GREEN_WONDERFUL);
            break;
        case CHEN_WONDERFUL_YELLOW:
            row_append(SHOP_GENERAL_STORE_YELLOW_WONDERFUL);
            break;
        case CHEN_WONDERFUL_ORANGE:
            row_append(SHOP_GENERAL_STORE_ORANGE_WONDERFUL);
            break;
        case CHEN_WONDERFUL_PURPLE:
            row_append(SHOP_GENERAL_STORE_PURPLE_WONDERFUL);
            break;
        case CHEN_WONDERFUL_INDIGO:
            row_append(SHOP_GENERAL_STORE_INDIGO_WONDERFUL);
            break;
        }
    }
    if (GameState::instance()->stat_get(STAT_TOOL_BOX_OWNED) == 0) {
        row_append(SHOP_GENERAL_STORE_TOOL_BOX);
    }
    if (GameState::instance()->stat_get(STAT_BEAUTY_BOX_OWNED) == 0) {
        row_append(SHOP_GENERAL_STORE_BEAUTY_BOX);
    }
    if (GameState::instance()->stat_get(STAT_HOUSE_SIZE) >= HOUSE_SIZE_MEDIUM) {
        if (GameState::instance()->stat_get(STAT_REFRIGERATOR_OWNED) == 0) {
            row_append(SHOP_GENERAL_STORE_REFRIGERATOR);
        }
        if (GameState::instance()->stat_get(STAT_CABINET_OWNED) == 0) {
            row_append(SHOP_GENERAL_STORE_CABINET);
        }
        if (GameState::instance()->stat_get(STAT_KITCHEN_OWNED) == 0 &&
            GameState::instance()->stat_get(STAT_REFRIGERATOR_OWNED) != 0) {
            row_append(SHOP_GENERAL_STORE_KITCHEN);
        }
    }
    if (GameState::instance()->stat_get(STAT_HOUSE_SIZE) >= HOUSE_SIZE_LARGE &&
        GameState::instance()->stat_get(STAT_SPOUSE_BED_OWNED) == 0) {
        if (GameState::instance()->stat_get(STAT_PLAYER_IS_GIRL) == 0) {
            row_append(SHOP_GENERAL_STORE_WIFES_BED);
        } else {
            row_append(SHOP_GENERAL_STORE_HUSBANDS_BED);
        }
    }
    /* STAT_DAYS_MARRIED skips the nights the spouse is expecting (game_stats_daily_refresh
     * counts those in STAT_DAYS_EXPECTING), so a pregnancy delays the Kid's Bed. */
    if (GameState::instance()->stat_get(STAT_HOUSE_SIZE) >= HOUSE_SIZE_XL &&
        GameState::instance()->stat_get(STAT_KIDS_BED_OWNED) == 0 &&
        GameState::instance()->stat_get(STAT_DAYS_MARRIED) >= SHOP_KIDS_BED_DAYS_MARRIED) {
        row_append(SHOP_GENERAL_STORE_KIDS_BED);
    }
    row_append(SHOP_GENERAL_STORE_SELL_ITEM_IM_HOLDING);
}

/* The accessory shop's stock list (SHOP_KIND_ACCESSORIES): the earrings, pendants and shoes, a
 * larger size 7 nights after the one before it was first made (ACCESSORY_NEXT_SIZE_MADE), the Witch
 * Princess's smallest 7 nights after both the Goddess's and the Kappa's; the rings 7 nights after
 * the Witch Princess Pendant (L); the Pedometer while there is none in the toolbar, the rucksack
 * and, once owned, the Beauty Box; the Godhand after the last pendant. */
void ShopMain::stock_accessories_build()
{
    u8 page = 0;
    u8 slot = 0;

    row_append(SHOP_ACCESSORIES_HARVEST_GODDESS_EARRINGS_S);
    if (GameState::instance()->stat_get(STAT_HARVEST_GODDESS_EARRINGS_S_MADE) >=
        ACCESSORY_NEXT_SIZE_MADE)
        row_append(SHOP_ACCESSORIES_HARVEST_GODDESS_EARRINGS_M);
    if (GameState::instance()->stat_get(STAT_HARVEST_GODDESS_EARRINGS_M_MADE) >=
        ACCESSORY_NEXT_SIZE_MADE)
        row_append(SHOP_ACCESSORIES_HARVEST_GODDESS_EARRINGS_L);
    row_append(SHOP_ACCESSORIES_KAPPA_EARRINGS_S);
    if (GameState::instance()->stat_get(STAT_KAPPA_EARRINGS_S_MADE) >= ACCESSORY_NEXT_SIZE_MADE)
        row_append(SHOP_ACCESSORIES_KAPPA_EARRINGS_M);
    if (GameState::instance()->stat_get(STAT_KAPPA_EARRINGS_M_MADE) >= ACCESSORY_NEXT_SIZE_MADE)
        row_append(SHOP_ACCESSORIES_KAPPA_EARRINGS_L);
    if (GameState::instance()->stat_get(STAT_HARVEST_GODDESS_EARRINGS_S_MADE) >=
            ACCESSORY_NEXT_SIZE_MADE &&
        GameState::instance()->stat_get(STAT_KAPPA_EARRINGS_S_MADE) >= ACCESSORY_NEXT_SIZE_MADE)
        row_append(SHOP_ACCESSORIES_WITCH_PRINCESS_EARRINGS_S);
    if (GameState::instance()->stat_get(STAT_WITCH_PRINCESS_EARRINGS_S_MADE) >=
        ACCESSORY_NEXT_SIZE_MADE)
        row_append(SHOP_ACCESSORIES_WITCH_PRINCESS_EARRINGS_M);
    if (GameState::instance()->stat_get(STAT_WITCH_PRINCESS_EARRINGS_M_MADE) >=
        ACCESSORY_NEXT_SIZE_MADE)
        row_append(SHOP_ACCESSORIES_WITCH_PRINCESS_EARRINGS_L);
    row_append(SHOP_ACCESSORIES_FRIENDSHIP_PENDANT_S);
    if (GameState::instance()->stat_get(STAT_FRIENDSHIP_PENDANT_S_MADE) >= ACCESSORY_NEXT_SIZE_MADE)
        row_append(SHOP_ACCESSORIES_FRIENDSHIP_PENDANT_M);
    if (GameState::instance()->stat_get(STAT_FRIENDSHIP_PENDANT_M_MADE) >= ACCESSORY_NEXT_SIZE_MADE)
        row_append(SHOP_ACCESSORIES_FRIENDSHIP_PENDANT_L);
    row_append(SHOP_ACCESSORIES_TURBO_SHOES);
    if (GameState::instance()->stat_get(STAT_WITCH_PRINCESS_PENDANT_L_MADE) >=
        ACCESSORY_NEXT_SIZE_MADE)
        row_append(SHOP_ACCESSORIES_TIME_SLOWING_RING);
    if (GameState::instance()->stat_get(STAT_WITCH_PRINCESS_PENDANT_L_MADE) >=
        ACCESSORY_NEXT_SIZE_MADE)
        row_append(SHOP_ACCESSORIES_TIME_QUICKENING_RING);
    row_append(SHOP_ACCESSORIES_HARVEST_GODDESS_PENDANT_S);
    if (GameState::instance()->stat_get(STAT_HARVEST_GODDESS_PENDANT_S_MADE) >=
        ACCESSORY_NEXT_SIZE_MADE)
        row_append(SHOP_ACCESSORIES_HARVEST_GODDESS_PENDANT_M);
    if (GameState::instance()->stat_get(STAT_HARVEST_GODDESS_PENDANT_M_MADE) >=
        ACCESSORY_NEXT_SIZE_MADE)
        row_append(SHOP_ACCESSORIES_HARVEST_GODDESS_PENDANT_L);
    row_append(SHOP_ACCESSORIES_KAPPA_PENDANT_S);
    if (GameState::instance()->stat_get(STAT_KAPPA_PENDANT_S_MADE) >= ACCESSORY_NEXT_SIZE_MADE)
        row_append(SHOP_ACCESSORIES_KAPPA_PENDANT_M);
    if (GameState::instance()->stat_get(STAT_KAPPA_PENDANT_M_MADE) >= ACCESSORY_NEXT_SIZE_MADE)
        row_append(SHOP_ACCESSORIES_KAPPA_PENDANT_L);
    if (GameState::instance()->stat_get(STAT_HARVEST_GODDESS_PENDANT_S_MADE) >=
            ACCESSORY_NEXT_SIZE_MADE &&
        GameState::instance()->stat_get(STAT_KAPPA_PENDANT_S_MADE) >= ACCESSORY_NEXT_SIZE_MADE)
        row_append(SHOP_ACCESSORIES_WITCH_PRINCESS_PENDANT_S);
    if (GameState::instance()->stat_get(STAT_WITCH_PRINCESS_PENDANT_S_MADE) >=
        ACCESSORY_NEXT_SIZE_MADE)
        row_append(SHOP_ACCESSORIES_WITCH_PRINCESS_PENDANT_M);
    if (GameState::instance()->stat_get(STAT_WITCH_PRINCESS_PENDANT_M_MADE) >=
        ACCESSORY_NEXT_SIZE_MADE)
        row_append(SHOP_ACCESSORIES_WITCH_PRINCESS_PENDANT_L);
    if (!item_find_in_toolbar(ITEM_PEDOMETER, &slot, true) &&
        !item_find_in_rucksack(ITEM_PEDOMETER, &page, &slot, true) &&
        (GameState::instance()->stat_get(STAT_BEAUTY_BOX_OWNED) == 0 ||
         !item_find_in_beauty_box(ITEM_PEDOMETER, &page, &slot, true)))
        row_append(SHOP_ACCESSORIES_PEDOMETER);
    if (GameState::instance()->stat_get(STAT_WITCH_PRINCESS_PENDANT_L_MADE) >= 1)
        row_append(SHOP_ACCESSORIES_GODHAND);
}

/* The number of a tool in the Tool Box, the rucksack and the toolbar. */
static inline int tools_owned(ItemId item_id)
{
    int tool_box_count = item_count_in_tool_box(item_id);
    int rucksack_count = item_count_in_rucksack(item_id);
    int toolbar_count = item_count_in_toolbar(item_id);

    return rucksack_count + toolbar_count + tool_box_count;
}

/* The animal shop's stock list (SHOP_KIND_ANIMAL_GOODS): Pet Food, Animal Medicine and the
 * Bell always; the Brush, Milker and Clipper until one is bought today and while fewer than
 * SHOP_TOOL_MAX are owned; Bird Feed, Fodder, the Miracle Potions and the livestock once their
 * building stands (sheep only with two of the ranchers Kipp to Graham on the island), and the
 * sale of a kind of animal the player has. */
void ShopMain::stock_animal_goods_build()
{
    int rancher_count = 0;
    for (int i = NPC_KIPP; i <= NPC_GRAHAM; i++) {
        if (GameState::instance()->inhabitant_state_get(i) != INHABITANT_NOT_COME)
            rancher_count++;
    }

    if (GameState::instance()->stat_get(STAT_COOP_ORDER) == BUILD_DONE)
        row_append(SHOP_ANIMAL_GOODS_BIRD_FEED);
    if (GameState::instance()->stat_get(STAT_BARN_ORDER) == BUILD_DONE)
        row_append(SHOP_ANIMAL_GOODS_FODDER);
    row_append(SHOP_ANIMAL_GOODS_PET_FOOD);
    row_append(SHOP_ANIMAL_GOODS_ANIMAL_MEDICINE);
    if (GameState::instance()->stat_get(STAT_BARN_ORDER) == BUILD_DONE) {
        row_append(SHOP_ANIMAL_GOODS_COW_MIRACLE_POTION);
        row_append(SHOP_ANIMAL_GOODS_SHEEP_MIRACLE_POTION);
    }
    row_append(SHOP_ANIMAL_GOODS_BELL);

    if (GameState::instance()->stat_get(STAT_BRUSH_BOUGHT_TODAY) == 0) {
        if (tools_owned(ITEM_BRUSH) < SHOP_TOOL_MAX)
            row_append(SHOP_ANIMAL_GOODS_BRUSH);
    }
    if (GameState::instance()->stat_get(STAT_MILKER_BOUGHT_TODAY) == 0) {
        if (tools_owned(ITEM_MILKER) < SHOP_TOOL_MAX)
            row_append(SHOP_ANIMAL_GOODS_MILKER);
    }
    if (GameState::instance()->stat_get(STAT_CLIPPER_BOUGHT_TODAY) == 0) {
        if (tools_owned(ITEM_CLIPPER) < SHOP_TOOL_MAX)
            row_append(SHOP_ANIMAL_GOODS_CLIPPER);
    }

    if (GameState::instance()->stat_get(STAT_COOP_ORDER) == BUILD_DONE)
        row_append(SHOP_ANIMAL_GOODS_BUY_A_CHICKEN);
    if (GameState::instance()->animal_count(ANIMAL_CHICK) >= 1 ||
        GameState::instance()->animal_count(ANIMAL_CHICKEN) >= 1)
        row_append(SHOP_ANIMAL_GOODS_SELL_A_CHICKEN);
    if (GameState::instance()->stat_get(STAT_BARN_ORDER) == BUILD_DONE)
        row_append(SHOP_ANIMAL_GOODS_BUY_A_COW);
    if (GameState::instance()->animal_count(ANIMAL_CALF) >= 1 ||
        GameState::instance()->animal_count(ANIMAL_COW) >= 1 ||
        GameState::instance()->animal_count(ANIMAL_COW_PREGNANT) >= 1)
        row_append(SHOP_ANIMAL_GOODS_SELL_A_COW);
    if (GameState::instance()->stat_get(STAT_BARN_ORDER) == BUILD_DONE && rancher_count >= 2)
        row_append(SHOP_ANIMAL_GOODS_BUY_A_SHEEP);
    if (GameState::instance()->animal_count(ANIMAL_LAMB) >= 1 ||
        GameState::instance()->animal_count(ANIMAL_SHEEP) >= 1 ||
        GameState::instance()->animal_count(ANIMAL_SHEEP_NAKED) >= 1 ||
        GameState::instance()->animal_count(ANIMAL_SHEEP_PREGNANT) >= 1)
        row_append(SHOP_ANIMAL_GOODS_SELL_A_SHEEP);
}

/* The lumber and tools stock list (SHOP_KIND_LUMBER), the first page of Gannon's shop: lumber,
 * stone and gold lumber, and each tool until one is bought today, while fewer than SHOP_TOOL_MAX
 * are owned. */
void ShopMain::stock_lumber_build()
{
    row_append(SHOP_LUMBER_LUMBER);
    row_append(SHOP_LUMBER_MATERIAL_STONE);
    row_append(SHOP_LUMBER_GOLD_LUMBER);

    if (GameState::instance()->stat_get(STAT_HOE_BOUGHT_TODAY) == 0) {
        if (tools_owned(ITEM_HOE) < SHOP_TOOL_MAX)
            row_append(SHOP_LUMBER_HOE);
    }

    if (GameState::instance()->stat_get(STAT_SICKLE_BOUGHT_TODAY) == 0) {
        if (tools_owned(ITEM_SICKLE) < SHOP_TOOL_MAX)
            row_append(SHOP_LUMBER_SICKLE);
    }

    if (GameState::instance()->stat_get(STAT_AXE_BOUGHT_TODAY) == 0) {
        if (tools_owned(ITEM_AXE) < SHOP_TOOL_MAX)
            row_append(SHOP_LUMBER_AXE);
    }

    if (GameState::instance()->stat_get(STAT_HAMMER_BOUGHT_TODAY) == 0) {
        if (tools_owned(ITEM_HAMMER) < SHOP_TOOL_MAX)
            row_append(SHOP_LUMBER_HAMMER);
    }

    if (GameState::instance()->stat_get(STAT_WATERING_CAN_BOUGHT_TODAY) == 0) {
        if (tools_owned(ITEM_WATERING_CAN) < SHOP_TOOL_MAX)
            row_append(SHOP_LUMBER_WATERING_CAN);
    }
}

/* Gannon's Build list (SHOP_KIND_BUILDINGS): the house's and the ranch buildings' upgrades that
 * are left, the buildings not built yet, a line for each storage piece owned (it stays, for Change
 * Material), the makers not owned (the last three need the larger Maker Shed), and the next bridge
 * and road in their order. */
void ShopMain::stock_buildings_build()
{
    if (GameState::instance()->stat_get(STAT_HOUSE_SIZE) < HOUSE_SIZE_LARGE ||
        (GameState::instance()->stat_get(STAT_MARRIED) != 0 &&
         GameState::instance()->stat_get(STAT_HOUSE_SIZE) < HOUSE_SIZE_XL) ||
        GameState::instance()->stat_get(STAT_BATH_OWNED) == 0 ||
        GameState::instance()->stat_get(STAT_RESTROOM_OWNED) == 0)
        row_append(SHOP_BUILDINGS_UPGRADE_HOUSE);

    if (GameState::instance()->stat_get(STAT_COOP_BUILT) == 0)
        row_append(SHOP_BUILDINGS_BUILD_A_CHICKEN_COOP);

    if (GameState::instance()->stat_get(STAT_COOP_BUILT) != 0) {
        if (GameState::instance()->stat_get(STAT_COOP_SIZE) < COOP_SIZE_XL ||
            GameState::instance()->stat_get(STAT_COOP_FEEDER_COUNT) < STAT_COOP_FEEDERS ||
            GameState::instance()->stat_get(STAT_COOP_INCUBATOR_COUNT) < STAT_INCUBATORS ||
            GameState::instance()->stat_get(STAT_COOP_DISPENSER_STAGE) < DISPENSER_STAGE_2 ||
            GameState::instance()->stat_get(STAT_COOP_BIN) == 0)
            row_append(SHOP_BUILDINGS_UPGRADE_CHICKEN_COOP);
    }

    if (GameState::instance()->stat_get(STAT_BARN_BUILT) == 0)
        row_append(SHOP_BUILDINGS_BUILD_AN_ANIMAL_BARN);

    if (GameState::instance()->stat_get(STAT_BARN_BUILT) != 0) {
        if (GameState::instance()->stat_get(STAT_BARN_SIZE) < BARN_SIZE_XL ||
            GameState::instance()->stat_get(STAT_BARN_FEEDER_COUNT) < STAT_BARN_FEEDERS ||
            GameState::instance()->stat_get(STAT_BARN_PEN_COUNT) < STAT_BIRTHING_PENS ||
            GameState::instance()->stat_get(STAT_BARN_DISPENSER_STAGE) < DISPENSER_STAGE_2 ||
            GameState::instance()->stat_get(STAT_BARN_BIN) == 0)
            row_append(SHOP_BUILDINGS_UPGRADE_ANIMAL_BARN);
    }

    if (GameState::instance()->stat_get(STAT_STABLE_DISPENSER_STAGE) < DISPENSER_STAGE_2)
        row_append(SHOP_BUILDINGS_UPGRADE_STABLE);

    if (GameState::instance()->stat_get(STAT_SUPPLY_SHED_ENLARGED) < 1 ||
        GameState::instance()->stat_get(STAT_STORAGES_BUILT) < STORAGES_BUILT_BOTH)
        row_append(SHOP_BUILDINGS_UPGRADE_SUPPLY_SHED);

    if (GameState::instance()->stat_get(STAT_MAKER_SHED_BUILT) == 0)
        row_append(SHOP_BUILDINGS_BUILD_A_MAKER_SHED);

    if (GameState::instance()->stat_get(STAT_MAKER_SHED_BUILT) != 0) {
        if (GameState::instance()->stat_get(STAT_MAKER_SHED_ENLARGED) == 0 ||
            GameState::instance()->stat_get(STAT_MAKER_SHED_BIN) == 0)
            row_append(SHOP_BUILDINGS_UPGRADE_MAKER_SHED);
    }

    if (GameState::instance()->stat_get(STAT_GREENHOUSE_BUILT) == 0)
        row_append(SHOP_BUILDINGS_BUILD_A_GREENHOUSE);

    if (GameState::instance()->stat_get(STAT_GREENHOUSE_BUILT) != 0) {
        if (GameState::instance()->stat_get(STAT_GREENHOUSE_ENLARGED) == 0 ||
            GameState::instance()->stat_get(STAT_GREENHOUSE_BIN) == 0 ||
            GameState::instance()->stat_get(STAT_GREENHOUSE_WATER_SPIGOT_BUILT) == 0)
            row_append(SHOP_BUILDINGS_UPGRADE_GREENHOUSE);
    }

    if (GameState::instance()->stat_get(STAT_TOOL_BOX_OWNED) != 0)
        row_append(SHOP_BUILDINGS_UPGRADE_TOOL_BOX);
    if (GameState::instance()->stat_get(STAT_REFRIGERATOR_OWNED) != 0)
        row_append(SHOP_BUILDINGS_UPGRADE_REFRIGERATOR);
    if (GameState::instance()->stat_get(STAT_CABINET_OWNED) != 0)
        row_append(SHOP_BUILDINGS_UPGRADE_CABINET);
    if (GameState::instance()->stat_get(STAT_BEAUTY_BOX_OWNED) != 0)
        row_append(SHOP_BUILDINGS_UPGRADE_BEAUTY_BOX);

    if (GameState::instance()->stat_get(STAT_MAKER_SHED_BUILT) != 0) {
        if (GameState::instance()->stat_get(STAT_MAYONNAISE_MAKER_OWNED) == 0)
            row_append(SHOP_BUILDINGS_MAYONNAISE_MAKER);
        if (GameState::instance()->stat_get(STAT_CHEESE_MAKER_OWNED) == 0)
            row_append(SHOP_BUILDINGS_CHEESE_MAKER);
        if (GameState::instance()->stat_get(STAT_YOGURT_MAKER_OWNED) == 0)
            row_append(SHOP_BUILDINGS_YOGURT_MAKER);
        if (GameState::instance()->stat_get(STAT_BUTTER_MAKER_OWNED) == 0)
            row_append(SHOP_BUILDINGS_BUTTER_MAKER);
        if (GameState::instance()->stat_get(STAT_YARN_MAKER_OWNED) == 0)
            row_append(SHOP_BUILDINGS_YARN_MAKER);
        if (GameState::instance()->stat_get(STAT_SEED_MAKER_OWNED) == 0)
            row_append(SHOP_BUILDINGS_SEED_MAKER);
    }

    if (GameState::instance()->stat_get(STAT_MAKER_SHED_BUILT) != 0 &&
        GameState::instance()->stat_get(STAT_MAKER_SHED_ENLARGED) != 0) {
        if (GameState::instance()->stat_get(STAT_THRESHER_OWNED) == 0)
            row_append(SHOP_BUILDINGS_THRESHER);
        if (GameState::instance()->stat_get(STAT_FLOUR_MILL_OWNED) == 0)
            row_append(SHOP_BUILDINGS_FLOUR_MILL);
        if (GameState::instance()->stat_get(STAT_QUALITY_IMPROVER_OWNED) == 0)
            row_append(SHOP_BUILDINGS_QUALITY_IMPROVER);
    }

    if (GameState::instance()->stat_get(STAT_BRIDGE_A_STAGE) == BUILD_NONE)
        row_append(SHOP_BUILDINGS_BRIDGE_E_TOWN_TO_MEADOW);
    if (GameState::instance()->stat_get(STAT_BRIDGE_A_STAGE) == BUILD_DONE &&
        GameState::instance()->stat_get(STAT_BRIDGE_B_STAGE) == BUILD_NONE)
        row_append(SHOP_BUILDINGS_BRIDGE_W_TOWN_TO_FOREST);
    if (GameState::instance()->stat_get(STAT_BRIDGE_B_STAGE) == BUILD_DONE &&
        GameState::instance()->stat_get(STAT_BRIDGE_C_STAGE) == BUILD_NONE)
        row_append(SHOP_BUILDINGS_BRIDGE_E_TOWN_TO_JUNGLE);
    if (GameState::instance()->stat_get(STAT_ROAD_FROM_RANCH_STAGE) == BUILD_NONE)
        row_append(SHOP_BUILDINGS_UPGRADE_ROAD_FROM_RANCH);
    if (GameState::instance()->stat_get(STAT_ROAD_FROM_RANCH_STAGE) == BUILD_DONE &&
        GameState::instance()->stat_get(STAT_ROAD_WEST_TOWN_MAIN_STAGE) == BUILD_NONE)
        row_append(SHOP_BUILDINGS_UPGRADE_W_TOWN_MAIN_ROAD);
    if (GameState::instance()->stat_get(STAT_ROAD_WEST_TOWN_MAIN_STAGE) == BUILD_DONE &&
        GameState::instance()->stat_get(STAT_ROAD_TO_BEACH_STAGE) == BUILD_NONE)
        row_append(SHOP_BUILDINGS_UPGRADE_ROAD_TO_BEACH);
    if (GameState::instance()->stat_get(STAT_ROAD_TO_BEACH_STAGE) == BUILD_DONE &&
        GameState::instance()->stat_get(STAT_ROAD_AT_REGIS_STAGE) == BUILD_NONE &&
        GameState::instance()->inhabitant_state_get(NPC_REGIS) != INHABITANT_NOT_COME)
        row_append(SHOP_BUILDINGS_UPGRADE_ROAD_AT_REGIS);
    if (GameState::instance()->stat_get(STAT_ROAD_AT_REGIS_STAGE) == BUILD_DONE &&
        GameState::instance()->stat_get(STAT_ROAD_PIERRE_INN_STAGE) == BUILD_NONE &&
        GameState::instance()->inhabitant_state_get(NPC_PIERRE) != INHABITANT_NOT_COME &&
        GameState::instance()->stat_get(STAT_HOTEL_STAGE) >= DEVELOPMENT_BUILT)
        row_append(SHOP_BUILDINGS_UPGRADE_ROAD_PIERRES_INN);
    if (GameState::instance()->stat_get(STAT_ROAD_PIERRE_INN_STAGE) == BUILD_DONE &&
        GameState::instance()->stat_get(STAT_ROAD_AT_INN_STAGE) == BUILD_NONE &&
        GameState::instance()->stat_get(STAT_HOTEL_STAGE) >= DEVELOPMENT_BUILT)
        row_append(SHOP_BUILDINGS_UPGRADE_ROAD_AT_INN);
    if (GameState::instance()->stat_get(STAT_ROAD_AT_INN_STAGE) == BUILD_DONE &&
        GameState::instance()->stat_get(STAT_ROAD_CAFE_DINER_STAGE) == BUILD_NONE &&
        GameState::instance()->stat_get(STAT_DINER_STAGE) >= DEVELOPMENT_BUILT &&
        GameState::instance()->stat_get(STAT_CAFE_STAGE) >= DEVELOPMENT_BUILT)
        row_append(SHOP_BUILDINGS_UPGRADE_ROAD_CAFE_DINER);
    if (GameState::instance()->stat_get(STAT_ROAD_CAFE_DINER_STAGE) == BUILD_DONE &&
        GameState::instance()->stat_get(STAT_ROAD_TO_MEADOW_STAGE) == BUILD_NONE)
        row_append(SHOP_BUILDINGS_UPGRADE_ROAD_TO_MEADOW);
}

/* The Diner's menu (SHOP_KIND_DINER): Water, the noodles, the rice dishes and the curries.
 * Water, Noodles, Buckwheat Noodles and Curry Rice are always there, the others once their
 * recipe is known; Mushroom Rice is there in Fall only. */
void ShopMain::stock_diner_build()
{
    GameDate today;
    GameDate date;

    game_date_get(&date);
    today = date;

    row_append(SHOP_DINER_WATER);
    row_append(SHOP_DINER_NOODLES);
    if (GameState::instance()->recipe_known_get(ITEM_CURRY_NOODLES))
        row_append(SHOP_DINER_CURRY_NOODLES);
    if (GameState::instance()->recipe_known_get(ITEM_TEMPURA_NOODLES))
        row_append(SHOP_DINER_TEMPURA_NOODLES);
    if (GameState::instance()->recipe_known_get(ITEM_FRIED_THICK_NOODLES))
        row_append(SHOP_DINER_FRIED_THICK_NOODLES);
    row_append(SHOP_DINER_BUCKWHEAT_NOODLES);
    if (GameState::instance()->recipe_known_get(ITEM_TEMPURA_SOBA))
        row_append(SHOP_DINER_TEMPURA_SOBA);
    if (GameState::instance()->recipe_known_get(ITEM_FRIED_NOODLES))
        row_append(SHOP_DINER_FRIED_NOODLES);
    if (GameState::instance()->recipe_known_get(ITEM_TEMPURA_RICE))
        row_append(SHOP_DINER_TEMPURA_RICE);
    if (GameState::instance()->recipe_known_get(ITEM_FRIED_EGG_OVER_RICE))
        row_append(SHOP_DINER_FRIED_EGG_OVER_RICE);
    if (today.season == SEASON_FALL)
        row_append(SHOP_DINER_MUSHROOM_RICE);
    if (GameState::instance()->recipe_known_get(ITEM_MATSUTAKE_RICE))
        row_append(SHOP_DINER_MATSUTAKE_RICE);
    row_append(SHOP_DINER_CURRY_RICE);
    if (GameState::instance()->recipe_known_get(ITEM_DRY_CURRY))
        row_append(SHOP_DINER_DRY_CURRY);
}

/* The Cafe's menu (SHOP_KIND_CAFE): Water, sandwiches, toast, breads, eggs, juices and sweets.
 * Some are always there, others once their recipe is known; the fruit's and the tomato's juices
 * follow the season. */
void ShopMain::stock_cafe_build()
{
    GameDate today;
    GameDate date;

    game_date_get(&date);
    today = date;

    row_append(SHOP_CAFE_WATER);
    row_append(SHOP_CAFE_SANDWICH);
    if (GameState::instance()->recipe_known_get(ITEM_FRUIT_SANDWICH))
        row_append(SHOP_CAFE_FRUIT_SANDWICH);
    row_append(SHOP_CAFE_TOAST);
    if (GameState::instance()->recipe_known_get(ITEM_FRENCH_TOAST))
        row_append(SHOP_CAFE_FRENCH_TOAST);
    if (GameState::instance()->recipe_known_get(ITEM_JAM_BREAD))
        row_append(SHOP_CAFE_JAM_BREAD);
    if (GameState::instance()->recipe_known_get(ITEM_DINNER_ROLL))
        row_append(SHOP_CAFE_DINNER_ROLL);
    if (GameState::instance()->recipe_known_get(ITEM_RAISIN_BREAD))
        row_append(SHOP_CAFE_RAISIN_BREAD);
    if (GameState::instance()->recipe_known_get(ITEM_CURRY_BREAD))
        row_append(SHOP_CAFE_CURRY_BREAD);
    if (GameState::instance()->recipe_known_get(ITEM_STEAMED_BREAD))
        row_append(SHOP_CAFE_STEAMED_BREAD);
    row_append(SHOP_CAFE_SALAD);
    row_append(SHOP_CAFE_SPAGHETTI);
    row_append(SHOP_CAFE_BOILED_EGG);
    row_append(SHOP_CAFE_FRIED_EGG);
    row_append(SHOP_CAFE_OMELET);
    row_append(SHOP_CAFE_OMELET_RICE);
    s8 season = today.season;
    if (season == SEASON_SUMMER || season == SEASON_FALL) {
        row_append(SHOP_CAFE_PEACH_JUICE);
        row_append(SHOP_CAFE_BANANA_JUICE);
    }
    if (season == SEASON_FALL || season == SEASON_WINTER) {
        row_append(SHOP_CAFE_ORANGE_JUICE);
        row_append(SHOP_CAFE_APPLE_JUICE);
        row_append(SHOP_CAFE_GRAPE_JUICE);
    }
    if (season == SEASON_SUMMER || season == SEASON_FALL) {
        row_append(SHOP_CAFE_TOMATO_JUICE);
        row_append(SHOP_CAFE_PINEAPPLE_JUICE);
    }
    if (GameState::instance()->recipe_known_get(ITEM_FRUIT_JUICE))
        row_append(SHOP_CAFE_FRUIT_JUICE);
    if (GameState::instance()->recipe_known_get(ITEM_VEGETABLE_JUICE))
        row_append(SHOP_CAFE_VEGETABLE_JUICE);
    if (GameState::instance()->recipe_known_get(ITEM_MIXED_JUICE))
        row_append(SHOP_CAFE_MIXED_JUICE);
    if (GameState::instance()->recipe_known_get(ITEM_FRUIT_SMOOTHIE))
        row_append(SHOP_CAFE_FRUIT_SMOOTHIE);
    if (GameState::instance()->recipe_known_get(ITEM_VEGETABLE_SMOOTHIE))
        row_append(SHOP_CAFE_VEGETABLE_SMOOTHIE);
    if (GameState::instance()->recipe_known_get(ITEM_MIXED_SMOOTHIE))
        row_append(SHOP_CAFE_MIXED_SMOOTHIE);
    row_append(SHOP_CAFE_CAKE);
    if (GameState::instance()->recipe_known_get(ITEM_CHOCOLATE_CAKE))
        row_append(SHOP_CAFE_CHOCOLATE_CAKE);
    row_append(SHOP_CAFE_SPONGE_CAKE);
    row_append(SHOP_CAFE_COOKIE);
    if (GameState::instance()->recipe_known_get(ITEM_CHOCOLATE_COOKIE))
        row_append(SHOP_CAFE_CHOCOLATE_COOKIE);
    row_append(SHOP_CAFE_ICE_CREAM);
}

/* The house's upgrades still open: the next size (the last one when married), and from the Large
 * House on the bath and the restroom. */
void ShopMain::enlarge_page_house_build()
{
    if (GameState::instance()->stat_get(STAT_HOUSE_SIZE) == HOUSE_SIZE_SMALL)
        enlarge_row_create(SHOP_ENLARGE_HOUSE_1);
    if (GameState::instance()->stat_get(STAT_HOUSE_SIZE) == HOUSE_SIZE_MEDIUM)
        enlarge_row_create(SHOP_ENLARGE_HOUSE_2);
    if (GameState::instance()->stat_get(STAT_MARRIED) != 0 &&
        GameState::instance()->stat_get(STAT_HOUSE_SIZE) == HOUSE_SIZE_LARGE)
        enlarge_row_create(SHOP_ENLARGE_HOUSE_3);
    if (GameState::instance()->stat_get(STAT_HOUSE_SIZE) >= HOUSE_SIZE_LARGE) {
        if (GameState::instance()->stat_get(STAT_BATH_OWNED) == 0)
            enlarge_row_create(SHOP_ENLARGE_HOUSE_BATH);
        if (GameState::instance()->stat_get(STAT_RESTROOM_OWNED) == 0)
            enlarge_row_create(SHOP_ENLARGE_HOUSE_RESTROOM);
    }
}

/* The coop's upgrades still open: the next size, the feeders its size allows, the incubators,
 * the Feed Dispenser's next stage and the shipping bin. */
void ShopMain::enlarge_page_coop_build()
{
    if (GameState::instance()->stat_get(STAT_COOP_SIZE) == COOP_SIZE_SMALL)
        enlarge_row_create(SHOP_ENLARGE_COOP_1);
    if (GameState::instance()->stat_get(STAT_COOP_SIZE) == COOP_SIZE_MEDIUM)
        enlarge_row_create(SHOP_ENLARGE_COOP_2);
    if ((GameState::instance()->stat_get(STAT_COOP_SIZE) == COOP_SIZE_SMALL &&
         GameState::instance()->stat_get(STAT_COOP_FEEDER_COUNT) < FEEDERS_SMALL) ||
        (GameState::instance()->stat_get(STAT_COOP_SIZE) == COOP_SIZE_MEDIUM &&
         GameState::instance()->stat_get(STAT_COOP_FEEDER_COUNT) < FEEDERS_MEDIUM) ||
        (GameState::instance()->stat_get(STAT_COOP_SIZE) == COOP_SIZE_XL &&
         GameState::instance()->stat_get(STAT_COOP_FEEDER_COUNT) < STAT_COOP_FEEDERS))
        enlarge_row_create(SHOP_ENLARGE_COOP_FEEDER);
    if (GameState::instance()->stat_get(STAT_COOP_INCUBATOR_COUNT) < STAT_INCUBATORS)
        enlarge_row_create(SHOP_ENLARGE_COOP_INCUBATOR);
    if (GameState::instance()->stat_get(STAT_COOP_DISPENSER_STAGE) == DISPENSER_STAGE_START)
        enlarge_row_create(SHOP_ENLARGE_COOP_DISPENSER_1);
    if (GameState::instance()->stat_get(STAT_COOP_DISPENSER_STAGE) == DISPENSER_STAGE_1)
        enlarge_row_create(SHOP_ENLARGE_COOP_DISPENSER_2);
    if (GameState::instance()->stat_get(STAT_COOP_BIN) == 0)
        enlarge_row_create(SHOP_ENLARGE_COOP_SHIPPING_BIN);
}

/* The barn's upgrades still open: the next size, the feeders and birthing pens its size allows,
 * the Feed Dispenser's next stage and the shipping bin. */
void ShopMain::enlarge_page_barn_build()
{
    if (GameState::instance()->stat_get(STAT_BARN_SIZE) == BARN_SIZE_SMALL)
        enlarge_row_create(SHOP_ENLARGE_BARN_1);
    if (GameState::instance()->stat_get(STAT_BARN_SIZE) == BARN_SIZE_MEDIUM)
        enlarge_row_create(SHOP_ENLARGE_BARN_2);
    if ((GameState::instance()->stat_get(STAT_BARN_SIZE) == BARN_SIZE_SMALL &&
         GameState::instance()->stat_get(STAT_BARN_FEEDER_COUNT) < FEEDERS_SMALL) ||
        (GameState::instance()->stat_get(STAT_BARN_SIZE) == BARN_SIZE_MEDIUM &&
         GameState::instance()->stat_get(STAT_BARN_FEEDER_COUNT) < FEEDERS_MEDIUM) ||
        (GameState::instance()->stat_get(STAT_BARN_SIZE) == BARN_SIZE_XL &&
         GameState::instance()->stat_get(STAT_BARN_FEEDER_COUNT) < STAT_BARN_FEEDERS))
        enlarge_row_create(SHOP_ENLARGE_BARN_FEEDER);
    if ((GameState::instance()->stat_get(STAT_BARN_SIZE) == BARN_SIZE_SMALL &&
         GameState::instance()->stat_get(STAT_BARN_PEN_COUNT) < BIRTHING_PENS_SMALL) ||
        (GameState::instance()->stat_get(STAT_BARN_SIZE) >= BARN_SIZE_MEDIUM &&
         GameState::instance()->stat_get(STAT_BARN_PEN_COUNT) < STAT_BIRTHING_PENS))
        enlarge_row_create(SHOP_ENLARGE_BARN_BIRTHING_PEN);
    if (GameState::instance()->stat_get(STAT_BARN_DISPENSER_STAGE) == DISPENSER_STAGE_START)
        enlarge_row_create(SHOP_ENLARGE_BARN_DISPENSER_1);
    if (GameState::instance()->stat_get(STAT_BARN_DISPENSER_STAGE) == DISPENSER_STAGE_1)
        enlarge_row_create(SHOP_ENLARGE_BARN_DISPENSER_2);
    if (GameState::instance()->stat_get(STAT_BARN_BIN) == 0)
        enlarge_row_create(SHOP_ENLARGE_BARN_SHIPPING_BIN);
}

/* The next stage of the stable's Feed Dispenser. */
void ShopMain::enlarge_page_stable_build()
{
    if (GameState::instance()->stat_get(STAT_STABLE_DISPENSER_STAGE) == DISPENSER_STAGE_START)
        enlarge_row_create(SHOP_ENLARGE_STABLE_DISPENSER_1);
    if (GameState::instance()->stat_get(STAT_STABLE_DISPENSER_STAGE) == DISPENSER_STAGE_1)
        enlarge_row_create(SHOP_ENLARGE_STABLE_DISPENSER_2);
}

/* The supply shed's upgrades still open: its capacity, and the storage for Material Stone and
 * for Gold Lumber. */
void ShopMain::enlarge_page_supply_shed_build()
{
    if (GameState::instance()->stat_get(STAT_SUPPLY_SHED_ENLARGED) == 0)
        enlarge_row_create(SHOP_ENLARGE_SUPPLY_SHED_CAPACITY);
    if (GameState::instance()->stat_get(STAT_STORAGES_BUILT) == STORAGES_BUILT_NONE ||
        GameState::instance()->stat_get(STAT_STORAGES_BUILT) == STORAGES_BUILT_GOLD)
        enlarge_row_create(SHOP_ENLARGE_SUPPLY_SHED_MATERIAL_STONE);
    if (GameState::instance()->stat_get(STAT_STORAGES_BUILT) == STORAGES_BUILT_NONE ||
        GameState::instance()->stat_get(STAT_STORAGES_BUILT) == STORAGES_BUILT_STONE)
        enlarge_row_create(SHOP_ENLARGE_SUPPLY_SHED_GOLD_LUMBER);
}

/* The maker shed's upgrades still open: its size and the shipping bin. */
void ShopMain::enlarge_page_maker_shed_build()
{
    if (GameState::instance()->stat_get(STAT_MAKER_SHED_ENLARGED) == 0)
        enlarge_row_create(SHOP_ENLARGE_MAKER_SHED_1);
    if (GameState::instance()->stat_get(STAT_MAKER_SHED_BIN) == 0)
        enlarge_row_create(SHOP_ENLARGE_MAKER_SHED_SHIPPING_BIN);
}

/* The greenhouse's upgrades still open: its size, the shipping bin and the water spigot. */
void ShopMain::enlarge_page_greenhouse_build()
{
    if (GameState::instance()->stat_get(STAT_GREENHOUSE_ENLARGED) == 0)
        enlarge_row_create(SHOP_ENLARGE_GREENHOUSE_1);
    if (GameState::instance()->stat_get(STAT_GREENHOUSE_BIN) == 0)
        enlarge_row_create(SHOP_ENLARGE_GREENHOUSE_SHIPPING_BIN);
    if (GameState::instance()->stat_get(STAT_GREENHOUSE_WATER_SPIGOT_BUILT) == 0)
        enlarge_row_create(SHOP_ENLARGE_GREENHOUSE_WATER_SPIGOT);
}

/* The Tool Box's next upgrade, once the one before it is done, and Change Material. */
void ShopMain::enlarge_page_tool_box_build()
{
    if (GameState::instance()->stat_get(STAT_TOOL_BOX_UPGRADE_1) < BUILD_ORDERED)
        enlarge_row_create(SHOP_ENLARGE_TOOL_BOX_1);
    if (GameState::instance()->stat_get(STAT_TOOL_BOX_UPGRADE_1) == BUILD_DONE) {
        if (GameState::instance()->stat_get(STAT_TOOL_BOX_UPGRADE_2) < BUILD_ORDERED)
            enlarge_row_create(SHOP_ENLARGE_TOOL_BOX_2);
    }
    if (GameState::instance()->stat_get(STAT_TOOL_BOX_UPGRADE_2) == BUILD_DONE) {
        if (GameState::instance()->stat_get(STAT_TOOL_BOX_UPGRADE_3) < BUILD_ORDERED)
            enlarge_row_create(SHOP_ENLARGE_TOOL_BOX_3);
    }
    enlarge_row_create(SHOP_ENLARGE_TOOL_BOX_MATERIAL);
}

/* The Refrigerator's next upgrade, once the one before it is done, and Change Material. */
void ShopMain::enlarge_page_refrigerator_build()
{
    if (GameState::instance()->stat_get(STAT_REFRIGERATOR_UPGRADE_1) < BUILD_ORDERED)
        enlarge_row_create(SHOP_ENLARGE_REFRIGERATOR_1);
    if (GameState::instance()->stat_get(STAT_REFRIGERATOR_UPGRADE_1) == BUILD_DONE) {
        if (GameState::instance()->stat_get(STAT_REFRIGERATOR_UPGRADE_2) < BUILD_ORDERED)
            enlarge_row_create(SHOP_ENLARGE_REFRIGERATOR_2);
    }
    if (GameState::instance()->stat_get(STAT_REFRIGERATOR_UPGRADE_2) == BUILD_DONE) {
        if (GameState::instance()->stat_get(STAT_REFRIGERATOR_UPGRADE_3) < BUILD_ORDERED)
            enlarge_row_create(SHOP_ENLARGE_REFRIGERATOR_3);
    }
    enlarge_row_create(SHOP_ENLARGE_REFRIGERATOR_MATERIAL);
}

/* The Cabinet's next upgrade, once the one before it is done, and Change Material. */
void ShopMain::enlarge_page_cabinet_build()
{
    if (GameState::instance()->stat_get(STAT_CABINET_UPGRADE_1) < BUILD_ORDERED)
        enlarge_row_create(SHOP_ENLARGE_CABINET_1);
    if (GameState::instance()->stat_get(STAT_CABINET_UPGRADE_1) == BUILD_DONE) {
        if (GameState::instance()->stat_get(STAT_CABINET_UPGRADE_2) < BUILD_ORDERED)
            enlarge_row_create(SHOP_ENLARGE_CABINET_2);
    }
    if (GameState::instance()->stat_get(STAT_CABINET_UPGRADE_2) == BUILD_DONE) {
        if (GameState::instance()->stat_get(STAT_CABINET_UPGRADE_3) < BUILD_ORDERED)
            enlarge_row_create(SHOP_ENLARGE_CABINET_3);
    }
    enlarge_row_create(SHOP_ENLARGE_CABINET_MATERIAL);
}

/* The Beauty Box's next upgrade, once the one before it is done, and Change Material. */
void ShopMain::enlarge_page_beauty_box_build()
{
    if (GameState::instance()->stat_get(STAT_BEAUTY_BOX_UPGRADE_1) < BUILD_ORDERED)
        enlarge_row_create(SHOP_ENLARGE_BEAUTY_BOX_1);
    if (GameState::instance()->stat_get(STAT_BEAUTY_BOX_UPGRADE_1) == BUILD_DONE) {
        if (GameState::instance()->stat_get(STAT_BEAUTY_BOX_UPGRADE_2) < BUILD_ORDERED)
            enlarge_row_create(SHOP_ENLARGE_BEAUTY_BOX_2);
    }
    if (GameState::instance()->stat_get(STAT_BEAUTY_BOX_UPGRADE_2) == BUILD_DONE) {
        if (GameState::instance()->stat_get(STAT_BEAUTY_BOX_UPGRADE_3) < BUILD_ORDERED)
            enlarge_row_create(SHOP_ENLARGE_BEAUTY_BOX_3);
    }
    enlarge_row_create(SHOP_ENLARGE_BEAUTY_BOX_MATERIAL);
}
