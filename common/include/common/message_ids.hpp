/* message_ids.hpp: the message banks game code names (the text archive, rom/mes/MessageData*.bin)
 * and the entries it uses by number; a short entry (a label or title) shows its US text, a longer
 * one is cited by its bank and entry. */
#ifndef IOH_MESSAGE_IDS_HPP
#define IOH_MESSAGE_IDS_HPP

enum MessageBank {
    /* the calendar's day texts: 0..21 the festivals (festival_resolve), then the personal days */
    MSG_BANK_CALENDAR = 0x7,
    /* the animals' show classes, "Master Class Chicken" .. */
    MSG_BANK_ANIMAL_CLASSES = 0x4f,
    /* the diary's save / load menu */
    MSG_BANK_DIARY = 0x54,
    /* the choice words, "Yes" / "No" .. */
    MSG_BANK_CHOICES = 0x55,
    /* the staff roll, one entry a line */
    MSG_BANK_STAFF_ROLL = 0x56,
    /* the events' titles, entries 392..866 */
    MSG_BANK_EVENT_TITLES = 0x58,
    /* the residents' profiles, entry = resident index - 1 */
    MSG_BANK_INHABITANT_PROFILES = 0x5a,
    /* the items' names and descriptions, entry = ItemId */
    MSG_BANK_ITEMS = 0x5b,
    /* the build and upgrade orders and their costs */
    MSG_BANK_UPGRADES = 0x5c,
    /* Charlie's lines (a merchant's son, Eliza's friend) and the Wonderful counter's */
    MSG_BANK_CHARLIE = 0x5f,
    /* the field's messages (what the player cannot do now), the rucksack's and the kitchen's */
    MSG_BANK_FIELD = 0x72,
    /* the phone's Wi-Fi menu: rankings, the friend roster, the friend-code exchange */
    MSG_BANK_WIFI_MENU = 0x7d,
    /* the Nintendo Wi-Fi Connection messages */
    MSG_BANK_WFC = 0x7e,
    /* short labels: rancher titles, title words, names, captions, crops */
    MSG_BANK_LABELS = 0x7f,
    /* the Brush's: why an animal cannot be brushed */
    MSG_BANK_BRUSH = 0x0,
    /* the Clippers': why a sheep cannot be shorn */
    MSG_BANK_SHEAR = 0x1,
    /* leading an animal: where it cannot go, and when it will not */
    MSG_BANK_ANIMAL_MOVE = 0x2,
    /* the Animal Medicine's */
    MSG_BANK_ANIMAL_MEDICINE = 0x3,
    /* the Milker's: why a cow cannot be milked */
    MSG_BANK_MILK = 0x4,
    /* the Miracle Potions': the pregnancy, or why not */
    MSG_BANK_MIRACLE_POTION = 0x5,
    /* how an animal the player talks to is feeling */
    MSG_BANK_ANIMAL_MOOD = 0x6,
    /* the developers' talk test, in Japanese: friendship readouts, "no free message" */
    MSG_BANK_DEBUG_TALK = 0x4e,
    /* lines of scenes that are in no inhabitant's bank: the telephone, a wedding's words, the
     * opening's crew
     */
    MSG_BANK_SCENES = 0x50,
    /* the Teleport Stone's: its prompt and the areas */
    MSG_BANK_TELEPORT = 0x51,
    /* Noe's help: the prompt and the topics */
    MSG_BANK_NOE_HELP = 0x57,
    /* the animal festivals' other entrants: their towns and their names */
    MSG_BANK_FESTIVAL_ENTRANTS = 0x59,
    /* the game-show demo's, in Japanese */
    MSG_BANK_SHOW_DEMO = 0x7c,

