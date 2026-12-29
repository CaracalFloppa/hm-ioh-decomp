/* Fishing: how long a bite takes, and what is caught. */
#ifndef IOH_FISH_CATCH_HPP
#define IOH_FISH_CATCH_HPP

#include "common/map_ids.hpp"

struct FishingLine;

int fish_bite_delay_base(void);
bool fish_catch_roll(MapId map_type, int season, int reel_polls, int rarity_roll, FishingLine *out);
bool fish_can_bite(MapId map_type, int season, int rarity_roll, int fish);

#endif
