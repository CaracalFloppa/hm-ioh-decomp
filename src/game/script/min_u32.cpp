/* min_u32.cpp: the smaller of two unsigned values. */
#include "game/script/min_u32.hpp"

#include "common/types.h"

// --------------------
// FUNCTIONS
// --------------------

/* The smaller of two unsigned values, by reference. */
const u32 &min_u32(const u32 &first, const u32 &second)
{
    return first < second ? first : second;
}
