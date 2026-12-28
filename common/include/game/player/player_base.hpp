/* player_base.hpp: the calls other files make to the player's file that aren't Player's members. */
#ifndef IOH_PLAYER_BASE_HPP
#define IOH_PLAYER_BASE_HPP

/* Whether midnight has passed since the last sleep. */
bool calendar_day_advanced(void);
/* Start the Fullness drain again from its smallest step's wait. */
void fullness_drain_reset(void);

#endif