    /* the inhabitants' own lines, a bank each (SCRIPT_CMD_NPC_MESSAGE_BANK gives an inhabitant's)
     */
    MSG_BANK_MEGAN = 0x8,
    MSG_BANK_TINA = 0x9,
    MSG_BANK_RAQUEL = 0xa,
    MSG_BANK_SACHI = 0xb,
    MSG_BANK_AMY = 0xc,
    MSG_BANK_TESS = 0xd,
    MSG_BANK_REBECCA = 0xe,
    MSG_BANK_EMMA = 0xf,
    MSG_BANK_KELLY = 0x10,
    MSG_BANK_ROSS = 0x11,
    MSG_BANK_JEAN = 0x12,
    MSG_BANK_RITA = 0x13,
    MSG_BANK_DARIA = 0x14,
    MSG_BANK_BROOK = 0x15,
    MSG_BANK_KALEB = 0x16,
    MSG_BANK_SHANE = 0x17,
    MSG_BANK_TYLER = 0x18,
    MSG_BANK_YOSHI = 0x19,
    MSG_BANK_IKU = 0x1a,
    MSG_BANK_KENT = 0x1b,
    MSG_BANK_HARVEY = 0x1c,
    MSG_BANK_NOE = 0x1d,
    MSG_BANK_NEIL = 0x1e,
    MSG_BANK_EARL = 0x1f,
    MSG_BANK_ROCK = 0x20,
    MSG_BANK_BEN = 0x21,
    MSG_BANK_KALEN = 0x22,
    MSG_BANK_MANFRED = 0x23,
    MSG_BANK_LUKE = 0x24,
    MSG_BANK_TAKA = 0x25,
    MSG_BANK_LLOYD = 0x26,
    MSG_BANK_DANIEL = 0x27,
    MSG_BANK_LOGAN = 0x28,
    MSG_BANK_JAKE = 0x29,
    MSG_BANK_HIRO = 0x2a,
    MSG_BANK_BRENT = 0x2b,
    MSG_BANK_GAIL = 0x2c,
    MSG_BANK_NIMA = 0x2d,
    MSG_BANK_JOSHUA = 0x2e,
    MSG_BANK_DOMINIC = 0x2f,
    MSG_BANK_ROB = 0x30,
    MSG_BANK_JAMES = 0x31,
    MSG_BANK_SEAN = 0x32,
    MSG_BANK_LANCE = 0x33,
    MSG_BANK_GERALD = 0x34,
    MSG_BANK_JON = 0x35,
    MSG_BANK_KNOX = 0x36,
    MSG_BANK_PHILIP = 0x37,
    MSG_BANK_BLAIR = 0x38,
    MSG_BANK_MADELYNN = 0x39,
    MSG_BANK_NICOLE = 0x3a,
    MSG_BANK_MOIRA = 0x3b,
    MSG_BANK_ANABELLE = 0x3c,
    MSG_BANK_WINONA = 0x3d,
    MSG_BANK_THELMA = 0x3e,
    MSG_BANK_BEA = 0x3f,
    MSG_BANK_KIPP = 0x40,
    MSG_BANK_BUCK = 0x41,
    MSG_BANK_WAYNE = 0x42,
    MSG_BANK_ELISON = 0x43,
    MSG_BANK_FRED = 0x44,
    MSG_BANK_KEVIN = 0x45,
    MSG_BANK_GRAHAM = 0x46,
    MSG_BANK_MARISA = 0x47,
    MSG_BANK_VANESSA = 0x48,
    MSG_BANK_ROBIN = 0x49,
    MSG_BANK_HAZEL = 0x4a,
    MSG_BANK_TONYA = 0x4b,
    MSG_BANK_TERESA = 0x4c,
    MSG_BANK_AIYLEE = 0x4d,
    MSG_BANK_ALISA = 0x5d,
    MSG_BANK_SABRINA = 0x5e,
    MSG_BANK_CHEN = 0x60,
    MSG_BANK_CHILD_A = 0x61,
    MSG_BANK_CHILD_B = 0x62,
    MSG_BANK_CLIFF = 0x63,
    MSG_BANK_DENNY = 0x64,
    MSG_BANK_REGIS = 0x65,
    MSG_BANK_DR_TRENT = 0x66,
    MSG_BANK_ELIZA = 0x67,
    MSG_BANK_ELLIOT = 0x68,
    MSG_BANK_FELICIA = 0x69,
    MSG_BANK_HARVEST_GODDESS = 0x6a,
    MSG_BANK_GANNON = 0x6b,
    MSG_BANK_JULIA = 0x6c,
    MSG_BANK_KAREN = 0x6d,
    MSG_BANK_LANNA = 0x6e,
    MSG_BANK_MIRABELLE = 0x6f,
    MSG_BANK_NATALIE = 0x70,
    MSG_BANK_PIERRE = 0x71,
    MSG_BANK_MARK = 0x73,
    MSG_BANK_CHELSEA = 0x74,
    MSG_BANK_POPURI = 0x75,
    MSG_BANK_NATHAN = 0x76,
    MSG_BANK_SHEA = 0x77,
    MSG_BANK_TARO = 0x78,
    MSG_BANK_VAUGHN = 0x79,
    MSG_BANK_WADA = 0x7a,
    MSG_BANK_WITCH_PRINCESS = 0x7b,
};

