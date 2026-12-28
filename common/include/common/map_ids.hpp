/* map_ids.hpp: the map types (Map3d's type, the animals' and eggs' maps, the doors' places), named
 * from the game's US English names where it names a map (message bank 0x51, entries 0x64..0x6D: the
 * outdoor maps; bank 0x72's town signs and build signs: the rooms, one per size; the comment keeps
 * the file name), else from the map file names; a comment says what the place is where that is
 * known. */
#ifndef IOH_MAP_IDS_HPP
#define IOH_MAP_IDS_HPP

enum MapId {
    MAP_NONE = -1,              /* no map: Map3d's next and previous map before a change */
    MAP_MOUNTAINTOP_AREA = 0x0, /* summit_area */
    MAP_MOUNTAIN_AREA = 0x1,
    MAP_FOREST_AREA = 0x2,
    MAP_WEST_TOWN_AREA = 0x3,  /* town00_area */
    MAP_EAST_TOWN_AREA = 0x4,  /* town01_area */
    MAP_BEACH_AREA = 0x5,      /* seaside_area */
    MAP_JUNGLE_AREA = 0x6,     /* wild_area */
    MAP_MEADOW_AREA = 0x7,     /* Prairie_area */
    MAP_RANCH_AREA = 0x8,      /* Pasture_area: the ranch (the game's Ranch) */
    MAP_RICE_FIELD_AREA = 0x9, /* rice_area */
    MAP_CHURCH_ROOM = 0xa,
    MAP_WITCH_ROOM = 0xb,     /* the Witch Princess's house */
    MAP_INN_SMALL_ROOM = 0xc, /* inna01_room */
    MAP_INN_LARGE_ROOM = 0xd, /* inna02_room */
    MAP_INNAGUA01_ROOM = 0xe,
    MAP_INNAGUB01_ROOM = 0xf,
    MAP_INNAGUC01_ROOM = 0x10,
    MAP_INNAGUD01_ROOM = 0x11,
    MAP_CHEN_SHOP_ROOM = 0x12,    /* peddler_room */
    MAP_TARO_HOUSE_ROOM = 0x13,   /* broker01_room */
    MAP_CARPENTER_ROOM = 0x14,    /* carpenter01_room: Gannon's */
    MAP_ANIMAL_STORE_ROOM = 0x15, /* animal01_room: Mirabelle's */
    MAP_RICH01_ROOM = 0x16,       /* Regis's mansion */
    MAP_RICH02_ROOM = 0x17,       /* Regis's mansion */
    MAP_RICHUP_ROOM = 0x18,
    MAP_GOURMET_ROOM = 0x19, /* Pierre's house */
    MAP_IDOL_ROOM = 0x1a,    /* Lanna's house */
    MAP_DINER_ROOM = 0x1b,   /* restaurant_room */
    MAP_CAFE_ROOM = 0x1c,
    MAP_HOTEL_SMALL_ROOM = 0x1d, /* innb01_room */
    MAP_HOTEL_LARGE_ROOM = 0x1e, /* innb02_room */
    MAP_INNBGUA_ROOM = 0x1f,
    MAP_INNBGUB_ROOM = 0x20,
    MAP_INNBGUC_ROOM = 0x21,
    MAP_INNBGUD_ROOM = 0x22,
    MAP_INNBGUE_ROOM = 0x23,
    MAP_FISHER_ROOM = 0x24, /* Denny's house */
    MAP_TENT_ROOM = 0x25,
    MAP_MY01_ROOM = 0x26,             /* the player's house, the size STAT_HOUSE_SIZE picks */
    MAP_MY02_ROOM = 0x27,             /* the player's house, the size STAT_HOUSE_SIZE picks */
    MAP_MY03_ROOM = 0x28,             /* the player's house, the size STAT_HOUSE_SIZE picks */
    MAP_MY04_ROOM = 0x29,             /* the player's house, the size STAT_HOUSE_SIZE picks */
    MAP_STABLE_ROOM = 0x2a,           /* pet_room: the dog's and the horse's home map */
    MAP_BARN_SMALL_ROOM = 0x2b,       /* stable01_room: the cows' and sheep's home map */
    MAP_BARN_MEDIUM_ROOM = 0x2c,      /* stable02_room */
    MAP_BARN_XL_ROOM = 0x2d,          /* stable03_room */
    MAP_COOP_SMALL_ROOM = 0x2e,       /* hen01_room: the chickens' home map */
    MAP_COOP_MEDIUM_ROOM = 0x2f,      /* hen02_room */
    MAP_COOP_XL_ROOM = 0x30,          /* hen03_room */
    MAP_MAKER_SHED_SMALL_ROOM = 0x31, /* maker01_room */
    MAP_MAKER_SHED_XL_ROOM = 0x32,    /* maker02_room */
    MAP_GREENHOUSE_SMALL_ROOM = 0x33, /* green01_room */
    MAP_GREENHOUSE_XL_ROOM = 0x34,    /* green02_room */
    MAP_MINEA_ROOM = 0x35,            /* the mine */
    MAP_MINEB_ROOM = 0x36,
    MAP_MINEC_ROOM = 0x37,
    MAP_MINED_ROOM = 0x38,
    MAP_MINEE_ROOM = 0x39,
    MAP_OPENING = 0x3a,
    MAP_AREA_LAST = MAP_RICE_FIELD_AREA, /* the last outdoor map (weather, the running clock) */
    MAP_ROOM_FIRST = MAP_CHURCH_ROOM,    /* the first indoor map */
    MAP_COUNT = 59
};

#endif
