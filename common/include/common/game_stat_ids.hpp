/* game_stat_ids.hpp: the game stats' ids (GameState::stat_get / stat_set / stat_add_clamped;
 * bank 0 0x000..0x1FE one bit each, bank 1 0x1FF..0x2FA bytes, bank 2 0x2FB..0x30B halfwords,
 * bank 3 0x30C..0x313 words). A stat without a name is one the code and the scripts show no use
 * for. A stat's name comes from the game's English text (the scripts, the menus, Gannon's Build
 * list), so an inhabitant in a name goes by that English name ("Lanna", not her model name
 * LILY), as NpcId does (npc_ids.hpp). */
#ifndef IOH_GAME_STAT_IDS_HPP
#define IOH_GAME_STAT_IDS_HPP

/* The four stat banks (game_stat_bank_get): what GameState::stat_get / stat_set
 * and the limits tables (game_stat_limits.cpp) switch on. */
enum GameStatBank {
    STAT_BANK_BITS = 0,   /* 0x000..0x1FE, one bit each */
    STAT_BANK_BYTES = 1,  /* 0x1FF..0x2FA */
    STAT_BANK_HALVES = 2, /* 0x2FB..0x30B */
    STAT_BANK_WORDS = 3   /* 0x30C..0x313 */
};

/* Where the banks after the first start (game_stat_bank_get; each bank's arrays are indexed from
 * its first id), and the number of stat ids. */
enum GameStatBankFirst {
    STAT_BANK_BYTES_FIRST = 0x1FF,
    STAT_BANK_HALVES_FIRST = 0x2FB,
    STAT_BANK_WORDS_FIRST = 0x30C,
    STAT_ID_COUNT = 0x314
};

/* The banks' lengths: GameState's stat arrays and the limits tables (game_stat_limits.cpp). The bit
 * bank's tables hold 512 entries (16 words of bits), one more than its ids. */
#define STAT_BANK_BITS_COUNT 512
#define STAT_BANK_BYTES_COUNT (STAT_BANK_HALVES_FIRST - STAT_BANK_BYTES_FIRST)
#define STAT_BANK_HALVES_COUNT (STAT_BANK_WORDS_FIRST - STAT_BANK_HALVES_FIRST)
#define STAT_BANK_WORDS_COUNT (STAT_ID_COUNT - STAT_BANK_WORDS_FIRST)

enum GameStatId {
    /* The family (GameState::residents_and_family_come, marriage_state; SubShisanMain's family
     * rows). */
    /* the other protagonist is record 2 (Chelsea) while 0, record 1 (Mark) when set */
    STAT_PLAYER_IS_GIRL = 0,
    STAT_CHILD_BORN = 0x1,    /* SCRIPT_CMD_CHILD_BIRTH (the birth) sets it */
    STAT_MARRIED = 0x2,       /* SCRIPT_CMD_WEDDING (the wedding) sets it with STAT_SPOUSE */
    STAT_CHILD_IS_GIRL = 0x3, /* the child is record 13 while 0, 14 when set */
    /* Taro's forecast heard today (Script.bin 213), cleared nightly */
    STAT_FORECAST_HEARD = 0x4,

    /* The furniture the player owns. */
    STAT_TOOL_BOX_OWNED = 0x5,
    STAT_BEAUTY_BOX_OWNED = 0x6,
    STAT_CABINET_OWNED = 0x7,
    STAT_REFRIGERATOR_OWNED = 0x8,
    STAT_KITCHEN_OWNED = 0x9, /* Chen's store, Script.bin 818 */
    /* SubExtension's "Bath", "Restroom" and "Wife's Bed" / "Husband's Bed" rows */
    STAT_BATH_OWNED = 0xA,
    STAT_RESTROOM_OWNED = 0xB,
    STAT_SPOUSE_BED_OWNED = 0xC,
    STAT_KIDS_BED_OWNED = 0xD, /* the Kid's Bed */

    /* The ranch buildings. */
    STAT_COOP_BUILT = 0xE,
    STAT_COOP_BIN = 0xF,     /* SubExtension's coop page, "Shipng Bin" */
    STAT_INCUBATOR_0 = 0x10, /* the coop's four incubators, 16..19 (Script.bin 176..179) */
    STAT_INCUBATOR_1 = 0x11,
    STAT_INCUBATOR_2 = 0x12,
    STAT_INCUBATOR_3 = 0x13,
    STAT_COOP_FEEDER_0 = 0x14, /* the coop's twelve feeders, 20..31 (docs/systems/animals.md) */
    STAT_COOP_FEEDER_1 = 0x15,
    STAT_COOP_FEEDER_2 = 0x16,
    STAT_COOP_FEEDER_3 = 0x17,
    STAT_COOP_FEEDER_4 = 0x18,
    STAT_COOP_FEEDER_5 = 0x19,
    STAT_COOP_FEEDER_6 = 0x1A,
    STAT_COOP_FEEDER_7 = 0x1B,
    STAT_COOP_FEEDER_8 = 0x1C,
    STAT_COOP_FEEDER_9 = 0x1D,
    STAT_COOP_FEEDER_10 = 0x1E,
    STAT_COOP_FEEDER_11 = 0x1F,
    STAT_BARN_BUILT = 0x20,
    STAT_BARN_BIN = 0x21,       /* SubExtension's barn page, "Shipng Bin" */
    STAT_BIRTHING_PEN_0 = 0x22, /* the barn's four birthing pens, 34..37 */
    STAT_BIRTHING_PEN_1 = 0x23,
    STAT_BIRTHING_PEN_2 = 0x24,
    STAT_BIRTHING_PEN_3 = 0x25,
    STAT_BARN_FEEDER_0 = 0x26, /* the barn's twelve feeders, 38..49 */
    STAT_BARN_FEEDER_1 = 0x27,
    STAT_BARN_FEEDER_2 = 0x28,
    STAT_BARN_FEEDER_3 = 0x29,
    STAT_BARN_FEEDER_4 = 0x2A,
    STAT_BARN_FEEDER_5 = 0x2B,
    STAT_BARN_FEEDER_6 = 0x2C,
    STAT_BARN_FEEDER_7 = 0x2D,
    STAT_BARN_FEEDER_8 = 0x2E,
    STAT_BARN_FEEDER_9 = 0x2F,
    STAT_BARN_FEEDER_10 = 0x30,
    STAT_BARN_FEEDER_11 = 0x31,
    /* the two pet food bins (FieldScene::facility_items_place places their item 0x15A) */
    STAT_PET_FEEDER_0 = 0x32,
    STAT_PET_FEEDER_1 = 0x33,
    STAT_MAKER_SHED_BUILT = 0x34,
    STAT_MAKER_SHED_ENLARGED = 0x35,
    /* The makers (SubExtension's maker page, by its row labels; ShisanBuildCard::building_level
     * counts 8 points each). */
    STAT_CHEESE_MAKER_OWNED = 0x36,
    STAT_YARN_MAKER_OWNED = 0x37,
    STAT_MAYONNAISE_MAKER_OWNED = 0x38,
    STAT_YOGURT_MAKER_OWNED = 0x39,
    STAT_BUTTER_MAKER_OWNED = 0x3A,
    STAT_SEED_MAKER_OWNED = 0x3B,
    STAT_THRESHER_OWNED = 0x3C,
    STAT_FLOUR_MILL_OWNED = 0x3D,
    STAT_QUALITY_IMPROVER_OWNED = 0x3E,
    STAT_MAKER_SHED_BIN = 0x3F,
    STAT_GREENHOUSE_BUILT = 0x40,
    STAT_GREENHOUSE_ENLARGED = 0x41,
    STAT_GREENHOUSE_WATER_SPIGOT_BUILT = 0x42,
    STAT_GREENHOUSE_BIN = 0x43,
    /* the Supply Shed holds 999 of a material, with this set 65,535 */
    STAT_SUPPLY_SHED_ENLARGED = 0x44,
    /* Mirabelle's tools bought today (Script.bin 820 sets one on a purchase, the daily refresh
     * clears them); her list offers the tool again only while it is clear and the player holds
     * fewer than five */
    STAT_BRUSH_BOUGHT_TODAY = 0x45,
    STAT_MILKER_BOUGHT_TODAY = 0x46,
    /* the animal shop's supplies ever bought (Script.bin 820 sets one on a purchase of the row:
     * SHOP_ANIMAL_GOODS_BIRD_FEED .. SHOP_ANIMAL_GOODS_SHEEP_MIRACLE_POTION); no script and no code
     * reads them, nothing clears them */
    STAT_BIRD_FEED_BOUGHT = 0x47,
    STAT_FODDER_BOUGHT = 0x48,
    STAT_PET_FOOD_BOUGHT = 0x49,
    STAT_ANIMAL_MEDICINE_BOUGHT = 0x4A,
    STAT_COW_MIRACLE_POTION_BOUGHT = 0x4B,
    STAT_SHEEP_MIRACLE_POTION_BOUGHT = 0x4C,
    /* Mirabelle's tools ever bought from her (Script.bin 820 rows 63..66); all four remodel her
     * shop (BUILD_COND_ANIMAL_TOOLS) */
    STAT_BELL_BOUGHT = 0x4D,
    STAT_BRUSH_BOUGHT = 0x4E,
    STAT_MILKER_BOUGHT = 0x4F,
    STAT_CLIPPER_BOUGHT = 0x50,
    STAT_CLIPPER_BOUGHT_TODAY = 0x51,
    /* Gannon's tools bought today (Script.bin 821 sets one on a purchase, the daily refresh clears
     * them); his list offers the tool again only while it is clear and the player holds fewer than
     * five (ShopMain::stock_lumber_build) */
    STAT_HOE_BOUGHT_TODAY = 0x52,
    STAT_SICKLE_BOUGHT_TODAY = 0x53,
    STAT_AXE_BOUGHT_TODAY = 0x54,
    STAT_HAMMER_BOUGHT_TODAY = 0x55,
    STAT_WATERING_CAN_BOUGHT_TODAY = 0x56,
    /* a new recipe made today at the Diner (Script.bin 824) / the Cafe (825): set when the cook's
     * try succeeds (SCRIPT_CMD_RECIPE_LEARN learns the recipe), tested before the next try, cleared
     * nightly */
    STAT_DINER_RECIPE_MADE_TODAY = 0x57,
    STAT_CAFE_RECIPE_MADE_TODAY = 0x58,

