/* The shop screen: an object-manager pool node (ShopMain, an ObjectNode) with the shop's stock, the
 * item rows, the quantity dialog, the enlarge rows and the upper screen's panel. Its item rows are
 * ShopMainMenu (game/shops/ShopMainMenu.hpp). */
#ifndef IOH_SHOPMAIN_HPP
#define IOH_SHOPMAIN_HPP

#include "common/types.h"

#include "system/objects/object_node.hpp"

struct FieldScene;
struct XbbTable;
struct TouchManager;
struct CellSprite;
struct Msg;
struct Cell;
struct XbbArcManager;
class ShopPanel;

/* A stock line's category (ShopStockEntry::category), from the table's lines: what the row shows
 * and whether its item has grades. */
enum ShopStockCategory {
    SHOP_CATEGORY_ITEM,  /* seeds, tools, animals, medicine, rucksacks, the Teleport Stone */
    SHOP_CATEGORY_FOOD,  /* Chen's oil, curry powder and chocolate; the Diner's and Cafe's menus */
    SHOP_CATEGORY_GOODS, /* feed, lumber and stone, tickets, suns, Wonderfuls, the Blue Feather */
    SHOP_CATEGORY_ACCESSORY, /* bought with Orichalc (material_count) */
    SHOP_CATEGORY_BUILDING,  /* Gannon's buildings and upgrades */
    SHOP_CATEGORY_ROAD,      /* the bridges and roads */
    SHOP_CATEGORY_FURNITURE  /* the tool box, refrigerator, kitchen, beds */
};

/* One stock line of the shop's ShopMainMenu table. `words` is there only so that a line copies
 * word by word. */
typedef union ShopStockEntry {
    struct {
        char name[32];
        u8 unk_20[3];
        u8 category; /* ShopStockCategory */
        /* -1: none (an accessory, an "Upgrade .." line that opens a page, a line that sells) */
        s32 price;
        /* The materials the line also takes: Lumber for Gannon's buildings and bridges (with
         * `price`, the order "with my own lumber"), Adamantite for the makers, Orichalc for an
         * accessory (SHOP_CATEGORY_ACCESSORY, shown in place of the price). */
        s32 material_count;
        /* Gannon's price with his own materials (the order "pay for Gannon's"): the Coop 20,000
         * against 10,000 + 200 Lumber; 0 where there is no such order. */
        s32 materials_price;
    };
    u32 words[12];
} ShopStockEntry;
IOH_CHECK_OFFSET(ShopStockEntry, name, 0x00);
IOH_CHECK_OFFSET(ShopStockEntry, unk_20, 0x20);
IOH_CHECK_OFFSET(ShopStockEntry, category, 0x23);
IOH_CHECK_OFFSET(ShopStockEntry, price, 0x24);
IOH_CHECK_OFFSET(ShopStockEntry, material_count, 0x28);
IOH_CHECK_OFFSET(ShopStockEntry, materials_price, 0x2C);

/* The lines of the stock table (rom/shop/ShopMainMenu<lang>.bin: ShopMain::stock, a row's
 * index_get()), each named for its English line or for the item the shops' lists sell by it
 * (ShopMain.cpp's ShopEntry tables). The SHOP_STOCK_UPGRADE_ lines open a page of the enlargements
 * that building or piece lacks (ShopMain::enlarge_page_build). */
