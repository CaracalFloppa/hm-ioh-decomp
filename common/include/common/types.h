/* Shared scalar typedefs and the compile-time offset check used by the struct headers. */
#ifndef IOH_TYPES_H
#define IOH_TYPES_H

/* A source that includes NitroSDK headers first (<nitro/...>) gets the SDK's own scalar types
 * instead: the same sizes, but u32/s32 are long there. */
#ifndef NITRO_TYPES_H_
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef signed short s16;
typedef unsigned long u32;
typedef signed long s32;
typedef unsigned long long u64;
typedef signed long long s64;
#endif

/* clang keeps a null pointer null through the conversion to a second base class, so the
 * null-pointer form reads the wrong offset for that base's members there: clang takes its
 * builtin. */
#ifdef __clang__
#define IOH_OFFSETOF(type, field) __builtin_offsetof(type, field)
#else
#define IOH_OFFSETOF(type, field) ((unsigned long)&(((type *)0)->field))
#endif
/* There is no _Static_assert before C11; a negative array size is a hard error, and the typedef
 * costs no code or data. */
#define IOH_CHECK_OFFSET(type, field, off)                                                         \
    typedef char ioh_check_##type##_##field[(IOH_OFFSETOF(type, field) == (off)) ? 1 : -1]
#define IOH_CHECK_SIZE(type, size)                                                                 \
    typedef char ioh_check_size_##type[(sizeof(type) == (size)) ? 1 : -1]
/* A table's row count (its static_assert): one row per value of the enum that indexes it. */
#define IOH_CHECK_COUNT(table, count)                                                              \
    typedef char ioh_check_count_##table[(sizeof(table) / sizeof((table)[0]) == (count)) ? 1 : -1]

/* An array's element count, as an int (a loop over the array itself: `for (i = 0; i <
 * ARRAY_COUNT(rows); i++)`). A count that means more than the array's length is a named constant
 * instead. */
#ifdef __cplusplus
#define ARRAY_COUNT(a) static_cast<int>(sizeof(a) / sizeof((a)[0]))
#else
#define ARRAY_COUNT(a) ((int)(sizeof(a) / sizeof((a)[0])))
#endif

/* Marks a virtual function that overrides its base's. C++98 has no `override`, so the marker is
 * empty in the DS build; the GCC and clang builds read it as `override` and refuse a marked
 * function that overrides nothing (a misspelled name, a changed parameter, a base that lost the
 * function). */
#if defined(__cplusplus) && !defined(__MWERKS__)
#define IOH_OVERRIDE override
#else
#define IOH_OVERRIDE
#endif

#endif