    STAT_WONDERFUL_BOUGHT_TODAY = 0x59, /* Chen's shop */
    /* Pierre's house 90, Lanna's 91, Denny's 92 (docs/systems/development.md) */
    STAT_PIERRE_HOUSE_BUILT = 0x5A,
    STAT_LANNA_HOUSE_BUILT = 0x5B,
    STAT_DENNY_HOUSE_BUILT = 0x5C,
    STAT_SEAWEED_TODAY = 0x5D, /* the seaweed is on its rock today (Script.bin 183) */

    /* The heart events (Script.bin 503..610, nine a candidate): sixteen flags for each marriage
     * candidate, npc ids 1..12 in order, read as STAT_HEART_EVENTS_<candidate> + a HeartEventFlag.
     * The inhabitants' talk scripts (Script.bin 0xBF + id) test them to pick their lines. */
    STAT_HEART_EVENTS_MARK = 0x5E,
    STAT_HEART_EVENTS_CHELSEA = 0x6E,
    STAT_HEART_EVENTS_VAUGHN = 0x7E,
    STAT_HEART_EVENTS_ELLIOT = 0x8E,
    STAT_HEART_EVENTS_DENNY = 0x9E,
    STAT_HEART_EVENTS_SHEA = 0xAE,
    STAT_HEART_EVENTS_PIERRE = 0xBE,
    STAT_HEART_EVENTS_JULIA = 0xCE,
    STAT_HEART_EVENTS_NATALIE = 0xDE,
    STAT_HEART_EVENTS_LANNA = 0xEE,
    STAT_HEART_EVENTS_SABRINA = 0xFE,
    STAT_HEART_EVENTS_WITCH_PRINCESS = 0x10E,
    /* The rival couples' flags, seven a couple, read as STAT_RIVAL_EVENTS_<couple> + a
     * RivalCoupleFlag (the events Script.bin 611..626; the weddings 651..654, the doctor's news
     * 667..670 and the leaving for the birth 683..686). */
    STAT_RIVAL_EVENTS_ELLIOT_JULIA = 0x11E,
    STAT_RIVAL_EVENTS_VAUGHN_SABRINA = 0x125,
    STAT_RIVAL_EVENTS_DENNY_LANNA = 0x12C,
    STAT_RIVAL_EVENTS_PIERRE_NATALIE = 0x133,