enum ShopStockIndex {
    SHOP_STOCK_TURNIP_SEEDS = 0,
    SHOP_STOCK_POTATO_SEEDS = 1,
    SHOP_STOCK_CUCUMBER_SEEDS = 2,
    SHOP_STOCK_STRAWBERRY_SEEDS = 3,
    SHOP_STOCK_CABBAGE_SEEDS = 4,
    SHOP_STOCK_TOMATO_SEEDS = 5,
    SHOP_STOCK_CORN_SEEDS = 6,
    SHOP_STOCK_ONION_SEEDS = 7,
    SHOP_STOCK_PUMPKIN_SEEDS = 8,
    SHOP_STOCK_PINEAPPLE_SEEDS = 9,
    SHOP_STOCK_EGGPLANT_SEEDS = 10,
    SHOP_STOCK_CARROT_SEEDS = 11,
    SHOP_STOCK_YAM_SEEDS = 12,
    SHOP_STOCK_SPINACH_SEEDS = 13,
    SHOP_STOCK_BELL_PEPPER_SEEDS = 14,
    SHOP_STOCK_GRASS_SEEDS = 15,
    SHOP_STOCK_PEACH_SEEDS = 16,
    SHOP_STOCK_BANANA_SEEDS = 17,
    SHOP_STOCK_ORANGE_SEEDS = 18,
    SHOP_STOCK_APPLE_SEEDS = 19,
    SHOP_STOCK_GRAPE_SEEDS = 20,
    SHOP_STOCK_SHIITAKE_SEEDS = 21,
    SHOP_STOCK_TOADSTOOL_SEEDS = 22,
    SHOP_STOCK_MATSUTAKE_SEEDS = 23,
    SHOP_STOCK_RICE_SEEDS = 24,
    SHOP_STOCK_WHEAT_SEEDS = 25,
    SHOP_STOCK_SOYBEAN_SEEDS = 26,
    SHOP_STOCK_BUCKWHEAT_SEEDS = 27,
    SHOP_STOCK_OIL = 28,
    SHOP_STOCK_CURRY_POWDER = 29,
    SHOP_STOCK_CHOCOLATE = 30,
    SHOP_STOCK_10000G_TICKET = 31,
    SHOP_STOCK_1000000G_TICKET = 32,
    SHOP_STOCK_THE_SPRING_SUN = 33,
    SHOP_STOCK_THE_SUMMER_SUN = 34,
    SHOP_STOCK_THE_FALL_SUN = 35,
    SHOP_STOCK_THE_WINTER_SUN = 36,
    SHOP_STOCK_BLUE_FEATHER = 37,
    SHOP_STOCK_TELEPORT_STONE = 38,
    SHOP_STOCK_MEDIUM_RUCKSACK = 39,
    SHOP_STOCK_BIG_RUCKSACK = 40,
    SHOP_STOCK_RED_WONDERFUL = 41,
    SHOP_STOCK_BLUE_WONDERFUL = 42,
    SHOP_STOCK_GREEN_WONDERFUL = 43,
    SHOP_STOCK_YELLOW_WONDERFUL = 44,
    SHOP_STOCK_ORANGE_WONDERFUL = 45,
    SHOP_STOCK_PURPLE_WONDERFUL = 46,
    SHOP_STOCK_INDIGO_WONDERFUL = 47,
    SHOP_STOCK_TOOL_BOX = 48,
    SHOP_STOCK_BEAUTY_BOX = 49,
    SHOP_STOCK_REFRIGERATOR = 50, /* "Refrigerator" */
    SHOP_STOCK_CABINET = 51,
    SHOP_STOCK_KITCHEN = 52,
    SHOP_STOCK_WIFES_BED = 53,
    SHOP_STOCK_HUSBANDS_BED = 54,
    SHOP_STOCK_KIDS_BED = 55,
    /* "Sell Item I'm Holding": the stack in the toolbar's selected slot (ShopMain::row_choose) */
    SHOP_STOCK_SELL_HELD_ITEM = 56,
    SHOP_STOCK_BIRD_FEED = 57,
    SHOP_STOCK_FODDER = 58,
    SHOP_STOCK_PET_FOOD = 59,
    SHOP_STOCK_ANIMAL_MEDICINE = 60,
    SHOP_STOCK_COW_MIRACLE_POTION = 61,
    SHOP_STOCK_SHEEP_MIRACLE_POTION = 62,
    SHOP_STOCK_BELL = 63,
    SHOP_STOCK_BRUSH = 64,
    SHOP_STOCK_MILKER = 65,
    SHOP_STOCK_CLIPPER = 66,
    SHOP_STOCK_BUY_CHICKEN = 67,
    SHOP_STOCK_SELL_CHICKEN = 68,
    SHOP_STOCK_BUY_COW = 69,
    SHOP_STOCK_SELL_COW = 70,
    SHOP_STOCK_BUY_SHEEP = 71,
    SHOP_STOCK_SELL_SHEEP = 72,
    SHOP_STOCK_LUMBER = 73,
    SHOP_STOCK_STONE = 74,
    SHOP_STOCK_GOLD_LUMBER = 75,
    SHOP_STOCK_HOE = 76,
    SHOP_STOCK_SICKLE = 77,
    SHOP_STOCK_AXE = 78,
    SHOP_STOCK_HAMMER = 79,
    SHOP_STOCK_WATERING_CAN = 80,
    SHOP_STOCK_UPGRADE_HOUSE = 81,
    SHOP_STOCK_BUILD_COOP = 82,
    SHOP_STOCK_UPGRADE_COOP = 83,
    SHOP_STOCK_BUILD_BARN = 84,
    SHOP_STOCK_UPGRADE_BARN = 85,
    SHOP_STOCK_UPGRADE_STABLE = 86,
    SHOP_STOCK_UPGRADE_SUPPLY_SHED = 87,
    SHOP_STOCK_BUILD_MAKER_SHED = 88,
    SHOP_STOCK_UPGRADE_MAKER_SHED = 89,
    SHOP_STOCK_BUILD_GREENHOUSE = 90,
    SHOP_STOCK_UPGRADE_GREENHOUSE = 91,
    SHOP_STOCK_UPGRADE_TOOL_BOX = 92,
    SHOP_STOCK_UPGRADE_REFRIGERATOR = 93,
    SHOP_STOCK_UPGRADE_CABINET = 94,
    SHOP_STOCK_UPGRADE_BEAUTY_BOX = 95,
    SHOP_STOCK_MAYONNAISE_MAKER = 96,
    SHOP_STOCK_CHEESE_MAKER = 97,
    SHOP_STOCK_YOGURT_MAKER = 98,
    SHOP_STOCK_BUTTER_MAKER = 99,
    SHOP_STOCK_YARN_MAKER = 100,
    SHOP_STOCK_SEED_MAKER = 101,
    SHOP_STOCK_THRESHER = 102,
    SHOP_STOCK_FLOUR_MILL = 103,
    SHOP_STOCK_QUALITY_IMPROVER = 104,
    SHOP_STOCK_BRIDGE_FOREST = 105, /* "Bridge: W.Town to Forest" */
    SHOP_STOCK_BRIDGE_MEADOW = 106, /* "Bridge: E.Town to Meadow" */
    SHOP_STOCK_BRIDGE_JUNGLE = 107, /* "Bridge: E.Town to Jungle" */
    SHOP_STOCK_ROAD_RANCH = 108,
    SHOP_STOCK_ROAD_WEST_TOWN = 109, /* "Upgrade W.Town Main Road" */
    SHOP_STOCK_ROAD_BEACH = 110,
    SHOP_STOCK_ROAD_REGIS = 111,
    SHOP_STOCK_ROAD_PIERRE_INN = 112,
    SHOP_STOCK_ROAD_INN = 113,
    SHOP_STOCK_ROAD_CAFE_DINER = 114,
    SHOP_STOCK_ROAD_MEADOW = 115,
    SHOP_STOCK_WATER = 116,
    SHOP_STOCK_NOODLES = 117,
    SHOP_STOCK_CURRY_NOODLES = 118,
    SHOP_STOCK_TEMPURA_NOODLES = 119,
    SHOP_STOCK_FRIED_THICK_NOODLES = 120,
    SHOP_STOCK_BUCKWHEAT_NOODLES = 121,
    SHOP_STOCK_TEMPURA_SOBA = 122,
    SHOP_STOCK_FRIED_NOODLES = 123,
    SHOP_STOCK_TEMPURA_RICE = 124,
    SHOP_STOCK_FRIED_EGG_OVER_RICE = 125,
    SHOP_STOCK_MUSHROOM_RICE = 126,
    SHOP_STOCK_MATSUTAKE_RICE = 127,
    SHOP_STOCK_CURRY_RICE = 128,
    SHOP_STOCK_DRY_CURRY = 129,
    SHOP_STOCK_SANDWICH = 130,
    SHOP_STOCK_FRUIT_SANDWICH = 131,
    SHOP_STOCK_TOAST = 132,
    SHOP_STOCK_FRENCH_TOAST = 133,
    SHOP_STOCK_JAM_BREAD = 134,
    SHOP_STOCK_DINNER_ROLL = 135,
    SHOP_STOCK_RAISIN_BREAD = 136,
    SHOP_STOCK_CURRY_BREAD = 137,
    SHOP_STOCK_STEAMED_BREAD = 138,
    SHOP_STOCK_CHEESE_STEAMED_BREAD = 139, /* no shop lists it */
    SHOP_STOCK_SALAD = 140,
    SHOP_STOCK_SPAGHETTI = 141,
    SHOP_STOCK_BOILED_EGG = 142,
    SHOP_STOCK_FRIED_EGG = 143,
    SHOP_STOCK_OMELET = 144,
    SHOP_STOCK_OMELET_RICE = 145,
    SHOP_STOCK_PEACH_JUICE = 146,
    SHOP_STOCK_BANANA_JUICE = 147,
    SHOP_STOCK_ORANGE_JUICE = 148,
    SHOP_STOCK_APPLE_JUICE = 149,
    SHOP_STOCK_GRAPE_JUICE = 150,
    SHOP_STOCK_TOMATO_JUICE = 151,
    SHOP_STOCK_PINEAPPLE_JUICE = 152,
    SHOP_STOCK_FRUIT_JUICE = 153,
    SHOP_STOCK_VEGETABLE_JUICE = 154,
    SHOP_STOCK_MIXED_JUICE = 155,
    SHOP_STOCK_FRUIT_SMOOTHIE = 156,
    SHOP_STOCK_VEGETABLE_SMOOTHIE = 157,
    SHOP_STOCK_MIXED_SMOOTHIE = 158,
    SHOP_STOCK_CAKE = 159,
    SHOP_STOCK_CHOCOLATE_CAKE = 160,
    SHOP_STOCK_SPONGE_CAKE = 161,
    SHOP_STOCK_COOKIE = 162,
    SHOP_STOCK_CHOCOLATE_COOKIE = 163,
    SHOP_STOCK_ICE_CREAM = 164,
    SHOP_STOCK_HARVEST_GODDESS_EARRINGS_S = 165,
    SHOP_STOCK_HARVEST_GODDESS_EARRINGS_M = 166,
    SHOP_STOCK_HARVEST_GODDESS_EARRINGS_L = 167,
    SHOP_STOCK_KAPPA_EARRINGS_S = 168,
    SHOP_STOCK_KAPPA_EARRINGS_M = 169,
    SHOP_STOCK_KAPPA_EARRINGS_L = 170,
    SHOP_STOCK_WITCH_PRINCESS_EARRINGS_S = 171,
    SHOP_STOCK_WITCH_PRINCESS_EARRINGS_M = 172,
    SHOP_STOCK_WITCH_PRINCESS_EARRINGS_L = 173,
    SHOP_STOCK_FRIENDSHIP_PENDANT_S = 174,
    SHOP_STOCK_FRIENDSHIP_PENDANT_M = 175,
    SHOP_STOCK_FRIENDSHIP_PENDANT_L = 176,
    SHOP_STOCK_TURBO_SHOES = 177,
    SHOP_STOCK_TIME_SLOWING_RING = 178,
    SHOP_STOCK_TIME_QUICKENING_RING = 179,
    SHOP_STOCK_HARVEST_GODDESS_PENDANT_S = 180,
    SHOP_STOCK_HARVEST_GODDESS_PENDANT_M = 181,
    SHOP_STOCK_HARVEST_GODDESS_PENDANT_L = 182,
    SHOP_STOCK_KAPPA_PENDANT_S = 183,
    SHOP_STOCK_KAPPA_PENDANT_M = 184,
    SHOP_STOCK_KAPPA_PENDANT_L = 185,
    SHOP_STOCK_WITCH_PRINCESS_PENDANT_S = 186,
    SHOP_STOCK_WITCH_PRINCESS_PENDANT_M = 187,
    SHOP_STOCK_WITCH_PRINCESS_PENDANT_L = 188,
    SHOP_STOCK_PEDOMETER = 189,
    SHOP_STOCK_GODHAND = 190,
};

