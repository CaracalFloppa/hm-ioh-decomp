/* Host-test stand-in for NitroSDK's nitro/types.h (tools/test_host_systems.py): the SDK's scalar types, with
 * u32 / s32 as long as in the SDK. */
#ifndef NITRO_TYPES_H_
#define NITRO_TYPES_H_

typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef signed short s16;
typedef unsigned long u32;
typedef signed long s32;
typedef unsigned long long u64;
typedef signed long long s64;

typedef int BOOL;
#define TRUE 1
#define FALSE 0

#ifndef NULL
#define NULL 0
#endif

#endif
