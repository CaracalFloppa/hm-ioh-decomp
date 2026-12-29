/* Fishing: how long a bite takes, which fish bites, and how good the catch is. */
#include "game/fishing/fish_catch.hpp"

#include "common/types.h"

#include "game/calendar/game_clock.hpp"
#include "game/calendar/weather.hpp"
#include "game/fishing/FishDataBase.hpp"
#include "game/game_state/game_state.hpp"
#include "game/game_state/records_object.hpp"
#include "game/items/item_stack.hpp"
#include "game/player/player.hpp"

#include "system/math/random.hpp"

// --------------------
// CONSTANTS
// --------------------

/* A catch's quality, by how soon after the bite the player reels it in: each band is
 * FISH_REEL_BAND_POLLS polls long, one poll a frame. */
#define FISH_REEL_BAND_POLLS 12
enum FishReelBand {
    FISH_REEL_BAND_BEST = 2, /* and every band before it */
    FISH_REEL_BAND_GOOD,
    FISH_REEL_BAND_FAIR,
    FISH_REEL_BAND_POOR,
};
/* A band's lowest quality; a catch gets up to the spread more. The late ones come after
 * FISH_REEL_BAND_POOR. */
enum FishQuality {
    FISH_QUALITY_LATE = 100,
    FISH_QUALITY_POOR = 121,
    FISH_QUALITY_FAIR = 141,
    FISH_QUALITY_GOOD = 161,
    FISH_QUALITY_BEST = 181,
};
#define FISH_QUALITY_SPREAD 19
#define FISH_QUALITY_LATE_SPREAD 20

/* How long a bite takes by the time of day: in polls, one a frame, times FISH_WAIT_SCALE. */
#define FISH_WAIT_MORNING 260.0f
#define FISH_WAIT_NOON 620.0f
#define FISH_WAIT_EVENING 380.0f
#define FISH_WAIT_NIGHT 440.0f
#define FISH_WAIT_SCALE 12.0f

// --------------------
// DATA
// --------------------

/* When each wait begins. */
static const Clock fish_bite_morning = {6, 0};
static const Clock fish_bite_noon = {12, 0};
static const Clock fish_bite_evening = {18, 0};
static const Clock fish_bite_night = {22, 0};

// --------------------
// FUNCTIONS
// --------------------

static inline bool clock_at_or_after(const Clock &now, const Clock &start)
{
    return game_clock_hhmm_to_seconds(start.v) <= game_clock_hhmm_to_seconds(now.v);
}

static inline bool clock_before(const Clock &now, const Clock &end)
{
    return game_clock_hhmm_to_seconds(now.v) < game_clock_hhmm_to_seconds(end.v);
}

/* How many polls a fish takes to bite, at least: without a time ring 21 in the morning, 51 at
 * noon, 31 in the evening and 36 at night. */
int fish_bite_delay_base(void)
{
    Clock now = *game_clock_get();
    /* The Time Slowing Ring halves the wait and the Time Quickening Ring doubles it.
     * SCRIPT_CMD_FISH_ARM_BITE scales the time to reel in the same way. */
    float wait_scale = FISH_WAIT_SCALE * GameState::instance()->time_scale;
    int delay;

    if (clock_at_or_after(now, fish_bite_morning) && clock_before(now, fish_bite_noon)) {
        delay = (int)(FISH_WAIT_MORNING / wait_scale);
    } else if (clock_at_or_after(now, fish_bite_noon) && clock_before(now, fish_bite_evening)) {
        delay = (int)(FISH_WAIT_NOON / wait_scale);
    } else if (clock_at_or_after(now, fish_bite_evening) && clock_before(now, fish_bite_night)) {
        delay = (int)(FISH_WAIT_EVENING / wait_scale);
    } else {
        delay = (int)(FISH_WAIT_NIGHT / wait_scale);
    }
    return (s16)delay;
}

/* Catch something: pick what can bite here now, and roll its length and grades. False when
 * nothing can. `reel_polls` is how long the player took to reel it in. */