/* The lines of the enlarge table (rom/shop/ShopEnlargeMenu<lang>.bin: ShopMain::enlarge,
 * ShopMain::enlarge_row_create and a row's index_get()), named for the building's page that lists
 * them (ShopMain::enlarge_page_*_build) and their English text. */
enum ShopEnlargeEntry {
    /* "Upgrade": the house's sizes 1..3 (the third only when married) */
    SHOP_ENLARGE_HOUSE_1 = 0,
    SHOP_ENLARGE_HOUSE_2 = 1,
    SHOP_ENLARGE_HOUSE_3 = 2,
    /* "Add a Bath" */
    SHOP_ENLARGE_HOUSE_BATH = 3,
    /* "Add a Restroom" */
    SHOP_ENLARGE_HOUSE_RESTROOM = 4,
    SHOP_ENLARGE_COOP_1 = 5,
    SHOP_ENLARGE_COOP_2 = 6,
    SHOP_ENLARGE_COOP_FEEDER = 7,
    SHOP_ENLARGE_COOP_INCUBATOR = 8,
    /* "Upgrade Feed Dispenser", twice */
    SHOP_ENLARGE_COOP_DISPENSER_1 = 9,
    SHOP_ENLARGE_COOP_DISPENSER_2 = 10,
    SHOP_ENLARGE_COOP_SHIPPING_BIN = 11,
    SHOP_ENLARGE_BARN_1 = 12,
    SHOP_ENLARGE_BARN_2 = 13,
    SHOP_ENLARGE_BARN_FEEDER = 14,
    SHOP_ENLARGE_BARN_BIRTHING_PEN = 15,
    SHOP_ENLARGE_BARN_DISPENSER_1 = 16,
    SHOP_ENLARGE_BARN_DISPENSER_2 = 17,
    SHOP_ENLARGE_BARN_SHIPPING_BIN = 18,
    SHOP_ENLARGE_STABLE_DISPENSER_1 = 19,
    SHOP_ENLARGE_STABLE_DISPENSER_2 = 20,
    /* "Upgrade Capacity" */
    SHOP_ENLARGE_SUPPLY_SHED_CAPACITY = 21,
    /* "Hold Material Stone" */
    SHOP_ENLARGE_SUPPLY_SHED_MATERIAL_STONE = 22,
    /* "Hold Gold Lumber" */
    SHOP_ENLARGE_SUPPLY_SHED_GOLD_LUMBER = 23,
    SHOP_ENLARGE_MAKER_SHED_1 = 24,
    SHOP_ENLARGE_MAKER_SHED_SHIPPING_BIN = 25,
    SHOP_ENLARGE_GREENHOUSE_1 = 26,
    SHOP_ENLARGE_GREENHOUSE_SHIPPING_BIN = 27,
    /* "Add a Water Spigot" */
    SHOP_ENLARGE_GREENHOUSE_WATER_SPIGOT = 28,
    /* the storage pieces: "Upgrade" x 3 and "Change Material" (the materials' window) each */
    SHOP_ENLARGE_TOOL_BOX_1 = 29,
    SHOP_ENLARGE_TOOL_BOX_2 = 30,
    SHOP_ENLARGE_TOOL_BOX_3 = 31,
    SHOP_ENLARGE_TOOL_BOX_MATERIAL = 32,
    SHOP_ENLARGE_REFRIGERATOR_1 = 33,
    SHOP_ENLARGE_REFRIGERATOR_2 = 34,
    SHOP_ENLARGE_REFRIGERATOR_3 = 35,
    SHOP_ENLARGE_REFRIGERATOR_MATERIAL = 36,
    SHOP_ENLARGE_CABINET_1 = 37,
    SHOP_ENLARGE_CABINET_2 = 38,
    SHOP_ENLARGE_CABINET_3 = 39,
    SHOP_ENLARGE_CABINET_MATERIAL = 40,
    SHOP_ENLARGE_BEAUTY_BOX_1 = 41,
    SHOP_ENLARGE_BEAUTY_BOX_2 = 42,
    SHOP_ENLARGE_BEAUTY_BOX_3 = 43,
    SHOP_ENLARGE_BEAUTY_BOX_MATERIAL = 44
};