    /* The family's yearly events at the house (Script.bin 20 starts each, 18:00-21:59, only
     * while its flag is 0). Each event's script op sets its flag (+100 rancher points,
     * SCRIPT_CMD_ANNIVERSARY_SEEN .. SCRIPT_CMD_CHILD_BIRTHDAY_SEEN); cleared on Spring 1. */
    STAT_ANNIVERSARY_EVENT_SEEN = 0x13A,    /* SCRIPT_CMD_ANNIVERSARY_SEEN, events 691..702 */
    STAT_CHILD_BIRTHDAY_EVENT_SEEN = 0x13B, /* SCRIPT_CMD_CHILD_BIRTHDAY_SEEN, events 443..454 */
    /* SCRIPT_CMD_SPOUSE_BIRTHDAY_SEEN, events 455..466; SCRIPT_CMD_PLAYER_BIRTHDAY_SEEN also sets
     * it on a shared birthday */
    STAT_SPOUSE_BIRTHDAY_EVENT_SEEN = 0x13C,
    /* set by the gift scripts (Script.bin 292..) when the player gives the spouse a gift on their
     * birthday; the spouse's birthday events 455..466 read it */
    STAT_SPOUSE_BIRTHDAY_GIFT_GIVEN = 0x13D,
    STAT_PLAYER_BIRTHDAY_EVENT_SEEN = 0x13E, /* SCRIPT_CMD_PLAYER_BIRTHDAY_SEEN, events 467..478 */
    /* set by SCRIPT_CMD_PREGNANCY; the nights count STAT_DAYS_EXPECTING while it stands */
    STAT_EXPECTING = 0x13F,
    /* set by SCRIPT_CMD_CHILD_BIRTH with STAT_CHILD_BORN; GameState::expecting_child holds while
     * STAT_EXPECTING is set and this is not */
    STAT_BIRTH_DONE = 0x140,
    /* The child's two events, once each (never cleared): the crawling child at the ranch
     * (Script.bin 2 starts 479..490 only while 0; their SCRIPT_CMD_CHILD_CRAWLING_SEEN sets it)
     * and the walk (Script.bin 20 starts 491..502; SCRIPT_CMD_CHILD_WALK_SEEN) */
    STAT_CHILD_CRAWLING_EVENT_SEEN = 0x141,
    STAT_CHILD_WALK_EVENT_SEEN = 0x142,
    /* New Year's Day: set by the festival's scene (Script.bin 703); the Meadow entry (Script.bin
     * 16) starts the festival on Spring 1 (from year 1) only while it is 0. Cleared on Spring 1. */
    STAT_NEW_YEARS_DAY_HELD = 0x143,
    /* The Goddess Festival (docs/systems/festivals.md): Nathan and Alisa plan it in the Church
     * (Script.bin 705; festival_resolve holds it only then); on Spring 7 a single candidate of the
     * other sex with 30,000 friendship points or more offers, in their talk, a choice that asks
     * them to the Goddess Festival: their asked flag is set whatever the answer, a Yes sets
     * STAT_GODDESS_FESTIVAL_HAS_DATE and the date's code STAT_GODDESS_FESTIVAL_DATE. Cleared on
     * Spring 1. */
    STAT_GODDESS_FESTIVAL_PLANNED = 0x144,
    /* set by the morning visit that announces it (Script.bin 706: the festival is tomorrow at
     * 10:00); the married player's morning (Script.bin 886) reads it */
    STAT_GODDESS_FESTIVAL_ANNOUNCED = 0x145,
    STAT_GODDESS_FESTIVAL_HAS_DATE = 0x146,
    STAT_GODDESS_FESTIVAL_ASKED_CHELSEA = 0x147,
    STAT_GODDESS_FESTIVAL_ASKED_JULIA = 0x148,
    STAT_GODDESS_FESTIVAL_ASKED_NATALIE = 0x149,
    STAT_GODDESS_FESTIVAL_ASKED_LANNA = 0x14A,
    STAT_GODDESS_FESTIVAL_ASKED_SABRINA = 0x14B,
    STAT_GODDESS_FESTIVAL_ASKED_MARK = 0x14C,
    STAT_GODDESS_FESTIVAL_ASKED_VAUGHN = 0x14D,
    STAT_GODDESS_FESTIVAL_ASKED_ELLIOT = 0x14E,
    STAT_GODDESS_FESTIVAL_ASKED_DENNY = 0x14F,
    STAT_GODDESS_FESTIVAL_ASKED_PIERRE = 0x150,
    /* set by the festival morning's visit (Script.bin 708): on Spring 8 the date (or the spouse)
     * calls at the farmhouse (come to pick the player up) and waits; the morning visits (886) run
     * it only while 0, the Meadow entry (16) walks in with the partner (787) only while 1, and the
     * farmhouse entry (20) runs the "You're late" scene (709) only while 1. Cleared on Spring 1. */
    STAT_GODDESS_FESTIVAL_PARTNER_CALLED = 0x151,
    /* set when the partner's festival is missed (Script.bin 709: back home too late, it is no use
     * going to the festival now, -10,000 friendship points; Script.bin 707 sets it too, its caller
     * not found); the Meadow entry (16) walks in with the partner only while 0. Cleared on Spring
     * 1. */
    STAT_GODDESS_FESTIVAL_PARTNER_MISSED = 0x152,
    /* set by the festival's Meadow scene (Script.bin 710); on Spring 8 the Meadow entry (Script.bin
     * 16) starts the festival (711 from 10:00 to 18:00) only while it is 0 */
    STAT_GODDESS_FESTIVAL_HELD = 0x153,
    /* Spring Thanksgiving: a boy player's Cookie or Chocolate Cookie to a bachelorette on Spring 14
     * (her gift script sets her mark; cleared on Spring 1); a girl player's bachelors' visits on
     * Spring 14 (Script.bin 712 from the farmhouse door 20; cleared on Fall 1). */
    STAT_SPRING_THANKSGIVING_GIFT_CHELSEA = 0x154,
    STAT_SPRING_THANKSGIVING_GIFT_JULIA = 0x155,
    STAT_SPRING_THANKSGIVING_GIFT_NATALIE = 0x156,
    STAT_SPRING_THANKSGIVING_GIFT_LANNA = 0x157,
    STAT_SPRING_THANKSGIVING_GIFT_SABRINA = 0x158,
    STAT_SPRING_THANKSGIVING_GIFT_WITCH_PRINCESS = 0x159,
    STAT_SPRING_THANKSGIVING_VISIT_MARK = 0x15A,
    STAT_SPRING_THANKSGIVING_VISIT_VAUGHN = 0x15B,
    STAT_SPRING_THANKSGIVING_VISIT_ELLIOT = 0x15C,
    STAT_SPRING_THANKSGIVING_VISIT_DENNY = 0x15D,
    STAT_SPRING_THANKSGIVING_VISIT_SHEA = 0x15E,
    STAT_SPRING_THANKSGIVING_VISIT_PIERRE = 0x15F,
    /* The year's festivals, in calendar order (cleared on Spring 1, but for
     * STAT_FIREWORKS_ANNOUNCED and STAT_SNOW_FESTIVAL_ANNOUNCED, which nothing clears). Each
     * festival has up to five flags, named by the scripts that write and read them (Script.bin,
     * scanned for literal stats in its SCRIPT_CMD_STAT_* commands): ANNOUNCED  set by the morning
     * visit the day before (Script.bin 886, the morning, runs the visit only while 0);
     * ENTERED    the player entered (an animal at the registration visit, a crop / fish at the
     * inhabitant's talk);
     * HELD       set by the festival's Meadow scene; the Meadow entry (Script.bin 16) starts the
     * festival only
     *            while 0;
     * WON        the player's entry won;
     * NO_SHOW    the next morning's visit after an entered animal festival the player skipped (the
     * organizer
     *            scolds the player for not showing up); 886 runs it only while 0. */
    /* Script.bin 714 (0x2CA), Mirabelle's registration visit */
    STAT_SHEEP_FESTIVAL_ANNOUNCED = 0x160,
    STAT_SHEEP_FESTIVAL_ENTERED = 0x161,
    STAT_SHEEP_FESTIVAL_HELD = 0x162, /* Script.bin 715 */
    STAT_SHEEP_FESTIVAL_WON = 0x163,
    STAT_SHEEP_FESTIVAL_NO_SHOW = 0x164, /* Script.bin 717 */
    /* Script.bin 718: the Cooking Festival's sign-up notice */
    STAT_COOKING_FESTIVAL_ANNOUNCED = 0x165,
    /* Script.bin 719, the Meadow's registration set-up */
    STAT_COOKING_FESTIVAL_SIGN_UP_HELD = 0x166,
    STAT_COOKING_FESTIVAL_HELD = 0x167, /* Script.bin 720 */
    /* signed up for the Cooking Festival with Pierre (his talk, Script.bin 198; the Meadow's set-up
     * 719 clears it) */
    STAT_COOKING_FESTIVAL_SIGNED_UP = 0x168,
    /* Pierre's talk (198) sets it, the festival (720) reads it */
    STAT_COOKING_FESTIVAL_ENTERED = 0x169,
    /* Script.bin 722: Felicia announces the Crop Festival */
    STAT_SPRING_CROP_FESTIVAL_ANNOUNCED = 0x16A,
    STAT_SPRING_CROP_FESTIVAL_HELD = 0x16B, /* Script.bin 723 */
    STAT_SPRING_CROP_FESTIVAL_ENTERED = 0x16C,
    STAT_SPRING_CROP_FESTIVAL_WON = 0x16D,
    STAT_CHICKEN_FESTIVAL_ANNOUNCED = 0x16E, /* Script.bin 725 (0x2D5), the registration visit */
    STAT_CHICKEN_FESTIVAL_ENTERED = 0x16F,
    STAT_CHICKEN_FESTIVAL_HELD = 0x170, /* Script.bin 727 */
    STAT_CHICKEN_FESTIVAL_WON = 0x171,
    STAT_CHICKEN_FESTIVAL_NO_SHOW = 0x172, /* Script.bin 728 */
    /* Script.bin 729: "we're having the Mining Festival tomorrow" */
    STAT_MINING_FESTIVAL_ANNOUNCED = 0x173,
    STAT_MINING_FESTIVAL_HELD = 0x174, /* Script.bin 730 */
    STAT_MINING_FESTIVAL_ENTERED = 0x175,
    STAT_MINING_FESTIVAL_WON = 0x176,
    STAT_HORSE_FESTIVAL_ANNOUNCED = 0x177, /* Script.bin 732 (0x2DC), the registration visit */
    STAT_HORSE_FESTIVAL_ENTERED = 0x178,
    STAT_HORSE_FESTIVAL_HELD = 0x179, /* Script.bin 733 */
    STAT_HORSE_FESTIVAL_WON = 0x17A,
    STAT_HORSE_FESTIVAL_NO_SHOW = 0x17B, /* Script.bin 735 */
    /* Gannon's announcements the day before (Script.bin 736; the Snow Festival's 758 below);
     * festival_resolve holds each festival only then */
    STAT_FIREWORKS_ANNOUNCED = 0x17C,
    STAT_FIREWORKS_HELD = 0x17D, /* Script.bin 737 (with a date) and 738 */
    /* Script.bin 740: "tomorrow is the Summer Crop Festival!" */
    STAT_SUMMER_CROP_FESTIVAL_ANNOUNCED = 0x17E,
    STAT_SUMMER_CROP_FESTIVAL_HELD = 0x17F, /* Script.bin 741 */
    STAT_SUMMER_CROP_FESTIVAL_ENTERED = 0x180,
    STAT_SUMMER_CROP_FESTIVAL_WON = 0x181,
    /* Script.bin 743: "the Harvest Festival is tomorrow" */
    STAT_HARVEST_FESTIVAL_ANNOUNCED = 0x182,
    STAT_HARVEST_FESTIVAL_HELD = 0x183,  /* Script.bin 744, Felicia's pot */
    STAT_COW_FESTIVAL_ANNOUNCED = 0x184, /* Script.bin 746 (0x2EA), the registration visit */
    STAT_COW_FESTIVAL_ENTERED = 0x185,
    STAT_COW_FESTIVAL_HELD = 0x186, /* Script.bin 747 */
    STAT_COW_FESTIVAL_WON = 0x187,
    STAT_COW_FESTIVAL_NO_SHOW = 0x188,    /* Script.bin 749 */
    STAT_RICE_FESTIVAL_ANNOUNCED = 0x189, /* Script.bin 750, Taro: "I'm throwing a festival" */
    STAT_RICE_FESTIVAL_HELD = 0x18A,      /* Script.bin 751 */
    /* Script.bin 753: "tomorrow is the Fall Crop Festival!" */
    STAT_FALL_CROP_FESTIVAL_ANNOUNCED = 0x18B,
    STAT_FALL_CROP_FESTIVAL_HELD = 0x18C, /* Script.bin 754 */
    STAT_FALL_CROP_FESTIVAL_ENTERED = 0x18D,
    STAT_FALL_CROP_FESTIVAL_WON = 0x18E,
    /* the Pumpkin Festival's visitors at the farmhouse door (Script.bin 20 starts 756 for
     * Charlie 6-8, Eliza 8-10, Popuri 10-12 only while their flag is 0; 756 writes it), and the
     * married player's family visit (757, 14-18) */
    STAT_PUMPKIN_FESTIVAL_VISIT_CHARLIE = 0x18F,
    STAT_PUMPKIN_FESTIVAL_VISIT_ELIZA = 0x190,
    STAT_PUMPKIN_FESTIVAL_VISIT_POPURI = 0x191,
    STAT_PUMPKIN_FESTIVAL_FAMILY_VISIT = 0x192,
    STAT_SNOW_FESTIVAL_ANNOUNCED = 0x193, /* Gannon, Script.bin 758 */
    STAT_SNOW_FESTIVAL_HELD = 0x194,      /* Script.bin 759 */
    STAT_DOG_FESTIVAL_ANNOUNCED = 0x195,  /* Script.bin 761 (0x2F9), the registration visit */
    STAT_DOG_FESTIVAL_ENTERED = 0x196,
    STAT_DOG_FESTIVAL_HELD = 0x197, /* Script.bin 762 */
    STAT_DOG_FESTIVAL_WON = 0x198,
    STAT_DOG_FESTIVAL_NO_SHOW = 0x199, /* Script.bin 764 */
    /* Winter Thanksgiving: a girl player's Chocolate or Chocolate Cake to a bachelor on Winter 14
     * (his gift script sets his mark; cleared on Fall 1); a boy player's bachelorettes' visits on
     * Winter 14 (Script.bin 765; cleared on Spring 1). */
    STAT_WINTER_THANKSGIVING_VISIT_CHELSEA = 0x19A,
    STAT_WINTER_THANKSGIVING_VISIT_JULIA = 0x19B,
    STAT_WINTER_THANKSGIVING_VISIT_NATALIE = 0x19C,
    STAT_WINTER_THANKSGIVING_VISIT_LANNA = 0x19D,
    STAT_WINTER_THANKSGIVING_VISIT_SABRINA = 0x19E,
    STAT_WINTER_THANKSGIVING_VISIT_WITCH_PRINCESS = 0x19F,
    STAT_WINTER_THANKSGIVING_GIFT_MARK = 0x1A0,
    STAT_WINTER_THANKSGIVING_GIFT_VAUGHN = 0x1A1,
    STAT_WINTER_THANKSGIVING_GIFT_ELLIOT = 0x1A2,
    STAT_WINTER_THANKSGIVING_GIFT_DENNY = 0x1A3,
    STAT_WINTER_THANKSGIVING_GIFT_SHEA = 0x1A4,
    STAT_WINTER_THANKSGIVING_GIFT_PIERRE = 0x1A5,
    /* Script.bin 767: Denny announces the Fishing Contest for tomorrow */
    STAT_FISHING_CONTEST_ANNOUNCED = 0x1A6,
    STAT_FISHING_CONTEST_HELD = 0x1A7,    /* Script.bin 768 */
    STAT_FISHING_CONTEST_ENTERED = 0x1A8, /* Denny's talk (Script.bin 196) */
    STAT_FISHING_CONTEST_WON = 0x1A9,
    /* Lanna took first place in the Fishing Contest: Script.bin 768 stores (the winner == Lanna's
     * entry), Lanna's talk (201) picks her winner's or her loser's line by it. Cleared on Spring
     * 1. */
    STAT_FISHING_CONTEST_LANNA_WON = 0x1AA,
    /* Unused: only Script.bin 770 sets it (to 1, and ends; no script names 770 and no code
     * starts it), no script or code reads it; cleared on Spring 1. */
    STAT_UNUSED_1AB = 0x1AB,
    /* Starry Night (docs/systems/festivals.md): on Winter 23 a single candidate with 30,000
     * friendship points or more invites the player in their talk, once (their asked flag; the
     * host's code in STAT_STARRY_NIGHT_HOST). Cleared on Spring 1. */
    STAT_STARRY_NIGHT_ASKED_CHELSEA = 0x1AC,
    STAT_STARRY_NIGHT_ASKED_JULIA = 0x1AD,
    STAT_STARRY_NIGHT_ASKED_NATALIE = 0x1AE,
    STAT_STARRY_NIGHT_ASKED_LANNA = 0x1AF,
    STAT_STARRY_NIGHT_ASKED_SABRINA = 0x1B0,
    STAT_STARRY_NIGHT_ASKED_WITCH_PRINCESS = 0x1B1,
    STAT_STARRY_NIGHT_ASKED_MARK = 0x1B2,
    STAT_STARRY_NIGHT_ASKED_VAUGHN = 0x1B3,
    STAT_STARRY_NIGHT_ASKED_ELLIOT = 0x1B4,
    STAT_STARRY_NIGHT_ASKED_DENNY = 0x1B5,
    STAT_STARRY_NIGHT_ASKED_SHEA = 0x1B6,
    STAT_STARRY_NIGHT_ASKED_PIERRE = 0x1B7,
    /* the Starry Night dinners: set by every host's dinner (Script.bin 771..782), read by the
     * hosts' doors (Script.bin 20, 26, 27, 31..33, 39, 40), which start the dinner only while 0 */
    STAT_STARRY_NIGHT_DINNER_HELD = 0x1B8,
    /* the married player's dinner (Script.bin 783, from the door 20) */
    STAT_STARRY_NIGHT_FAMILY_DINNER_HELD = 0x1B9,
    STAT_NEW_YEARS_EVE_HELD = 0x1BA, /* Script.bin 784; the Meadow entry (16) reads it */
    /* the festival latch: festival predicates, cleared by the daily refresh */
    STAT_FESTIVAL_ACTIVE = 0x1BB,
    /* the rival couple back from Mineral Town with their child (Script.bin 690, 688, 689, 687) */
    STAT_RIVAL_PIERRE_NATALIE_RETURNED = 0x1BC,
    STAT_RIVAL_ELLIOT_JULIA_RETURNED = 0x1BD,
    STAT_RIVAL_DENNY_LANNA_RETURNED = 0x1BE,
    STAT_RIVAL_VAUGHN_SABRINA_RETURNED = 0x1BF,
    /* The scenes seen once, each set by its own event; the caller starts it only while 0. The
     * island's prosperity (Script.bin 886, the night, starts them in order:
     * EVENT_A_GROWING_ISLAND, then _30 and _40, each after the one before it). */
    STAT_A_GROWING_ISLAND_SEEN = 0x1C0,
    STAT_ISLAND_PROSPERITY_30_SEEN = 0x1C1,
    STAT_ISLAND_PROSPERITY_40_SEEN = 0x1C2,
    /* set at the end of EVENT_WALK_THIS_WAY, the new game's opening scene; nothing reads it */
    STAT_WALK_THIS_WAY_SEEN = 0x1C3,
    /* EVENT_FESTIVAL_IN_YOUR_HONOR (the night starts it only while 0); EVENT_CREDITS sets it too */
    STAT_FESTIVAL_IN_YOUR_HONOR_SEEN = 0x1C4,
    /* the rice paddies found: Charlie's event 859 sets it (a Yellow Wonderful on the Hammer);
     * Chen's Rice seeds and Teleport Stone rows need it */
    STAT_RICE_PADDY_FOUND = 0x1C5,
    STAT_WADA_TOWER = 0x1C6, /* Wada's tower */
    /* the Goddess's offering (Script.bin 191) starts it only while 0 */
    STAT_NAME_OF_THE_ISLAND_SEEN = 0x1C7,
    /* The remodeled buildings' scenes, each started by the building's door only while 0. */
    STAT_REMODELED_CHURCH_SEEN = 0x1C8,
    STAT_CHENS_REMODELED_SHOP_SEEN = 0x1C9,
    STAT_TAROS_REMODELED_HOUSE_SEEN = 0x1CA,
    STAT_ELIZA_CHECKS_IN_SEEN = 0x1CB, /* Gannon's shop door */
    STAT_THE_REMODELED_ANIMAL_SHOP_SEEN = 0x1CC,
    STAT_GANNON_EXPANDS_THE_DINER_SEEN = 0x1CD,
    STAT_CAFETERIA_CONSTRUCTION_SEEN = 0x1CE,
    STAT_GANNONS_HANDIWORK_AT_THE_INN_SEEN = 0x1CF,
    STAT_UPGRADED_INN_SEEN = 0x1D0, /* the Hotel's door */
    STAT_REGIS_REMODELS_SEEN = 0x1D1,
    STAT_A_NICE_CATCH_SEEN = 0x1D2, /* the farmhouse's way out */
    /* Charlie's two lessons at Chen's store door; his talk opens his shop (Script.bin 819) once
     * either is seen */
    STAT_EQUIPPING_WONDERFUL_STONES_SEEN = 0x1D3,
    STAT_HOW_TO_MAKE_ACCESSORIES_SEEN = 0x1D4,
    /* The Harvest Sprites met, each on a way between two maps (an EVENT_EXIT_* script). */
    STAT_BEN_MET = 0x1D5,
    STAT_KALEN_MET = 0x1D6, /* most festivals need it (festival_resolve) */
    STAT_MANFRED_MET = 0x1D7,
    STAT_NEIL_MET = 0x1D8,
    STAT_EARL_MET = 0x1D9,
    STAT_ROCK_MET = 0x1DA,
    /* the mining lesson (Script.bin 831, started by the mine entrance) given; the records' ore
     * page needs it */
    STAT_MINING_LESSON_GIVEN = 0x1DB,
    STAT_DINER_ENTERED = 0x1DC, /* Script.bin 35 */
    STAT_CAFE_ENTERED = 0x1DD,  /* Script.bin 34 */
    /* the completion scenes started (Goddess's 846 / 847 / 848: completion_checks.cpp) */
    STAT_ALL_SHIPPED_SCENE = 0x1DE,
    STAT_ALL_FISH_SCENE = 0x1DF,
    STAT_ALL_MINE_FINDS_SCENE = 0x1E0,
    /* the Goddess's floor-255 reward (Script.bin 844): flipped on every visit; while 0 she gives an
     * item, while 1 a recipe (STAT_MINE_GODDESS_RECIPES_TAUGHT), or an item again once all 18 are
     * taught */
    STAT_MINE_GODDESS_RECIPE_TURN = 0x1E1,
    STAT_HORSE_GIVEN = 0x1E2, /* Chen's horse scene, event 812 */
    STAT_DOG_GIVEN = 0x1E3,   /* Mirabelle's dog scene, event 813 */
    /* Taro's year-1 morning lessons, each set when given (Script.bin 886, the wake-up) */
    STAT_CROP_LESSON_GIVEN = 0x1E4,     /* Spring 4, event 827 */
    STAT_TOOLS_LESSON_GIVEN = 0x1E5,    /* Spring 6, event 830: the Hammer and the Axe */
    STAT_SHIPPING_LESSON_GIVEN = 0x1E6, /* Spring 5, event 834 */
    STAT_PHONE_LESSON_GIVEN = 0x1E7,    /* Spring 7, event 833 */
    /* EVENT_ABOUT_MINES (the mine entrance's door starts it only while 0; it sets
     * STAT_MINING_LESSON_GIVEN too) */
    STAT_ABOUT_MINES_SEEN = 0x1E8,
    STAT_ABOUT_GREENHOUSES_SEEN = 0x1E9, /* set by EVENT_ABOUT_GREENHOUSES; nothing reads it */
    /* a collapse between 0:00 and 5:59 (Script.bin 835): 886 then runs the night update once, and
     * the night's payout skips the sleep bonus */
    STAT_COLLAPSED_AFTER_MIDNIGHT = 0x1EA,
    /* set by the night that finishes one of the piece's upgrades (game_stats_daily_refresh) */
    STAT_TOOL_BOX_UPGRADE_FINISHED = 0x1EB,
    STAT_REFRIGERATOR_UPGRADE_FINISHED = 0x1EC,
    STAT_CABINET_UPGRADE_FINISHED = 0x1ED,
    STAT_BEAUTY_BOX_UPGRADE_FINISHED = 0x1EE,

