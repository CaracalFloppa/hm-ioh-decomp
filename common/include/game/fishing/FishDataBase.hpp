/* The fish: where and when each lives, how long it gets, and what item it is. */
#ifndef IOH_FISHDATABASE_HPP
#define IOH_FISHDATABASE_HPP

#include "common/singleton.h"
#include "common/types.h"

/* The waters a fish lives in. */
enum FishWater {
    FISH_WATER_RANCH = 0x01, /* the ranch and the rice field */
    FISH_WATER_POND = 0x02,  /* the forest's Goddess Pond */
    FISH_WATER_WEST_TOWN = 0x04,
    FISH_WATER_EAST_TOWN = 0x08, /* and the meadow */
    FISH_WATER_JUNGLE = 0x10,
    FISH_WATER_OCEAN = 0x20, /* the beach */
};

/* What a catch of a species is: a fish by its length, one of the six king fish, or something
 * else. */
enum FishKind {
    FISH_KIND_FISH,
    FISH_KIND_CARP,
    FISH_KIND_HUCHEN,
    FISH_KIND_SPA_CATFISH,
    FISH_KIND_SQUID,
    FISH_KIND_ANGLER_FISH,
    FISH_KIND_COELACANTH,
    FISH_KIND_PIRATE_TREASURE,
    FISH_KIND_FOSSIL_OF_FISH,
    FISH_KIND_BOTTLE,
    FISH_KIND_EMPTY_CAN,
    FISH_KIND_BRANCH,
    FISH_KIND_FISH_BONES,
    FISH_KIND_BOOT,
};

/* The species in order: the fish, then the six king fish, all but the Huchen with a condition of
 * their own (fish_can_bite), then the junk. */
enum FishSpeciesId {
    FISH_SPECIES_HUCHEN = 45,      /* West Town; no other condition */
    FISH_SPECIES_ANGLER_FISH = 46, /* the ocean; sunny or clear */
    FISH_SPECIES_SPA_CATFISH = 47, /* East Town; rain or drizzle */
    FISH_SPECIES_CARP = 48,        /* the Goddess Pond; once the other five kings are caught */
    FISH_SPECIES_COELACANTH = 49,  /* the jungle; 06:00-11:59 */
    FISH_SPECIES_SQUID = 50,       /* the ocean; 21:00-04:00 */
    FISH_SPECIES_KING_FIRST = FISH_SPECIES_HUCHEN,
    FISH_SPECIES_KING_LAST = FISH_SPECIES_SQUID,
    FISH_SPECIES_FISH_COUNT = 51, /* what comes before counts as a fish for the career */
    FISH_SPECIES_COUNT = 58,      /* and the seven junk catches */
};

/* The longest small and medium fish, in cm. */
#define FISH_LENGTH_SMALL_MAX 50
#define FISH_LENGTH_MEDIUM_MAX 100

struct FishSpecies {
    char name[18];
    u8 kind; /* a FishKind */
    u8 size_min;
    u8 size_max;
    u8 water_mask;  /* FishWater */
    u8 season_mask; /* 1 << SEASON_SPRING and on */
    u8 rarity;      /* it bites only on a rarity roll of this or more (fish_can_bite) */
};
IOH_CHECK_OFFSET(FishSpecies, name, 0x00);
IOH_CHECK_OFFSET(FishSpecies, kind, 0x12);
IOH_CHECK_OFFSET(FishSpecies, size_min, 0x13);
IOH_CHECK_OFFSET(FishSpecies, size_max, 0x14);
IOH_CHECK_OFFSET(FishSpecies, water_mask, 0x15);
IOH_CHECK_OFFSET(FishSpecies, season_mask, 0x16);
IOH_CHECK_OFFSET(FishSpecies, rarity, 0x17);

struct FishDataBase : Singleton<FishDataBase> {
    FishDataBase();
    virtual ~FishDataBase();

    void reload();
    char *species_name(int fish);
    int species_kind(int fish);
    unsigned char species_size_min(int fish);
    unsigned char species_size_max(int fish);
    bool lives_in_map(int fish, int map_type);
    bool is_in_season(int fish, int season);
    unsigned char species_rarity(int fish);
    int species_item_id(int fish, int length);

    FishSpecies *species;
};

IOH_CHECK_SIZE(FishSpecies, 0x18);
IOH_CHECK_OFFSET(FishDataBase, species, 0x04);
IOH_CHECK_SIZE(FishDataBase, 0x08);

#endif