/* The grade a shop row's item carries: the quality, size and freshness of the ItemStack it shows;
 * returned by value by ShopMainMenu::grade_get. */
struct ShopItemGrade {
    u8 quality;
    u8 size;
    u8 freshness;
};

/* One entry of a shop kind's list (ShopMain.cpp's tables): the line of the ShopMainMenu table its
 * row shows and the id the row carries (ShopMain::row_create). */
struct ShopEntry {
    ShopStockIndex stock_index;
    s32 item_id;
};

/* The values the field script reads off a row by column (ShopMain::selected_row_value,
 * ShopMainMenu::column_get): the price, the material count, the materials' price. */
enum ShopRowColumn {
    SHOP_COLUMN_PRICE,
    SHOP_COLUMN_MATERIALS,
    SHOP_COLUMN_MATERIALS_PRICE, /* with Gannon's materials */
    SHOP_ROW_COLUMNS
};
/* The values the field script reads off an enlarge row by column (ShopMain::enlarge_row_value,
 * ShopEnlargeRow::column_get, ShopEnlargeRecord::prices; the record's `price` is how much material
 * it takes). From rom/shop/ShopEnlargeMenuU.bin and the prices the game shows (Gannon's buildings,
 * furniture upgrades and Change Material): the price in each material, then the money with your own
 * material. A building is lumber only: House Medium is 10,000 G with Gannon's lumber, 3000 G + 200
 * of your own (columns 1..3 are 0). A furniture upgrade: Medium 6000 / 20,000 / 10,002,000 G paying
 * for Gannon's Lumber / Material Stone / Gold Lumber, 2000 G + 100 of your own; no Mythic Stone
 * price (upgrading in your own Mythic Stone costs no money). Change Material: 1000 / 100,000 /
 * 1,000,000 / 5,000,000 G into each material. */
