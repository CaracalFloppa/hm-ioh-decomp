/* The <time.h> subset the Wi-Fi libraries use (vendor/msl-include has none). */
#ifndef WIFI_STUB_TIME_H
#define WIFI_STUB_TIME_H
#ifdef __cplusplus
extern "C" {
#endif
/* signed: GP's peer timeout check (time(NULL) > peer->timeout) compiles to a signed compare in retail */
typedef long time_t;
typedef unsigned long clock_t;
struct tm {
    int tm_sec, tm_min, tm_hour, tm_mday, tm_mon, tm_year, tm_wday, tm_yday, tm_isdst;
};
time_t time(time_t *t);
struct tm *gmtime(const time_t *t);
struct tm *localtime(const time_t *t);
time_t mktime(struct tm *tm);
char *ctime(const time_t *t);
#ifdef __cplusplus
}
#endif
#endif
