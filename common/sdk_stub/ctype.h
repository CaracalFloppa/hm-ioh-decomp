/* MSL's ctype.h (vendor/msl-include) and the tolower its copy lacks, the twin of its toupper on __lower_mapC:
 * MSL's case-insensitive string compares (__msl_strnicmp, __msl_stricmp) use it. */
#ifndef STUB_CTYPE_H
#define STUB_CTYPE_H
#include "../../vendor/msl-include/ctype.h"
#ifdef __cplusplus
extern "C" {
#endif

static inline int tolower(int c) {
    return ((c < 0) || (c >= __msl_cmap_size)) ? c : (int)(_MSL_CLOWER_ACCESS[c]);
}

#ifdef __cplusplus
}
#endif
#endif
