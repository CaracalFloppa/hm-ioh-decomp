/* random.cpp: the game's random numbers. */
#include "system/math/random.hpp"

// --------------------
// CONSTANTS
// --------------------

/* The linear congruential generator's step, the C library's rand's: x * RAND_MULTIPLIER +
 * RAND_INCREMENT. */
#define RAND_MULTIPLIER 0x41C64E6D
#define RAND_INCREMENT 0x3039
#define RAND_SEED_BEFORE_FIRST_SET 0xDEADBEEF /* the state until rand_seed_set */

// --------------------
// DATA
// --------------------

/* The generator's state; FarmMain seeds it from the clock (hour * minute * second). */
static u32 sSeed = RAND_SEED_BEFORE_FIRST_SET;

// --------------------
// FUNCTIONS
// --------------------

/* One step of the linear congruential generator, returning the state's top half. */
unsigned int rand_u16()
{
    unsigned int next = sSeed * RAND_MULTIPLIER + RAND_INCREMENT;

    sSeed = next;
    return (next >> 16) & 0xFFFF;
}

void rand_seed_set(int seed)
{
    sSeed = seed;
}

/* Two steps' halves packed into one word, the first step's on top. */
u32 rand_u32()
{
    u32 high = rand_u16();
    return high << 16 | rand_u16();
}

/* 0..max. */
u32 rand_up_to(u32 max)
{
    /* max + 1 wraps to 0 for a max of 0xFFFFFFFF: a remainder by 0, which the runtime's division
     * (_u32_div_f) gives as 0. rand_range(0, count - 1) with count 0 lands here and gets 0. */
    return rand_u32() % (max + 1);
}

/* Min..max; the bounds may come in either order. */
u32 rand_range(u32 min, u32 max)
{
    if (min > max)
        swap(min, max);
    return min + rand_up_to(max - min);
}

/* Exchanges two words (rand_range's bounds, the shuffles in animal_record.cpp and
 * animal_manager.cpp). */
void swap(u32 &first, u32 &second)
{
    u32 saved = first;
    first = second;
    second = saved;
}

/* True with a `percent` in 100 chance. */
bool rand_percent(unsigned int percent)
{
    return percent > rand_up_to(99);
}
