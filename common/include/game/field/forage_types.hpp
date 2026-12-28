/* The kinds of forage: a MapForageRecord's `type`. A kind is named after the crop type it looks
 * like (map_forage_type_crop_type), or after the item it picks up as (map_forage_type_item_id). */
#ifndef IOH_FORAGE_TYPES_HPP
#define IOH_FORAGE_TYPES_HPP

enum ForageType {
    /* what the tools break; the first four can also be picked up */
    FORAGE_WEEDS1 = 0,
    FORAGE_WEEDS2 = 1,
    FORAGE_STONE = 2,
    FORAGE_BRANCH = 3,
    FORAGE_STUMP = 4,
    FORAGE_BIG_STONE = 5,
    FORAGE_ROCK = 6,
    /* flowers and grasses */
    FORAGE_MOON_DROP = 7,
    FORAGE_PINKCAT_FLOWER = 8,
    FORAGE_BLUE_MAGIC_FLOWER = 9,
    FORAGE_RED_MAGIC_FLOWER = 10,
    FORAGE_TOYFLOWER = 11,
    FORAGE_BLUE_GRASS = 12,
    FORAGE_GREEN_GRASS = 13,
    FORAGE_RED_GRASS = 14,
    FORAGE_YELLOW_GRASS = 15,
    FORAGE_ORANGE_GRASS = 16,
    FORAGE_PURPLE_GRASS = 17,
    FORAGE_INDIGO_GRASS = 18,
    FORAGE_WHITE_GRASS = 19,
    /* mushrooms */
    FORAGE_SHIITAKE = 20,
    FORAGE_MATSUTAKE = 21,
    FORAGE_TOADSTOOL = 22,
    /* Never lie on a map: the night's damage to the ranch's cells (Ground::debris_place). It
     * happens on any night; a storm only raises the counts. */
    FORAGE_NIGHT_UNTILL = 23,       /* a tilled cell with nothing on it is untilled again */
    FORAGE_NIGHT_LUMBER_BREAK = 24, /* a piece of lumber put down breaks */
    FORAGE_NIGHT_TREE_FELL = 25,    /* a fruit tree past its seed falls, and leaves a stump */
    FORAGE_TYPE_COUNT = 26
};

#endif