enum ShopEnlargeColumn {
    SHOP_ENLARGE_PRICE_LUMBER,
    SHOP_ENLARGE_PRICE_MATERIAL_STONE,
    SHOP_ENLARGE_PRICE_GOLD_LUMBER,
    SHOP_ENLARGE_PRICE_MYTHIC_STONE,
    SHOP_ENLARGE_PRICE_OWN_MATERIAL,
    SHOP_ENLARGE_COLUMNS
};

struct ShopMainMenu; /* one item row, game/shops/ShopMainMenu.hpp */
struct ShopButtonWidget;
struct ShopArrowWidget;
struct ShopEnlargeRow;
union ShopEnlargeRecord;

/* ShopMain::screen_flags' bits. */
enum ShopMainFlag {
    SHOP_MAIN_LIVE = 0x01, /* the scene is up (the constructor) */
    /* the quantity dialog: its arrows and the Buy / Cancel buttons */
    SHOP_MAIN_QUANTITY_SHOWN = 0x02,
    SHOP_MAIN_ENLARGE_SHOWN = 0x04, /* the enlarge rows and their button (enlarge_visible_set) */
    SHOP_MAIN_BUILT = 0x08,         /* the page is built (is_ready) */
    SHOP_MAIN_ROWS_HIDDEN = 0x10,   /* the item rows are not drawn (rows_visible_set(0)) */
};