    /* Bank 1, bytes. */
    STAT_PLAYER_BIRTHDAY_SEASON = 0x200, /* is_player_birthday */
    STAT_PLAYER_BIRTHDAY_DAY = 0x201,
    STAT_RUCKSACK_PAGES = 0x202, /* 12 spaces a page */
    STAT_FIANCE = 0x203,         /* the record engaged to, 0xFF none */
    STAT_DAYS_ENGAGED = 0x204,   /* +1 a night while engaged; the wedding at 7 */
    STAT_SPOUSE = 0x205,         /* the record married to (GameState::marriage_state) */
    /* the wedding's date: SubShisanMain's spouse row, SubCalendar's anniversary (season and day) */
    STAT_WEDDING_YEAR = 0x206,
    STAT_WEDDING_SEASON = 0x207,
    STAT_WEDDING_DAY = 0x208,
    /* +1 a night married and not expecting (Kid's Bed at 30) */
    STAT_DAYS_MARRIED = 0x209,
    STAT_DAYS_EXPECTING = 0x20A, /* +1 a night while expecting */
    STAT_MINE_FLOOR = 0x20B,     /* the floor the player is on (docs/systems/mines.md) */
    STAT_CHILD_STAGE = 0x20C,    /* the child's growth stage 0..2 (npc_model's growth tables) */
    /* the child's birth date: SubShisanMain's child row, is_child_birthday (season and day) */
    STAT_CHILD_BIRTH_YEAR = 0x20D,
    STAT_CHILD_BIRTHDAY_SEASON = 0x20E,
    STAT_CHILD_BIRTHDAY_DAY = 0x20F,
    /* dishes cooked this season (CookWindow::dish_result_apply +1; cleared on each season's day 0;
     * appear.xbb's moving out / back tests read it) */
    STAT_DISHES_COOKED_SEASON = 0x210,
    STAT_HOUSE_SIZE = 0x211, /* the house's map */
    /* What each storage piece is made of, 0 Lumber, 1 Material Stone, 2 Gold Lumber, 3 Mythic Stone
     * (BoxTool's pages, ShisanBuildCard::building_level's Mythic Stone point). */
    STAT_TOOL_BOX_MATERIAL = 0x212,
    STAT_BEAUTY_BOX_MATERIAL = 0x213,
    STAT_CABINET_MATERIAL = 0x214,
    STAT_REFRIGERATOR_MATERIAL = 0x215,
    /* The coop's and the barn's pages (SubExtension): the size (CoopSize, BarnSize; the barn's
     * picks its map, AnimalActor::door_transfer), the incubators / birthing pens and the feeders
     * built, the Feed Dispenser's stage 0..2; the stable has only the dispenser. */
    STAT_COOP_SIZE = 0x216,
    STAT_COOP_INCUBATOR_COUNT = 0x217,
    STAT_COOP_FEEDER_COUNT = 0x218,
    STAT_COOP_DISPENSER_STAGE = 0x219,
    /* the nights an incubator's egg has sat, 0x21A..0x21D (SCRIPT_CMD_ANIMAL_DAY_CHANGE +1 a night;
     * hatches at 3: docs/systems/animals.md) */
    STAT_INCUBATOR_NIGHTS_0 = 0x21A,
    STAT_INCUBATOR_NIGHTS_1 = 0x21B,
    STAT_INCUBATOR_NIGHTS_2 = 0x21C,
    STAT_INCUBATOR_NIGHTS_3 = 0x21D,
    /* the quality of the egg each incubator holds (its incubator event, Script.bin 176..179, stores
     * the held egg's); the hatch (Script.bin 815) gives the chick 5 / 2 of it */
    STAT_INCUBATOR_EGG_QUALITY_0 = 0x21E,
    STAT_INCUBATOR_EGG_QUALITY_1 = 0x21F,
    STAT_INCUBATOR_EGG_QUALITY_2 = 0x220,
    STAT_INCUBATOR_EGG_QUALITY_3 = 0x221,
    STAT_BARN_SIZE = 0x222,
    STAT_BARN_PEN_COUNT = 0x223,
    STAT_BARN_FEEDER_COUNT = 0x224,
    STAT_BARN_DISPENSER_STAGE = 0x225,
    STAT_STABLE_DISPENSER_STAGE = 0x226,
    STAT_STORAGES_BUILT = 0x227,    /* StoragesBuilt bits */
    STAT_GREENHOUSE_SEASON = 0x228, /* the season the greenhouse grows */
    /* The contests' wins and the animal festivals' places: each festival's script adds 1 on its
     * result (with STAT_FESTIVALS_WON for a win); SubShisanMain's "Event Result" box shows the four
     * wins under their icons and the five festivals' firsts, seconds and thirds summed by crown. */
    STAT_COOKING_FESTIVAL_WINS = 0x229, /* script 0x2D0 */
    STAT_MINING_FESTIVAL_WINS = 0x22A,  /* script 0x2DA */
    STAT_CROP_FESTIVAL_WINS = 0x22B,    /* scripts 0x2D3, 0x2E5, 0x2F2 (all three) */
    STAT_FISHING_CONTEST_WINS = 0x22C,  /* script 0x300 */
    STAT_COW_FESTIVAL_FIRST = 0x22D,    /* script 0x2EB; then SECOND, THIRD */
    STAT_COW_FESTIVAL_SECOND = 0x22E,
    STAT_COW_FESTIVAL_THIRD = 0x22F,
    STAT_SHEEP_FESTIVAL_FIRST = 0x230, /* script 0x2CB */
    STAT_SHEEP_FESTIVAL_SECOND = 0x231,
    STAT_SHEEP_FESTIVAL_THIRD = 0x232,
    STAT_CHICKEN_FESTIVAL_FIRST = 0x233, /* script 0x2D7 */
    STAT_CHICKEN_FESTIVAL_SECOND = 0x234,
    STAT_CHICKEN_FESTIVAL_THIRD = 0x235,
    STAT_DOG_FESTIVAL_FIRST = 0x236, /* script 0x2FA */
    STAT_DOG_FESTIVAL_SECOND = 0x237,
    STAT_DOG_FESTIVAL_THIRD = 0x238,
    STAT_HORSE_FESTIVAL_FIRST = 0x239, /* script 0x2DD */
    STAT_HORSE_FESTIVAL_SECOND = 0x23A,
    STAT_HORSE_FESTIVAL_THIRD = 0x23B,
    STAT_FESTIVALS_WON_YEAR = 0x23C, /* cleared on Spring 1 */
    /* the makers' products made (maker scripts 121..125; AppearData's visitors read them) */
    STAT_CHEESE_MADE = 0x23D,
    STAT_YARN_MADE = 0x23E,
    STAT_MAYONNAISE_MADE = 0x23F,
    STAT_YOGURT_MADE = 0x240,
    STAT_BUTTER_MADE = 0x241,
    STAT_ITEMS_SHIPPED_SEASON = 0x242,
    /* GameState::shipping_add's kinds, counted with STAT_ITEMS_SHIPPED_SEASON (cleared on the
     * season's first night) */
    STAT_FISH_SHIPPED_SEASON = 0x243,       /* ITEM_FISH_S..ITEM_FISH_L */
    STAT_RICE_SHIPPED_SEASON = 0x244,       /* ITEM_RICE, ITEM_RAW_RICE */
    STAT_ORE_SHIPPED_SEASON = 0x245,        /* ITEM_JUNK_ORE..ITEM_AMETHYST */
    STAT_VEGETABLES_SHIPPED_SEASON = 0x246, /* ITEM_TURNIP..ITEM_BELL_PEPPER */
    STAT_FRUIT_SHIPPED_SEASON = 0x247,      /* ITEM_PEACH..ITEM_GRAPE */
    STAT_CHEESE_SHIPPED_SEASON = 0x248,
    STAT_YARN_SHIPPED_SEASON = 0x249,
    STAT_MAYONNAISE_SHIPPED_SEASON = 0x24A,
    STAT_YOGURT_SHIPPED_SEASON = 0x24B,
    STAT_BUTTER_SHIPPED_SEASON = 0x24C,
    STAT_MINE_LOWEST_FLOOR = 0x24D, /* SubMine's "Lowest Flr" */
    /* The Wonderful slots of each tool the shops sell today, rolled every night to 1..min(year + 3,
     * 10) (the year from 0); the price is 1000 G x the slots (docs/systems/items-and-rucksack.md).
     * The animal shop's three: */
    STAT_SHOP_BRUSH_SLOTS = 0x24E,
    STAT_SHOP_MILKER_SLOTS = 0x24F,
    STAT_SHOP_CLIPPER_SLOTS = 0x250,
    /* the Wonderful Chen sells today: 1..7 by the Winter date when the rancher points end in 5, 0
     * none */
    STAT_CHEN_WINTER_WONDERFUL = 0x251,
    /* nights since Chen sold the Medium Rucksack (set 1 by Script.bin 818, +1 a night); his Big
     * Rucksack row shows at 7 */
    STAT_MEDIUM_RUCKSACK_NIGHTS = 0x252,
    /* Charlie's accessories' made marks: 1 when one is first made, +1 a night up to 8; the next
     * accessory is listed at 8 (ShopMain::stock_accessories_build) */
    STAT_HARVEST_GODDESS_EARRINGS_S_MADE = 0x253,
    STAT_HARVEST_GODDESS_EARRINGS_M_MADE = 0x254,
    STAT_KAPPA_EARRINGS_S_MADE = 0x255,
    STAT_KAPPA_EARRINGS_M_MADE = 0x256,
    STAT_WITCH_PRINCESS_EARRINGS_S_MADE = 0x257,
    STAT_WITCH_PRINCESS_EARRINGS_M_MADE = 0x258,
    STAT_FRIENDSHIP_PENDANT_S_MADE = 0x259,
    STAT_FRIENDSHIP_PENDANT_M_MADE = 0x25A,
    STAT_HARVEST_GODDESS_PENDANT_S_MADE = 0x25B,
    STAT_HARVEST_GODDESS_PENDANT_M_MADE = 0x25C,
    STAT_KAPPA_PENDANT_S_MADE = 0x25D,
    STAT_KAPPA_PENDANT_M_MADE = 0x25E,
    STAT_WITCH_PRINCESS_PENDANT_S_MADE = 0x25F,
    STAT_WITCH_PRINCESS_PENDANT_M_MADE = 0x260,
    STAT_WITCH_PRINCESS_PENDANT_L_MADE = 0x261, /* the Godhand at 1, the Time Rings at 8 */
    /* the tool shop's five: */
    STAT_SHOP_HOE_SLOTS = 0x262,
    STAT_SHOP_SICKLE_SLOTS = 0x263,
    STAT_SHOP_AXE_SLOTS = 0x264,
    STAT_SHOP_HAMMER_SLOTS = 0x265,
    STAT_SHOP_WATERING_CAN_SLOTS = 0x266,
    /* the seaweed's Sz (Script.bin 183 gives it): +10 a Spring night it stays, up to 200, else back
     * to 100 */
    STAT_SEAWEED_SIZE = 0x267,
    /* The buildings' development stages (ScheduleLoader::conditions_ok;
     * docs/systems/development.md). */
    STAT_CHURCH_STAGE = 0x268,
    STAT_INN_STAGE = 0x269,
    STAT_CHEN_STORE_STAGE = 0x26A,
    STAT_TARO_HOUSE_STAGE = 0x26B,     /* build.xbb's entries 4..6 */
    STAT_GANNON_SHOP_STAGE = 0x26C,    /* Gannon's */
    STAT_MIRABELLE_SHOP_STAGE = 0x26D, /* Mirabelle's */
    STAT_MANSION_STAGE = 0x26E,
    STAT_DINER_STAGE = 0x26F,
    STAT_CAFE_STAGE = 0x270,
    STAT_HOTEL_STAGE = 0x271,
    /* The inhabitants talked to at the three gift festivals (each talk's festival case adds 1; the
     * festival's scene, Script.bin 703 / 751 / 784, gives an item for each). Cleared on Spring
     * 1. */
    STAT_RICE_CAKE_FESTIVAL_TALKS = 0x272,
    STAT_RICE_FESTIVAL_TALKS = 0x273,
    STAT_NEW_YEARS_EVE_TALKS = 0x274,
    /* The Snow Festival's helpers (a SnowFestivalHelp each): asked in their talk at the festival;
     * Script.bin 759 gives +800 to each who helps. Cleared on Spring 1. */
    STAT_SNOW_FESTIVAL_HELPER_ELLIOT = 0x275,
    STAT_SNOW_FESTIVAL_HELPER_NATALIE = 0x276,
    STAT_SNOW_FESTIVAL_HELPER_FELICIA = 0x277,
    STAT_SNOW_FESTIVAL_HELPER_CHARLIE = 0x278,
    STAT_SNOW_FESTIVAL_HELPER_JULIA = 0x279,
    STAT_SNOW_FESTIVAL_HELPER_VAUGHN = 0x27A,
    STAT_SNOW_FESTIVAL_HELPER_ELIZA = 0x27B,
    STAT_SNOW_FESTIVAL_HELPER_DENNY = 0x27C,
    STAT_SNOW_FESTIVAL_HELPER_LANNA = 0x27D,
    /* BUG: the ceremony ranks Pierre's help under Elliot: with Pierre helping, Elliot stands in
     * Pierre's place with Pierre's friendship and Pierre is not at the ceremony. Pierre still gets
     * his 800 friendship points. */
    STAT_SNOW_FESTIVAL_HELPER_PIERRE = 0x27E,
    STAT_SNOW_FESTIVAL_HELPER_SABRINA = 0x27F,
    STAT_SNOW_FESTIVAL_HELPER_MARK = 0x280,
    STAT_SNOW_FESTIVAL_HELPER_CHELSEA = 0x281,
    STAT_SNOW_FESTIVAL_HELPER_CHILD = 0x282,
    /* the milestones' ranks (pedometer_milestone_check, offering_ .., thrown_item_ .., collapse_
     * .., witch_princess_gift_milestone_check: each starts its event with rank + 1, then adds 1) */
    STAT_PEDOMETER_RANK = 0x283,
    /* the Goddess's floor-255 visits in the mine (Script.bin 844, from the stairs / pitfall scripts
     * 883 / 884): a MineGoddessStage; the night turns REWARDED_TODAY back into FLOOR_255 */
    STAT_MINE_GODDESS_STAGE = 0x284,
    STAT_OFFERING_RANK = 0x285,
    STAT_THROWN_ITEM_RANK = 0x286,
    /* the poisoning milestone's rank (Script.bin 850 stores the rank it was started with; the
     * Harvest Festival's pot, 744, starts it by STAT_POISONING_COUNT) */
    STAT_POISONING_RANK = 0x287,
    STAT_COLLAPSE_RANK = 0x288,
    STAT_WITCH_PRINCESS_GIFT_RANK = 0x289,
    /* The rival couples' nights, one stat a couple, read as STAT_RIVAL_DAYS_<stage> + a
     * RivalCouple: +1 a night at the couple's latest stage (game_stats_daily_refresh, clamped),
     * like the player's STAT_DAYS_ENGAGED ..: the wedding at 7 nights engaged (the fourth event
     * seen), the doctor's news from 30 married, the leaving at 60 expecting, the return at 30
     * away. */
    STAT_RIVAL_DAYS_ENGAGED = 0x28A,
    STAT_RIVAL_DAYS_MARRIED = 0x28E,
    STAT_RIVAL_DAYS_EXPECTING = 0x292,
    STAT_RIVAL_DAYS_AWAY = 0x296,
    /* the Goddess Festival's date, a GoddessFestivalDate (set by the date's talk; Script.bin 709,
     * the morning visit, reads it) */
    STAT_GODDESS_FESTIVAL_DATE = 0x29A,
    /* Unused: written every Spring 1 (the year while it is 9 or less, then a random 0..9) and read
     * nowhere, by no script and no code but that store */
    STAT_UNUSED_29B = 0x29B,
    /* The Cooking Festival: the category the player signs up for in Pierre's talk (Script.bin 198;
     * a ScriptDishCategory), and the judging's rating of the entry (720: 0 best .. 4, 5 the wrong
     * category). */
    STAT_COOKING_FESTIVAL_CATEGORY = 0x29C,
    STAT_COOKING_FESTIVAL_RATING = 0x29D,
    /* Unused: only the Cooking Festival's debug start (Script.bin 720 under force_record_write)
     * sets it, to 0; no script and no code reads it */
    STAT_UNUSED_29E = 0x29E,
    /* The crop of the year of each season's Crop Festival, 0..4 among that season's five (message
     * bank 0x7F's MSG_LABEL_CROPS; SubCalendar). Spring's is set on Fall 1, summer's and fall's on
     * Spring 1. */
    STAT_SPRING_CROP_OF_YEAR = 0x29F,
    /* the candidate whose Fireworks invitation the player accepted (their talk sets it, then starts
     * EVENT_FIREWORKS_FESTIVAL_WITH_PARTNER), a FireworksPartner; no script and no code reads it */
    STAT_FIREWORKS_PARTNER = 0x2A0,
    /* the Harvest Festival pot's verdict on the player's dish, a HarvestPotResult (Script.bin 744,
     * EVENT_HARVEST_FESTIVAL_CEREMONY) */
    STAT_HARVEST_FESTIVAL_POT_RESULT = 0x2A1,
    STAT_POISONING_COUNT = 0x2A2, /* the Harvest Festival pot's poisonings (Script.bin 744) */
    STAT_SUMMER_CROP_OF_YEAR = 0x2A3,
    STAT_FALL_CROP_OF_YEAR = 0x2A4,
    STAT_STARRY_NIGHT_HOST = 0x2A5, /* the host code the player accepted, cleared on Spring 1 */
    /* the Goddess's liked offerings this season (Script.bin 191 adds 1 when the offering raised her
     * friendship; cleared on each season's day 0) */
    STAT_OFFERINGS_LIKED_SEASON = 0x2A6,
    STAT_FESTIVALS_ENTERED_YEAR = 0x2A7, /* watching an animal festival counts */
    /* the recipes the Goddess has taught on floor 255 (Script.bin 844: +1 each, 18 at most) */
    STAT_MINE_GODDESS_RECIPES_TAUGHT = 0x2A8,
    /* Gannon's building order: an order sets 1 (Script.bin 821), the night turns 1 into 2, his
     * finishing visit (Script.bin 442) clears it; the morning's births and deaths run only while 0
     * (docs/systems/development.md) */
    STAT_CONSTRUCTION_PENDING = 0x2A9,
    /* The bridges and the roads, by the developers' letters and by where they are (each a
     * BuildState). */
    STAT_BRIDGE_B_STAGE = 0x2AA,
    STAT_BRIDGE_A_STAGE = 0x2AB,
    STAT_BRIDGE_C_STAGE = 0x2AC,
    /* The roads (2 built, 1 ordered), Gannon's Build list codes 27..34
     * (ShopMain::stock_buildings_build), each offered after the one before it is built; named as
     * the list shows them, in game (Road from Ranch, W.Town Main Road, Road to Beach, Road at
     * Regis' (once Regis has come), Road Pierre's/Inn, Road at Inn, Road Cafe/Diner, Road to
     * Meadow). GameState::development_score counts each built one. */
    STAT_ROAD_FROM_RANCH_STAGE = 0x2AD,
    STAT_ROAD_WEST_TOWN_MAIN_STAGE = 0x2AE,
    STAT_ROAD_TO_BEACH_STAGE = 0x2AF,
    STAT_ROAD_AT_REGIS_STAGE = 0x2B0,
    STAT_ROAD_PIERRE_INN_STAGE = 0x2B1,
    STAT_ROAD_AT_INN_STAGE = 0x2B2,
    STAT_ROAD_CAFE_DINER_STAGE = 0x2B3,
    STAT_ROAD_TO_MEADOW_STAGE = 0x2B4,
    /* Orders the night delivers (game_stats_daily_refresh): the house's extensions (1 ->
     * STAT_HOUSE_SIZE 1..3), the bath and the restroom (1 -> owned). */
    STAT_HOUSE_ENLARGE_1_ORDERED = 0x2B5,
    STAT_HOUSE_ENLARGE_2_ORDERED = 0x2B6,
    STAT_HOUSE_ENLARGE_3_ORDERED = 0x2B7,
    /* The enlargements Gannon builds (his shop, Script.bin 821, sets 1 for the SHOP_ENLARGE_* row;
     * his finishing visit, 442, builds it and sets 2: a BuildState), and the buildings and makers
     * he is ordered to build (by their shop line, SHOP_STOCK_BUILD_* and the makers). */
    STAT_STABLE_DISPENSER_1_ORDER = 0x2B8,
    STAT_STABLE_DISPENSER_2_ORDER = 0x2B9,
    STAT_BARN_ENLARGE_1_ORDER = 0x2BA,
    STAT_BARN_ENLARGE_2_ORDER = 0x2BB,
    STAT_BARN_DISPENSER_1_ORDER = 0x2BC,
    STAT_BARN_DISPENSER_2_ORDER = 0x2BD,
    STAT_BARN_FEEDER_ORDER = 0x2BE,
    STAT_BARN_BIRTHING_PEN_ORDER = 0x2BF,
    STAT_BARN_SHIPPING_BIN_ORDER = 0x2C0,
    STAT_COOP_ENLARGE_1_ORDER = 0x2C1,
    STAT_COOP_ENLARGE_2_ORDER = 0x2C2,
    STAT_COOP_DISPENSER_1_ORDER = 0x2C3,
    STAT_COOP_DISPENSER_2_ORDER = 0x2C4,
    STAT_COOP_FEEDER_ORDER = 0x2C5,
    STAT_COOP_INCUBATOR_ORDER = 0x2C6,
    STAT_COOP_SHIPPING_BIN_ORDER = 0x2C7,
    STAT_SUPPLY_SHED_ENLARGE_ORDER = 0x2C8, /* "Upgrade Capacity" */
    STAT_MAKER_SHED_ENLARGE_ORDER = 0x2C9,
    STAT_MAKER_SHED_SHIPPING_BIN_ORDER = 0x2CA,
    STAT_GREENHOUSE_ENLARGE_ORDER = 0x2CB,
    STAT_GREENHOUSE_SHIPPING_BIN_ORDER = 0x2CC,
    STAT_GREENHOUSE_WATER_SPIGOT_ORDER = 0x2CD,
    STAT_MAKER_SHED_ORDER = 0x2CE,
    /* Gannon's building jobs (BuildState): 1 ordered, 2 built. */
    /* The greenhouse: Gannon's shop (Script.bin 821) sets 1, his build notice (442)
     * sets 2; Chen's store sells the four Suns only on 2. */
    STAT_GREENHOUSE_ORDER = 0x2CF,
    /* the animal shop sells chickens (coop) and cows (barn) only on 2 */
    STAT_COOP_ORDER = 0x2D0,
    STAT_BARN_ORDER = 0x2D1,
    STAT_CHEESE_MAKER_ORDER = 0x2D2,
    STAT_YARN_MAKER_ORDER = 0x2D3,
    STAT_MAYONNAISE_MAKER_ORDER = 0x2D4,
    STAT_YOGURT_MAKER_ORDER = 0x2D5,
    STAT_BUTTER_MAKER_ORDER = 0x2D6,
    STAT_SEED_MAKER_ORDER = 0x2D7,
    STAT_THRESHER_ORDER = 0x2D8,
    STAT_FLOUR_MILL_ORDER = 0x2D9,
    STAT_QUALITY_IMPROVER_ORDER = 0x2DA,
    STAT_BATH_ORDERED = 0x2DB,
    STAT_RESTROOM_ORDERED = 0x2DC,
    STAT_SUPPLY_SHED_MATERIAL_STONE_ORDER = 0x2DD, /* "Hold Material Stone" */
    STAT_SUPPLY_SHED_GOLD_LUMBER_ORDER = 0x2DE,    /* "Hold Gold Lumber" */
    /* The storage pieces' upgrades, levels 1..3 (1 ordered, 2 done: the night finishes one;
     * GameState:: tool_box_upgrade_level .., SubExtension's level meters), and what each piece is
     * made of (one flag a material; the night copies the set one into its STAT_*_MATERIAL and
     * clears the others). */
    STAT_TOOL_BOX_UPGRADE_1 = 0x2DF,
    STAT_TOOL_BOX_UPGRADE_2 = 0x2E0,
    STAT_TOOL_BOX_UPGRADE_3 = 0x2E1,
    STAT_TOOL_BOX_MADE_OF_LUMBER = 0x2E2,
    STAT_TOOL_BOX_MADE_OF_MATERIAL_STONE = 0x2E3,
    STAT_TOOL_BOX_MADE_OF_GOLD_LUMBER = 0x2E4,
    STAT_TOOL_BOX_MADE_OF_MYTHIC_STONE = 0x2E5,
    STAT_REFRIGERATOR_UPGRADE_1 = 0x2E6,
    STAT_REFRIGERATOR_UPGRADE_2 = 0x2E7,
    STAT_REFRIGERATOR_UPGRADE_3 = 0x2E8,
    STAT_REFRIGERATOR_MADE_OF_LUMBER = 0x2E9,
    STAT_REFRIGERATOR_MADE_OF_MATERIAL_STONE = 0x2EA,
    STAT_REFRIGERATOR_MADE_OF_GOLD_LUMBER = 0x2EB,
    STAT_REFRIGERATOR_MADE_OF_MYTHIC_STONE = 0x2EC,
    STAT_CABINET_UPGRADE_1 = 0x2ED,
    STAT_CABINET_UPGRADE_2 = 0x2EE,
    STAT_CABINET_UPGRADE_3 = 0x2EF,
    STAT_CABINET_MADE_OF_LUMBER = 0x2F0,
    STAT_CABINET_MADE_OF_MATERIAL_STONE = 0x2F1,
    STAT_CABINET_MADE_OF_GOLD_LUMBER = 0x2F2,
    STAT_CABINET_MADE_OF_MYTHIC_STONE = 0x2F3,
    STAT_BEAUTY_BOX_UPGRADE_1 = 0x2F4,
    STAT_BEAUTY_BOX_UPGRADE_2 = 0x2F5,
    STAT_BEAUTY_BOX_UPGRADE_3 = 0x2F6,
    STAT_BEAUTY_BOX_MADE_OF_LUMBER = 0x2F7,
    STAT_BEAUTY_BOX_MADE_OF_MATERIAL_STONE = 0x2F8,
    STAT_BEAUTY_BOX_MADE_OF_GOLD_LUMBER = 0x2F9,
    STAT_BEAUTY_BOX_MADE_OF_MYTHIC_STONE = 0x2FA,

