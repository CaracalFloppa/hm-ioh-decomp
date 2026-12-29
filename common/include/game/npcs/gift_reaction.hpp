/* gift_reaction.hpp: what an inhabitant thinks of a gift. */
#ifndef IOH_GIFT_REACTION_HPP
#define IOH_GIFT_REACTION_HPP

#include "common/animal_types.hpp"

/* An inhabitant's reaction to a gift (item_reaction_get, animal_reaction_get): the gift script
 * (EVENT_GIFT_BASE + the id) picks its line and the friendship points by it, +800 / +500 / +300 /
 * +100 / -500 / -800 / -5000 for a resident, Special .. HORROR, tripled on a birthday for the liked
 * four; TALK_INSTEAD sends the talk script, and GIFT_NONE matches no case of the gift script's
 * switch (no points). */
enum GiftReaction {
    GIFT_SPECIAL = 0,
    GIFT_LOVES = 1,
    GIFT_REALLY_LIKES = 2,
    GIFT_LIKES = 3,
    GIFT_DISLIKES = 4,
    GIFT_HATES = 5,
    GIFT_HORROR = 6,
    GIFT_TALK_INSTEAD = 7,
    GIFT_NONE = 9
};

int animal_reaction_get(int index, AnimalType animal_type);
int item_reaction_get(int index, int item_id);

int reaction_get(int index, const unsigned char *data);

#endif
