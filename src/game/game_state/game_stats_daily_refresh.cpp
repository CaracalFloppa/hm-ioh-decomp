/* game_stats_daily_refresh.cpp: the nightly game-stat refresh.
 *
 * SCRIPT_CMD_NIGHT_NEW_DAY runs it once the sleep has moved the date on, so `today` is the new
 * morning: the new year's resets run on Spring day 0 (a girl's Thanksgiving visits and gifts, and
 * the Spring Crop Festival's crop, on Fall day 0), the season's on every day 0. It clears the
 * festival and daily flags, counts the couples' days, delivers the night's orders, rolls the shops'
 * daily stock, decays item freshness (item_grades_daily_update), adds the rancher points, and last
 * keeps the records object's catch length and food of the day when they are the best yet, and
 * starts them again from 0. */
#include "game/game_state/game_stats_daily_refresh.hpp"

#include "common/game_stat_ids.hpp"
#include "common/item_ids.hpp"
#include "common/npc_ids.hpp"

#include "game/calendar/game_clock.hpp"
#include "game/game_state/game_state.hpp"
#include "game/game_state/records_object.hpp"
#include "game/items/item_containers.hpp"
#include "game/script/min_u32.hpp"

#include "system/math/random.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* How many Wonderful slots a tool in the shops has today: 1 up to three more than the year (from
 * 0), at most 10. */
static inline u32 shop_tool_slots_roll(void)
{
    u32 level_max;
    GameDate today;

    game_date_get(&today);
    level_max = today.year + 3;
    return rand_range(1, min_u32(level_max, 10));
}