    /* Bank 2, halfwords. */
    STAT_CHILD_NIGHTS = 0x2FB,  /* the child's nights; the stage turns at 240 and 480 */
    STAT_FESTIVALS_WON = 0x2FC, /* lifetime */
    /* The rival couples' nights: +1 a night while one partner has come (not INHABITANT_NOT_COME;
     * game_stats_daily_refresh): Sabrina, Julia, Lanna and Pierre for a boy player, Vaughn, Elliot,
     * Denny and Natalie for a girl. For Pierre / Natalie that is the player's own sex, unlike the
     * other three. Their events need 120 / 240 / 360. */
    STAT_RIVAL_NIGHTS_VAUGHN_SABRINA = 0x2FD,
    STAT_RIVAL_NIGHTS_ELLIOT_JULIA = 0x2FE,
    STAT_RIVAL_NIGHTS_DENNY_LANNA = 0x2FF,
    STAT_RIVAL_NIGHTS_PIERRE_NATALIE = 0x300,
    STAT_BIRD_FEED_STORED = 0x301, /* the Feed Dispensers */
    STAT_FODDER_STORED = 0x302,
    STAT_PET_FOOD_STORED = 0x303,
    STAT_LUMBER_STORED = 0x304, /* the Supply Shed */
    STAT_MATERIAL_STONE_STORED = 0x305,
    STAT_GOLD_LUMBER_STORED = 0x306,
    /* the Goddess's liked offerings, ever: Script.bin 191 adds 1 when the offering raised her
     * friendship (offering_milestone_check, AppearData) */
    STAT_OFFERINGS_LIKED = 0x307,
    /* the gifts the Witch Princess liked, ever: Script.bin 303 adds 1 when the gift raised her
     * friendship (witch_princess_gift_milestone_check) */
    STAT_WITCH_PRINCESS_GIFTS = 0x308,
    STAT_COLLAPSES = 0x309,    /* collapse_milestone_check */
    STAT_ITEMS_THROWN = 0x30A, /* thrown onto the field (Item::land; thrown_item_milestone_check) */
    STAT_FESTIVALS_ENTERED = 0x30B, /* lifetime */