/* bank 0x7 (MSG_BANK_CALENDAR) */
enum CalendarMessageId {
    MSG_CALENDAR_INHABITANT_BIRTHDAY = 0x16,
    MSG_CALENDAR_ANNIVERSARY_M = 0x17,
    MSG_CALENDAR_ANNIVERSARY_W = 0x18,
    MSG_CALENDAR_NO_EVENTS = 0x19,
    MSG_CALENDAR_FAMILY_BIRTHDAY = 0x1a,
};

/* bank 0x54 (MSG_BANK_DIARY) */
enum DiaryMessageId {
    MSG_DIARY_SAVE_OR_LOAD = 0x0,
    /* "Save" */
    MSG_DIARY_SAVE = 0x1,
    /* "Load" */
    MSG_DIARY_LOAD = 0x2,
    /* "Go Back" */
    MSG_DIARY_GO_BACK = 0x3,
    MSG_DIARY_OVERWRITE = 0xa,
    /* "Saving" */
    MSG_DIARY_SAVING = 0xd,
    /* "Saved" */
    MSG_DIARY_SAVED = 0xe,
    MSG_DIARY_SAVE_FAILED = 0xf,
    MSG_DIARY_SELECT_GAME_TO_LOAD = 0x14,
    MSG_DIARY_LOAD_THIS_GAME = 0x15,
    /* "Loading" */
    MSG_DIARY_LOADING = 0x16,
    /* "Loaded" */
    MSG_DIARY_LOADED = 0x17,
    MSG_DIARY_LOAD_FAILED = 0x18,
    MSG_DIARY_WHICH_FILE = 0x19,
    MSG_DIARY_USE_THIS_FILE = 0x1a,
};

/* bank 0x55 (MSG_BANK_CHOICES) */
enum ChoicesMessageId {
    /* "Yes" */
    MSG_CHOICE_YES = 0x0,
    /* "No" */
    MSG_CHOICE_NO = 0x1,
};

/* bank 0x5f (MSG_BANK_CHARLIE) */
enum CharlieMessageId {
    MSG_CHARLIE_WHICH_WONDERFUL = 0x3f6,
    MSG_CHARLIE_CANNOT_EQUIP_THIS = 0x3f7,
    MSG_CHARLIE_NOT_A_WONDERFUL = 0x3fc,
    MSG_CHARLIE_WONT_GET_ANYWHERE = 0x3fd,
    MSG_CHARLIE_EQUIP_WONDERFUL_PROMPT = 0x3fe,
    MSG_CHARLIE_TOOL_HOLDS_NO_MORE = 0x3ff,
    MSG_CHARLIE_CANNOT_REMOVE_NOW = 0x400,
    MSG_CHARLIE_REMOVE_WONDERFUL_PROMPT = 0x401,
    MSG_CHARLIE_REMOVE_RUCKSACK_FULL = 0x402,
    MSG_CHARLIE_NEED_ANYTHING_ELSE = 0x40d,
};

