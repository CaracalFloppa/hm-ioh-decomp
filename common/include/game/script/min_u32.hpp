/* min_u32.hpp: the smaller of two unsigned values (src/game/script/min_u32.cpp). */
#ifndef IOH_MIN_U32_HPP
#define IOH_MIN_U32_HPP

#include "common/types.h"

/* The smaller of two unsigned values, by reference: callers pass constants and read the result
 * through the reference. */
const u32 &min_u32(const u32 &first, const u32 &second);

#endif