    /* Bank 3, words. */
    /* the ranch's score; a festival's script adds 100, 500 or 1000 */
    STAT_RANCHER_POINTS = 0x30C,
    /* the G the shipping bin has paid, ever (Script.bin 111 adds each shipment's value); nothing
     * reads it */
    STAT_SHIPPED_GOLD = 0x30D,
    STAT_RICE_SHIPPED_YEAR = 0x30E,
    STAT_ROCKS_SMASHED = 0x30F,   /* SubMine's "Smashed" */
    STAT_MINE_DUG = 0x310,        /* "Dug" */
    STAT_MINE_FALLEN = 0x311,     /* "Fallen" */
    STAT_CHEN_GOLD_SPENT = 0x312, /* G spent at Chen's (Script.bin 818) */
    /* G spent in the shops: every gold purchase in Chen's (Script.bin 818, also
     * STAT_CHEN_GOLD_SPENT), Mirabelle's (820), Gannon's (821), the Diner's (822) and the Cafe's
     * (823) scripts adds the price; a sale does not, and Charlie (819) takes Orichalc, not gold. A
     * visitor's appear.xbb condition 85 reads it. */
    STAT_GOLD_SPENT = 0x313,
};

/* The runs of stats above: one each for the coop's incubators and feeders, the barn's birthing pens
 * and feeders, and the two pet bins (STAT_INCUBATOR_0.., STAT_COOP_FEEDER_0..,
 * STAT_BIRTHING_PEN_0.., STAT_BARN_FEEDER_0.., STAT_PET_FEEDER_0 / _1); the SubExtension counts
 * (STAT_COOP_INCUBATOR_COUNT ..) reach these at most. */