/* bank 0x5c (MSG_BANK_UPGRADES) */
enum UpgradesMessageId {
    MSG_UPGRADE_MEDIUM_RUCKSACK = 0x0,
    MSG_UPGRADE_BIG_RUCKSACK = 0x1,
    MSG_UPGRADE_TOOL_BOX = 0x2,
    MSG_UPGRADE_BEAUTY_BOX = 0x3,
    MSG_UPGRADE_REFRIGERATOR = 0x4,
    MSG_UPGRADE_CABINET = 0x5,
    MSG_UPGRADE_KITCHEN = 0x6,
    MSG_UPGRADE_WIFES_BED = 0x7,
    MSG_UPGRADE_HUSBANDS_BED = 0x8,
    MSG_UPGRADE_CHILDS_BED = 0x9,
    MSG_UPGRADE_HOUSE_1 = 0x64,
    MSG_UPGRADE_HOUSE_2 = 0x65,
    MSG_UPGRADE_HOUSE_3 = 0x66,
    MSG_UPGRADE_BATH = 0x67,
    MSG_UPGRADE_RESTROOM = 0x68,
    MSG_UPGRADE_COOP_BUILD = 0x6e,
    MSG_UPGRADE_COOP_1 = 0x6f,
    MSG_UPGRADE_COOP_2 = 0x70,
    MSG_UPGRADE_COOP_FEEDER = 0x71,
    MSG_UPGRADE_COOP_INCUBATOR = 0x72,
    MSG_UPGRADE_COOP_DISPENSER_1 = 0x73,
    MSG_UPGRADE_COOP_DISPENSER_2 = 0x74,
    MSG_UPGRADE_COOP_SHIPPING_BIN = 0x75,
    MSG_UPGRADE_BARN_BUILD = 0x78,
    MSG_UPGRADE_BARN_1 = 0x79,
    MSG_UPGRADE_BARN_2 = 0x7a,
    MSG_UPGRADE_BARN_FEEDER = 0x7b,
    MSG_UPGRADE_BARN_BIRTHING_PEN = 0x7c,
    MSG_UPGRADE_BARN_DISPENSER_1 = 0x7d,
    MSG_UPGRADE_BARN_DISPENSER_2 = 0x7e,
    MSG_UPGRADE_BARN_SHIPPING_BIN = 0x7f,
    MSG_UPGRADE_STABLE_DISPENSER_1 = 0x82,
    MSG_UPGRADE_STABLE_DISPENSER_2 = 0x83,
    MSG_UPGRADE_SUPPLY_SHED_CAPACITY = 0x8c,
    MSG_UPGRADE_SUPPLY_SHED_MATERIAL_STONE = 0x8d,
    MSG_UPGRADE_SUPPLY_SHED_GOLD_LUMBER = 0x8e,
    MSG_UPGRADE_MAKER_SHED_BUILD = 0x96,
    MSG_UPGRADE_MAKER_SHED_1 = 0x97,
    MSG_UPGRADE_MAKER_SHED_SHIPPING_BIN = 0x98,
    MSG_UPGRADE_GREENHOUSE_BUILD = 0xa0,
    MSG_UPGRADE_GREENHOUSE_1 = 0xa1,
    MSG_UPGRADE_GREENHOUSE_SHIPPING_BIN = 0xa2,
    MSG_UPGRADE_GREENHOUSE_WATER_SPIGOT = 0xa3,
    MSG_UPGRADE_STORAGE_1_LUMBER = 0xaa,
    MSG_UPGRADE_STORAGE_1_MATERIAL_STONE = 0xab,
    MSG_UPGRADE_STORAGE_1_GOLD_LUMBER = 0xac,
    MSG_UPGRADE_STORAGE_1_MYTHIC_STONE = 0xad,
    MSG_UPGRADE_STORAGE_2_LUMBER = 0xae,
    MSG_UPGRADE_STORAGE_2_MATERIAL_STONE = 0xaf,
    MSG_UPGRADE_STORAGE_2_GOLD_LUMBER = 0xb0,
    MSG_UPGRADE_STORAGE_2_MYTHIC_STONE = 0xb1,
    MSG_UPGRADE_STORAGE_3_LUMBER = 0xb2,
    MSG_UPGRADE_STORAGE_3_MATERIAL_STONE = 0xb3,
    MSG_UPGRADE_STORAGE_3_GOLD_LUMBER = 0xb4,
    MSG_UPGRADE_STORAGE_3_MYTHIC_STONE = 0xb5,
    MSG_UPGRADE_MAYONNAISE_MAKER = 0xbe,
    MSG_UPGRADE_CHEESE_MAKER = 0xbf,
    MSG_UPGRADE_YOGURT_MAKER = 0xc0,
    MSG_UPGRADE_BUTTER_MAKER = 0xc1,
    MSG_UPGRADE_YARN_MAKER = 0xc2,
    MSG_UPGRADE_SEED_MAKER = 0xc3,
    MSG_UPGRADE_THRESHER = 0xc4,
    MSG_UPGRADE_FLOUR_MILL = 0xc5,
    MSG_UPGRADE_QUALITY_IMPROVER = 0xc6,
    MSG_UPGRADE_BRIDGE_FOREST = 0xc8,
    MSG_UPGRADE_BRIDGE_MEADOW = 0xc9,
    MSG_UPGRADE_BRIDGE_JUNGLE = 0xca,
    MSG_UPGRADE_ROAD_RANCH = 0xcb,
    MSG_UPGRADE_ROAD_WEST_TOWN = 0xcc,
    MSG_UPGRADE_ROAD_BEACH = 0xcd,
    MSG_UPGRADE_ROAD_REGIS = 0xce,
    MSG_UPGRADE_ROAD_PIERRE_INN = 0xcf,
    MSG_UPGRADE_ROAD_INN = 0xd0,
    MSG_UPGRADE_ROAD_CAFE_DINER = 0xd1,
    MSG_UPGRADE_ROAD_MEADOW = 0xd2,
    /* "Change Material" */
    MSG_UPGRADE_CHANGE_MATERIAL = 0xfa,
    MSG_UPGRADE_CHANGE_MATERIAL_LEVEL_0_LUMBER = 0xfb,
    MSG_UPGRADE_CHANGE_MATERIAL_LEVEL_0_MATERIAL_STONE = 0xfc,
    MSG_UPGRADE_CHANGE_MATERIAL_LEVEL_0_GOLD_LUMBER = 0xfd,
    MSG_UPGRADE_CHANGE_MATERIAL_LEVEL_0_MYTHIC_STONE = 0xfe,
    MSG_UPGRADE_CHANGE_MATERIAL_LEVEL_1_LUMBER = 0xff,
    MSG_UPGRADE_CHANGE_MATERIAL_LEVEL_1_MATERIAL_STONE = 0x100,
    MSG_UPGRADE_CHANGE_MATERIAL_LEVEL_1_GOLD_LUMBER = 0x101,
    MSG_UPGRADE_CHANGE_MATERIAL_LEVEL_1_MYTHIC_STONE = 0x102,
    MSG_UPGRADE_CHANGE_MATERIAL_LEVEL_2_LUMBER = 0x103,
    MSG_UPGRADE_CHANGE_MATERIAL_LEVEL_2_MATERIAL_STONE = 0x104,
    MSG_UPGRADE_CHANGE_MATERIAL_LEVEL_2_GOLD_LUMBER = 0x105,
    MSG_UPGRADE_CHANGE_MATERIAL_LEVEL_2_MYTHIC_STONE = 0x106,
    MSG_UPGRADE_CHANGE_MATERIAL_LEVEL_3_LUMBER = 0x107,
    MSG_UPGRADE_CHANGE_MATERIAL_LEVEL_3_MATERIAL_STONE = 0x108,
    MSG_UPGRADE_CHANGE_MATERIAL_LEVEL_3_GOLD_LUMBER = 0x109,
    MSG_UPGRADE_CHANGE_MATERIAL_LEVEL_3_MYTHIC_STONE = 0x10a,
    MSG_UPGRADE_WATER = 0x12c,
    MSG_UPGRADE_BUY_CHICKEN = 0x190,
    MSG_UPGRADE_SELL_CHICKEN = 0x191,
    MSG_UPGRADE_BUY_COW = 0x192,
    MSG_UPGRADE_SELL_COW = 0x193,
    MSG_UPGRADE_BUY_SHEEP = 0x194,
    MSG_UPGRADE_SELL_SHEEP = 0x195,
};

