/* The fish: where and when each lives, how long it gets, and what item it is. */
#include "game/fishing/FishDataBase.hpp"

#include "common/heap.h"
#include "common/item_ids.hpp"
#include "common/language.hpp"
#include "common/map_ids.hpp"

#include "system/filesystem/File.hpp"

// --------------------
// DATA
// --------------------

/* Only the English one is ever read. */
static const char *fish_database_paths[LANGUAGE_COUNT] = {
    /* LANGUAGE_ENGLISH */ "rom/fish/FishDataBaseU.bin",
    /* LANGUAGE_FRENCH */ "rom/fish/FishDataBaseF.bin",
    /* LANGUAGE_GERMAN */ "rom/fish/FishDataBaseG.bin",
    /* LANGUAGE_ITALIAN */ "rom/fish/FishDataBaseI.bin",
    /* LANGUAGE_SPANISH */ "rom/fish/FishDataBaseS.bin",
};

// --------------------
// FUNCTIONS
// --------------------

FishDataBase::FishDataBase()
{
    int count;
    const char *path;

    species = 0;
    path = fish_database_paths[LANGUAGE_ENGLISH];
    File file;
    file.open(path);
    count = 0;
    file.read(4, &count);
    species = new ("FishDataBase.cpp(82)") FishSpecies[count];
    file.read(count * sizeof(FishSpecies), species);
    file.close();
}

void FishDataBase::reload()
{
    int count;
    const char *path;

    path = fish_database_paths[LANGUAGE_ENGLISH];
    File file;
    file.open(path);
    count = 0;
    file.read(4, &count);
    /* BUG: the old table is never freed (ItemDataBase::reload deletes its own first): each call,
     * from MessageManager::text_load whenever STAT_PLAYER_IS_GIRL no longer matches the open
     * texts, leaks 1,392 bytes of heap. */
    species = new ("FishDataBase.cpp(97)") FishSpecies[count];
    file.read(count * sizeof(FishSpecies), species);
    file.close();
}

FishDataBase::~FishDataBase()
{
    delete[] species;
}

char *FishDataBase::species_name(int fish)
{
    return species[fish].name;
}

int FishDataBase::species_kind(int fish)
{
    return species[fish].kind;
}

unsigned char FishDataBase::species_size_min(int fish)
{
    return species[fish].size_min;
}

unsigned char FishDataBase::species_size_max(int fish)
{
    return species[fish].size_max;
}

/* Whether a species lives in the water of a map. */
bool FishDataBase::lives_in_map(int fish, int map_type)
{
    bool lives;

    lives = false;
    switch (map_type) {
    case MAP_RANCH_AREA:
    case MAP_RICE_FIELD_AREA:
        lives = (species[fish].water_mask & FISH_WATER_RANCH) != 0;
        break;
    case MAP_FOREST_AREA:
        lives = (species[fish].water_mask & FISH_WATER_POND) != 0;
        break;
    case MAP_WEST_TOWN_AREA:
        lives = (species[fish].water_mask & FISH_WATER_WEST_TOWN) != 0;
        break;
    case MAP_EAST_TOWN_AREA:
    case MAP_MEADOW_AREA:
        lives = (species[fish].water_mask & FISH_WATER_EAST_TOWN) != 0;
        break;
    case MAP_JUNGLE_AREA:
        lives = (species[fish].water_mask & FISH_WATER_JUNGLE) != 0;
        break;
    case MAP_BEACH_AREA:
        lives = (species[fish].water_mask & FISH_WATER_OCEAN) != 0;
        break;
    case MAP_MOUNTAINTOP_AREA:
    case MAP_MOUNTAIN_AREA:
        break;
    }
    return lives;
}

bool FishDataBase::is_in_season(int fish, int season)
{
    return (species[fish].season_mask & (1 << season)) != 0;
}

unsigned char FishDataBase::species_rarity(int fish)
{
    return species[fish].rarity;
}

/* The item a catch is: a fish by its length, anything else by its kind. */
int FishDataBase::species_item_id(int fish, int length)
{
    int item_id = -1;

    switch (species[fish].kind) {
    case FISH_KIND_FISH:
        if (length <= FISH_LENGTH_SMALL_MAX)
            item_id = ITEM_FISH_S;
        else if (length <= FISH_LENGTH_MEDIUM_MAX)
            item_id = ITEM_FISH_M;
        else
            item_id = ITEM_FISH_L;
        break;
    case FISH_KIND_CARP:
        item_id = ITEM_CARP;
        break;
    case FISH_KIND_HUCHEN:
        item_id = ITEM_HUCHEN;
        break;
    case FISH_KIND_SPA_CATFISH:
        item_id = ITEM_SPA_CATFISH;
        break;
    case FISH_KIND_SQUID:
        item_id = ITEM_SQUID;
        break;
    case FISH_KIND_ANGLER_FISH:
        item_id = ITEM_ANGLER_FISH;
        break;
    case FISH_KIND_COELACANTH:
        item_id = ITEM_COELACANTH;
        break;
    case FISH_KIND_PIRATE_TREASURE:
        item_id = ITEM_PIRATE_TREASURE;
        break;
    case FISH_KIND_FOSSIL_OF_FISH:
        item_id = ITEM_FOSSIL_OF_FISH;
        break;
    case FISH_KIND_BOTTLE:
        item_id = ITEM_BOTTLE;
        break;
    case FISH_KIND_EMPTY_CAN:
        item_id = ITEM_EMPTY_CAN;
        break;
    case FISH_KIND_BRANCH:
        item_id = ITEM_BRANCH;
        break;
    case FISH_KIND_FISH_BONES:
        item_id = ITEM_FISH_BONES;
        break;
    case FISH_KIND_BOOT:
        item_id = ITEM_BOOT;
        break;
    }
    return item_id;
}