#define STAT_INCUBATORS 4
#define STAT_COOP_FEEDERS 12
#define STAT_BIRTHING_PENS 4
#define STAT_BARN_FEEDERS 12
#define STAT_PET_FEEDERS 2

/* A marriage candidate's heart-event flags, from its STAT_HEART_EVENTS_<candidate>. Each event's
 * script sets its SEEN flag and, after the choice, its FRIENDLY_ANSWER flag: 1 for the answer that
 * gains more friendship points, 0 for the other (the answers pick the next event). Yellow #4 and
 * the Orange event ask nothing. */
enum HeartEventFlag {
    HEART_PURPLE_SEEN = 0,
    HEART_PURPLE_FRIENDLY_ANSWER = 1,
    HEART_BLUE_1_SEEN = 2,
    HEART_BLUE_1_FRIENDLY_ANSWER = 3,
    HEART_BLUE_2_SEEN = 4,
    HEART_BLUE_2_FRIENDLY_ANSWER = 5,
    HEART_YELLOW_1_SEEN = 6,
    HEART_YELLOW_1_FRIENDLY_ANSWER = 7,
    HEART_YELLOW_2_SEEN = 8,
    HEART_YELLOW_2_FRIENDLY_ANSWER = 9,
    HEART_YELLOW_3_SEEN = 10,
    HEART_YELLOW_3_FRIENDLY_ANSWER = 11,
    HEART_YELLOW_4_SEEN = 12,
    HEART_ORANGE_SEEN = 13,
    HEART_ENGAGED = 14, /* the proposal accepted (its scene sets it with STAT_FIANCE) */
    HEART_MARRIED = 15, /* the wedding, SCRIPT_CMD_WEDDING */
    HEART_EVENT_FLAG_COUNT = 16
};

/* A rival couple's flags, from its STAT_RIVAL_EVENTS_<couple>: its four events seen in order (the
 * fourth makes the couple engaged: GameState::engagement_state), the wedding held, the doctor's
 * news (the wife expecting) and the couple gone to Mineral Town for the birth. */