/* bank 0x72 (MSG_BANK_FIELD) */
enum FieldMessageId {
    MSG_FIELD_CANNOT_MOVE_NOW = 0x0,
    MSG_FIELD_CANNOT_MOVE_HERE = 0x1,
    MSG_FIELD_NO_DIARY_WHILE_CARRYING = 0x8,
    MSG_FIELD_IMPROVER_RUCKSACK_FULL = 0x384,
    MSG_FIELD_IMPROVER_SLOTS_FULL = 0x385,
    MSG_FIELD_NOT_FOR_IMPROVER = 0x386,
    MSG_FIELD_IMPROVER_CANNOT_MOVE = 0x387,
    MSG_FIELD_CANNOT_PICK_UP_FULL = 0x388,
    MSG_FIELD_CANNOT_HARVEST_FULL = 0x389,
    MSG_FIELD_NOT_EDIBLE = 0x578,
    MSG_FIELD_CHOOSE_FOOD_FIRST = 0x579,
    MSG_FIELD_CANNOT_DISCARD = 0x57a,
    MSG_FIELD_CHOOSE_DISCARD_FIRST = 0x57b,
    MSG_FIELD_NO_ROOM_IN_RUCKSACK = 0x5dc,
    /* + the box's offset (BoxTrunkStorage::box_message_id): tool box, cabinet, refrigerator, beauty
     * box */
    MSG_FIELD_NO_ROOM_IN_BOX = 0x5dd,
    MSG_FIELD_NOT_FOR_RUCKSACK = 0x5e1,
    /* + the box's offset, as MSG_FIELD_NO_ROOM_IN_BOX */
    MSG_FIELD_NOT_FOR_BOX = 0x5e2,
    MSG_FIELD_CANNOT_PUT_HERE = 0x5e6,
    MSG_FIELD_EQUIP_SLOTS_FULL = 0x5e7,
    MSG_FIELD_RUCKSACK_FULL_FODDER = 0x2328,
    MSG_FIELD_REAP_NEEDS_CHARGE = 0x2329,
    MSG_FIELD_RUCKSACK_FULL_RICE = 0x232a,
    MSG_FIELD_RUCKSACK_FULL_WHEAT = 0x232b,
    MSG_FIELD_RUCKSACK_FULL_SOYBEANS = 0x232c,
    MSG_FIELD_RUCKSACK_FULL_BUCKWHEAT = 0x232d,
    MSG_FIELD_REAP_NEEDS_YELLOW_SICKLE = 0x232e,
    MSG_FIELD_RUCKSACK_FULL_STONE = 0x2331,
    MSG_FIELD_RUCKSACK_FULL_LUMBER = 0x2332,
    MSG_FIELD_RUCKSACK_FULL_CARRY = 0x2333,
    MSG_FIELD_COOK_PROMPT = 0x642,
    MSG_FIELD_COOK_BEST = 0x643,
    MSG_FIELD_COOK_BASIC = 0x644,
    MSG_FIELD_COOK_ALTER = 0x645,
    MSG_FIELD_COOK_QUIT = 0x646,
    MSG_FIELD_COOK_HIGH_QUALITY = 0x647,
    MSG_FIELD_COOK_BIG = 0x648,
    MSG_FIELD_COOK_FRESH = 0x649,
    MSG_FIELD_COOK_RANDOM = 0x64a,
    MSG_FIELD_COOK_ALTER_QUIT = 0x64b,
    MSG_FIELD_COOK_SHORT_OF_INGREDIENTS = 0x64c,
    MSG_FIELD_COOK_CONFIRM = 0x64e,
    MSG_FIELD_COOK_MADE = 0x64f,
    MSG_FIELD_COOK_WRITE_RECIPE = 0x650,
    MSG_FIELD_COOK_OVERWRITE_PROMPT = 0x651,
    MSG_FIELD_COOK_OVERWRITE = 0x652,
    MSG_FIELD_COOK_KEEP_RECIPE = 0x653,
    MSG_FIELD_COOK_RECIPE_FULL = 0x654,
    MSG_FIELD_COOK_NO_INGREDIENTS = 0x655,
    MSG_FIELD_COOK_COMPARED = 0x656,
    /* + comparison: -1 "more", 0 "equal", 1 "less"; the first: "equal" */
    MSG_FIELD_COOK_EQUAL = 0x658,
    MSG_FIELD_COOK_NOT_AN_INGREDIENT = 0x65a,
    MSG_FIELD_CANNOT_DISCARD_IN_TUTORIAL = 0x1f4a,
};

