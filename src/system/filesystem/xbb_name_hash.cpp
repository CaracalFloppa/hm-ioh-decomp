/* xbb_name_hash.cpp: the hash an XBB archive finds its files by name with
 * (XbbTable::index_by_name). */
#include "common/types.h"

// --------------------
// CONSTANTS
// --------------------

/* x rotated left by n bits (a 32-bit word: n is taken mod 32) */
#define ROTATE_LEFT(x, n) (((x) << ((n) & 31)) | ((x) >> (32 - ((n) & 31))))

// --------------------
// FUNCTIONS
// --------------------

u32 xbb_name_hash(const char *name, u32 seed)
{
    int total;
    int sum;
    int i;
    signed char character;

    sum = 0;
    total = 0;
    i = 0;
    while (name[i] != 0) {
        character = name[i];
        i++;
        total += character;
        sum += ROTATE_LEFT(character, total);
        sum += ROTATE_LEFT(seed, character);
    }
    return sum;
}
