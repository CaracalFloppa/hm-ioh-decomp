/* xbb_name_hash.hpp: the hash an XBB file finds its files by name with. */
#ifndef IOH_XBB_NAME_HASH_HPP
#define IOH_XBB_NAME_HASH_HPP

#include "common/types.h"

u32 xbb_name_hash(const char *name, u32 seed);

#endif