/* bank 0x7d (MSG_BANK_WIFI_MENU) */
enum WifiMenuMessageId {
    /* + the ranking's label index (RecordsObject::stat_label_index); the first: "Rancher Title
     * Rank"
     */
    MSG_WIFI_RANKING_TITLES = 0x0,
    /* + the ranking's label index */
    MSG_WIFI_RANKING_DESCRIPTIONS = 0x64,
    /* + item: register / update, submit, explanation, view, go back; the first: "Register/Update
     * Rankings"
     */
    MSG_WIFI_RANKING_MENU = 0xcd,
    MSG_WIFI_RANKING_INFO_CURRENT = 0xd2,
    MSG_WIFI_RANKING_NOT_REGISTERED = 0xd3,
    MSG_WIFI_RANKING_REGISTERED = 0xd4,
    MSG_WIFI_RANKING_REGISTER_PROMPT = 0xd9,
    MSG_WIFI_RANKING_REGISTRATION_COMPLETE = 0xda,
    MSG_WIFI_ROSTER_FULL = 0xe6,
    MSG_WIFI_WIRELESS_PROMPT = 0xe7,
    MSG_WIFI_EXCHANGE_COMMUNICATING = 0xe8,
    MSG_WIFI_EXCHANGE_PROMPT = 0xe9,
    MSG_WIFI_EXCHANGE_CONFIRMING = 0xea,
    MSG_WIFI_EXCHANGE_DONE = 0xeb,
    MSG_WIFI_EXCHANGE_REGISTRATION_FAILED = 0xec,
    MSG_WIFI_EXCHANGE_CANCELED = 0xed,
    MSG_WIFI_EXCHANGE_FAILED = 0xee,
    MSG_WIFI_EXCHANGE_WAITING = 0xef,
    MSG_WIFI_EXCHANGE_SEARCHING = 0xf0,
    /* + page: 12 pages */
    MSG_WIFI_RANKING_EXPLANATION = 0x12c,
};

