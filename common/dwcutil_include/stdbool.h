/* MSL C's <stdbool.h> in C99 mode, for the setup utility's sources: `bool` is the
 * compiler's one-byte _Bool. The utility's `bool` is one byte in the game; vendor/msl-include's copy (never edited)
 * defines bool as int. stdbool.h includes nothing. */
#ifndef _C_STDBOOL_H
#define _C_STDBOOL_H

#ifndef __cplusplus
    #define bool                          _Bool
    #define true                          1
    #define false                         0
    #define __bool_true_false_are_defined 1
#endif

#endif