void game_stats_daily_refresh(void)
{
    GameState *game_state;
    GameDate today;
    GameDate date;
    int crop;
    RecordsObject *records;

    game_state = GameState::instance();
    game_date_get(&date);
    today = date;

    /* the new year: last year's festivals, invitations, gifts and events; the crops of the year */
    if (today.season == SEASON_SPRING && today.day == 0) {
        game_state->stat_set(STAT_FESTIVALS_WON_YEAR, 0);
        game_state->stat_set(STAT_FESTIVALS_ENTERED_YEAR, 0);
        game_state->stat_set(STAT_RICE_SHIPPED_YEAR, 0);
        game_state->stat_set(STAT_NEW_YEARS_DAY_HELD, 0);
        game_state->stat_set(STAT_RICE_CAKE_FESTIVAL_TALKS, 0);
        game_state->stat_set(STAT_GODDESS_FESTIVAL_ANNOUNCED, 0);
        game_state->stat_set(STAT_GODDESS_FESTIVAL_HAS_DATE, 0);
        game_state->stat_set(STAT_GODDESS_FESTIVAL_ASKED_CHELSEA, 0);
        game_state->stat_set(STAT_GODDESS_FESTIVAL_ASKED_JULIA, 0);
        game_state->stat_set(STAT_GODDESS_FESTIVAL_ASKED_NATALIE, 0);
        game_state->stat_set(STAT_GODDESS_FESTIVAL_ASKED_LANNA, 0);
        game_state->stat_set(STAT_GODDESS_FESTIVAL_ASKED_SABRINA, 0);
        game_state->stat_set(STAT_GODDESS_FESTIVAL_ASKED_MARK, 0);
        game_state->stat_set(STAT_GODDESS_FESTIVAL_ASKED_VAUGHN, 0);
        game_state->stat_set(STAT_GODDESS_FESTIVAL_ASKED_ELLIOT, 0);
        game_state->stat_set(STAT_GODDESS_FESTIVAL_ASKED_DENNY, 0);
        game_state->stat_set(STAT_GODDESS_FESTIVAL_ASKED_PIERRE, 0);
        game_state->stat_set(STAT_GODDESS_FESTIVAL_DATE, 0);
        game_state->stat_set(STAT_GODDESS_FESTIVAL_PARTNER_CALLED, 0);
        game_state->stat_set(STAT_GODDESS_FESTIVAL_PARTNER_MISSED, 0);
        game_state->stat_set(STAT_GODDESS_FESTIVAL_HELD, 0);
        game_state->stat_set(STAT_SHEEP_FESTIVAL_ANNOUNCED, 0);
        game_state->stat_set(STAT_SHEEP_FESTIVAL_ENTERED, 0);
        game_state->stat_set(STAT_SHEEP_FESTIVAL_HELD, 0);
        game_state->stat_set(STAT_SHEEP_FESTIVAL_WON, 0);
        game_state->stat_set(STAT_SHEEP_FESTIVAL_NO_SHOW, 0);
        game_state->stat_set(STAT_COOKING_FESTIVAL_ANNOUNCED, 0);
        game_state->stat_set(STAT_COOKING_FESTIVAL_SIGN_UP_HELD, 0);
        game_state->stat_set(STAT_COOKING_FESTIVAL_HELD, 0);
        game_state->stat_set(STAT_COOKING_FESTIVAL_SIGNED_UP, 0);
        game_state->stat_set(STAT_COOKING_FESTIVAL_ENTERED, 0);
        game_state->stat_set(STAT_SPRING_CROP_FESTIVAL_ANNOUNCED, 0);
        game_state->stat_set(STAT_SPRING_CROP_FESTIVAL_HELD, 0);
        game_state->stat_set(STAT_SPRING_CROP_FESTIVAL_ENTERED, 0);
        game_state->stat_set(STAT_SPRING_CROP_FESTIVAL_WON, 0);
        game_state->stat_set(STAT_CHICKEN_FESTIVAL_ANNOUNCED, 0);
        game_state->stat_set(STAT_CHICKEN_FESTIVAL_ENTERED, 0);
        game_state->stat_set(STAT_CHICKEN_FESTIVAL_HELD, 0);
        game_state->stat_set(STAT_CHICKEN_FESTIVAL_WON, 0);
        game_state->stat_set(STAT_CHICKEN_FESTIVAL_NO_SHOW, 0);
        game_state->stat_set(STAT_MINING_FESTIVAL_ANNOUNCED, 0);
        game_state->stat_set(STAT_MINING_FESTIVAL_HELD, 0);
        game_state->stat_set(STAT_MINING_FESTIVAL_ENTERED, 0);
        game_state->stat_set(STAT_MINING_FESTIVAL_WON, 0);
        game_state->stat_set(STAT_HORSE_FESTIVAL_ANNOUNCED, 0);
        game_state->stat_set(STAT_HORSE_FESTIVAL_ENTERED, 0);
        game_state->stat_set(STAT_HORSE_FESTIVAL_HELD, 0);
        game_state->stat_set(STAT_HORSE_FESTIVAL_WON, 0);
        game_state->stat_set(STAT_HORSE_FESTIVAL_NO_SHOW, 0);
        /* BUG: STAT_FIREWORKS_ANNOUNCED and STAT_SNOW_FESTIVAL_ANNOUNCED are not cleared, here or
         * anywhere, unlike the other festivals' flags. Gannon comes to announce the two only while
         * they are 0, so he does so in one year only. The festivals are still held. */
        game_state->stat_set(STAT_FIREWORKS_HELD, 0);
        game_state->stat_set(STAT_SUMMER_CROP_FESTIVAL_ANNOUNCED, 0);
        game_state->stat_set(STAT_SUMMER_CROP_FESTIVAL_HELD, 0);
        game_state->stat_set(STAT_SUMMER_CROP_FESTIVAL_ENTERED, 0);
        game_state->stat_set(STAT_SUMMER_CROP_FESTIVAL_WON, 0);
        game_state->stat_set(STAT_HARVEST_FESTIVAL_ANNOUNCED, 0);
        game_state->stat_set(STAT_HARVEST_FESTIVAL_HELD, 0);
        game_state->stat_set(STAT_COW_FESTIVAL_ANNOUNCED, 0);
        game_state->stat_set(STAT_COW_FESTIVAL_ENTERED, 0);
        game_state->stat_set(STAT_COW_FESTIVAL_HELD, 0);
        game_state->stat_set(STAT_COW_FESTIVAL_WON, 0);
        game_state->stat_set(STAT_COW_FESTIVAL_NO_SHOW, 0);
        game_state->stat_set(STAT_RICE_FESTIVAL_ANNOUNCED, 0);
        game_state->stat_set(STAT_RICE_FESTIVAL_HELD, 0);
        game_state->stat_set(STAT_RICE_FESTIVAL_TALKS, 0);
        game_state->stat_set(STAT_FALL_CROP_FESTIVAL_ANNOUNCED, 0);
        game_state->stat_set(STAT_FALL_CROP_FESTIVAL_HELD, 0);
        game_state->stat_set(STAT_FALL_CROP_FESTIVAL_ENTERED, 0);
        game_state->stat_set(STAT_FALL_CROP_FESTIVAL_WON, 0);
        game_state->stat_set(STAT_PUMPKIN_FESTIVAL_VISIT_CHARLIE, 0);
        game_state->stat_set(STAT_PUMPKIN_FESTIVAL_VISIT_ELIZA, 0);
        game_state->stat_set(STAT_PUMPKIN_FESTIVAL_VISIT_POPURI, 0);
        game_state->stat_set(STAT_PUMPKIN_FESTIVAL_FAMILY_VISIT, 0);
        game_state->stat_set(STAT_DOG_FESTIVAL_ANNOUNCED, 0);
        game_state->stat_set(STAT_DOG_FESTIVAL_ENTERED, 0);
        game_state->stat_set(STAT_DOG_FESTIVAL_HELD, 0);
        game_state->stat_set(STAT_DOG_FESTIVAL_WON, 0);
        game_state->stat_set(STAT_DOG_FESTIVAL_NO_SHOW, 0);
        game_state->stat_set(STAT_FISHING_CONTEST_ANNOUNCED, 0);
        game_state->stat_set(STAT_FISHING_CONTEST_HELD, 0);
        game_state->stat_set(STAT_FISHING_CONTEST_ENTERED, 0);
        game_state->stat_set(STAT_FISHING_CONTEST_WON, 0);
        game_state->stat_set(STAT_FISHING_CONTEST_LANNA_WON, 0);
        game_state->stat_set(STAT_SNOW_FESTIVAL_HELD, 0);
        game_state->stat_set(STAT_SNOW_FESTIVAL_HELPER_ELLIOT, 0);
        game_state->stat_set(STAT_SNOW_FESTIVAL_HELPER_NATALIE, 0);
        game_state->stat_set(STAT_SNOW_FESTIVAL_HELPER_FELICIA, 0);
        game_state->stat_set(STAT_SNOW_FESTIVAL_HELPER_CHARLIE, 0);
        game_state->stat_set(STAT_SNOW_FESTIVAL_HELPER_JULIA, 0);
        game_state->stat_set(STAT_SNOW_FESTIVAL_HELPER_VAUGHN, 0);
        game_state->stat_set(STAT_SNOW_FESTIVAL_HELPER_ELIZA, 0);
        game_state->stat_set(STAT_SNOW_FESTIVAL_HELPER_DENNY, 0);
        game_state->stat_set(STAT_SNOW_FESTIVAL_HELPER_LANNA, 0);
        game_state->stat_set(STAT_SNOW_FESTIVAL_HELPER_PIERRE, 0);
        game_state->stat_set(STAT_SNOW_FESTIVAL_HELPER_SABRINA, 0);
        game_state->stat_set(STAT_SNOW_FESTIVAL_HELPER_MARK, 0);
        game_state->stat_set(STAT_SNOW_FESTIVAL_HELPER_CHELSEA, 0);
        game_state->stat_set(STAT_SNOW_FESTIVAL_HELPER_CHILD, 0);
        game_state->stat_set(STAT_UNUSED_1AB, 0);
        game_state->stat_set(STAT_STARRY_NIGHT_ASKED_CHELSEA, 0);
        game_state->stat_set(STAT_STARRY_NIGHT_ASKED_JULIA, 0);
        game_state->stat_set(STAT_STARRY_NIGHT_ASKED_NATALIE, 0);
        game_state->stat_set(STAT_STARRY_NIGHT_ASKED_LANNA, 0);
        game_state->stat_set(STAT_STARRY_NIGHT_ASKED_SABRINA, 0);
        game_state->stat_set(STAT_STARRY_NIGHT_ASKED_WITCH_PRINCESS, 0);
        game_state->stat_set(STAT_STARRY_NIGHT_ASKED_MARK, 0);
        game_state->stat_set(STAT_STARRY_NIGHT_ASKED_VAUGHN, 0);
        game_state->stat_set(STAT_STARRY_NIGHT_ASKED_ELLIOT, 0);
        game_state->stat_set(STAT_STARRY_NIGHT_ASKED_DENNY, 0);
        game_state->stat_set(STAT_STARRY_NIGHT_ASKED_SHEA, 0);
        game_state->stat_set(STAT_STARRY_NIGHT_ASKED_PIERRE, 0);
        game_state->stat_set(STAT_STARRY_NIGHT_DINNER_HELD, 0);
        game_state->stat_set(STAT_STARRY_NIGHT_FAMILY_DINNER_HELD, 0);
        game_state->stat_set(STAT_STARRY_NIGHT_HOST, 0);
        game_state->stat_set(STAT_NEW_YEARS_EVE_HELD, 0);
        game_state->stat_set(STAT_NEW_YEARS_EVE_TALKS, 0);
        game_state->stat_set(STAT_ANNIVERSARY_EVENT_SEEN, 0);
        game_state->stat_set(STAT_CHILD_BIRTHDAY_EVENT_SEEN, 0);
        game_state->stat_set(STAT_SPOUSE_BIRTHDAY_EVENT_SEEN, 0);
        game_state->stat_set(STAT_SPOUSE_BIRTHDAY_GIFT_GIVEN, 0);
        game_state->stat_set(STAT_PLAYER_BIRTHDAY_EVENT_SEEN, 0);
        if (game_state->stat_get(STAT_PLAYER_IS_GIRL) == 0) {
            game_state->stat_set(STAT_SPRING_THANKSGIVING_GIFT_CHELSEA, 0);
            game_state->stat_set(STAT_SPRING_THANKSGIVING_GIFT_JULIA, 0);
            game_state->stat_set(STAT_SPRING_THANKSGIVING_GIFT_NATALIE, 0);
            game_state->stat_set(STAT_SPRING_THANKSGIVING_GIFT_LANNA, 0);
            game_state->stat_set(STAT_SPRING_THANKSGIVING_GIFT_SABRINA, 0);
            game_state->stat_set(STAT_SPRING_THANKSGIVING_GIFT_WITCH_PRINCESS, 0);
            game_state->stat_set(STAT_WINTER_THANKSGIVING_VISIT_CHELSEA, 0);
            game_state->stat_set(STAT_WINTER_THANKSGIVING_VISIT_JULIA, 0);
            game_state->stat_set(STAT_WINTER_THANKSGIVING_VISIT_NATALIE, 0);
            game_state->stat_set(STAT_WINTER_THANKSGIVING_VISIT_LANNA, 0);
            game_state->stat_set(STAT_WINTER_THANKSGIVING_VISIT_SABRINA, 0);
            game_state->stat_set(STAT_WINTER_THANKSGIVING_VISIT_WITCH_PRINCESS, 0);
        }
        crop = today.year % CROP_OF_YEAR_CHOICES;
        game_state->stat_set(STAT_SUMMER_CROP_OF_YEAR, crop);
        game_state->stat_set(STAT_FALL_CROP_OF_YEAR, crop);
        if (today.year <= game_year(10)) {
            game_state->stat_set(STAT_UNUSED_29B, today.year);
        } else {
            game_state->stat_set(STAT_UNUSED_29B, rand_range(0, 9));
        }
    }
    /* Fall 1: a girl's Thanksgivings, and next Spring's crop of the year */
    if (today.season == SEASON_FALL && today.day == 0) {
        if (game_state->stat_get(STAT_PLAYER_IS_GIRL) == 1) {
            game_state->stat_set(STAT_SPRING_THANKSGIVING_VISIT_MARK, 0);
            game_state->stat_set(STAT_SPRING_THANKSGIVING_VISIT_VAUGHN, 0);
            game_state->stat_set(STAT_SPRING_THANKSGIVING_VISIT_ELLIOT, 0);
            game_state->stat_set(STAT_SPRING_THANKSGIVING_VISIT_DENNY, 0);
            game_state->stat_set(STAT_SPRING_THANKSGIVING_VISIT_SHEA, 0);
            game_state->stat_set(STAT_SPRING_THANKSGIVING_VISIT_PIERRE, 0);
            game_state->stat_set(STAT_WINTER_THANKSGIVING_GIFT_MARK, 0);
            game_state->stat_set(STAT_WINTER_THANKSGIVING_GIFT_VAUGHN, 0);
            game_state->stat_set(STAT_WINTER_THANKSGIVING_GIFT_ELLIOT, 0);
            game_state->stat_set(STAT_WINTER_THANKSGIVING_GIFT_DENNY, 0);
            game_state->stat_set(STAT_WINTER_THANKSGIVING_GIFT_SHEA, 0);
            game_state->stat_set(STAT_WINTER_THANKSGIVING_GIFT_PIERRE, 0);
        }
        game_state->stat_set(STAT_SPRING_CROP_OF_YEAR, (today.year + 1) % CROP_OF_YEAR_CHOICES);
    }
    /* the new season's counts */
    if (today.day == 0) {
        game_state->stat_set(STAT_DISHES_COOKED_SEASON, 0);
        game_state->stat_set(STAT_ITEMS_SHIPPED_SEASON, 0);
        game_state->stat_set(STAT_FISH_SHIPPED_SEASON, 0);
        game_state->stat_set(STAT_RICE_SHIPPED_SEASON, 0);
        game_state->stat_set(STAT_ORE_SHIPPED_SEASON, 0);
        game_state->stat_set(STAT_VEGETABLES_SHIPPED_SEASON, 0);
        game_state->stat_set(STAT_FRUIT_SHIPPED_SEASON, 0);
        game_state->stat_set(STAT_CHEESE_SHIPPED_SEASON, 0);
        game_state->stat_set(STAT_YARN_SHIPPED_SEASON, 0);
        game_state->stat_set(STAT_MAYONNAISE_SHIPPED_SEASON, 0);
        game_state->stat_set(STAT_YOGURT_SHIPPED_SEASON, 0);
        game_state->stat_set(STAT_BUTTER_SHIPPED_SEASON, 0);
        game_state->stat_set(STAT_OFFERINGS_LIKED_SEASON, 0);
    }
    /* the seaweed on the beach, which grows through Spring */
    if (today.season == SEASON_SPRING) {
        if (game_state->stat_get(STAT_SEAWEED_TODAY) == 1) {
            game_state->stat_add_clamped(STAT_SEAWEED_SIZE, SEAWEED_GROWTH);
        } else {
            game_state->stat_set(STAT_SEAWEED_SIZE, SEAWEED_START_SIZE);
            game_state->stat_set(STAT_SEAWEED_TODAY, 1);
        }
    } else {
        game_state->stat_set(STAT_SEAWEED_TODAY, 0);
    }
    /* the player's couple: engaged, expecting, married */
    if (game_state->stat_get(STAT_FIANCE) != NPC_NONE) {
        game_state->stat_add_clamped(STAT_DAYS_ENGAGED, 1);
    } else if (game_state->stat_get(STAT_MARRIED) != 0) {
        if (game_state->expecting_child(FAMILY_PLAYER)) {
            game_state->stat_add_clamped(STAT_DAYS_EXPECTING, 1);
        } else {
            game_state->stat_add_clamped(STAT_DAYS_MARRIED, 1);
        }
    }
    game_state->stat_set(STAT_FESTIVAL_ACTIVE, 0);
    /* the rival couples: away for a birth, expecting, married, engaged */
    if (game_state->stat_get(STAT_RIVAL_EVENTS_ELLIOT_JULIA + RIVAL_LEFT_FOR_BIRTH) != 0) {
        game_state->stat_add_clamped(STAT_RIVAL_DAYS_AWAY + RIVAL_ELLIOT_JULIA, 1);
    } else if (game_state->stat_get(STAT_RIVAL_EVENTS_ELLIOT_JULIA + RIVAL_EXPECTING) != 0) {
        game_state->stat_add_clamped(STAT_RIVAL_DAYS_EXPECTING + RIVAL_ELLIOT_JULIA, 1);
    } else if (game_state->stat_get(STAT_RIVAL_EVENTS_ELLIOT_JULIA + RIVAL_WEDDING_HELD) != 0) {
        game_state->stat_add_clamped(STAT_RIVAL_DAYS_MARRIED + RIVAL_ELLIOT_JULIA, 1);
    } else if (game_state->stat_get(STAT_RIVAL_EVENTS_ELLIOT_JULIA + RIVAL_EVENT_4_SEEN) != 0) {
        game_state->stat_add_clamped(STAT_RIVAL_DAYS_ENGAGED + RIVAL_ELLIOT_JULIA, 1);
    }
    if (game_state->stat_get(STAT_RIVAL_EVENTS_PIERRE_NATALIE + RIVAL_LEFT_FOR_BIRTH) != 0) {
        game_state->stat_add_clamped(STAT_RIVAL_DAYS_AWAY + RIVAL_PIERRE_NATALIE, 1);
    } else if (game_state->stat_get(STAT_RIVAL_EVENTS_PIERRE_NATALIE + RIVAL_EXPECTING) != 0) {
        game_state->stat_add_clamped(STAT_RIVAL_DAYS_EXPECTING + RIVAL_PIERRE_NATALIE, 1);
    } else if (game_state->stat_get(STAT_RIVAL_EVENTS_PIERRE_NATALIE + RIVAL_WEDDING_HELD) != 0) {
        game_state->stat_add_clamped(STAT_RIVAL_DAYS_MARRIED + RIVAL_PIERRE_NATALIE, 1);
    } else if (game_state->stat_get(STAT_RIVAL_EVENTS_PIERRE_NATALIE + RIVAL_EVENT_4_SEEN) != 0) {
        game_state->stat_add_clamped(STAT_RIVAL_DAYS_ENGAGED + RIVAL_PIERRE_NATALIE, 1);
    }
    if (game_state->stat_get(STAT_RIVAL_EVENTS_DENNY_LANNA + RIVAL_LEFT_FOR_BIRTH) != 0) {
        game_state->stat_add_clamped(STAT_RIVAL_DAYS_AWAY + RIVAL_DENNY_LANNA, 1);
    } else if (game_state->stat_get(STAT_RIVAL_EVENTS_DENNY_LANNA + RIVAL_EXPECTING) != 0) {
        game_state->stat_add_clamped(STAT_RIVAL_DAYS_EXPECTING + RIVAL_DENNY_LANNA, 1);
    } else if (game_state->stat_get(STAT_RIVAL_EVENTS_DENNY_LANNA + RIVAL_WEDDING_HELD) != 0) {
        game_state->stat_add_clamped(STAT_RIVAL_DAYS_MARRIED + RIVAL_DENNY_LANNA, 1);
    } else if (game_state->stat_get(STAT_RIVAL_EVENTS_DENNY_LANNA + RIVAL_EVENT_4_SEEN) != 0) {
        game_state->stat_add_clamped(STAT_RIVAL_DAYS_ENGAGED + RIVAL_DENNY_LANNA, 1);
    }
    if (game_state->stat_get(STAT_RIVAL_EVENTS_VAUGHN_SABRINA + RIVAL_LEFT_FOR_BIRTH) != 0) {
        game_state->stat_add_clamped(STAT_RIVAL_DAYS_AWAY + RIVAL_VAUGHN_SABRINA, 1);
    } else if (game_state->stat_get(STAT_RIVAL_EVENTS_VAUGHN_SABRINA + RIVAL_EXPECTING) != 0) {
        game_state->stat_add_clamped(STAT_RIVAL_DAYS_EXPECTING + RIVAL_VAUGHN_SABRINA, 1);
    } else if (game_state->stat_get(STAT_RIVAL_EVENTS_VAUGHN_SABRINA + RIVAL_WEDDING_HELD) != 0) {
        game_state->stat_add_clamped(STAT_RIVAL_DAYS_MARRIED + RIVAL_VAUGHN_SABRINA, 1);
    } else if (game_state->stat_get(STAT_RIVAL_EVENTS_VAUGHN_SABRINA + RIVAL_EVENT_4_SEEN) != 0) {
        game_state->stat_add_clamped(STAT_RIVAL_DAYS_ENGAGED + RIVAL_VAUGHN_SABRINA, 1);
    }
    /* the nights between the rivals' scenes */
    if (game_state->stat_get(STAT_PLAYER_IS_GIRL) == 0) {
        if (game_state->inhabitant_state_get(NPC_SABRINA) != INHABITANT_NOT_COME) {
            game_state->stat_add_clamped(STAT_RIVAL_NIGHTS_VAUGHN_SABRINA, 1);
        }
    } else {
        if (game_state->inhabitant_state_get(NPC_VAUGHN) != INHABITANT_NOT_COME) {
            game_state->stat_add_clamped(STAT_RIVAL_NIGHTS_VAUGHN_SABRINA, 1);
        }
    }
    if (game_state->stat_get(STAT_PLAYER_IS_GIRL) == 0) {
        if (game_state->inhabitant_state_get(NPC_JULIA) != INHABITANT_NOT_COME) {
            game_state->stat_add_clamped(STAT_RIVAL_NIGHTS_ELLIOT_JULIA, 1);
        }
    } else {
        if (game_state->inhabitant_state_get(NPC_ELLIOT) != INHABITANT_NOT_COME) {
            game_state->stat_add_clamped(STAT_RIVAL_NIGHTS_ELLIOT_JULIA, 1);
        }
    }
    if (game_state->stat_get(STAT_PLAYER_IS_GIRL) == 0) {
        if (game_state->inhabitant_state_get(NPC_LANNA) != INHABITANT_NOT_COME) {
            game_state->stat_add_clamped(STAT_RIVAL_NIGHTS_DENNY_LANNA, 1);
        }
    } else {
        if (game_state->inhabitant_state_get(NPC_DENNY) != INHABITANT_NOT_COME) {
            game_state->stat_add_clamped(STAT_RIVAL_NIGHTS_DENNY_LANNA, 1);
        }
    }
    /* BUG: Pierre and Natalie are swapped when the nights between the rivals' scenes are counted.
     * For the other three couples they count from the arrival of the one the player can marry; for
     * this one a boy's count from Pierre's and a girl's from Natalie's. A girl, whose Natalie is
     * there from the start, has counted her nights when Pierre moves in, and their scenes can
     * follow one another sooner; a boy's wait for Pierre. */
    if (game_state->stat_get(STAT_PLAYER_IS_GIRL) == 0) {
        if (game_state->inhabitant_state_get(NPC_PIERRE) != INHABITANT_NOT_COME) {
            game_state->stat_add_clamped(STAT_RIVAL_NIGHTS_PIERRE_NATALIE, 1);
        }
    } else {
        if (game_state->inhabitant_state_get(NPC_NATALIE) != INHABITANT_NOT_COME) {
            game_state->stat_add_clamped(STAT_RIVAL_NIGHTS_PIERRE_NATALIE, 1);
        }
    }
    if (game_state->stat_get(STAT_CONSTRUCTION_PENDING) == BUILD_ORDERED) {
        game_state->stat_set(STAT_CONSTRUCTION_PENDING, BUILD_DONE);
    }
    game_state->stat_set(STAT_MINE_FLOOR, 0);
    game_state->stat_add_clamped(STAT_RANCHER_POINTS, today.year + 1);
    if (game_state->stat_get(STAT_MINE_GODDESS_STAGE) == MINE_GODDESS_REWARDED_TODAY) {
        game_state->stat_set(STAT_MINE_GODDESS_STAGE, MINE_GODDESS_FLOOR_255);
    }
    /* the day's purchases and talks, and the Wonderful Chen sells in Winter */
    game_state->stat_set(STAT_CLIPPER_BOUGHT_TODAY, 0);
    game_state->stat_set(STAT_BRUSH_BOUGHT_TODAY, 0);
    game_state->stat_set(STAT_MILKER_BOUGHT_TODAY, 0);
    game_state->stat_set(STAT_HOE_BOUGHT_TODAY, 0);
    game_state->stat_set(STAT_SICKLE_BOUGHT_TODAY, 0);
    game_state->stat_set(STAT_AXE_BOUGHT_TODAY, 0);
    game_state->stat_set(STAT_HAMMER_BOUGHT_TODAY, 0);
    game_state->stat_set(STAT_WATERING_CAN_BOUGHT_TODAY, 0);
    game_state->stat_set(STAT_WONDERFUL_BOUGHT_TODAY, 0);
    game_state->stat_set(STAT_DINER_RECIPE_MADE_TODAY, 0);
    game_state->stat_set(STAT_CAFE_RECIPE_MADE_TODAY, 0);
    game_state->stat_set(STAT_FORECAST_HEARD, 0);
    game_state->stat_set(STAT_CHEN_WINTER_WONDERFUL, CHEN_WONDERFUL_NONE);
    /* The digit is read after tonight's year bonus but before the Lithograph and Bottle bonus at
     * the end, so with either owned the morning's rancher points can end in another digit. */
    if (today.season == SEASON_WINTER &&
        (unsigned int)game_state->stat_get(STAT_RANCHER_POINTS) % 10 ==
            CHEN_WONDERFUL_RANCHER_POINTS_DIGIT) {
        if (today.day >= season_day(1) && today.day <= season_day(6)) {
            game_state->stat_set(STAT_CHEN_WINTER_WONDERFUL, CHEN_WONDERFUL_RED);
        } else if (today.day == season_day(7)) {
            game_state->stat_set(STAT_CHEN_WINTER_WONDERFUL, CHEN_WONDERFUL_INDIGO);
        } else if (today.day >= season_day(8) && today.day <= season_day(13)) {
            game_state->stat_set(STAT_CHEN_WINTER_WONDERFUL, CHEN_WONDERFUL_YELLOW);
        } else if (today.day >= season_day(14) && today.day <= season_day(19)) {
            game_state->stat_set(STAT_CHEN_WINTER_WONDERFUL, CHEN_WONDERFUL_BLUE);
        } else if (today.day >= season_day(20) && today.day <= season_day(22)) {
            game_state->stat_set(STAT_CHEN_WINTER_WONDERFUL, CHEN_WONDERFUL_GREEN);
        } else if (today.day >= season_day(23) && today.day <= season_day(25)) {
            game_state->stat_set(STAT_CHEN_WINTER_WONDERFUL, CHEN_WONDERFUL_ORANGE);
        } else if (today.day >= season_day(26)) {
            game_state->stat_set(STAT_CHEN_WINTER_WONDERFUL, CHEN_WONDERFUL_PURPLE);
        }
    }
    /* the tools in the shops */
    game_state->stat_set(STAT_SHOP_BRUSH_SLOTS, shop_tool_slots_roll());
    game_state->stat_set(STAT_SHOP_MILKER_SLOTS, shop_tool_slots_roll());
    game_state->stat_set(STAT_SHOP_CLIPPER_SLOTS, shop_tool_slots_roll());
    game_state->stat_set(STAT_SHOP_HOE_SLOTS, shop_tool_slots_roll());
    game_state->stat_set(STAT_SHOP_SICKLE_SLOTS, shop_tool_slots_roll());
    game_state->stat_set(STAT_SHOP_AXE_SLOTS, shop_tool_slots_roll());
    game_state->stat_set(STAT_SHOP_HAMMER_SLOTS, shop_tool_slots_roll());
    game_state->stat_set(STAT_SHOP_WATERING_CAN_SLOTS, shop_tool_slots_roll());
    /* the nights since the Medium Rucksack and each accessory, for the next size */
    if (GameState::instance()->stat_get(STAT_MEDIUM_RUCKSACK_NIGHTS) != 0) {
        GameState::instance()->stat_add_clamped(STAT_MEDIUM_RUCKSACK_NIGHTS, 1);
    }
    if (GameState::instance()->stat_get(STAT_HARVEST_GODDESS_EARRINGS_S_MADE) != 0) {
        GameState::instance()->stat_add_clamped(STAT_HARVEST_GODDESS_EARRINGS_S_MADE, 1);
    }
    if (GameState::instance()->stat_get(STAT_HARVEST_GODDESS_EARRINGS_M_MADE) != 0) {
        GameState::instance()->stat_add_clamped(STAT_HARVEST_GODDESS_EARRINGS_M_MADE, 1);
    }
    if (GameState::instance()->stat_get(STAT_KAPPA_EARRINGS_S_MADE) != 0) {
        GameState::instance()->stat_add_clamped(STAT_KAPPA_EARRINGS_S_MADE, 1);
    }
    if (GameState::instance()->stat_get(STAT_KAPPA_EARRINGS_M_MADE) != 0) {
        GameState::instance()->stat_add_clamped(STAT_KAPPA_EARRINGS_M_MADE, 1);
    }
    if (GameState::instance()->stat_get(STAT_WITCH_PRINCESS_EARRINGS_S_MADE) != 0) {
        GameState::instance()->stat_add_clamped(STAT_WITCH_PRINCESS_EARRINGS_S_MADE, 1);
    }
    if (GameState::instance()->stat_get(STAT_WITCH_PRINCESS_EARRINGS_M_MADE) != 0) {
        GameState::instance()->stat_add_clamped(STAT_WITCH_PRINCESS_EARRINGS_M_MADE, 1);
    }
    if (GameState::instance()->stat_get(STAT_FRIENDSHIP_PENDANT_S_MADE) != 0) {
        GameState::instance()->stat_add_clamped(STAT_FRIENDSHIP_PENDANT_S_MADE, 1);
    }
    if (GameState::instance()->stat_get(STAT_FRIENDSHIP_PENDANT_M_MADE) != 0) {
        GameState::instance()->stat_add_clamped(STAT_FRIENDSHIP_PENDANT_M_MADE, 1);
    }
    if (GameState::instance()->stat_get(STAT_HARVEST_GODDESS_PENDANT_S_MADE) != 0) {
        GameState::instance()->stat_add_clamped(STAT_HARVEST_GODDESS_PENDANT_S_MADE, 1);
    }
    if (GameState::instance()->stat_get(STAT_HARVEST_GODDESS_PENDANT_M_MADE) != 0) {
        GameState::instance()->stat_add_clamped(STAT_HARVEST_GODDESS_PENDANT_M_MADE, 1);
    }
    if (GameState::instance()->stat_get(STAT_KAPPA_PENDANT_S_MADE) != 0) {
        GameState::instance()->stat_add_clamped(STAT_KAPPA_PENDANT_S_MADE, 1);
    }
    if (GameState::instance()->stat_get(STAT_KAPPA_PENDANT_M_MADE) != 0) {
        GameState::instance()->stat_add_clamped(STAT_KAPPA_PENDANT_M_MADE, 1);
    }
    if (GameState::instance()->stat_get(STAT_WITCH_PRINCESS_PENDANT_S_MADE) != 0) {
        GameState::instance()->stat_add_clamped(STAT_WITCH_PRINCESS_PENDANT_S_MADE, 1);
    }
    if (GameState::instance()->stat_get(STAT_WITCH_PRINCESS_PENDANT_M_MADE) != 0) {
        GameState::instance()->stat_add_clamped(STAT_WITCH_PRINCESS_PENDANT_M_MADE, 1);
    }
    if (GameState::instance()->stat_get(STAT_WITCH_PRINCESS_PENDANT_L_MADE) != 0) {
        GameState::instance()->stat_add_clamped(STAT_WITCH_PRINCESS_PENDANT_L_MADE, 1);
    }
    if (game_state->stat_get(STAT_HOUSE_ENLARGE_1_ORDERED) == 1) {
        game_state->stat_set(STAT_HOUSE_SIZE, HOUSE_SIZE_MEDIUM);
    } else if (game_state->stat_get(STAT_HOUSE_ENLARGE_2_ORDERED) == 1) {
        game_state->stat_set(STAT_HOUSE_SIZE, HOUSE_SIZE_LARGE);
    } else if (game_state->stat_get(STAT_HOUSE_ENLARGE_3_ORDERED) == 1) {
        game_state->stat_set(STAT_HOUSE_SIZE, HOUSE_SIZE_XL);
    }
    if (game_state->stat_get(STAT_BATH_ORDERED) == 1) {
        game_state->stat_set(STAT_BATH_OWNED, 1);
    }
    if (game_state->stat_get(STAT_RESTROOM_ORDERED) == 1) {
        game_state->stat_set(STAT_RESTROOM_OWNED, 1);
    }
    if (game_state->stat_get(STAT_TOOL_BOX_MADE_OF_LUMBER) == 1) {
        game_state->stat_set(STAT_TOOL_BOX_MADE_OF_MATERIAL_STONE, 0);
        game_state->stat_set(STAT_TOOL_BOX_MADE_OF_GOLD_LUMBER, 0);
        game_state->stat_set(STAT_TOOL_BOX_MADE_OF_MYTHIC_STONE, 0);
        game_state->stat_set(STAT_TOOL_BOX_MATERIAL, MATERIAL_LUMBER);
    } else if (game_state->stat_get(STAT_TOOL_BOX_MADE_OF_MATERIAL_STONE) == 1) {
        game_state->stat_set(STAT_TOOL_BOX_MADE_OF_LUMBER, 0);
        game_state->stat_set(STAT_TOOL_BOX_MADE_OF_GOLD_LUMBER, 0);
        game_state->stat_set(STAT_TOOL_BOX_MADE_OF_MYTHIC_STONE, 0);
        game_state->stat_set(STAT_TOOL_BOX_MATERIAL, MATERIAL_STONE);
    } else if (game_state->stat_get(STAT_TOOL_BOX_MADE_OF_GOLD_LUMBER) == 1) {
        game_state->stat_set(STAT_TOOL_BOX_MADE_OF_LUMBER, 0);
        game_state->stat_set(STAT_TOOL_BOX_MADE_OF_MATERIAL_STONE, 0);
        game_state->stat_set(STAT_TOOL_BOX_MADE_OF_MYTHIC_STONE, 0);
        game_state->stat_set(STAT_TOOL_BOX_MATERIAL, MATERIAL_GOLD);
    } else if (game_state->stat_get(STAT_TOOL_BOX_MADE_OF_MYTHIC_STONE) == 1) {
        game_state->stat_set(STAT_TOOL_BOX_MADE_OF_LUMBER, 0);
        game_state->stat_set(STAT_TOOL_BOX_MADE_OF_MATERIAL_STONE, 0);
        game_state->stat_set(STAT_TOOL_BOX_MADE_OF_GOLD_LUMBER, 0);
        game_state->stat_set(STAT_TOOL_BOX_MATERIAL, MATERIAL_MYTHIC_STONE);
    }
    if (game_state->stat_get(STAT_TOOL_BOX_UPGRADE_1) == BUILD_ORDERED) {
        game_state->stat_set(STAT_TOOL_BOX_UPGRADE_1, BUILD_DONE);
        game_state->stat_set(STAT_TOOL_BOX_UPGRADE_FINISHED, 1);
    } else if (game_state->stat_get(STAT_TOOL_BOX_UPGRADE_2) == BUILD_ORDERED) {
        game_state->stat_set(STAT_TOOL_BOX_UPGRADE_2, BUILD_DONE);
        game_state->stat_set(STAT_TOOL_BOX_UPGRADE_FINISHED, 1);
    } else if (game_state->stat_get(STAT_TOOL_BOX_UPGRADE_3) == BUILD_ORDERED) {
        game_state->stat_set(STAT_TOOL_BOX_UPGRADE_3, BUILD_DONE);
        game_state->stat_set(STAT_TOOL_BOX_UPGRADE_FINISHED, 1);
    }
    if (game_state->stat_get(STAT_BEAUTY_BOX_MADE_OF_LUMBER) == 1) {
        game_state->stat_set(STAT_BEAUTY_BOX_MADE_OF_MATERIAL_STONE, 0);
        game_state->stat_set(STAT_BEAUTY_BOX_MADE_OF_GOLD_LUMBER, 0);
        game_state->stat_set(STAT_BEAUTY_BOX_MADE_OF_MYTHIC_STONE, 0);
        game_state->stat_set(STAT_BEAUTY_BOX_MATERIAL, MATERIAL_LUMBER);
    } else if (game_state->stat_get(STAT_BEAUTY_BOX_MADE_OF_MATERIAL_STONE) == 1) {
        game_state->stat_set(STAT_BEAUTY_BOX_MADE_OF_LUMBER, 0);
        game_state->stat_set(STAT_BEAUTY_BOX_MADE_OF_GOLD_LUMBER, 0);
        game_state->stat_set(STAT_BEAUTY_BOX_MADE_OF_MYTHIC_STONE, 0);
        game_state->stat_set(STAT_BEAUTY_BOX_MATERIAL, MATERIAL_STONE);
    } else if (game_state->stat_get(STAT_BEAUTY_BOX_MADE_OF_GOLD_LUMBER) == 1) {
        game_state->stat_set(STAT_BEAUTY_BOX_MADE_OF_LUMBER, 0);
        game_state->stat_set(STAT_BEAUTY_BOX_MADE_OF_MATERIAL_STONE, 0);
        game_state->stat_set(STAT_BEAUTY_BOX_MADE_OF_MYTHIC_STONE, 0);
        game_state->stat_set(STAT_BEAUTY_BOX_MATERIAL, MATERIAL_GOLD);
    } else if (game_state->stat_get(STAT_BEAUTY_BOX_MADE_OF_MYTHIC_STONE) == 1) {
        game_state->stat_set(STAT_BEAUTY_BOX_MADE_OF_LUMBER, 0);
        game_state->stat_set(STAT_BEAUTY_BOX_MADE_OF_MATERIAL_STONE, 0);
        game_state->stat_set(STAT_BEAUTY_BOX_MADE_OF_GOLD_LUMBER, 0);
        game_state->stat_set(STAT_BEAUTY_BOX_MATERIAL, MATERIAL_MYTHIC_STONE);
    }
    if (game_state->stat_get(STAT_BEAUTY_BOX_UPGRADE_1) == BUILD_ORDERED) {
        game_state->stat_set(STAT_BEAUTY_BOX_UPGRADE_1, BUILD_DONE);
        game_state->stat_set(STAT_BEAUTY_BOX_UPGRADE_FINISHED, 1);
    } else if (game_state->stat_get(STAT_BEAUTY_BOX_UPGRADE_2) == BUILD_ORDERED) {
        game_state->stat_set(STAT_BEAUTY_BOX_UPGRADE_2, BUILD_DONE);
        game_state->stat_set(STAT_BEAUTY_BOX_UPGRADE_FINISHED, 1);
    } else if (game_state->stat_get(STAT_BEAUTY_BOX_UPGRADE_3) == BUILD_ORDERED) {
        game_state->stat_set(STAT_BEAUTY_BOX_UPGRADE_3, BUILD_DONE);
        game_state->stat_set(STAT_BEAUTY_BOX_UPGRADE_FINISHED, 1);
    }
    if (game_state->stat_get(STAT_REFRIGERATOR_MADE_OF_LUMBER) == 1) {
        game_state->stat_set(STAT_REFRIGERATOR_MADE_OF_MATERIAL_STONE, 0);
        game_state->stat_set(STAT_REFRIGERATOR_MADE_OF_GOLD_LUMBER, 0);
        game_state->stat_set(STAT_REFRIGERATOR_MADE_OF_MYTHIC_STONE, 0);
        game_state->stat_set(STAT_REFRIGERATOR_MATERIAL, MATERIAL_LUMBER);
    } else if (game_state->stat_get(STAT_REFRIGERATOR_MADE_OF_MATERIAL_STONE) == 1) {
        game_state->stat_set(STAT_REFRIGERATOR_MADE_OF_LUMBER, 0);
        game_state->stat_set(STAT_REFRIGERATOR_MADE_OF_GOLD_LUMBER, 0);
        game_state->stat_set(STAT_REFRIGERATOR_MADE_OF_MYTHIC_STONE, 0);
        game_state->stat_set(STAT_REFRIGERATOR_MATERIAL, MATERIAL_STONE);
    } else if (game_state->stat_get(STAT_REFRIGERATOR_MADE_OF_GOLD_LUMBER) == 1) {
        game_state->stat_set(STAT_REFRIGERATOR_MADE_OF_LUMBER, 0);
        game_state->stat_set(STAT_REFRIGERATOR_MADE_OF_MATERIAL_STONE, 0);
        game_state->stat_set(STAT_REFRIGERATOR_MADE_OF_MYTHIC_STONE, 0);
        game_state->stat_set(STAT_REFRIGERATOR_MATERIAL, MATERIAL_GOLD);
    } else if (game_state->stat_get(STAT_REFRIGERATOR_MADE_OF_MYTHIC_STONE) == 1) {
        game_state->stat_set(STAT_REFRIGERATOR_MADE_OF_LUMBER, 0);
        game_state->stat_set(STAT_REFRIGERATOR_MADE_OF_MATERIAL_STONE, 0);
        game_state->stat_set(STAT_REFRIGERATOR_MADE_OF_GOLD_LUMBER, 0);
        game_state->stat_set(STAT_REFRIGERATOR_MATERIAL, MATERIAL_MYTHIC_STONE);
    }
    if (game_state->stat_get(STAT_REFRIGERATOR_UPGRADE_1) == BUILD_ORDERED) {
        game_state->stat_set(STAT_REFRIGERATOR_UPGRADE_1, BUILD_DONE);
        game_state->stat_set(STAT_REFRIGERATOR_UPGRADE_FINISHED, 1);
    } else if (game_state->stat_get(STAT_REFRIGERATOR_UPGRADE_2) == BUILD_ORDERED) {
        game_state->stat_set(STAT_REFRIGERATOR_UPGRADE_2, BUILD_DONE);
        game_state->stat_set(STAT_REFRIGERATOR_UPGRADE_FINISHED, 1);
    } else if (game_state->stat_get(STAT_REFRIGERATOR_UPGRADE_3) == BUILD_ORDERED) {
        game_state->stat_set(STAT_REFRIGERATOR_UPGRADE_3, BUILD_DONE);
        game_state->stat_set(STAT_REFRIGERATOR_UPGRADE_FINISHED, 1);
    }
    if (game_state->stat_get(STAT_CABINET_MADE_OF_LUMBER) == 1) {
        game_state->stat_set(STAT_CABINET_MADE_OF_MATERIAL_STONE, 0);
        game_state->stat_set(STAT_CABINET_MADE_OF_GOLD_LUMBER, 0);
        game_state->stat_set(STAT_CABINET_MADE_OF_MYTHIC_STONE, 0);
        game_state->stat_set(STAT_CABINET_MATERIAL, MATERIAL_LUMBER);
    } else if (game_state->stat_get(STAT_CABINET_MADE_OF_MATERIAL_STONE) == 1) {
        game_state->stat_set(STAT_CABINET_MADE_OF_LUMBER, 0);
        game_state->stat_set(STAT_CABINET_MADE_OF_GOLD_LUMBER, 0);
        game_state->stat_set(STAT_CABINET_MADE_OF_MYTHIC_STONE, 0);
        game_state->stat_set(STAT_CABINET_MATERIAL, MATERIAL_STONE);
    } else if (game_state->stat_get(STAT_CABINET_MADE_OF_GOLD_LUMBER) == 1) {
        game_state->stat_set(STAT_CABINET_MADE_OF_LUMBER, 0);
        game_state->stat_set(STAT_CABINET_MADE_OF_MATERIAL_STONE, 0);
        game_state->stat_set(STAT_CABINET_MADE_OF_MYTHIC_STONE, 0);
        game_state->stat_set(STAT_CABINET_MATERIAL, MATERIAL_GOLD);
    } else if (game_state->stat_get(STAT_CABINET_MADE_OF_MYTHIC_STONE) == 1) {
        game_state->stat_set(STAT_CABINET_MADE_OF_LUMBER, 0);
        game_state->stat_set(STAT_CABINET_MADE_OF_MATERIAL_STONE, 0);
        game_state->stat_set(STAT_CABINET_MADE_OF_GOLD_LUMBER, 0);
        game_state->stat_set(STAT_CABINET_MATERIAL, MATERIAL_MYTHIC_STONE);
    }
    if (game_state->stat_get(STAT_CABINET_UPGRADE_1) == BUILD_ORDERED) {
        game_state->stat_set(STAT_CABINET_UPGRADE_1, BUILD_DONE);
        game_state->stat_set(STAT_CABINET_UPGRADE_FINISHED, 1);
    } else if (game_state->stat_get(STAT_CABINET_UPGRADE_2) == BUILD_ORDERED) {
        game_state->stat_set(STAT_CABINET_UPGRADE_2, BUILD_DONE);
        game_state->stat_set(STAT_CABINET_UPGRADE_FINISHED, 1);
    } else if (game_state->stat_get(STAT_CABINET_UPGRADE_3) == BUILD_ORDERED) {
        game_state->stat_set(STAT_CABINET_UPGRADE_3, BUILD_DONE);
        game_state->stat_set(STAT_CABINET_UPGRADE_FINISHED, 1);
    }
    item_grades_daily_update();
    game_state->stat_add_clamped(
        STAT_RANCHER_POINTS,
        (today.year + 1) * (item_count_owned(ITEM_LITHOGRAPH) + item_count_owned(ITEM_BOTTLE)));
    game_state->rancher_title_refresh();
    records = RecordsObject::instance();
    records->day_catch_length_keep_best();
    records->day_fullness_keep_best();
    records->day_catch_length_set(0);
    records->day_fullness_set(0);
}