/* bank 0x7e (MSG_BANK_WFC) */
enum WfcMessageId {
    MSG_WFC_USER_INFO_ERASED = 0x1,
    MSG_WFC_CONNECT_PROMPT = 0x2,
    MSG_WFC_SAVE_USER_INFO_PROMPT = 0x3,
    MSG_WFC_USER_INFO_SAVED = 0x4,
    MSG_WFC_USER_INFO_MISMATCH = 0x5,
    MSG_WFC_UPDATE_USER_INFO_PROMPT = 0x6,
    MSG_WFC_UPDATE_CONFIRM = 0x7,
    MSG_WFC_CONNECTING = 0x8,
    MSG_WFC_USER_NAME_REJECTED = 0x9,
    MSG_WFC_DISCONNECT_PROMPT = 0xa,
    MSG_WFC_DISCONNECTING = 0xb,
    MSG_WFC_DISCONNECTED = 0xc,
    MSG_WFC_CHANGE_NAME_PROMPT = 0x15,
    MSG_WFC_TURN_POWER_OFF = 0x16,
    MSG_WFC_SAVING = 0x19,
    MSG_WFC_WRITE_FAILED = 0x1a,
    MSG_WFC_FRIEND_CODE_CHANGED = 0x1e,
    MSG_WFC_INITIALIZE_PROMPT = 0x1f,
    MSG_WFC_UNABLE_TO_CONNECT = 0x64,
    MSG_WFC_HIGH_TRAFFIC = 0x65,
    MSG_WFC_ID_REMOVED = 0x66,
    MSG_WFC_SERVICE_DISCONTINUED = 0x67,
    MSG_WFC_ACCESS_POINT_BUSY = 0x68,
    MSG_WFC_NO_ACCESS_POINT = 0x69,
    MSG_WFC_NO_COMPATIBLE_ACCESS_POINT = 0x6a,
    MSG_WFC_USB_CONNECTOR_UNREACHABLE = 0x6b,
    MSG_WFC_CHECK_SETTINGS = 0x6c,
    MSG_WFC_NO_RESPONSE = 0x6d,
    MSG_WFC_COMMUNICATION_DISCONNECTED = 0x6e,
    MSG_WFC_COMMUNICATION_ERROR = 0x6f,
};

