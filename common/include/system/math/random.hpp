/* random.hpp: the game's random numbers. */
#ifndef IOH_RANDOM_HPP
#define IOH_RANDOM_HPP

#include "common/types.h"

unsigned int rand_u16();
void rand_seed_set(int seed);
u32 rand_u32();
u32 rand_up_to(u32 max);
u32 rand_range(u32 min, u32 max);
void swap(u32 &first, u32 &second);
bool rand_percent(unsigned int percent);

#endif