/* ShopMain::kind: the shop, by the stock list rows_build builds (the script's argument). */
enum ShopKind {
    SHOP_KIND_GENERAL_STORE, /* tools and seeds (shop_entries_general_store) */
    SHOP_KIND_ACCESSORIES,
    SHOP_KIND_ANIMAL_GOODS,
    SHOP_KIND_LUMBER,    /* materials */
    SHOP_KIND_BUILDINGS, /* the build list */
    SHOP_KIND_DINER,     /* the noodle and rice menu */
    SHOP_KIND_CAFE,
};

/* ShopMain::mode (mode_set): which part of the shop menu takes the touches. */
enum ShopMainMode {
    SHOP_MAIN_MODE_LIST,     /* the stock rows, the scroll arrows and the return button */
    SHOP_MAIN_MODE_QUANTITY, /* the quantity dialog: Buy, Cancel and the four arrows */
    SHOP_MAIN_MODE_ENLARGE,  /* the enlarge rows and their button */
    SHOP_MAIN_MODE_PANEL,    /* the upper screen's panel, until it is idle: then saved_mode again */
    SHOP_MAIN_MODE_DONE,     /* a result is set: the script reads it */
};

/* ShopMain's three results (list_result, quantity_result, enlarge_result), read by the shop
 * scripts. */
enum ShopMainResult {
    SHOP_MAIN_RESULT_NONE,
    SHOP_MAIN_RESULT_ACCEPT, /* the selected row picked again (list, enlarge), or Buy */
    SHOP_MAIN_RESULT_BACK,   /* the return button, Cancel, or the enlarge rows' cancel button */
};

/* The list page: its rows on screen at once, and the band of y a row is shown in
 * (rows_visibility_apply). */
#define SHOP_LIST_ROWS 6
#define SHOP_ROW_HEIGHT 22       /* from one row to the next, in pixels */
#define SHOP_LIST_FIRST_ROW_Y 41 /* the top row's y */
#define SHOP_LIST_TOP_Y 20
#define SHOP_LIST_BOTTOM_Y 172

#define SHOP_QUANTITY_STEP 10 /* the tens arrows' step (the small one is 1) */

/* The stock lists' thresholds: a crop shipped this many times (each crop of a set) brings new
 * seeds; the Kid's Bed waits for the days married; the Teleport Stone waits for this many
 * inhabitants on the island. */