enum RivalCoupleFlag {
    RIVAL_EVENT_1_SEEN = 0,
    RIVAL_EVENT_2_SEEN = 1,
    RIVAL_EVENT_3_SEEN = 2,
    RIVAL_EVENT_4_SEEN = 3,
    RIVAL_WEDDING_HELD = 4,
    RIVAL_EXPECTING = 5,
    RIVAL_LEFT_FOR_BIRTH = 6
};

/* The rival couples in the order of STAT_RIVAL_NIGHTS_<couple> and STAT_RIVAL_DAYS_<stage>. */
enum RivalCouple {
    RIVAL_VAUGHN_SABRINA = 0,
    RIVAL_ELLIOT_JULIA = 1,
    RIVAL_DENNY_LANNA = 2,
    RIVAL_PIERRE_NATALIE = 3
};

/* STAT_CHEN_WINTER_WONDERFUL: the Wonderful Chen sells today (ShopMain's tool list), by the Winter
 * date. */
enum ChenWonderful {
    CHEN_WONDERFUL_NONE,
    CHEN_WONDERFUL_RED,
    CHEN_WONDERFUL_BLUE,
    CHEN_WONDERFUL_GREEN,
    CHEN_WONDERFUL_YELLOW,
    CHEN_WONDERFUL_ORANGE,
    CHEN_WONDERFUL_PURPLE,
    CHEN_WONDERFUL_INDIGO,
};
/* Chen sells one only on a Winter day when STAT_RANCHER_POINTS ends in this digit
 * (game_stats_daily_refresh). */
#define CHEN_WONDERFUL_RANCHER_POINTS_DIGIT 5

/* STAT_SEAWEED_SIZE on the morning the seaweed comes back; +10 each Spring morning it stays on its
 * rock. */
#define SEAWEED_START_SIZE 100
#define SEAWEED_GROWTH 10 /* a night */

/* What a storage piece is made of: its STAT_<piece>_MATERIAL (tool box, beauty box, cabinet,
 * refrigerator), the shop's upgrade orders (MSG_UPGRADE_STORAGE_<level>_<material>) and
 * SubExtension's material icon. The developers call the first three TIMBER_MATERIAL, STONE_MATERIAL
 * and GOLD_MATERIAL (effects BREAK_*_MATERIAL, the records' icons shisan_icon_*_material); Mythic
 * Stone has no developer name in the game's files, so it keeps its English one. A Mythic Stone
 * piece keeps its food fresh (item_containers.cpp's daily decay skips it). */
enum StorageMaterial {
    MATERIAL_LUMBER = 0, /* Lumber */
    MATERIAL_STONE = 1,
    MATERIAL_GOLD = 2, /* Gold Lumber */
    MATERIAL_MYTHIC_STONE = 3,
    MATERIAL_COUNT
};

/* STAT_STORAGES_BUILT: the supply shed's two storages Gannon adds, one bit each, in either order
 * (ShopMain offers each one's row while its bit is clear; SubExtension shows each one's material
 * icon). */
enum StoragesBuilt {
    STORAGES_BUILT_NONE = 0,
    STORAGES_BUILT_STONE = 1, /* the Material Stone storage */
    STORAGES_BUILT_GOLD = 2,  /* the Gold Lumber storage */
    STORAGES_BUILT_BOTH = 3,
};

/* A building job's stat: Gannon's orders (STAT_GREENHOUSE_ORDER, STAT_COOP_ORDER, STAT_BARN_ORDER),
 * the storage pieces' upgrades (STAT_*_UPGRADE_1..3), the bridges and the roads
 * (STAT_BRIDGE_*_STAGE, STAT_ROAD_*_STAGE): the order sets ORDERED, the night (or Gannon's
 * finishing visit) DONE. STAT_CONSTRUCTION_PENDING, the job under way, goes the same way: the order
 * sets ORDERED, the night turns it DONE (EVENT_CONSTRUCTION_DONE shows the building the morning
 * after) and the finishing visit back to NONE. */
enum BuildState {
    BUILD_NONE,
    BUILD_ORDERED,
    BUILD_DONE,
};

/* A village building's development stage (STAT_CHURCH_STAGE .. STAT_HOTEL_STAGE;
 * docs/systems/development.md): the Inn's, the mansion's and the Hotel's pick their map
 * (door_open.cpp). */
enum DevelopmentStage {
    DEVELOPMENT_NOT_BUILT,
    DEVELOPMENT_BUILT,
    DEVELOPMENT_REMODELED,
};

/* The ranch buildings' sizes (STAT_HOUSE_SIZE, STAT_COOP_SIZE, STAT_BARN_SIZE): each enlargement
 * Gannon builds (SHOP_ENLARGE_HOUSE_1 .., SHOP_ENLARGE_COOP_1 .., SHOP_ENLARGE_BARN_1 ..) is one
 * size more, and the size picks the building's map (my01..my04, hen01..hen03, stable01..stable03).
 * The names are the game's own words: the extension screen (SubExtension) shows a building's size
 * as "Sml", "Med", "Lg" or "XL", the house's four sizes in that order and a coop's or barn's
 * largest as "XL" (its meter's top cap). */
enum HouseSize {
    HOUSE_SIZE_SMALL,
    HOUSE_SIZE_MEDIUM, /* the refrigerator is sold from here (ShopMain) */
    HOUSE_SIZE_LARGE,  /* the spouse's bed, the bath and the restroom */
    HOUSE_SIZE_XL,     /* the third enlargement, for a married player: the kid's bed */
};
enum CoopSize { COOP_SIZE_SMALL, COOP_SIZE_MEDIUM, COOP_SIZE_XL, COOP_SIZE_COUNT };
enum BarnSize { BARN_SIZE_SMALL, BARN_SIZE_MEDIUM, BARN_SIZE_XL, BARN_SIZE_COUNT };
/* The feeders a coop or a barn holds at its small and medium sizes (ShopMain sells them up to
 * these; at XL STAT_COOP_FEEDERS / STAT_BARN_FEEDERS), and a small barn's birthing pens
 * (STAT_BIRTHING_PENS from medium on). */
#define FEEDERS_SMALL 4
#define FEEDERS_MEDIUM 8
/* The feeders a coop or a barn comes with: Gannon's finishing visit (Script.bin 442) sets
 * STAT_COOP_FEEDER_COUNT / STAT_BARN_FEEDER_COUNT to this with STAT_COOP_BUILT /
 * STAT_BARN_BUILT. */
#define FEEDERS_BUILT 2
#define BIRTHING_PENS_SMALL 2
/* A feed dispenser's stage (STAT_COOP_DISPENSER_STAGE, STAT_BARN_DISPENSER_STAGE,
 * STAT_STABLE_DISPENSER_STAGE): its two upgrades (SHOP_ENLARGE_COOP_DISPENSER_1 / _2 ..). */
enum DispenserStage {
    DISPENSER_STAGE_START,
    DISPENSER_STAGE_1,
    DISPENSER_STAGE_2,
};

/* STAT_MINE_GODDESS_STAGE: the floor the Goddess next meets the player on (Script.bin 883 / 884
 * start her scene, 844, at that floor or below it, and 844 adds 1), and her floor-255 visit
 * rewarded today (844 sets it; the night turns it back). */
enum MineGoddessStage {
    MINE_GODDESS_FLOOR_50 = 0,
    MINE_GODDESS_FLOOR_100 = 1,
    MINE_GODDESS_FLOOR_150 = 2,
    MINE_GODDESS_FLOOR_200 = 3,
    MINE_GODDESS_FLOOR_255 = 4,
    MINE_GODDESS_REWARDED_TODAY = 5,
};

/* STAT_SNOW_FESTIVAL_HELPER_<inhabitant>: what came of asking for help with the snowman (the talk
 * scripts' Snow Festival case, Script.bin 192..303: an inhabitant of 30,000 friendship points or
 * more helps). */
enum SnowFestivalHelp {
    SNOW_HELP_NOT_ASKED = 0,
    SNOW_HELP_AGREED = 1,
    SNOW_HELP_REFUSED = 2,
    SNOW_HELP_NOT_WANTED = 3, /* the player chose not to ask */
};

/* STAT_HARVEST_FESTIVAL_POT_RESULT: the pot with the player's dish in it. */
enum HarvestPotResult {
    HARVEST_POT_GOOD = 0, /* +1000 with every taster */
    HARVEST_POT_BAD = 1,
    HARVEST_POT_POISONED = 2,
};

/* STAT_GODDESS_FESTIVAL_DATE: the candidate the player goes with, in the talk scripts' order. */
enum GoddessFestivalDate {
    GODDESS_DATE_NONE = 0,
    GODDESS_DATE_NATALIE = 1,
    GODDESS_DATE_JULIA = 2,
    GODDESS_DATE_LANNA = 3,
    GODDESS_DATE_SABRINA = 4,
    GODDESS_DATE_CHELSEA = 5,
    GODDESS_DATE_ELLIOT = 6,
    GODDESS_DATE_VAUGHN = 7,
    GODDESS_DATE_DENNY = 8,
    GODDESS_DATE_PIERRE = 9,
    GODDESS_DATE_MARK = 10,
};

/* STAT_FIREWORKS_PARTNER: the candidate the player watches the fireworks with. */
enum FireworksPartner {
    FIREWORKS_PARTNER_ELLIOT = 0,
    FIREWORKS_PARTNER_VAUGHN = 1,
    FIREWORKS_PARTNER_DENNY = 2,
    FIREWORKS_PARTNER_PIERRE = 3,
    FIREWORKS_PARTNER_SHEA = 4,
    FIREWORKS_PARTNER_MARK = 5,
    FIREWORKS_PARTNER_NATALIE = 6,
    FIREWORKS_PARTNER_JULIA = 7,
    FIREWORKS_PARTNER_LANNA = 8,
    FIREWORKS_PARTNER_SABRINA = 9,
    FIREWORKS_PARTNER_WITCH_PRINCESS = 10,
    FIREWORKS_PARTNER_CHELSEA = 11,
};

/* STAT_SPRING_CROP_OF_YEAR, STAT_SUMMER_CROP_OF_YEAR, STAT_FALL_CROP_OF_YEAR: one of the season's
 * five crops. */
#define CROP_OF_YEAR_CHOICES 5

#endif