bool fish_catch_roll(MapId map_type, int season, int reel_polls, int rarity_roll, FishingLine *out)
{
    int matches[FISH_SPECIES_COUNT];
    int i;
    int count;
    int band;
    int quality;
    int size;
    FishDataBase *database;
    RecordsObject *records;

    count = 0;
    for (i = 0; i < FISH_SPECIES_COUNT; i++) {
        if (fish_can_bite(map_type, season, rarity_roll, i)) {
            matches[count] = i;
            count++;
        }
    }
    if (count == 0)
        return false;

    out->fish = matches[rand_up_to(count - 1)];

    database = FishDataBase::instance();
    out->length = (u8)rand_range(database->species_size_min(out->fish),
                                 database->species_size_max(out->fish));

    /* The player has 49 polls at most, by a roll as few as 9 (SCRIPT_CMD_FISH_ARM_BITE), so the
     * poor and late bands need the Time Quickening Ring; with the Time Slowing Ring every catch is
     * in the best one. */
    band = reel_polls / FISH_REEL_BAND_POLLS;
    quality = rand_up_to(FISH_QUALITY_SPREAD);
    if (band <= FISH_REEL_BAND_BEST) {
        quality += FISH_QUALITY_BEST;
    } else if (band <= FISH_REEL_BAND_GOOD) {
        quality += FISH_QUALITY_GOOD;
    } else if (band <= FISH_REEL_BAND_FAIR) {
        quality += FISH_QUALITY_FAIR;
    } else if (band <= FISH_REEL_BAND_POOR) {
        quality += FISH_QUALITY_POOR;
    } else {
        quality = rand_up_to(FISH_QUALITY_LATE_SPREAD) + FISH_QUALITY_LATE;
    }
    out->quality = (u8)quality;

    /* The size grade: 100 for the shortest of the small, medium or large fish, ITEM_GRADE_MAX
     * for the longest (large ones at 250 cm). */
    if (out->length <= FISH_LENGTH_SMALL_MAX) {
        size = (int)(98.0f + 100.0f * out->length / 49.0f);
    } else if (out->length <= FISH_LENGTH_MEDIUM_MAX) {
        size = (int)(98.0f + 100.0f * (out->length - FISH_LENGTH_SMALL_MAX) / 49.0f);
    } else {
        size = (int)(100.0f + 100.0f * (out->length - FISH_LENGTH_MEDIUM_MAX) / 149.0f);
    }
    out->size = (u8)size;
    out->freshness = ITEM_GRADE_MAX;

    records = RecordsObject::instance();
    records->day_catch_length_add(out->length);
    if (out->fish < FISH_SPECIES_FISH_COUNT)
        records->career_fisher_add(1);
    else
        records->trash_fishing_add(1);
    return true;
}

/* When the Coelacanth bites, and the Squid. */
static const Clock coelacanth_from = {6, 0};
static const Clock coelacanth_until = {11, 59};
static const Clock squid_from = {21, 0};
static const Clock squid_until = {4, 0};

/* Whether a species can bite here now, for this rarity roll. The king fish (FISH_SPECIES_KING_FIRST
 * on), all but the Huchen, have conditions of their own. */
bool fish_can_bite(MapId map_type, int season, int rarity_roll, int fish)
{
    bool catchable;

    if (!FishDataBase::instance()->lives_in_map(fish, map_type))
        return false;
    if (!FishDataBase::instance()->is_in_season(fish, season & 0xff))
        return false;
    if (FishDataBase::instance()->species_rarity(fish) > rarity_roll)
        return false;

    catchable = false;
    switch (fish) {
    case FISH_SPECIES_HUCHEN:
        catchable = true;
        break;
    case FISH_SPECIES_ANGLER_FISH:
        if (weather_get(0) == WEATHER_CLEAR || weather_get(0) == WEATHER_SUNNY)
            catchable = true;
        break;
    case FISH_SPECIES_SPA_CATFISH:
        if (weather_get(0) == WEATHER_DRIZZLE || weather_get(0) == WEATHER_RAIN)
            catchable = true;
        break;
    case FISH_SPECIES_CARP:
        if (GameState::instance()->fish_catches_get(FISH_SPECIES_HUCHEN) > 0 &&
            GameState::instance()->fish_catches_get(FISH_SPECIES_ANGLER_FISH) > 0 &&
            GameState::instance()->fish_catches_get(FISH_SPECIES_SPA_CATFISH) > 0 &&
            GameState::instance()->fish_catches_get(FISH_SPECIES_COELACANTH) > 0 &&
            GameState::instance()->fish_catches_get(FISH_SPECIES_SQUID) > 0)
            catchable = true;
        break;
    case FISH_SPECIES_COELACANTH:
        if (clock_at_or_after(*game_clock_get(), coelacanth_from) &&
            clock_at_or_after(coelacanth_until, *game_clock_get()))
            catchable = true;
        break;
    case FISH_SPECIES_SQUID:
        if (clock_at_or_after(*game_clock_get(), squid_from) ||
            clock_at_or_after(squid_until, *game_clock_get()))
            catchable = true;
        break;
    default:
        catchable = true;
        break;
    }
    return catchable;
}