#define SHOP_SEEDS_SHIPPED_MIN 100
#define SHOP_KIDS_BED_DAYS_MARRIED 30
#define SHOP_TELEPORT_STONE_INHABITANTS_MIN 30
#define SHOP_TREE_SEEDS_YEAR 2 /* the year the tree seeds go on sale, 1-based (Year 2) */

/* The shop screen, built by the scene request with the shop's kind (SceneRequest::screen_create)
 * in a block of POOL_SHOP_MAIN. */
struct ShopMain : ObjectNode {
    ShopMain(FieldScene *scene, ShopKind kind);
    virtual ~ShopMain();
    virtual bool update();
    virtual void render();
    void release_children();                /* every child retired, once */
    static void *operator new(size_t size); /* a block of its object pool */

    /* The screen's own steps and accessors (ShopMain.cpp); the script's shop
     * commands (FieldScene::cmd_screens) and the rows and widgets call them. */
    void rows_build();
    void enlarge_page_build(int stock_index);
    bool is_ready();
    void mode_set(int mode);
    void list_result_set(int result);
    void quantity_result_set(int result);
    void enlarge_result_set(int result);
    void quantity_visible_set(int visible);
    void enlarge_visible_set(int visible);
    void background_dim_set(int visible);
    void input_disable();
    void first_row_set(int first);
    void rows_visible_set(int visible);
    int mode_get();
    int list_result_get();
    int quantity_result_get();
    int enlarge_result_get();
    int selected_row_stock_index();
    char *selected_row_name();
    int selected_row_item_id();
    u8 selected_row_quality();
    u8 selected_row_size();
    u8 selected_row_freshness();
    u8 selected_row_wonderful_slots();
    int selected_row_value(ShopRowColumn column);
    int enlarge_row_index();
    int stock_price_get(int i);
    unsigned char stock_category_get(int i);
    int quantity_get();
    int total_price_get();
    char first_row_get();
    int enlarge_row_material_count();
    int enlarge_row_value(ShopEnlargeColumn column);
    void money_display_update();
    void selection_cancel();
    void quantity_buttons_release();
    void enlarge_selection_cancel();
    void quantity_dialog_open(int index, int item_id, int limit);
    void material_order_show(int material, int level);
    TouchManager *touch_get();
    void button_choose(ShopButtonWidget *button);
    void row_choose(ShopMainMenu *row);
    void enlarge_row_choose(ShopEnlargeRow *row);
    void arrow_press(ShopArrowWidget *button);
    void widgets_create();
    bool row_pool_build_step();
    void row_create(ShopStockIndex index, int item_id);
    void row_append(int index);
    void enlarge_row_create(ShopEnlargeEntry index);
    void rows_clear();
    bool enlarge_rows_release();
    void quantity_display_update(int quantity);
    void total_price_display_update(int total);
    void list_mode_update();
    void quantity_mode_update(); /* SHOP_MAIN_MODE_QUANTITY, the touch manager */
    /* SHOP_MAIN_MODE_ENLARGE, the selection dropped when no row is focused */
    void enlarge_mode_update();
    void panel_mode_update(); /* SHOP_MAIN_MODE_PANEL, the saved mode back once the panel is idle */
    void rows_visibility_apply(); /* the rows outside the list's band hidden */

    /* The stock lists rows_build builds by shop kind, each appending the kind's rows
     * that are on sale (row_append). */
    void stock_general_store_build(); /* SHOP_KIND_GENERAL_STORE */
    void stock_accessories_build();   /* SHOP_KIND_ACCESSORIES */
    void stock_animal_goods_build();  /* SHOP_KIND_ANIMAL_GOODS */
    void stock_lumber_build();        /* SHOP_KIND_LUMBER */
    void stock_buildings_build();     /* SHOP_KIND_BUILDINGS */
    void stock_diner_build();         /* SHOP_KIND_DINER */
    void stock_cafe_build();          /* SHOP_KIND_CAFE */

    /* The enlarge rows' pages, one per building or storage piece (enlarge_page_build), each adding
     * the enlarge lines its progression stats leave open (enlarge_row_create). */
    void enlarge_page_house_build();
    void enlarge_page_coop_build();
    void enlarge_page_barn_build();
    void enlarge_page_stable_build();
    void enlarge_page_supply_shed_build();
    void enlarge_page_maker_shed_build();
    void enlarge_page_greenhouse_build();
    void enlarge_page_tool_box_build();
    void enlarge_page_refrigerator_build();
    void enlarge_page_cabinet_build();
    void enlarge_page_beauty_box_build();