/* bank 0x7f (MSG_BANK_LABELS) */
enum LabelsMessageId {
    /* + the title index; the first: "Novice Rancher Lv. 1" */
    MSG_LABEL_RANCHER_TITLES = 0x0,
    /* + group * 7 + word, 5 groups of 7 words; the first: "Light" */
    MSG_LABEL_TITLE_WORDS = 0x35,
    /* "Select a dish" */
    MSG_LABEL_SELECT_DISH = 0xc9,
    MSG_LABEL_MAKE_HOW_MANY = 0xca,
    /* "No saved data" */
    MSG_LABEL_NO_SAVED_DATA = 0xcc,
    /* "Data is corrupted" */
    MSG_LABEL_DATA_CORRUPTED = 0xcd,
    /* "Name:" */
    MSG_LABEL_NAME_CAPTION = 0xce,
    /* "Nickname:" */
    MSG_LABEL_NICKNAME_CAPTION = 0xcf,
    /* "Child's Name:" */
    MSG_LABEL_CHILD_NAME_CAPTION = 0xd0,
    /* "Island Name:" */
    MSG_LABEL_ISLAND_NAME_CAPTION = 0xd1,
    /* "Ranch Name:" */
    MSG_LABEL_RANCH_NAME_CAPTION = 0xd2,
    /* "Dog Name:" */
    MSG_LABEL_DOG_NAME_CAPTION = 0xd3,
    /* "Horse Name:" */
    MSG_LABEL_HORSE_NAME_CAPTION = 0xd4,
    /* "Chick Name:" */
    MSG_LABEL_CHICK_NAME_CAPTION = 0xd5,
    /* "Chicken Name:" */
    MSG_LABEL_CHICKEN_NAME_CAPTION = 0xd6,
    /* "Calf Name:" */
    MSG_LABEL_CALF_NAME_CAPTION = 0xd7,
    /* "Cow Name:" */
    MSG_LABEL_COW_NAME_CAPTION = 0xd8,
    /* "Lamb Name:" */
    MSG_LABEL_LAMB_NAME_CAPTION = 0xd9,
    /* "Sheep Name:" */
    MSG_LABEL_SHEEP_NAME_CAPTION = 0xda,
    /* "Friend's Name:" */
    MSG_LABEL_FRIEND_NAME_CAPTION = 0xdb,
    /* "Friend's Ranch Name:" */
    MSG_LABEL_FRIEND_RANCH_NAME_CAPTION = 0xdc,
    /* + season * 5 + crop: the crops of the year, 5 for each of spring, summer, fall; the first:
     * "Turnip"
     */
    MSG_LABEL_CROPS = 0xdd,
    MSG_LABEL_READ_FAILED = 0xec,
    MSG_LABEL_CONNECTING = 0xef,
    MSG_LABEL_NO_RESPONSE = 0xf0,
    /* + note: wrong code, already registered, your own code; the first: "Wrong Friend Code" */
    MSG_LABEL_FRIEND_CODE_NOTES = 0xf1,
    MSG_LABEL_DELETE_FRIEND_PROMPT = 0xf4,
    MSG_LABEL_SAVE_FIRST_PROMPT = 0xf5,
    MSG_LABEL_AUTOSAVE_NOTICE = 0xf6,
    /* "Rankings" */
    MSG_LABEL_RANKINGS = 0xf7,
    /* "Voice Chat" */
    MSG_LABEL_VOICE_CHAT = 0xf8,
    /* "Friend Roster" */
    MSG_LABEL_FRIEND_ROSTER = 0xf9,
    /* "Exchange Friend Codes" */
    MSG_LABEL_EXCHANGE_FRIEND_CODES = 0xfa,
    /* "Quit" */
    MSG_LABEL_QUIT = 0xfb,
    MSG_LABEL_RANK_PRIZE_WON = 0xfc,
    MSG_LABEL_PRIZE_RECEIVED = 0xfd,
    MSG_LABEL_RANKINGS_CALCULATING = 0xfe,
    MSG_LABEL_RECORDS_ALREADY_SUBMITTED = 0xff,
    MSG_LABEL_SUBMITTING_RECORDS = 0x100,
    MSG_LABEL_UPDATING_RECORDS = 0x101,
    MSG_LABEL_COMMUNICATION_FAILED = 0x102,
    MSG_LABEL_COMMUNICATION_CANCELED = 0x103,
    /* "View Rankings" */
    MSG_LABEL_VIEW_RANKINGS = 0x104,
    /* "Quit Voice Chat" */
    MSG_LABEL_QUIT_VOICE_CHAT = 0x105,
    /* + NpcId: the characters' display names (npc_ids.hpp; NPC_PLAYER's is empty) */
    MSG_LABEL_NAMES = 0x106,
};

#endif
