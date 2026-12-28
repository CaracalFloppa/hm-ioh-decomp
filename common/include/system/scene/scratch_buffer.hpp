/* scratch_buffer.hpp: a scratch area, resident with the scenes that do not load the Wi-Fi
 * library, and the function that returns it. The motion loaders unpack into it. */

#ifndef IOH_SCRATCH_BUFFER_HPP
#define IOH_SCRATCH_BUFFER_HPP

#include "common/types.h"

u8 *scratch_buffer(void); /* the start of the scratch area */

#endif /* IOH_SCRATCH_BUFFER_HPP */
