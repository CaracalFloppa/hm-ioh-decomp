/* event_ids.hpp: a name for every scene event (FieldScene::start_event,
 * GameState::pending_event_add, the running event in DSFarmScriptPlayer::event_id). An event id is
 * a chunk of rom/script/Script.bin (docs/systems/script-vm.md). A titled event (message bank 0x58,
 * MSG_BANK_EVENT_TITLES: entry n = event n) is EVENT_<title>; a title several events share gets the
 * scene's role (the festivals: _SETUP, _CONTEST, _CEREMONY ..) or the inhabitant the event is about
 * (NpcId's English names). The doors are named by the maps' door records and where they lead, the
 * inhabitants' talk and gift events by NpcId, the rest from the code, the chunk's texts and tests
 * in the game; EVENT_UNK_<n> is a chunk nothing explains. */
#ifndef IOH_EVENT_IDS_HPP
#define IOH_EVENT_IDS_HPP

enum EventId {
    /* No event: what the target queries return when no target answers
     * (Map3d::target_event_id_at_point, target_under_screen_point, locator_event_id). */
    EVENT_NONE = -1,
    /* The doors, events 0..99: the map record SCRIPT_<n> (the map's .lot) runs event n when the
     * player or an animal touches it; the script moves the player to the next map (and on the way
     * checks for the scenes that start there). FieldScene::event_start_hook leaves the toolbar
     * alone for a door, and an animal only takes a door while its building stands
     * (is_animal_door_open). A way between two outdoor maps is EVENT_EXIT_<from>_TO_<to> (their
     * MapId names), a building's door EVENT_DOOR_<building> and its way back out _OUT. No map has a
     * record for the _UNUSED_ doors and nothing starts them: each is a stub that moves the player
     * to MAP_WEST_TOWN_AREA. */
    EVENT_EXIT_RANCH_TO_WEST_TOWN = 0x0,
    EVENT_EXIT_RANCH_TO_RICE_FIELD = 0x1,
    EVENT_EXIT_WEST_TOWN_TO_RANCH = 0x2,
    EVENT_EXIT_WEST_TOWN_TO_BEACH = 0x3,
    EVENT_EXIT_WEST_TOWN_TO_EAST_TOWN = 0x4,
    EVENT_EXIT_EAST_TOWN_TO_WEST_TOWN = 0x5,
    EVENT_EXIT_BEACH_TO_WEST_TOWN = 0x6,
    EVENT_EXIT_RICE_FIELD_TO_RANCH = 0x7,
    EVENT_EXIT_JUNGLE_TO_EAST_TOWN = 0x8,
    EVENT_EXIT_FOREST_TO_WEST_TOWN = 0x9,
    EVENT_EXIT_FOREST_TO_MOUNTAIN = 0xa,
    EVENT_EXIT_EAST_TOWN_TO_JUNGLE = 0xb,
    EVENT_EXIT_MOUNTAIN_TO_FOREST = 0xc,
    EVENT_EXIT_MOUNTAIN_TO_MOUNTAINTOP = 0xd,
    EVENT_EXIT_MOUNTAINTOP_TO_MOUNTAIN = 0xe,
    EVENT_EXIT_MEADOW_TO_EAST_TOWN = 0xf,
    EVENT_EXIT_EAST_TOWN_TO_MEADOW = 0x10,
    EVENT_EXIT_WEST_TOWN_TO_FOREST = 0x11,
    EVENT_DOOR_MINEA = 0x12, /* the mine's entrance on the mountain */
    EVENT_DOOR_UNUSED_13 = 0x13,
    EVENT_DOOR_HOUSE = 0x14, /* the player's house (the room STAT_HOUSE_SIZE picks) */
    /* the ranch's door to MAP_STABLE_ROOM; the dog and the horse go through it too
     * (AnimalActor::door_transfer) */
    EVENT_DOOR_STABLE = 0x15,
    /* open with STAT_BARN_BUILT (is_animal_door_open); AnimalActor::door_transfer's way to the
     * barn */
    EVENT_DOOR_BARN = 0x16,
    EVENT_DOOR_COOP = 0x17,       /* open with STAT_COOP_BUILT; door_transfer's way to the coop */
    EVENT_DOOR_MAKER_SHED = 0x18, /* open with STAT_MAKER_SHED_BUILT */
    EVENT_DOOR_GREENHOUSE = 0x19, /* open with STAT_GREENHOUSE_BUILT */
    EVENT_DOOR_TARO_HOUSE = 0x1a, /* MAP_TARO_HOUSE_ROOM */
    EVENT_DOOR_MIRABELLE_SHOP = 0x1b,       /* open with STAT_MIRABELLE_SHOP_STAGE */
    EVENT_DOOR_GANNON_SHOP = 0x1c,          /* open with STAT_GANNON_SHOP_STAGE */
    EVENT_DOOR_CHEN_STORE = 0x1d,           /* MAP_CHEN_SHOP_ROOM */
    EVENT_DOOR_INN = 0x1e,                  /* open with STAT_INN_STAGE */
    EVENT_DOOR_MANSION = 0x1f,              /* open with STAT_MANSION_STAGE */
    EVENT_DOOR_PIERRE_HOUSE = 0x20,         /* open with STAT_PIERRE_HOUSE_BUILT */
    EVENT_DOOR_LANNA_HOUSE = 0x21,          /* open with STAT_LANNA_HOUSE_BUILT */
    EVENT_DOOR_CAFE = 0x22,                 /* open with STAT_CAFE_STAGE */
    EVENT_DOOR_DINER = 0x23,                /* open with STAT_DINER_STAGE */
    EVENT_DOOR_HOTEL = 0x24,                /* open with STAT_HOTEL_STAGE */
    EVENT_DOOR_CHURCH = 0x25,               /* open with STAT_CHURCH_STAGE */
    EVENT_DOOR_WITCH_PRINCESS_HOUSE = 0x26, /* MAP_WITCH_ROOM */
    EVENT_DOOR_DENNY_HOUSE = 0x27,          /* open with STAT_DENNY_HOUSE_BUILT */
    /* the tent's left door (its record lies 26 units left of the other's: +x is right) */
    EVENT_DOOR_TENT_LEFT = 0x28,
    EVENT_DOOR_TENT_RIGHT = 0x29, /* the tent's right door */
    EVENT_DOOR_UNUSED_42 = 0x2a,
    EVENT_DOOR_UNUSED_43 = 0x2b,
    EVENT_DOOR_UNUSED_44 = 0x2c,
    EVENT_DOOR_UNUSED_45 = 0x2d,
    EVENT_DOOR_UNUSED_46 = 0x2e,
    EVENT_DOOR_UNUSED_47 = 0x2f,
    EVENT_DOOR_UNUSED_48 = 0x30,
    EVENT_DOOR_UNUSED_49 = 0x31,
    EVENT_DOOR_HOUSE_OUT = 0x32,
    /* AnimalActor::door_transfer sends an animal through it to the ranch */
    EVENT_DOOR_STABLE_OUT = 0x33,
    /* AnimalActor::door_transfer sends an animal through it to the ranch */
    EVENT_DOOR_BARN_OUT = 0x34,
    /* AnimalActor::door_transfer sends an animal through it to the ranch */
    EVENT_DOOR_COOP_OUT = 0x35,
    EVENT_DOOR_MAKER_SHED_OUT = 0x36,
    EVENT_DOOR_GREENHOUSE_OUT = 0x37,
    EVENT_DOOR_TARO_HOUSE_OUT = 0x38,
    EVENT_DOOR_MIRABELLE_SHOP_OUT = 0x39,
    EVENT_DOOR_GANNON_SHOP_OUT = 0x3a,
    EVENT_DOOR_CHEN_STORE_OUT = 0x3b,
    EVENT_DOOR_INN_OUT = 0x3c,
    EVENT_DOOR_INN_ROOM_A = 0x3d, /* MAP_INNAGUA01_ROOM */
    EVENT_DOOR_INN_ROOM_B = 0x3e, /* MAP_INNAGUB01_ROOM */
    EVENT_DOOR_INN_ROOM_C = 0x3f, /* MAP_INNAGUC01_ROOM (the large Inn only) */
    EVENT_DOOR_INN_ROOM_D = 0x40, /* MAP_INNAGUD01_ROOM (the large Inn only) */
    EVENT_DOOR_INN_ROOM_A_OUT = 0x41,
    EVENT_DOOR_INN_ROOM_B_OUT = 0x42,
    EVENT_DOOR_INN_ROOM_C_OUT = 0x43,
    EVENT_DOOR_INN_ROOM_D_OUT = 0x44,
    EVENT_DOOR_HOTEL_OUT = 0x45,
    EVENT_DOOR_HOTEL_ROOM_A = 0x46, /* MAP_INNBGUA_ROOM */
    EVENT_DOOR_HOTEL_ROOM_B = 0x47, /* MAP_INNBGUB_ROOM */
    EVENT_DOOR_HOTEL_ROOM_C = 0x48, /* MAP_INNBGUC_ROOM (the large Hotel only) */
    EVENT_DOOR_HOTEL_ROOM_D = 0x49, /* MAP_INNBGUD_ROOM (the large Hotel only) */
    EVENT_DOOR_HOTEL_ROOM_E = 0x4a, /* MAP_INNBGUE_ROOM (the large Hotel only) */
    EVENT_DOOR_HOTEL_ROOM_A_OUT = 0x4b,
    EVENT_DOOR_HOTEL_ROOM_B_OUT = 0x4c,
    EVENT_DOOR_HOTEL_ROOM_C_OUT = 0x4d,
    EVENT_DOOR_HOTEL_ROOM_D_OUT = 0x4e,
    EVENT_DOOR_HOTEL_ROOM_E_OUT = 0x4f,
    EVENT_DOOR_DINER_OUT = 0x50,
    EVENT_DOOR_CAFE_OUT = 0x51,
    EVENT_DOOR_LANNA_HOUSE_OUT = 0x52,
    EVENT_DOOR_PIERRE_HOUSE_OUT = 0x53,
    EVENT_DOOR_MANSION_OUT = 0x54,
    EVENT_DOOR_MANSION_UPSTAIRS = 0x55, /* MAP_RICH02_ROOM to MAP_RICHUP_ROOM */
    EVENT_DOOR_MANSION_UPSTAIRS_OUT = 0x56,
    /* back out by EVENT_DOOR_TENT_LEFT (the place it puts the player) */
    EVENT_DOOR_TENT_LEFT_OUT = 0x57,
    EVENT_DOOR_TENT_RIGHT_OUT = 0x58, /* back out by EVENT_DOOR_TENT_RIGHT */
    EVENT_DOOR_CHURCH_OUT = 0x59,
    EVENT_DOOR_WITCH_PRINCESS_HOUSE_OUT = 0x5a,
    EVENT_DOOR_DENNY_HOUSE_OUT = 0x5b,
    EVENT_DOOR_MINEA_OUT = 0x5c,
    EVENT_DOOR_MINEB_TO_MINEC = 0x5d,
    EVENT_DOOR_MINEC_TO_MINEB = 0x5e,
    EVENT_DOOR_UNUSED_95 = 0x5f,
    EVENT_DOOR_UNUSED_96 = 0x60,
    EVENT_DOOR_UNUSED_97 = 0x61,
    EVENT_DOOR_UNUSED_98 = 0x62,
    EVENT_DOOR_UNUSED_99 = 0x63,
    EVENT_DOOR_LAST = 0x63, /* the last door id */
    /* The ranch's containers and machines: the event the game runs when an item is put in (each
     * chunk's first texts, MSG_BANK_FIELD, ask whether to put the item in, throw it away, ship it
     * ..; PlayerUser::not_at_station_event keeps the menu bar still while one runs). The map
     * records' names (the .lot's developer names) say where each one stands. */
    /* "shipment": the ranch, the barns, coops, sheds and greenhouses, West Town */
    EVENT_SHIPPING_BIN = 0x6f,
    EVENT_TRASH_CAN_HOUSE = 0x75, /* "dustbox": in the player's house */
    EVENT_CHEESE_MAKER = 0x79,
    EVENT_YARN_MAKER = 0x7a,
    EVENT_MAYONNAISE_MAKER = 0x7b,
    EVENT_YOGURT_MAKER = 0x7c,
    EVENT_BUTTER_MAKER = 0x7d,
    EVENT_SEED_MAKER = 0x7e,
    EVENT_THRESHER = 0x7f,
    EVENT_FLOUR_MILL = 0x80,
    /* no texts: it opens BoxTool mode 4 (SCRIPT_CMD_SCENE_REQUEST_BEGIN, SCENE_QUALITY_IMPROVER);
     * the makers' range end in Item::land */
    EVENT_QUALITY_IMPROVER = 0x81,
    /* "dustbin": West Town, East Town and the beach; the same texts as EVENT_TRASH_CAN_HOUSE */
    EVENT_TRASH_CAN_OUTDOORS = 0x8b,
    EVENT_PET_FOOD_DISPENSER = 0x8f,
    EVENT_FODDER_DISPENSER = 0x92,
    EVENT_BIRD_FEED_DISPENSER = 0xa3,
    EVENT_SUPPLY_SHED = 0xb5, /* asks whether to store the item in the supply shed */
    /* The animal buildings' feeders, pens and incubators, and the greenhouse's sun: an item is
     * placed on one (the chunks' texts name the feeder and its food, the birthing pen, the
     * incubator, the sun's place; PlayerUser's held-item drop targets; the records feedbox_000..,
     * maternity_000.., incubator_000.., sun). */
    EVENT_PET_FEEDER_1 = 0x90,
    EVENT_PET_FEEDER_2 = 0x91,
    EVENT_FODDER_FEEDER_1 = 0x93,
    EVENT_FODDER_FEEDER_2 = 0x94,
    EVENT_FODDER_FEEDER_3 = 0x95,
    EVENT_FODDER_FEEDER_4 = 0x96,
    EVENT_FODDER_FEEDER_5 = 0x97,
    EVENT_FODDER_FEEDER_6 = 0x98,
    EVENT_FODDER_FEEDER_7 = 0x99,
    EVENT_FODDER_FEEDER_8 = 0x9a,
    EVENT_FODDER_FEEDER_9 = 0x9b,
    EVENT_FODDER_FEEDER_10 = 0x9c,
    EVENT_FODDER_FEEDER_11 = 0x9d,
    EVENT_FODDER_FEEDER_12 = 0x9e,
    EVENT_BIRTHING_PEN_1 = 0x9f,
    EVENT_BIRTHING_PEN_2 = 0xa0,
    EVENT_BIRTHING_PEN_3 = 0xa1,
    EVENT_BIRTHING_PEN_4 = 0xa2,
    EVENT_BIRD_FEEDER_1 = 0xa4,
    EVENT_BIRD_FEEDER_2 = 0xa5,
    EVENT_BIRD_FEEDER_3 = 0xa6,
    EVENT_BIRD_FEEDER_4 = 0xa7,
    EVENT_BIRD_FEEDER_5 = 0xa8,
    EVENT_BIRD_FEEDER_6 = 0xa9,
    EVENT_BIRD_FEEDER_7 = 0xaa,
    EVENT_BIRD_FEEDER_8 = 0xab,
    EVENT_BIRD_FEEDER_9 = 0xac,
    EVENT_BIRD_FEEDER_10 = 0xad,
    EVENT_BIRD_FEEDER_11 = 0xae,
    EVENT_BIRD_FEEDER_12 = 0xaf,
    EVENT_INCUBATOR_1 = 0xb0,
    EVENT_INCUBATOR_2 = 0xb1,
    EVENT_INCUBATOR_3 = 0xb2,
    EVENT_INCUBATOR_4 = 0xb3,
    EVENT_SUN_SPOT = 0xb4,
    /* The player's house: the furniture a touch opens (the map records' developer names; the screen
     * each one opens is its SCRIPT_CMD_SCENE_REQUEST_BEGIN). */
    /* "mybed": asks whether to sleep (beside it), tells how to sleep (at its end) */
    EVENT_BED = 0x70,
    EVENT_CALENDAR = 0x71,     /* "calender": SCENE_CALENDAR */
    EVENT_TOOL_BOX = 0x72,     /* "tbox": SCENE_TOOL_BOX */
    EVENT_BEAUTY_BOX = 0x73,   /* "obox": SCENE_BEAUTY_BOX */
    EVENT_TELEPHONE = 0x74,    /* "phone": refused with an item held or a full rucksack */
    EVENT_REFRIGERATOR = 0x76, /* "icebox": SCENE_REFRIGERATOR */
    EVENT_CABINET = 0x77,      /* "shelf": SCENE_CABINET */
    /* "bdoor": the bath and the restroom (STAT_BATH_OWNED, STAT_RESTROOM_OWNED) */
    EVENT_BATH_DOOR = 0x78,
    EVENT_SPOUSE_BED_INFO = 0xb8, /* "wifebed": the spouse's bed */
    EVENT_CHILD_BED_INFO = 0xb9,  /* "babybed": the child's bed */
    EVENT_KITCHEN = 0xba,         /* the kitchen's sign, then the Cook choice */
    /* The signs: touching a building or a spot shows what it is (each chunk's first text, in
     * MSG_BANK_FIELD: the building's name and use, the food a dispenser has left, the large rock's
     * hardness; a town sign is unreadable until its building stands;
     * PlayerUser::interact_event_find's touch targets). */
    EVENT_ANIMAL_BARN_INFO = 0x64,
    EVENT_FODDER_DISPENSER_INFO = 0x65,
    EVENT_CHICKEN_COOP_INFO = 0x66,
    EVENT_BIRD_FEED_DISPENSER_INFO = 0x67,
    EVENT_PET_FOOD_DISPENSER_INFO = 0x68,
    EVENT_MAKER_SHED_INFO = 0x69,
    EVENT_SUPPLY_SHED_INFO = 0x6a,
    EVENT_GREENHOUSE_INFO = 0x6b,
    EVENT_HARVEST_SPRITE_HUT_INFO = 0x6c,
    EVENT_MUSHROOM_LOGS_INFO = 0x6d,
    EVENT_WATER_INFO = 0x6e, /* the watering can's refill spot */
    /* the greenhouse's record "sign": the same text as EVENT_WATER_INFO */
    EVENT_GREENHOUSE_WATER_INFO = 0x82,
    EVENT_STABLE_DISPENSER_INFO = 0x83, /* the pet food left */
    EVENT_BARN_DISPENSER_INFO = 0x84,   /* the fodder left */
    EVENT_COOP_DISPENSER_INFO = 0x85,   /* the bird feed left */
    EVENT_INN_SIGN = 0x86,              /* West Town's sign_00 */
    EVENT_MIRABELLE_SHOP_SIGN = 0x87,   /* sign_01: the Animal Store, closed on Saturdays */
    EVENT_GANNON_SHOP_SIGN = 0x88,      /* sign_02: the Carpenter, closed on Sundays */
    EVENT_CHEN_STORE_SIGN = 0x89,       /* sign_03: closed on Fridays */
    EVENT_TARO_HOUSE_SIGN = 0x8a,       /* sign_04 */
    EVENT_HOTEL_SIGN = 0x8c,            /* East Town's sign_00 */
    EVENT_DINER_SIGN = 0x8d,            /* sign_01 */
    EVENT_CAFE_SIGN = 0x8e,             /* sign_02 */
    EVENT_STABLE_INFO = 0xbb,
    EVENT_LARGE_ROCK_RANCH = 0xbc, /* "bigrock" on the ranch: a regular hammer cannot break it */
    EVENT_RICE_PADDY_INFO = 0xbd,
    EVENT_LARGE_ROCK_TOWN = 0xbe, /* "bigrock" in West Town: its text calls it unbreakable */
    /* The field's other touch targets. */
    /* "fairy" on the ranch: NPC_NOE's help topics (message bank 87) */
    EVENT_NOE_HELP = 0xb6,
    /* "norirock" on the beach: picks seaweed once a day (STAT_SEAWEED_TODAY) */
    EVENT_SEAWEED_ROCK = 0xb7,
    /* The inhabitants' talk events, EVENT_TALK_BASE + the inhabitant's NpcId
     * (InhabitantManager::touch_update). NPC_PLAYER's slot, the first, is the Forest spring's. */
    /* an item thrown into the spring (Item::land, the target under the item): Script.bin 191 takes
     * the held item (SCRIPT_CMD_TOOL_USE_UP) and plays the Harvest Goddess's reaction to it
     * (SCRIPT_CMD_NPC_ITEM_REACTION, NPC_HARVEST_GODDESS; her replies are message bank 106) */
    EVENT_GODDESS_OFFERING = 0xbf,
    EVENT_TALK_MARK = 0xc0,
    EVENT_TALK_CHELSEA = 0xc1,
    EVENT_TALK_VAUGHN = 0xc2,
    EVENT_TALK_ELLIOT = 0xc3,
    EVENT_TALK_DENNY = 0xc4,
    EVENT_TALK_SHEA = 0xc5,
    EVENT_TALK_PIERRE = 0xc6,
    EVENT_TALK_JULIA = 0xc7,
    EVENT_TALK_NATALIE = 0xc8,
    EVENT_TALK_LANNA = 0xc9,
    EVENT_TALK_SABRINA = 0xca,
    EVENT_TALK_WITCH_PRINCESS = 0xcb,
    EVENT_TALK_CHILD_A = 0xcc,
    EVENT_TALK_CHILD_B = 0xcd,
    EVENT_TALK_KAREN = 0xce,
    EVENT_TALK_POPURI = 0xcf,
    EVENT_TALK_DR_TRENT = 0xd0,
    EVENT_TALK_CLIFF = 0xd1,
    EVENT_TALK_CHEN = 0xd2,
    EVENT_TALK_CHARLIE = 0xd3,
    EVENT_TALK_FELICIA = 0xd4,
    EVENT_TALK_TARO = 0xd5,
    EVENT_TALK_GANNON = 0xd6,
    EVENT_TALK_ELIZA = 0xd7,
    EVENT_TALK_NATHAN = 0xd8,
    EVENT_TALK_ALISA = 0xd9,
    EVENT_TALK_MIRABELLE = 0xda,
    EVENT_TALK_REGIS = 0xdb,
    EVENT_TALK_WADA = 0xdc,
    EVENT_TALK_HARVEST_GODDESS = 0xdd,
    EVENT_TALK_NOE = 0xde,
    EVENT_TALK_NEIL = 0xdf,
    EVENT_TALK_EARL = 0xe0,
    EVENT_TALK_ROCK = 0xe1,
    EVENT_TALK_BEN = 0xe2,
    EVENT_TALK_KALEN = 0xe3,
    EVENT_TALK_MANFRED = 0xe4,
    EVENT_TALK_KIPP = 0xe5,
    EVENT_TALK_BUCK = 0xe6,
    EVENT_TALK_WAYNE = 0xe7,
    EVENT_TALK_ELISON = 0xe8,
    EVENT_TALK_FRED = 0xe9,
    EVENT_TALK_KEVIN = 0xea,
    EVENT_TALK_GRAHAM = 0xeb,
    EVENT_TALK_MEGAN = 0xec,
    EVENT_TALK_TINA = 0xed,
    EVENT_TALK_RAQUEL = 0xee,
    EVENT_TALK_SACHI = 0xef,
    EVENT_TALK_AMY = 0xf0,
    EVENT_TALK_TESS = 0xf1,
    EVENT_TALK_REBECCA = 0xf2,
    EVENT_TALK_KALEB = 0xf3,
    EVENT_TALK_SHANE = 0xf4,
    EVENT_TALK_TYLER = 0xf5,
    EVENT_TALK_YOSHI = 0xf6,
    EVENT_TALK_IKU = 0xf7,
    EVENT_TALK_KENT = 0xf8,
    EVENT_TALK_HARVEY = 0xf9,
    EVENT_TALK_BRENT = 0xfa,
    EVENT_TALK_GAIL = 0xfb,
    EVENT_TALK_NIMA = 0xfc,
    EVENT_TALK_JOSHUA = 0xfd,
    EVENT_TALK_DOMINIC = 0xfe,
    EVENT_TALK_ROB = 0xff,
    EVENT_TALK_JAMES = 0x100,
    EVENT_TALK_MARISA = 0x101,
    EVENT_TALK_VANESSA = 0x102,
    EVENT_TALK_ROBIN = 0x103,
    EVENT_TALK_HAZEL = 0x104,
    EVENT_TALK_TONYA = 0x105,
    EVENT_TALK_TERESA = 0x106,
    EVENT_TALK_AIYLEE = 0x107,
    EVENT_TALK_LUKE = 0x108,
    EVENT_TALK_TAKA = 0x109,
    EVENT_TALK_LLOYD = 0x10a,
    EVENT_TALK_DANIEL = 0x10b,
    EVENT_TALK_LOGAN = 0x10c,
    EVENT_TALK_JAKE = 0x10d,
    EVENT_TALK_HIRO = 0x10e,
    EVENT_TALK_SEAN = 0x10f,
    EVENT_TALK_LANCE = 0x110,
    EVENT_TALK_GERALD = 0x111,
    EVENT_TALK_JON = 0x112,
    EVENT_TALK_KNOX = 0x113,
    EVENT_TALK_PHILIP = 0x114,
    EVENT_TALK_BLAIR = 0x115,
    EVENT_TALK_MADELYNN = 0x116,
    EVENT_TALK_NICOLE = 0x117,
    EVENT_TALK_MOIRA = 0x118,
    EVENT_TALK_ANABELLE = 0x119,
    EVENT_TALK_WINONA = 0x11a,
    EVENT_TALK_THELMA = 0x11b,
    EVENT_TALK_BEA = 0x11c,
    EVENT_TALK_EMMA = 0x11d,
    EVENT_TALK_KELLY = 0x11e,
    EVENT_TALK_ROSS = 0x11f,
    EVENT_TALK_JEAN = 0x120,
    EVENT_TALK_RITA = 0x121,
    EVENT_TALK_DARIA = 0x122,
    EVENT_TALK_BROOK = 0x123,
    /* The inhabitants' gift reactions, EVENT_GIFT_BASE + the inhabitant's NpcId
     * (InhabitantManager::touch_update, an item held). Its NPC_PLAYER slot is NPC_BROOK's talk
     * event. */
    EVENT_GIFT_MARK = 0x124,
    EVENT_GIFT_CHELSEA = 0x125,
    EVENT_GIFT_VAUGHN = 0x126,
    EVENT_GIFT_ELLIOT = 0x127,
    EVENT_GIFT_DENNY = 0x128,
    EVENT_GIFT_SHEA = 0x129,
    EVENT_GIFT_PIERRE = 0x12a,
    EVENT_GIFT_JULIA = 0x12b,
    EVENT_GIFT_NATALIE = 0x12c,
    EVENT_GIFT_LANNA = 0x12d,
    EVENT_GIFT_SABRINA = 0x12e,
    EVENT_GIFT_WITCH_PRINCESS = 0x12f,
    EVENT_GIFT_CHILD_A = 0x130,
    EVENT_GIFT_CHILD_B = 0x131,
    EVENT_GIFT_KAREN = 0x132,
    EVENT_GIFT_POPURI = 0x133,
    EVENT_GIFT_DR_TRENT = 0x134,
    EVENT_GIFT_CLIFF = 0x135,
    EVENT_GIFT_CHEN = 0x136,
    EVENT_GIFT_CHARLIE = 0x137,
    EVENT_GIFT_FELICIA = 0x138,
    EVENT_GIFT_TARO = 0x139,
    EVENT_GIFT_GANNON = 0x13a,
    EVENT_GIFT_ELIZA = 0x13b,
    EVENT_GIFT_NATHAN = 0x13c,
    EVENT_GIFT_ALISA = 0x13d,
    EVENT_GIFT_MIRABELLE = 0x13e,
    EVENT_GIFT_REGIS = 0x13f,
    EVENT_GIFT_WADA = 0x140,
    EVENT_GIFT_HARVEST_GODDESS = 0x141,
    EVENT_GIFT_NOE = 0x142,
    EVENT_GIFT_NEIL = 0x143,
    EVENT_GIFT_EARL = 0x144,
    EVENT_GIFT_ROCK = 0x145,
    EVENT_GIFT_BEN = 0x146,
    EVENT_GIFT_KALEN = 0x147,
    EVENT_GIFT_MANFRED = 0x148,
    EVENT_GIFT_KIPP = 0x149,
    EVENT_GIFT_BUCK = 0x14a,
    EVENT_GIFT_WAYNE = 0x14b,
    EVENT_GIFT_ELISON = 0x14c,
    EVENT_GIFT_FRED = 0x14d,
    EVENT_GIFT_KEVIN = 0x14e,
    EVENT_GIFT_GRAHAM = 0x14f,
    EVENT_GIFT_MEGAN = 0x150,
    EVENT_GIFT_TINA = 0x151,
    EVENT_GIFT_RAQUEL = 0x152,
    EVENT_GIFT_SACHI = 0x153,
    EVENT_GIFT_AMY = 0x154,
    EVENT_GIFT_TESS = 0x155,
    EVENT_GIFT_REBECCA = 0x156,
    EVENT_GIFT_KALEB = 0x157,
    EVENT_GIFT_SHANE = 0x158,
    EVENT_GIFT_TYLER = 0x159,
    EVENT_GIFT_YOSHI = 0x15a,
    EVENT_GIFT_IKU = 0x15b,
    EVENT_GIFT_KENT = 0x15c,
    EVENT_GIFT_HARVEY = 0x15d,
    EVENT_GIFT_BRENT = 0x15e,
    EVENT_GIFT_GAIL = 0x15f,
    EVENT_GIFT_NIMA = 0x160,
    EVENT_GIFT_JOSHUA = 0x161,
    EVENT_GIFT_DOMINIC = 0x162,
    EVENT_GIFT_ROB = 0x163,
    EVENT_GIFT_JAMES = 0x164,
    EVENT_GIFT_MARISA = 0x165,
    EVENT_GIFT_VANESSA = 0x166,
    EVENT_GIFT_ROBIN = 0x167,
    EVENT_GIFT_HAZEL = 0x168,
    EVENT_GIFT_TONYA = 0x169,
    EVENT_GIFT_TERESA = 0x16a,
    EVENT_GIFT_AIYLEE = 0x16b,
    EVENT_GIFT_LUKE = 0x16c,
    EVENT_GIFT_TAKA = 0x16d,
    EVENT_GIFT_LLOYD = 0x16e,
    EVENT_GIFT_DANIEL = 0x16f,
    EVENT_GIFT_LOGAN = 0x170,
    EVENT_GIFT_JAKE = 0x171,
    EVENT_GIFT_HIRO = 0x172,
    EVENT_GIFT_SEAN = 0x173,
    EVENT_GIFT_LANCE = 0x174,
    EVENT_GIFT_GERALD = 0x175,
    EVENT_GIFT_JON = 0x176,
    EVENT_GIFT_KNOX = 0x177,
    EVENT_GIFT_PHILIP = 0x178,
    EVENT_GIFT_BLAIR = 0x179,
    EVENT_GIFT_MADELYNN = 0x17a,
    EVENT_GIFT_NICOLE = 0x17b,
    EVENT_GIFT_MOIRA = 0x17c,
    EVENT_GIFT_ANABELLE = 0x17d,
    EVENT_GIFT_WINONA = 0x17e,
    EVENT_GIFT_THELMA = 0x17f,
    EVENT_GIFT_BEA = 0x180,
    EVENT_GIFT_EMMA = 0x181,
    EVENT_GIFT_KELLY = 0x182,
    EVENT_GIFT_ROSS = 0x183,
    EVENT_GIFT_JEAN = 0x184,
    EVENT_GIFT_RITA = 0x185,
    EVENT_GIFT_DARIA = 0x186,
    EVENT_GIFT_BROOK = 0x187,
    /* The inhabitants' morning scenes (titled): InhabitantManager::appear_process queues an
     * inhabitant's arrival, departure or return scene instead of a plain move
     * (npc_arrival_event_ids, npc_departure_event_ids, npc_return_event_ids); the Jungle's and the
     * Forest's first visits are their doors'. */
    EVENT_A_CHURCH_ON_THE_ISLAND = 0x188,
    EVENT_THE_MINING_MAGNATE_APPEARS = 0x189,
    EVENT_THE_MERCHANT_FAMILY = 0x18a,
    EVENT_THE_ISLAND_TOURIST = 0x18b,
    EVENT_THE_WANDERING_FISHERMAN = 0x18c,
    EVENT_THE_VACATIONING_DOCTOR = 0x18d,
    EVENT_BEAUTY_AND_THE_BEAST = 0x18e,
    /* the Harvest Goddess's first meeting, started by an item thrown into the Forest's spring while
     * she is not yet met (Item::land) */
    EVENT_MYSTERY_OF_SPRING = 0x18f,
    EVENT_THE_MOUNTAIN_OF_A_MAN = 0x190,
    EVENT_NEW_NEIGHBORS = 0x191,
    EVENT_FRIENDS_OF_MINERAL_TOWN = 0x192,
    EVENT_A_POP_STAR_MAKES_HER_ENTRANCE = 0x193,
    EVENT_THE_LEGENDARY_GOURMET_FAMILY = 0x194,
    /* titled "A Kindred Spirit"; Mark's arrival (npc_arrival_event_ids) */
    EVENT_A_KINDRED_SPIRIT_MARK = 0x195,
    /* titled "A Kindred Spirit"; Chelsea's arrival (npc_arrival_event_ids) */
    EVENT_A_KINDRED_SPIRIT_CHELSEA = 0x196,
    /* the Jungle's first visit (EVENT_EXIT_EAST_TOWN_TO_JUNGLE): Manfred, its Harvest Sprite,
     * greets the player and tells of the two islanders who live there; then in their tent Shea,
     * wary of the stranger, meets the player with Wada and makes friends (STAT_MANFRED_MET) */
    EVENT_WELCOME_TO_THE_JUNGLE = 0x197,
    EVENT_THE_ANIMAL_TRADER_OF_FEW_WORDS = 0x198,
    EVENT_SOMEONE_WITCHY_THIS_WAY_COMES = 0x199,
    EVENT_GOODBYE_CHURCH_PEOPLE = 0x19a,
    EVENT_GOODBYE_REGIS_AND_SABRINA = 0x19b,
    /* unused: no script, map record or code starts it */
    EVENT_CHARLIE_AND_CHENS_LAST_EVENT = 0x19c,
    EVENT_GOODBYE_CLIFF = 0x19d,
    EVENT_GOODBYE_DENNY = 0x19e,
    EVENT_DR_TRENT_GOES_BACK_TO_WORK = 0x19f,
    EVENT_UNTIL_NEXT_TIME_FRIENDS = 0x1a0,
    EVENT_GOODBYE_LANNA = 0x1a1,
    EVENT_GOODBYE_PIERRE = 0x1a2,
    EVENT_GOODBYE_MARK = 0x1a3,
    EVENT_GOODBYE_CHELSEA = 0x1a4,
    EVENT_ALISA_AND_NATHAN_BACK_AGAIN = 0x1a5,
    EVENT_REGIS_AND_SABRINA_RETURN = 0x1a6,
    EVENT_CHARLIE_AND_CHEN_ARE_BACK = 0x1a7, /* unused: no script, map record or code starts it */
    EVENT_WELCOME_BACK_CLIFF = 0x1a8,
    EVENT_WELCOME_BACK_DENNY = 0x1a9,
    EVENT_WELCOME_BACK_DOCTOR = 0x1aa,
    EVENT_TWO_BEST_FRIENDS_BACK_AGAIN = 0x1ab,
    EVENT_WELCOME_BACK_LANNA = 0x1ac,
    EVENT_WELCOME_BACK_PIERRE = 0x1ad,
    EVENT_WELCOME_BACK_MARK = 0x1ae,
    EVENT_WELCOME_BACK_CHELSEA = 0x1af,
    /* The remodeled buildings' first visits (titled; each started by the building's door) and the
     * ranch's finished construction. */
    EVENT_REMODELED_CHURCH = 0x1b0,
    EVENT_GANNONS_HANDIWORK_AT_THE_INN = 0x1b1,
    EVENT_CHENS_REMODELED_SHOP = 0x1b2,
    EVENT_TAROS_REMODELED_HOUSE = 0x1b3,
    EVENT_ELIZA_CHECKS_IN = 0x1b4,
    EVENT_THE_REMODELED_ANIMAL_SHOP = 0x1b5,
    EVENT_REGIS_REMODELS = 0x1b6,
    EVENT_GANNON_EXPANDS_THE_DINER = 0x1b7,
    EVENT_CAFETERIA_CONSTRUCTION = 0x1b8,
    EVENT_UPGRADED_INN = 0x1b9,
    /* untitled: Gannon shows the finished building, the morning after (EVENT_DOOR_HOUSE_OUT with
     * STAT_CONSTRUCTION_PENDING 2; message bank 107) */
    EVENT_CONSTRUCTION_DONE = 0x1ba,
    /* The family events, one per spouse in the candidates' order (all titled "A Special Occasion"
     * but the child's): the birthday dinners, the child's two scenes, the weddings, the pregnancy,
     * the birth, the anniversary; and the rival couples' wedding, pregnancy, birth and return. */
    EVENT_CHILD_BIRTHDAY_SABRINA = 0x1bb,               /* titled "A Special Occasion" */
    EVENT_CHILD_BIRTHDAY_DENNY = 0x1bc,                 /* titled "A Special Occasion" */
    EVENT_CHILD_BIRTHDAY_ELLIOT = 0x1bd,                /* titled "A Special Occasion" */
    EVENT_CHILD_BIRTHDAY_JULIA = 0x1be,                 /* titled "A Special Occasion" */
    EVENT_CHILD_BIRTHDAY_LANNA = 0x1bf,                 /* titled "A Special Occasion" */
    EVENT_CHILD_BIRTHDAY_NATALIE = 0x1c0,               /* titled "A Special Occasion" */
    EVENT_CHILD_BIRTHDAY_PIERRE = 0x1c1,                /* titled "A Special Occasion" */
    EVENT_CHILD_BIRTHDAY_MARK = 0x1c2,                  /* titled "A Special Occasion" */
    EVENT_CHILD_BIRTHDAY_CHELSEA = 0x1c3,               /* titled "A Special Occasion" */
    EVENT_CHILD_BIRTHDAY_SHEA = 0x1c4,                  /* titled "A Special Occasion" */
    EVENT_CHILD_BIRTHDAY_VAUGHN = 0x1c5,                /* titled "A Special Occasion" */
    EVENT_CHILD_BIRTHDAY_WITCH_PRINCESS = 0x1c6,        /* titled "A Special Occasion" */
    EVENT_SPOUSE_BIRTHDAY_SABRINA = 0x1c7,              /* titled "A Special Occasion" */
    EVENT_SPOUSE_BIRTHDAY_DENNY = 0x1c8,                /* titled "A Special Occasion" */
    EVENT_SPOUSE_BIRTHDAY_ELLIOT = 0x1c9,               /* titled "A Special Occasion" */
    EVENT_SPOUSE_BIRTHDAY_JULIA = 0x1ca,                /* titled "A Special Occasion" */
    EVENT_SPOUSE_BIRTHDAY_LANNA = 0x1cb,                /* titled "A Special Occasion" */
    EVENT_SPOUSE_BIRTHDAY_NATALIE = 0x1cc,              /* titled "A Special Occasion" */
    EVENT_SPOUSE_BIRTHDAY_PIERRE = 0x1cd,               /* titled "A Special Occasion" */
    EVENT_SPOUSE_BIRTHDAY_MARK = 0x1ce,                 /* titled "A Special Occasion" */
    EVENT_SPOUSE_BIRTHDAY_CHELSEA = 0x1cf,              /* titled "A Special Occasion" */
    EVENT_SPOUSE_BIRTHDAY_SHEA = 0x1d0,                 /* titled "A Special Occasion" */
    EVENT_SPOUSE_BIRTHDAY_VAUGHN = 0x1d1,               /* titled "A Special Occasion" */
    EVENT_SPOUSE_BIRTHDAY_WITCH_PRINCESS = 0x1d2,       /* titled "A Special Occasion" */
    EVENT_PLAYER_BIRTHDAY_SABRINA = 0x1d3,              /* titled "A Special Occasion" */
    EVENT_PLAYER_BIRTHDAY_DENNY = 0x1d4,                /* titled "A Special Occasion" */
    EVENT_PLAYER_BIRTHDAY_ELLIOT = 0x1d5,               /* titled "A Special Occasion" */
    EVENT_PLAYER_BIRTHDAY_JULIA = 0x1d6,                /* titled "A Special Occasion" */
    EVENT_PLAYER_BIRTHDAY_LANNA = 0x1d7,                /* titled "A Special Occasion" */
    EVENT_PLAYER_BIRTHDAY_NATALIE = 0x1d8,              /* titled "A Special Occasion" */
    EVENT_PLAYER_BIRTHDAY_PIERRE = 0x1d9,               /* titled "A Special Occasion" */
    EVENT_PLAYER_BIRTHDAY_MARK = 0x1da,                 /* titled "A Special Occasion" */
    EVENT_PLAYER_BIRTHDAY_CHELSEA = 0x1db,              /* titled "A Special Occasion" */
    EVENT_PLAYER_BIRTHDAY_SHEA = 0x1dc,                 /* titled "A Special Occasion" */
    EVENT_PLAYER_BIRTHDAY_VAUGHN = 0x1dd,               /* titled "A Special Occasion" */
    EVENT_PLAYER_BIRTHDAY_WITCH_PRINCESS = 0x1de,       /* titled "A Special Occasion" */
    EVENT_FINDING_DADDY_SABRINA = 0x1df,                /* titled "Finding Daddy..." */
    EVENT_FINDING_MOMMY_DENNY = 0x1e0,                  /* titled "Finding Mommy..." */
    EVENT_FINDING_MOMMY_ELLIOT = 0x1e1,                 /* titled "Finding Mommy..." */
    EVENT_FINDING_DADDY_JULIA = 0x1e2,                  /* titled "Finding Daddy..." */
    EVENT_FINDING_DADDY_LANNA = 0x1e3,                  /* titled "Finding Daddy..." */
    EVENT_FINDING_DADDY_NATALIE = 0x1e4,                /* titled "Finding Daddy..." */
    EVENT_FINDING_MOMMY_PIERRE = 0x1e5,                 /* titled "Finding Mommy..." */
    EVENT_FINDING_MOMMY_MARK = 0x1e6,                   /* titled "Finding Mommy..." */
    EVENT_FINDING_DADDY_CHELSEA = 0x1e7,                /* titled "Finding Daddy..." */
    EVENT_FINDING_MOMMY_SHEA = 0x1e8,                   /* titled "Finding Mommy..." */
    EVENT_FINDING_MOMMY_VAUGHN = 0x1e9,                 /* titled "Finding Mommy..." */
    EVENT_FINDING_DADDY_WITCH_PRINCESS = 0x1ea,         /* titled "Finding Daddy..." */
    EVENT_SPENDING_QUALITY_TIME_SABRINA = 0x1eb,        /* titled "Spending Quality Time" */
    EVENT_SPENDING_QUALITY_TIME_DENNY = 0x1ec,          /* titled "Spending Quality Time" */
    EVENT_SPENDING_QUALITY_TIME_ELLIOT = 0x1ed,         /* titled "Spending Quality Time" */
    EVENT_SPENDING_QUALITY_TIME_JULIA = 0x1ee,          /* titled "Spending Quality Time" */
    EVENT_SPENDING_QUALITY_TIME_LANNA = 0x1ef,          /* titled "Spending Quality Time" */
    EVENT_SPENDING_QUALITY_TIME_NATALIE = 0x1f0,        /* titled "Spending Quality Time" */
    EVENT_SPENDING_QUALITY_TIME_PIERRE = 0x1f1,         /* titled "Spending Quality Time" */
    EVENT_SPENDING_QUALITY_TIME_MARK = 0x1f2,           /* titled "Spending Quality Time" */
    EVENT_SPENDING_QUALITY_TIME_CHELSEA = 0x1f3,        /* titled "Spending Quality Time" */
    EVENT_SPENDING_QUALITY_TIME_SHEA = 0x1f4,           /* titled "Spending Quality Time" */
    EVENT_SPENDING_QUALITY_TIME_VAUGHN = 0x1f5,         /* titled "Spending Quality Time" */
    EVENT_SPENDING_QUALITY_TIME_WITCH_PRINCESS = 0x1f6, /* titled "Spending Quality Time" */
    EVENT_WEDDING_SABRINA = 0x273,                      /* titled "Wedding" */
    EVENT_AFTER_THE_WEDDING_SABRINA = 0x274,            /* titled "After the Wedding..." */
    EVENT_WEDDING_DENNY = 0x275,                        /* titled "Wedding" */
    EVENT_AFTER_THE_WEDDING_DENNY = 0x276,              /* titled "After the Wedding..." */
    EVENT_WEDDING_ELLIOT = 0x277,                       /* titled "Wedding" */
    EVENT_AFTER_THE_WEDDING_ELLIOT = 0x278,             /* titled "After the Wedding..." */
    EVENT_WEDDING_JULIA = 0x279,                        /* titled "Wedding" */
    EVENT_AFTER_THE_WEDDING_JULIA = 0x27a,              /* titled "After the Wedding..." */
    EVENT_WEDDING_LANNA = 0x27b,                        /* titled "Wedding" */
    EVENT_AFTER_THE_WEDDING_LANNA = 0x27c,              /* titled "After the Wedding..." */
    EVENT_WEDDING_NATALIE = 0x27d,                      /* titled "Wedding" */
    EVENT_AFTER_THE_WEDDING_NATALIE = 0x27e,            /* titled "After the Wedding..." */
    EVENT_WEDDING_PIERRE = 0x27f,                       /* titled "Wedding" */
    EVENT_AFTER_THE_WEDDING_PIERRE = 0x280,             /* titled "After the Wedding..." */
    EVENT_WEDDING_MARK = 0x281,                         /* titled "Wedding" */
    EVENT_AFTER_THE_WEDDING_MARK = 0x282,               /* titled "After the Wedding..." */
    EVENT_WEDDING_CHELSEA = 0x283,                      /* titled "Wedding" */
    EVENT_AFTER_THE_WEDDING_CHELSEA = 0x284,            /* titled "After the Wedding..." */
    EVENT_WEDDING_SHEA = 0x285,                         /* titled "Wedding" */
    EVENT_AFTER_THE_WEDDING_SHEA = 0x286,               /* titled "After the Wedding..." */
    EVENT_WEDDING_VAUGHN = 0x287,                       /* titled "Wedding" */
    EVENT_AFTER_THE_WEDDING_VAUGHN = 0x288,             /* titled "After the Wedding..." */
    EVENT_WEDDING_WITCH_PRINCESS = 0x289,               /* titled "Wedding" */
    EVENT_AFTER_THE_WEDDING_WITCH_PRINCESS = 0x28a,     /* titled "After the Wedding..." */
    EVENT_DENNY_AND_LANNAS_WEDDING = 0x28b,
    EVENT_ELLIOT_AND_JULIAS_WEDDING = 0x28c,
    EVENT_PIERRE_AND_NATALIES_WEDDING = 0x28d,
    EVENT_VAUGHN_AND_SABRINAS_WEDDING = 0x28e,
    EVENT_THE_BIG_NEWS_SABRINA = 0x28f,        /* titled "The Big News" */
    EVENT_THE_BIG_NEWS_DENNY = 0x290,          /* titled "The Big News" */
    EVENT_THE_BIG_NEWS_ELLIOT = 0x291,         /* titled "The Big News" */
    EVENT_THE_BIG_NEWS_JULIA = 0x292,          /* titled "The Big News" */
    EVENT_THE_BIG_NEWS_LANNA = 0x293,          /* titled "The Big News" */
    EVENT_THE_BIG_NEWS_NATALIE = 0x294,        /* titled "The Big News" */
    EVENT_THE_BIG_NEWS_PIERRE = 0x295,         /* titled "The Big News" */
    EVENT_THE_BIG_NEWS_MARK = 0x296,           /* titled "The Big News" */
    EVENT_THE_BIG_NEWS_CHELSEA = 0x297,        /* titled "The Big News" */
    EVENT_THE_BIG_NEWS_SHEA = 0x298,           /* titled "The Big News" */
    EVENT_THE_BIG_NEWS_VAUGHN = 0x299,         /* titled "The Big News" */
    EVENT_THE_BIG_NEWS_WITCH_PRINCESS = 0x29a, /* titled "The Big News" */
    EVENT_THE_BIG_NEWS_DENNY_LANNA = 0x29b,    /* titled "The Big News" */
    EVENT_THE_BIG_NEWS_ELLIOT_JULIA = 0x29c,   /* titled "The Big News" */
    EVENT_THE_BIG_NEWS_PIERRE_NATALIE = 0x29d, /* titled "The Big News" */
    EVENT_THE_BIG_NEWS_VAUGHN_SABRINA = 0x29e, /* titled "The Big News" */
    EVENT_NEW_FAMILY_SABRINA = 0x29f,          /* titled "New Family" */
    EVENT_NEW_FAMILY_DENNY = 0x2a0,            /* titled "New Family" */
    EVENT_NEW_FAMILY_ELLIOT = 0x2a1,           /* titled "New Family" */
    EVENT_NEW_FAMILY_JULIA = 0x2a2,            /* titled "New Family" */
    EVENT_NEW_FAMILY_LANNA = 0x2a3,            /* titled "New Family" */
    EVENT_NEW_FAMILY_NATALIE = 0x2a4,          /* titled "New Family" */
    EVENT_NEW_FAMILY_PIERRE = 0x2a5,           /* titled "New Family" */
    EVENT_NEW_FAMILY_MARK = 0x2a6,             /* titled "New Family" */
    EVENT_NEW_FAMILY_CHELSEA = 0x2a7,          /* titled "New Family" */
    EVENT_NEW_FAMILY_SHEA = 0x2a8,             /* titled "New Family" */
    EVENT_NEW_FAMILY_VAUGHN = 0x2a9,           /* titled "New Family" */
    EVENT_NEW_FAMILY_WITCH_PRINCESS = 0x2aa,   /* titled "New Family" */
    EVENT_GOOD_LUCK_LANNA = 0x2ab,
    EVENT_GOOD_LUCK_JULIA = 0x2ac,
    EVENT_GOOD_LUCK_NATALIE = 0x2ad,
    EVENT_GOOD_LUCK_SABRINA = 0x2ae,
    EVENT_VAUGHN_SABRINA_BACK_AGAIN = 0x2af,
    EVENT_ELLIOT_JULIA_BACK_AGAIN = 0x2b0,
    EVENT_DENNY_LANNA_BACK_AGAIN = 0x2b1,
    EVENT_PIERRE_NATALIE_BACK_AGAIN = 0x2b2,
    EVENT_ANNIVERSARY_SABRINA = 0x2b3,        /* titled "A Special Occasion" */
    EVENT_ANNIVERSARY_DENNY = 0x2b4,          /* titled "A Special Occasion" */
    EVENT_ANNIVERSARY_ELLIOT = 0x2b5,         /* titled "A Special Occasion" */
    EVENT_ANNIVERSARY_JULIA = 0x2b6,          /* titled "A Special Occasion" */
    EVENT_ANNIVERSARY_LANNA = 0x2b7,          /* titled "A Special Occasion" */
    EVENT_ANNIVERSARY_NATALIE = 0x2b8,        /* titled "A Special Occasion" */
    EVENT_ANNIVERSARY_PIERRE = 0x2b9,         /* titled "A Special Occasion" */
    EVENT_ANNIVERSARY_MARK = 0x2ba,           /* titled "A Special Occasion" */
    EVENT_ANNIVERSARY_CHELSEA = 0x2bb,        /* titled "A Special Occasion" */
    EVENT_ANNIVERSARY_SHEA = 0x2bc,           /* titled "A Special Occasion" */
    EVENT_ANNIVERSARY_VAUGHN = 0x2bd,         /* titled "A Special Occasion" */
    EVENT_ANNIVERSARY_WITCH_PRINCESS = 0x2be, /* titled "A Special Occasion" */
    /* The candidates' heart events (titled), nine per candidate in the candidates' order: purple,
     * blue #1, blue #2, yellow #1..#4, the proposal ("Popping the Question", named by its
     * candidate), orange; cmd_npc_actor dresses some of them (a candidate's stand-in model, the
     * player's raising / running / tool model). */
    EVENT_SABRINA_AND_THE_SEA = 0x1f7,
    EVENT_OVERWORKED_SABRINA = 0x1f8,
    EVENT_SABRINAS_ERRAND = 0x1f9,
    EVENT_SABRINAS_INVITATION = 0x1fa,
    EVENT_SABRINAS_CHALLENGE = 0x1fb,
    EVENT_MEETING_AT_THE_BEACH = 0x1fc,
    EVENT_TEA_WITH_SABRINA = 0x1fd,
    EVENT_POPPING_THE_QUESTION_SABRINA = 0x1fe, /* titled "Popping the Question" */
    EVENT_CHANGE_OF_HEART = 0x1ff,
    EVENT_THE_DANGERS_OF_FISHING = 0x200,
    EVENT_FISH_STORY = 0x201,
    EVENT_DENNYS_BOAT = 0x202,
    EVENT_DENNYS_APPETITE = 0x203,
    EVENT_A_FOREBODING_WIND = 0x204,
    EVENT_HOW_DO_YOU_LIKE_YOUR_FISH = 0x205,
    EVENT_DENNYS_EMBARRASSMENT = 0x206,
    EVENT_POPPING_THE_QUESTION_DENNY = 0x207, /* titled "Popping the Question" */
    EVENT_DENNYS_OLD_HOUSE = 0x208,
    EVENT_BUSY_ELLIOT = 0x209,
    EVENT_WHATS_ON_ELLIOTS_MIND = 0x20a,
    EVENT_ELLIOT_AND_MILK = 0x20b,
    EVENT_A_CHAT_WITH_ELLIOT = 0x20c,
    EVENT_ELLIOTS_REQUEST = 0x20d,
    EVENT_QUESTIONABLE_ADVICE = 0x20e,
    EVENT_ELLIOTS_MISTAKES = 0x20f,
    EVENT_POPPING_THE_QUESTION_ELLIOT = 0x210, /* titled "Popping the Question" */
    EVENT_A_HEROIC_ATTEMPT = 0x211,
    EVENT_KIND_HEARTED_JULIA = 0x212,
    EVENT_SUSPICIOUS_BEHAVIOR = 0x213,
    EVENT_CHICKEN_ON_THE_RUN = 0x214,
    EVENT_GIFT_FOR_MOTHER = 0x215,
    EVENT_LAZY_JULIA = 0x216,
    EVENT_JULIAS_INVITATION = 0x217,
    EVENT_WILD_DOGS_AND_WILD_HEARTS = 0x218,
    EVENT_POPPING_THE_QUESTION_JULIA = 0x219, /* titled "Popping the Question" */
    EVENT_WHATS_DIFFERENT_ABOUT_JULIA = 0x21a,
    EVENT_FREEDOM_OR_FAME = 0x21b,
    EVENT_LANNAS_SINGING_VOICE = 0x21c,
    EVENT_HOOKED_ON_FISHING = 0x21d,
    EVENT_LANNAS_REQUEST = 0x21e,
    EVENT_A_CHAT_WITH_LANNA = 0x21f,
    EVENT_FISHING_WITH_LANNA = 0x220,
    EVENT_LANNAS_SIBLING_PROBLEMS = 0x221,
    EVENT_POPPING_THE_QUESTION_LANNA = 0x222, /* titled "Popping the Question" */
    EVENT_PRECIOUS_FISHING_ROD = 0x223,
    EVENT_NATALIES_JOB = 0x224,
    EVENT_SQUABBLING_SIBLINGS = 0x225,
    EVENT_A_HIKE_WITH_NATALIE = 0x226,
    EVENT_WHATS_WRONG_WITH_NATALIE = 0x227,
    EVENT_NATALIES_SANDWICH_RECIPE = 0x228,
    EVENT_TAKING_A_WALK_IN_WINTER = 0x229,
    EVENT_THE_TRUTH_IS_OUT_THERE = 0x22a,
    EVENT_POPPING_THE_QUESTION_NATALIE = 0x22b, /* titled "Popping the Question" */
    EVENT_WHO_HAS_NATALIES_HEART = 0x22c,
    EVENT_POPULAR_PIERRE = 0x22d,
    EVENT_GOURMET_TRAINING = 0x22e,
    EVENT_THE_MYSTERY_OF_PIERRES_HAT = 0x22f,
    EVENT_PHONE_CALL_OF_DESTINY = 0x230,
    EVENT_THE_LEGENDARY_WONDER_SPICE = 0x231,
    EVENT_COLESLAW_CHALLENGE = 0x232,
    EVENT_WHOSE_CUISINE_REIGNS_SUPREME = 0x233,
    EVENT_POPPING_THE_QUESTION_PIERRE = 0x234, /* titled "Popping the Question" */
    EVENT_PIERRE_THE_CHEF = 0x235,
    EVENT_WORK_TOOLS = 0x236,
    EVENT_MEASURING_STRENGTH = 0x237,
    EVENT_A_HELPING_HAND = 0x238,
    EVENT_A_FAMILIAR_STORY = 0x239,
    EVENT_MARK_AND_THE_DOG = 0x23a,
    EVENT_MARKS_INVITATION = 0x23b,
    EVENT_BAD_TIMING = 0x23c,
    EVENT_POPPING_THE_QUESTION_MARK = 0x23d, /* titled "Popping the Question" */
    EVENT_WANT_TO_HELP = 0x23e,
    EVENT_RANCH_TOUR = 0x23f,
    EVENT_RANCH_TOUR_2 = 0x240,
    EVENT_OFF_THE_BEATEN_PATH = 0x241,
    EVENT_THE_IDEAL_RANCH = 0x242,
    EVENT_RANCHERS_DAY_OFF = 0x243,
    EVENT_CHELSEAS_INVITATION = 0x244,
    /* Chelsea's yellow #4 slot, a collapse's scene: the player wakes at home, Chelsea found them
     * passed out in the field and scolds them for overworking (her friendship - 1000, her yellow #4
     * counted seen, STAT_RANCHER_POINTS + 500), then the night (EVENT_SLEEP).
     * player_collapse_handle (or EVENT_COLLAPSE_MILESTONE) starts it instead of EVENT_COLLAPSE
     * while she is on the island with 40,000 friendship points or more, her second blue event seen
     * without the friendly answer, her fourth yellow not yet */
    EVENT_DISILLUSIONMENT = 0x245,
    EVENT_POPPING_THE_QUESTION_CHELSEA = 0x246, /* titled "Popping the Question" */
    EVENT_CHELSEAS_CONSIDERATION = 0x247,
    EVENT_HUNTING = 0x248,
    EVENT_TOWER = 0x249,
    EVENT_MORE_HUNTING = 0x24a,
    EVENT_THE_STRONGEST = 0x24b,
    EVENT_SHEAS_PAST = 0x24c,
    EVENT_WORRY = 0x24d,
    EVENT_QUESTION = 0x24e,
    EVENT_POPPING_THE_QUESTION_SHEA = 0x24f, /* titled "Popping the Question" */
    EVENT_SHEAS_MISTAKE = 0x250,
    EVENT_MAVERICK = 0x251,
    EVENT_VAUGHNS_WORRY = 0x252,
    EVENT_WHAT_A_WASTE = 0x253,
    EVENT_LEADER_OF_THE_PACK = 0x254,
    EVENT_A_RELAXING_DAY = 0x255,
    EVENT_VAUGHN_HATES_CARROTS = 0x256,
    EVENT_A_BORN_WANDERER = 0x257,
    EVENT_POPPING_THE_QUESTION_VAUGHN = 0x258, /* titled "Popping the Question" */
    EVENT_VAUGHN_TO_THE_RESCUE = 0x259,
    EVENT_WITCH_PRINCESS_QUESTIONS = 0x25a,
    EVENT_ORGANIZING_A_MEDICINE_CABINET = 0x25b,
    EVENT_MORE_WITCH_PRINCESS_QUESTIONS = 0x25c,
    EVENT_WITCH_VS_GODDESS = 0x25d,
    EVENT_THE_W_PRINCESS_ON_A_RAINY_DAY = 0x25e,
    EVENT_THE_WITCH_PRINCESS_REQUEST = 0x25f,
    EVENT_THE_W_PRINCESS_INVITATION = 0x260,
    EVENT_POPPING_THE_QUESTION_WITCH_PRINCESS = 0x261, /* titled "Popping the Question" */
    EVENT_MAGIC_DOESNT_WORK = 0x262,
    /* The rival couples' four events each (titled): NPC_DENNY and NPC_LANNA, NPC_ELLIOT and
     * NPC_JULIA, NPC_PIERRE and NPC_NATALIE, NPC_VAUGHN and NPC_SABRINA. */
    EVENT_THE_POP_STAR_AND_THE_FISHERMAN = 0x263,
    EVENT_TRYING_TO_TEACH_LANNA = 0x264,
    EVENT_SILLY_ARGUMENT = 0x265,
    EVENT_A_FISHING_CHALLENGE = 0x266,
    EVENT_LENDING_A_HAND = 0x267,
    EVENT_JULIAS_THANKS = 0x268,
    EVENT_JULIA_AND_ELLIOT = 0x269,
    EVENT_A_SURPRISING_PROPOSAL = 0x26a,
    EVENT_OH_NO_MUSHROOMS = 0x26b,
    EVENT_WASTEFUL_PIERRE = 0x26c,
    EVENT_LOOKS_CAN_BE_DECEIVING = 0x26d,
    EVENT_CLUELESS_PIERRE = 0x26e,
    EVENT_THE_BEGINNING = 0x26f,
    EVENT_AND_THEN = 0x270,
    EVENT_FORTUNE_HUNTER = 0x271,
    EVENT_ONCE_AGAIN = 0x272,
    /* The festivals (titled): the invitations, the eves, the festivals' scenes, the day after.
     * GameState::festival_decoration_get gives each festival's events its decorations (Map3d's
     * record variant); Map3d's object list hides objects in some of them. A title several events
     * share gets the scene's role (_SETUP, _CONTEST, _CEREMONY ..), the candidate a dinner is with,
     * the host. "The Meadow setup" is SCRIPT_CMD_MAP_SET_FESTIVAL_DECORATION with the event's own
     * id: it puts up the festival's decorations. */
    /* titled "Rice Cake Festival"; the batter mixing: the festival, STAT_RANCHER_POINTS + 100 */
    EVENT_RICE_CAKE_FESTIVAL_CEREMONY = 0x2bf,
    /* titled "Rice Cake Festival"; the Meadow setup */
    EVENT_RICE_CAKE_FESTIVAL_SETUP = 0x2c0,
    EVENT_PLANNING_THE_H_G_FESTIVAL = 0x2c1,
    /* titled "H. Goddess Festival Tomorrow!"; the eve's announcement (Spring 7) */
    EVENT_H_GODDESS_FESTIVAL_TOMORROW_ANNOUNCEMENT = 0x2c2,
    /* titled "H. Goddess Festival Tomorrow!"; unused: sets STAT_GODDESS_FESTIVAL_PARTNER_MISSED and
     * ends */
    EVENT_H_GODDESS_FESTIVAL_TOMORROW_UNUSED = 0x2c3,
    /* titled "Let's Go to the H. G. Festival"; the morning reminder at home */
    EVENT_LETS_GO_TO_THE_H_G_FESTIVAL_REMINDER = 0x2c4,
    /* titled "Let's Go to the H. G. Festival"; the scolding for a missed festival after 18:00 */
    EVENT_LETS_GO_TO_THE_H_G_FESTIVAL_MISSED = 0x2c5,
    /* titled "The Harvest Goddess Festival"; the dance: STAT_RANCHER_POINTS + 100 */
    EVENT_THE_HARVEST_GODDESS_FESTIVAL_CEREMONY = 0x2c6,
    /* titled "The Harvest Goddess Festival"; the Meadow arrival and the partner's introduction */
    EVENT_THE_HARVEST_GODDESS_FESTIVAL_SETUP = 0x2c7,
    /* titled "Spring Thanksgiving Festival"; a single candidate's morning gift at the door */
    EVENT_SPRING_THANKSGIVING_FESTIVAL_DOORSTEP_GIFT = 0x2c8,
    /* titled "Spring Thanksgiving Festival"; the spouse's gift at night */
    EVENT_SPRING_THANKSGIVING_FESTIVAL_SPOUSE_GIFT = 0x2c9,
    EVENT_SHEEP_FESTIVAL_TOMORROW = 0x2ca,
    /* titled "Sheep Festival"; the contest: STAT_RANCHER_POINTS + 100 */
    EVENT_SHEEP_FESTIVAL_CONTEST = 0x2cb,
    /* titled "Sheep Festival"; the Meadow setup */
    EVENT_SHEEP_FESTIVAL_SETUP = 0x2cc,
    EVENT_YESTERDAYS_SHEEP_FESTIVAL = 0x2cd,
    EVENT_COOKING_FESTIVAL_TOMORROW = 0x2ce,
    /* titled "Cooking Festival"; the Meadow setup, the morning sign-up */
    EVENT_COOKING_FESTIVAL_SIGN_UP_SETUP = 0x2cf,
    /* titled "Cooking Festival"; the judging: STAT_RANCHER_POINTS + 100 */
    EVENT_COOKING_FESTIVAL_JUDGING = 0x2d0,
    /* titled "Cooking Festival"; the Meadow setup, the afternoon contest's */
    EVENT_COOKING_FESTIVAL_AFTERNOON_SETUP = 0x2d1,
    EVENT_SPRING_CROP_FESTIVAL_INVITE = 0x2d2,
    /* titled "Spring Crop Festival"; the contest: STAT_RANCHER_POINTS + 100 */
    EVENT_SPRING_CROP_FESTIVAL_CONTEST = 0x2d3,
    /* titled "Spring Crop Festival"; the Meadow setup */
    EVENT_SPRING_CROP_FESTIVAL_SETUP = 0x2d4,
    EVENT_CHICKEN_FESTIVAL_INVITATION = 0x2d5,
    /* titled "Chicken Festival"; the Meadow setup, here before the contest */
    EVENT_CHICKEN_FESTIVAL_SETUP = 0x2d6,
    /* titled "Chicken Festival"; the contest: STAT_RANCHER_POINTS + 100 */
    EVENT_CHICKEN_FESTIVAL_CONTEST = 0x2d7,
    EVENT_YESTERDAYS_CHICKEN_FEST = 0x2d8,
    EVENT_MINING_FESTIVAL_INVITATION = 0x2d9,
    /* titled "Mining Festival"; the contest: STAT_RANCHER_POINTS + 100 */
    EVENT_MINING_FESTIVAL_CONTEST = 0x2da,
    /* titled "Mining Festival"; the Meadow setup */
    EVENT_MINING_FESTIVAL_SETUP = 0x2db,
    EVENT_HORSE_FESTIVAL_TOMORROW = 0x2dc,
    /* titled "Horse Festival"; the race: STAT_RANCHER_POINTS + 100 */
    EVENT_HORSE_FESTIVAL_CONTEST = 0x2dd,
    /* titled "Horse Festival"; the Meadow setup */
    EVENT_HORSE_FESTIVAL_SETUP = 0x2de,
    EVENT_YESTERDAYS_HORSE_FESTIVAL = 0x2df,
    EVENT_FIREWORKS_FESTIVAL_TOMORROW = 0x2e0,
    /* titled "Fireworks Festival"; the fireworks with a partner: STAT_RANCHER_POINTS + 100 */
    EVENT_FIREWORKS_FESTIVAL_WITH_PARTNER = 0x2e1,
    /* titled "Fireworks Festival"; the fireworks without one: STAT_RANCHER_POINTS + 100 */
    EVENT_FIREWORKS_FESTIVAL_ALONE = 0x2e2,
    /* titled "Fireworks Festival"; the Meadow setup */
    EVENT_FIREWORKS_FESTIVAL_SETUP = 0x2e3,
    EVENT_SUMMER_CROP_FESTIVAL_INVITE = 0x2e4,
    /* titled "Summer Crop Festival"; the contest: STAT_RANCHER_POINTS + 100 */
    EVENT_SUMMER_CROP_FESTIVAL_CONTEST = 0x2e5,
    /* titled "Summer Crop Festival"; the Meadow setup */
    EVENT_SUMMER_CROP_FESTIVAL_SETUP = 0x2e6,
    EVENT_HARVEST_FESTIVAL_TOMORROW = 0x2e7,
    /* titled "Harvest Festival"; the pot: STAT_RANCHER_POINTS + 100 */
    EVENT_HARVEST_FESTIVAL_CEREMONY = 0x2e8,
    /* titled "Harvest Festival"; the Meadow setup */
    EVENT_HARVEST_FESTIVAL_SETUP = 0x2e9,
    EVENT_COW_FESTIVAL_TOMORROW = 0x2ea,
    /* titled "Cow Festival"; the contest: STAT_RANCHER_POINTS + 100 */
    EVENT_COW_FESTIVAL_CONTEST = 0x2eb,
    /* titled "Cow Festival"; the Meadow setup */
    EVENT_COW_FESTIVAL_SETUP = 0x2ec,
    EVENT_YESTERDAYS_COW_FESTIVAL = 0x2ed,
    EVENT_RICE_FESTIVAL_INVITATION = 0x2ee,
    /* titled "Rice Festival"; the festival: STAT_RANCHER_POINTS + 100 */
    EVENT_RICE_FESTIVAL_CEREMONY = 0x2ef,
    /* titled "Rice Festival"; the Meadow setup */
    EVENT_RICE_FESTIVAL_SETUP = 0x2f0,
    EVENT_FALL_CROP_FESTIVAL_INVITE = 0x2f1,
    /* titled "Fall Crop Festival"; the contest: STAT_RANCHER_POINTS + 100 */
    EVENT_FALL_CROP_FESTIVAL_CONTEST = 0x2f2,
    /* titled "Fall Crop Festival"; the Meadow setup */
    EVENT_FALL_CROP_FESTIVAL_SETUP = 0x2f3,
    /* titled "Pumpkin Festival"; the island children's morning candy visits */
    EVENT_PUMPKIN_FESTIVAL_DOORSTEP_CANDY = 0x2f4,
    /* titled "Pumpkin Festival"; the family feast at home */
    EVENT_PUMPKIN_FESTIVAL_FAMILY_FEAST = 0x2f5,
    EVENT_SNOW_FESTIVAL_INVITE = 0x2f6,
    /* titled "Snow Festival"; the festival: STAT_RANCHER_POINTS + 100 */
    EVENT_SNOW_FESTIVAL_CEREMONY = 0x2f7,
    /* titled "Snow Festival"; the Meadow setup; Map3d's object list hides the Meadow's
     * MEADOW_OBJ_SNOW while it runs */
    EVENT_SNOW_FESTIVAL_SETUP = 0x2f8,
    EVENT_DOG_FESTIVAL_TOMORROW = 0x2f9,
    /* titled "Dog Festival"; the contest: STAT_RANCHER_POINTS + 100 */
    EVENT_DOG_FESTIVAL_CONTEST = 0x2fa,
    /* titled "Dog Festival"; the Meadow setup */
    EVENT_DOG_FESTIVAL_SETUP = 0x2fb,
    EVENT_YESTERDAYS_DOG_FESTIVAL = 0x2fc,
    /* titled "Winter Thanksgiving Festival"; a single candidate's morning gift at the door */
    EVENT_WINTER_THANKSGIVING_FESTIVAL_DOORSTEP_GIFT = 0x2fd,
    /* titled "Winter Thanksgiving Festival"; the spouse's gift at night */
    EVENT_WINTER_THANKSGIVING_FESTIVAL_SPOUSE_GIFT = 0x2fe,
    EVENT_FISHING_CONTEST_INVITE = 0x2ff,
    /* the contest: STAT_RANCHER_POINTS + 100; STAT_FISHING_CONTEST_LANNA_WON */
    EVENT_FISHING_CONTEST = 0x300,
    /* titled "Fishing Contest"; the Meadow setup */
    EVENT_FISHING_CONTEST_SETUP = 0x301,
    /* titled "Starry Night Fest. Tomorrow!"; unused: nothing starts it; sets STAT_UNUSED_1AB and
     * ends */
    EVENT_STARRY_NIGHT_FEST_TOMORROW_UNUSED = 0x302,
    EVENT_STARRY_NIGHT_FESTIVAL_ELLIOT = 0x303, /* titled "Starry Night Festival" */
    EVENT_STARRY_NIGHT_FESTIVAL_VAUGHN = 0x304, /* titled "Starry Night Festival" */
    /* titled "Starry Night Festival"; Denny's dinner, in his shack (MAP_FISHER_ROOM) */
    EVENT_STARRY_NIGHT_FESTIVAL_DENNY = 0x305,
    EVENT_STARRY_NIGHT_FESTIVAL_PIERRE = 0x306, /* titled "Starry Night Festival" */
    /* titled "Starry Night Festival"; Shea's dinner, in his tent (MAP_TENT_ROOM) */
    EVENT_STARRY_NIGHT_FESTIVAL_SHEA = 0x307,
    EVENT_STARRY_NIGHT_FESTIVAL_MARK = 0x308,           /* titled "Starry Night Festival" */
    EVENT_STARRY_NIGHT_FESTIVAL_NATALIE = 0x309,        /* titled "Starry Night Festival" */
    EVENT_STARRY_NIGHT_FESTIVAL_JULIA = 0x30a,          /* titled "Starry Night Festival" */
    EVENT_STARRY_NIGHT_FESTIVAL_LANNA = 0x30b,          /* titled "Starry Night Festival" */
    EVENT_STARRY_NIGHT_FESTIVAL_SABRINA = 0x30c,        /* titled "Starry Night Festival" */
    EVENT_STARRY_NIGHT_FESTIVAL_WITCH_PRINCESS = 0x30d, /* titled "Starry Night Festival" */
    EVENT_STARRY_NIGHT_FESTIVAL_CHELSEA = 0x30e,        /* titled "Starry Night Festival" */
    /* titled "Starry Night Festival"; the family's dinner at home, married (EVENT_DOOR_HOUSE,
     * Winter 24 14:00..17:59)
     */
    EVENT_STARRY_NIGHT_FESTIVAL_FAMILY = 0x30f,
    /* titled "New Year's Eve Festival"; the feast: STAT_RANCHER_POINTS + 100; then the night
     * (886) */
    EVENT_NEW_YEARS_EVE_FESTIVAL_CEREMONY = 0x310,
    /* titled "New Year's Eve Festival"; the Meadow setup */
    EVENT_NEW_YEARS_EVE_FESTIVAL_SETUP = 0x311,
    EVENT_RICE_CAKE_FESTIVAL_TODAY = 0x312,
    /* titled "H. Goddess Festival Today!"; Spring 8, a dance partner called and the baby at home:
     * the player says so (messages 115 / 116, line 7120; EVENT_EXIT_EAST_TOWN_TO_MEADOW) */
    EVENT_H_GODDESS_FESTIVAL_TODAY_BABY_AT_HOME = 0x313,
    /* titled "H. Goddess Festival Today!"; Spring 8 before 10:00, walking into the Meadow
     * (EVENT_EXIT_EAST_TOWN_TO_MEADOW): Alisa stops the player (the festival is still being
     * prepared until 10:00) and they are back in East Town */
    EVENT_H_GODDESS_FESTIVAL_TODAY_EARLY = 0x314,
    EVENT_SHEEP_FESTIVAL_TODAY = 0x315,
    EVENT_COOKING_FESTIVAL_TODAY = 0x316,
    EVENT_SPRING_CROP_FESTIVAL_TODAY = 0x317,
    EVENT_CHICKEN_FESTIVAL_TODAY = 0x318,
    EVENT_MINING_FESTIVAL_TODAY = 0x319,
    EVENT_HORSE_FESTIVAL_TODAY = 0x31a,
    EVENT_FIREWORKS_FESTIVAL_TODAY = 0x31b,
    EVENT_SUMMER_CROP_FESTIVAL_TODAY = 0x31c,
    EVENT_HARVEST_FESTIVAL_TODAY = 0x31d,
    EVENT_COW_FESTIVAL_TODAY = 0x31e,
    EVENT_RICE_FESTIVAL_TODAY = 0x31f,
    EVENT_FALL_CROP_FESTIVAL_TODAY = 0x320,
    EVENT_SNOW_FESTIVAL_TODAY = 0x321,
    EVENT_DOG_FESTIVAL_TODAY = 0x322,
    EVENT_FISHING_CONTEST_TODAY = 0x323,
    EVENT_NEW_YEARS_FESTIVAL_TONIGHT = 0x324,
    /* titled "Starry Night Festival Today!"; unused: no script, map record or code starts it */
    EVENT_STARRY_NIGHT_FESTIVAL_TODAY_MIRABELLE = 0x325,
    /* titled "Starry Night Festival Today!"; unused: no script, map record or code starts it */
    EVENT_STARRY_NIGHT_FESTIVAL_TODAY_TARO = 0x326,
    /* titled "Starry Night Festival Today!"; unused: no script, map record or code starts it */
    EVENT_STARRY_NIGHT_FESTIVAL_TODAY_DENNY = 0x327,
    /* titled "Starry Night Festival Today!"; unused: no script, map record or code starts it */
    EVENT_STARRY_NIGHT_FESTIVAL_TODAY_PIERRE = 0x328,
    /* titled "Starry Night Festival Today!"; unused: no script, map record or code starts it */
    EVENT_STARRY_NIGHT_FESTIVAL_TODAY_LANNA = 0x329,
    /* titled "Starry Night Festival Today!"; unused: no script, map record or code starts it */
    EVENT_STARRY_NIGHT_FESTIVAL_TODAY_WADA = 0x32a,
    /* titled "Starry Night Festival Today!"; unused: no script, map record or code starts it */
    EVENT_STARRY_NIGHT_FESTIVAL_TODAY_REGIS = 0x32b,
    /* The pets' arrivals and the morning's animal births and deaths (Script.bin 886 by
     * SCRIPT_CMD_ANIMAL_GROUP_ANY: the morning groups 0 the illness deaths, 1 old age, 2 the
     * births). */
    EVENT_A_HORSE_IN_NEED_OF_A_HOME = 0x32c,
    EVENT_A_NEW_BEST_FRIEND = 0x32d,
    EVENT_ANIMAL_BIRTH = 0x32e, /* untitled: a cow or sheep born (group 2); the naming prompt */
    /* untitled: an incubated egg hatched (SCRIPT_CMD_INCUBATOR_EGG_DUE) */
    EVENT_CHICK_HATCH = 0x32f,
    /* untitled: the morning after animals died of old age (group 1): Taro comes to the player's
     * house, names them (up to four) and consoles the player */
    EVENT_ANIMAL_DEATH_OLD_AGE = 0x330,
    /* untitled: the morning after animals died of illness (group 0): Taro comes to the player's
     * house, names them (up to four) and scolds the player for neglecting them; for each one every
     * inhabitant on the island (INHABITANT_PRESENT) loses friendship, NpcId 1..30 2000, 31..100
     * 10 */
    EVENT_ANIMAL_DEATH_ILLNESS = 0x331,
    /* The shops' scripts (titled "Shop-Script", named by the shopkeeper whose talk event starts
     * it), the restaurants' recipes and Charlie's services. */
    /* titled "Shop-Script"; Chen's counter (EVENT_TALK_CHEN, EVENT_GIFT_CHEN): the general store's
     * screen (SCENE_SHOP_GENERAL_STORE) to buy, a purchase going to the rucksack or to the tool
     * box, refrigerator or cabinet (STAT_RANCHER_POINTS + 5, STAT_CHEN_GOLD_SPENT; the house's
     * furniture and the bigger rucksack are rows too), or to sell the item in the player's hands */
    EVENT_SHOP_SCRIPT_CHEN = 0x332,
    /* titled "Shop-Script"; Charlie's counter (EVENT_TALK_CHARLIE): Wonderfuls set into a tool
     * (SCENE_BOX_SUTEKI) and accessories made from Orichalc (SCENE_SHOP_ACCESSORIES), sent to the
     * rucksack or the beauty box; with the Hammer upgraded (HAMMER_HAS_YELLOW) and the rice paddies
     * not yet found (STAT_RICE_PADDY_FOUND), EVENT_A_STUBBORN_ROCK follows */
    EVENT_SHOP_SCRIPT_CHARLIE = 0x333,
    /* titled "Shop-Script"; Mirabelle's counter (EVENT_TALK_MIRABELLE): the animal goods screen
     * (SCENE_SHOP_ANIMAL_GOODS: feed into a dispenser or the rucksack, the animal tools, medicine,
     * Miracle Potions); a chicken, calf or lamb bought and named (SCENE_INPUT_SCREEN_CHICKEN /
     * _CALF / _LAMB); a grown animal sold (SCENE_SHISAN_MAIN_CHICKENS / _COWS / _SHEEP);
     * STAT_RANCHER_POINTS + 5 a purchase */
    EVENT_SHOP_SCRIPT_MIRABELLE = 0x334,
    /* titled "Shop-Script"; Gannon's counter (EVENT_TALK_GANNON): the lumber and tools screen
     * (SCENE_SHOP_LUMBER_TOOLS: lumber and stone into the supply shed, the tools) and the Build
     * list (SCENE_SHOP_BUILD_LIST): the ranch's buildings and their extensions, the house's, the
     * bridges and roads, the makers, the furniture's upgrades, each order a stat (STAT_*_ORDER,
     * STAT_CONSTRUCTION_PENDING; EVENT_CONSTRUCTION_DONE shows the finished building) */
    EVENT_SHOP_SCRIPT_GANNON = 0x335,
    /* titled "Shop-Script"; Luke's counter at the Diner (EVENT_TALK_LUKE): the noodle and rice menu
     * (SCENE_SHOP_NOODLE_RICE_MENU); the dish bought is eaten on the spot (stamina and fullness;
     * refused with the hands full); STAT_RANCHER_POINTS + 5 */
    EVENT_SHOP_SCRIPT_LUKE = 0x336,
    /* titled "Shop-Script"; Madelynn's counter at the Cafe (EVENT_TALK_MADELYNN): the bread menu
     * (SCENE_SHOP_BREAD_MENU); the dish bought is eaten on the spot (stamina and fullness; refused
     * with the hands full); STAT_RANCHER_POINTS + 5 */
    EVENT_SHOP_SCRIPT_MADELYNN = 0x337,
    /* Luke cooks with the ingredient the player holds out (EVENT_GIFT_LUKE): once the Diner is
     * remodeled (STAT_DINER_STAGE 2) and once a day (STAT_DINER_RECIPE_MADE_TODAY), a random roll
     * (30 in 100 fail), then a dish made with it and, when the player does not know it, its recipe
     * (SCRIPT_CMD_RECIPE_LEARN) */
    EVENT_RESTAURANT_RECIPE_ACCESS_EVENT = 0x338,
    /* Madelynn cooks with the ingredient the player holds out (EVENT_GIFT_MADELYNN): once the Cafe
     * is remodeled (STAT_CAFE_STAGE 2) and once a day (STAT_CAFE_RECIPE_MADE_TODAY), a random roll
     * (30 in 100 fail), then a dish made with it and, when the player does not know it, its recipe
     * (SCRIPT_CMD_RECIPE_LEARN) */
    EVENT_CAFE_RECIPE_ACCESS_EVENT = 0x339,
    EVENT_HOW_TO_MAKE_ACCESSORIES = 0x359,
    EVENT_EQUIPPING_WONDERFUL_STONES = 0x35a,
    EVENT_A_STUBBORN_ROCK = 0x35b,
    /* The lessons (titled): Taro's, started by the night (Script.bin 886) or after a building's
     * construction, and the mine's. */
    EVENT_ABOUT_ANIMAL_CARE = 0x33a,
    EVENT_ABOUT_CROPS = 0x33b,
    EVENT_ABOUT_FISHING = 0x33c,
    EVENT_ABOUT_CHICKEN_CARE = 0x33d,
    EVENT_ABOUT_THE_HAMMER_AND_AXE = 0x33e,
    EVENT_ABOUT_MINES = 0x33f,
    EVENT_ABOUT_GREENHOUSES = 0x340,
    EVENT_ABOUT_TELEPHONES = 0x341,
    EVENT_ABOUT_SHIPPING = 0x342,
    /* The milestone scenes (docs/systems/milestones.md): a congratulation when a running total
     * reaches a threshold (started with its rank, the threshold reached) or a collection is
     * complete; each adds 100 to STAT_RANCHER_POINTS. The Harvest Goddess's ones are hers, with her
     * portrait (her friendship + 3000), once she lives on the island; before that Noe's voice, no
     * portrait (her friendship + 5). The Witch Princess's ones are an unnamed voice until she lives
     * on the island, then hers, with her portrait (her friendship + 300). */
    /* the steps the Pedometer has counted: 10,000, 100,000 .. 1,000,000,000
     * (pedometer_milestone_check); the Harvest Goddess or Noe */
    EVENT_PEDOMETER_MILESTONE = 0x349,
    /* one item shipped 1,000, 2,000, 4,000 .. 10,000 times, the item named
     * (shipping_milestone_check starts it with the rank and the item); the Harvest Goddess or
     * Noe */
    EVENT_SHIPPING_MILESTONE = 0x34a,
    /* one fish caught 100, 200, 400 .. 1,000 times, the fish named (fish_book_milestone_check
     * queues it with the rank and the fish); the Harvest Goddess or Noe */
    EVENT_FISH_BOOK_MILESTONE = 0x34b,
    /* untitled: the mine's floors 50, 100, 150 and 200 reached for the first time (the Harvest
     * Goddess or Noe; STAT_MINE_GODDESS_STAGE + 1), then the lowest floor, 255: once a day the
     * Goddess gives a reward, a Wonderful and one of 18 curry and natto recipes by turns
     * (STAT_MINE_GODDESS_RECIPE_TURN; a recipe needs the kitchen), and a second visit that day only
     * gets her word that she congratulated the player today. The mine's stairs and pitfalls
     * (Script.bin 883 / 884) start it */
    EVENT_MINE_GODDESS_MILESTONE = 0x34c,
    /* the offerings the Harvest Goddess liked: 10, 100, 200, 400 .. 1,000
     * (offering_milestone_check); her thanks */
    EVENT_OFFERING_MILESTONE = 0x34d,
    /* every kind of item shipped (shipping_complete_check, once); the Harvest Goddess or Noe */
    EVENT_ALL_SHIPPED = 0x34e,
    /* every kind of fish caught (fish_book_complete_check, once); the Harvest Goddess or Noe */
    EVENT_ALL_FISH = 0x34f,
    /* every kind of mine find found (mine_finds_complete_check, once); the Harvest Goddess or
     * Noe */
    EVENT_ALL_MINE_FINDS = 0x350,
    /* items thrown away: 10, 100, 200, 400 .. 1,000 (thrown_item_milestone_check); the Witch
     * Princess */
    EVENT_THROWN_ITEM_MILESTONE = 0x351,
    /* untitled: the Harvest Festival's stew poisoned 5, 10 .. 35 times (STAT_POISONING_COUNT; the
     * festival's pot, Script.bin 744, starts it with the rank); the Witch Princess; then back to
     * the festival (EVENT_HARVEST_FESTIVAL_SETUP at the player's place) */
    EVENT_POISONING_MILESTONE = 0x352,
    /* the collapses (STAT_COLLAPSES) reaching 50, 100 .. 350 (collapse_milestone_check); the Witch
     * Princess, whose texts (bank 123, 7088..7101) count them as falls into the mine's pitfalls;
     * then the collapse goes on (EVENT_COLLAPSE, or EVENT_DISILLUSIONMENT under Chelsea's
     * conditions) */
    EVENT_COLLAPSE_MILESTONE = 0x353,
    /* the gifts given to the Witch Princess: 10, 100, 200, 400 .. 1,000
     * (witch_princess_gift_milestone_check); the Witch Princess */
    EVENT_WITCH_PRINCESS_GIFT_MILESTONE = 0x354,
    /* The island's story (titled, unless said): the opening, the island's growth, the Harvest
     * Sprites, the credits. */
    EVENT_A_GROWING_ISLAND = 0x344,
    /* titled "Island Prosperity"; Noe at the player's house in the morning: even more people are
     * coming to live on the island, thanks to the player (the night starts it once 30 inhabitants
     * have come, Script.bin 886; STAT_RANCHER_POINTS + 100) */
    EVENT_ISLAND_PROSPERITY_30 = 0x345,
    /* titled "Island Prosperity"; Noe at the player's house in the morning: the island is lively
     * with so many residents, well done (the night starts it once 40 inhabitants have come,
     * Script.bin 886; STAT_RANCHER_POINTS + 100) */
    EVENT_ISLAND_PROSPERITY_40 = 0x346,
    /* the new game's opening scene (Script.bin 839), started when a new game's diary file is chosen
     * (DiaryScreen::exit_to_new_game). Boarding a ship (staged on MAP_BEACH_AREA, BEACH_OBJ_SHIP
     * animating), the Sailor (NPC_JAKE's model) signs the player into the passenger log: the gender
     * (STAT_PLAYER_IS_GIRL), the name (SCENE_INPUT_SCREEN_NAME), the birthday
     * (SCENE_INPUT_BIRTHDAY), then the three to confirm (No asks again from the gender). Aboard:
     * the deck (MAP_OPENING), a nap in a cabin (MAP_INNBGUB_ROOM) until a storm wakes the player,
     * the Captain and the Sailor calling to hang on and ready the lifeboats, the opening picture
     * (SCENE_OPENING_SCREEN). Washed up on the beach, Taro wakes the player (the ship sank,
     * everyone reached the lifeboats); Felicia, Elliot and Natalie join them: the island is
     * deserted. From West Town Taro takes the player to the old ranch (MAP_RANCH_AREA), makes them
     * its rancher, gives them the house and asks the ranch's name (SCENE_INPUT_SCREEN_RANCH_NAME,
     * confirmed). Last, Noe offers the controls lesson: taught, the event ends with the player free
     * on the ranch to find her; skipped, the player's first evening at home, then the night
     * (STAT_RANCHER_POINTS + 100, EVENT_SLEEP). Sets STAT_WALK_THIS_WAY_SEEN and Taro's house to
     * stage 1 (STAT_TARO_HOUSE_STAGE) */
    EVENT_WALK_THIS_WAY = 0x347,
    /* Taro announces a festival in the player's honor (Script.bin 840, untitled); the field scene
     * leaves the crops' textures and one object pool out while it runs */
    EVENT_FESTIVAL_IN_YOUR_HONOR = 0x348,
    EVENT_HARVEST_SPRITE_OF_THE_MEADOW = 0x355,
    EVENT_HARVEST_SPRITE_OF_THE_TOWN = 0x356,
    EVENT_A_MOUNTAIN_HARVEST_SPRITE = 0x357,
    EVENT_A_MOUNTAINTOP_HARVEST_SPRITE = 0x358,
    EVENT_A_NICE_CATCH = 0x35c,
    EVENT_NAME_OF_THE_ISLAND = 0x35d,
    /* Wada's tower: in Shea and Wada's tent (MAP_TENT_ROOM) Wada accepts the player as a friend
     * and, the ground shaking, opens a way behind the tent's furniture (STAT_WADA_TOWER:
     * TENT_OBJ_DOGUB gives way to TENT_OBJ_DOGUA), leads the player through it to the Jungle and
     * leaves them there, welcome any time (STAT_RANCHER_POINTS + 100; EVENT_DOOR_TENT_LEFT starts
     * it, Script.bin 862) */
    EVENT_FRIEND_OF_WADA = 0x35e,
    EVENT_CREDITS = 0x360,
    /* unused: no script, map record or code starts it */
    EVENT_OPENING_FOR_GAME_EXHIBITIONS = 0x361,
    EVENT_ENDING_FOR_GAME_EXHIBITIONS = 0x362, /* unused: no script, map record or code starts it */
    /* The player's own events (untitled). */
    /* the collapse (Script.bin 835: at 0..5 h it sets STAT_COLLAPSED_AFTER_MIDNIGHT; then the
     * night, 886; docs/systems/player-condition.md) */
    EVENT_COLLAPSE = 0x343,
    /* the Teleport Stone's area list (Script.bin 863: PlayerUser's use of the stone; refused on
     * horseback or during another event) */
    EVENT_TELEPORT_STONE = 0x35f,
    EVENT_FISHING = 0x371, /* the Fishing Rod's cast and catch (docs/systems/fishing.md) */
    /* the night and the morning (Script.bin 886: the day change, the world tick, the morning
     * visits; docs/systems/script-vm.md) */
    EVENT_SLEEP = 0x376,
    /* The animals' tool events (docs/systems/script-vm.md). */
    EVENT_BRUSH = 0x363,         /* the Brush on one animal (AnimalActor::brush) */
    EVENT_BRUSH_CHARGED = 0x364, /* the charged Brush over the animals in reach */
    EVENT_PETTING = 0x365,       /* the petting minigame's event (minigame_event_get, class 1) */
    /* the Clippers on one sheep; the shearing minigame's event (class 3) */
    EVENT_SHEAR = 0x366,
    EVENT_SHEAR_CHARGED = 0x367, /* the charged Clippers over the sheep in reach */
    /* an animal touched while the player holds an item: the text that it cannot be petted */
    EVENT_PET_ITEM_HELD = 0x368,
    /* a calf, lamb or chick pushed into a door: refused (bank 2, entry 4) */
    EVENT_YOUNG_ANIMAL_AT_DOOR = 0x369,
    EVENT_HORSE_ITEM_HELD = 0x36a, /* the horse touched while the player holds an item */
    EVENT_ANIMAL_MEDICINE = 0x36b, /* SCRIPT_CMD_ANIMAL_RESET_STATUS cures the animal */
    /* the Milker on one animal; the milking minigame's event (class 2) */
    EVENT_MILK = 0x36c,
    EVENT_MILK_CHARGED = 0x36d, /* the charged Milker over the animals in reach */
    /* the mood minigames' start (AnimalActorBase::minigame_event; SCRIPT_CMD_MAP_LEAVE) */
    EVENT_ANIMAL_MINIGAME = 0x36e,
    EVENT_MIRACLE_POTION = 0x36f, /* the pregnancy */
    /* talking to an animal (Script.bin 880: its mood and pregnancy, bank 6) */
    EVENT_ANIMAL_TALK = 0x370,
    /* The mine (docs/systems/mines.md). */
    EVENT_MINE_STAIRS = 0x373,  /* Script.bin 883: asks whether to go down */
    EVENT_MINE_PITFALL = 0x374, /* Script.bin 884: a fall of 1..5 floors */
    EVENT_MINE_LADDER = 0x375,  /* Script.bin 885: out of the mine */
    /* The field's helpers. */
    /* a field message box: payload (bank, entry) (PlayerUser::message_queue) */
    EVENT_FIELD_MESSAGE = 0x377,
    /* the scene's first event on a map: payload the map (FieldScene::start_first_event); it starts
     * the festivals' Meadow setups */
    EVENT_MAP_ENTRY = 0x378,
    /* Chunks with nothing in them that nothing starts. */
    /* unknown: `end; end` and nothing else; no script, map record or code starts it */
    EVENT_UNK_882 = 0x372,
    /* unknown: the last chunk is empty (no bytes); nothing starts it */
    EVENT_UNK_889 = 0x379,
    /* The per-inhabitant event blocks: base + the inhabitant's NpcId
     * (InhabitantManager::touch_update starts a touched inhabitant's talk event, or its gift
     * reaction while the player holds an item). */
    /* the talk events (EVENT_GODDESS_OFFERING is NPC_PLAYER's slot) */
    EVENT_TALK_BASE = 0xbf,
    EVENT_GIFT_BASE = 0x123 /* the gift reactions */
};

#endif
