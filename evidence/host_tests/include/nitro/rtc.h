/* Host-test stand-in for NitroSDK's nitro/rtc.h (tools/test_host_systems.py): the clock's date and time. */
#ifndef HOST_NITRO_RTC_H
#define HOST_NITRO_RTC_H

#include <nitro/types.h>

typedef struct {
    u32 year, month, day, week;
} RTCDate;

typedef struct {
    u32 hour, minute, second;
} RTCTime;

#endif