    FieldScene *scene; /* the field scene the shop opens in (SceneRequest::screen_create) */
    ShopKind kind;
    u8 *gfx;
    XbbTable *gfx_table; /* the console .bin's XBB table */
    ShopStockEntry *stock;
    ShopEnlargeRecord *enlarge; /* shop_enlarge_menu_files */
    int mode;                   /* ShopMainMode */
    TouchManager *touch;        /* the rows' and buttons' touch rows */
    u16 screen_flags;           /* ShopMainFlag bits */
    CellSprite *background;     /* the scrolling pattern */
    CellSprite *top_bar;        /* shop_menu01 at the top, under the money text */
    CellSprite *bottom_bar;     /* shop_menu00, the bar at the bottom */
    Msg *money_text;
    Msg *money_unit_text;
    ShopArrowWidget *up_arrow;
    ShopArrowWidget *down_arrow;
    ShopButtonWidget *return_button;
    ShopMainMenu *selected_row;
    ShopMainMenu *rows[64];
    ShopMainMenu *row_pool[64];
    u8 row_pool_count;
    u8 row_count;
    s8 first_row;
    s8 scroll_step;
    s8 scroll_frames;
    u8 build_wait;
    u8 entry_count;
    u8 entries_built;
    ShopEntry *entry_table;
    CellSprite *quantity_window; /* shop_menu03, drawn while SHOP_MAIN_QUANTITY_SHOWN */
    Msg *name_text;
    Msg *quantity_tens_text;
    Msg *quantity_ones_text;
    Msg *total_text;
    ShopButtonWidget *buy_button;
    ShopButtonWidget *cancel_button;
    ShopArrowWidget *tens_up_arrow;
    ShopArrowWidget *tens_down_arrow;
    ShopArrowWidget *ones_up_arrow;
    ShopArrowWidget *ones_down_arrow;
    XbbArcManager *item_gfx; /* rom/pics/item/item.bin */
    CellSprite *icon_sprite;
    int selected_stock_index;
    int dialog_item_id;
    int quantity;
    int total_price;
    int max_quantity;
    Cell *enlarge_window;
    Msg *enlarge_title;
    ShopButtonWidget *enlarge_cancel_button;
    u8 enlarge_row_count;
    ShopEnlargeRow *enlarge_rows[5];
    ShopEnlargeRow *selected_enlarge_row;
    /* A cell of the enlarge rows' art (shop_menu06, shop_menu05's palette) at (0, 0), never shown
     * or moved; ShopEnlargeRow::look_set makes each row's cell from the same files. */
    Cell *enlarge_row_art;
    int list_result;     /* ShopMainResult */
    int quantity_result; /* ShopMainResult */
    int enlarge_result;  /* ShopMainResult */
    ShopPanel *panel;    /* game/shops/shop_panel.hpp */
    int saved_mode;      /* the ShopMainMode SHOP_MAIN_MODE_PANEL goes back to */
};
IOH_CHECK_OFFSET(ShopMain, background, 0x38);
IOH_CHECK_SIZE(ShopMain, 0x2F0);

IOH_CHECK_OFFSET(ShopMain, release, 0x010);
IOH_CHECK_OFFSET(ShopMain, scene, 0x014);
IOH_CHECK_OFFSET(ShopMain, stock, 0x024);
IOH_CHECK_OFFSET(ShopMain, screen_flags, 0x034);
IOH_CHECK_OFFSET(ShopMain, rows, 0x05C);
IOH_CHECK_OFFSET(ShopMain, row_pool, 0x15C);
IOH_CHECK_OFFSET(ShopMain, row_pool_count, 0x25C);
IOH_CHECK_OFFSET(ShopMain, entry_table, 0x264);
IOH_CHECK_OFFSET(ShopMain, selected_stock_index, 0x29C);
IOH_CHECK_OFFSET(ShopMain, enlarge_row_count, 0x2BC);
IOH_CHECK_OFFSET(ShopMain, enlarge_rows, 0x2C0);
IOH_CHECK_OFFSET(ShopMain, saved_mode, 0x2EC);
IOH_CHECK_SIZE(ShopStockEntry, 0x30);

#endif
