/* scratch_buffer.cpp: the scratch area and its accessor. */

#include "system/scene/scratch_buffer.hpp"

// --------------------
// DATA
// --------------------

/* The scratch area. */
static u8 s_scratch_buffer[311296];

// --------------------
// FUNCTIONS
// --------------------

u8 *scratch_buffer(void)
{
    return s_scratch_buffer;
}
