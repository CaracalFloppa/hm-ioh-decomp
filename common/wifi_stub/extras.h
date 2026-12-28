/* MSL's non-standard string extras, as declared for the Wi-Fi libraries (GameSpy's nonport.h includes it). */
#ifndef WIFI_STUB_EXTRAS_H
#define WIFI_STUB_EXTRAS_H
#include <stddef.h>
#include <time.h>
#ifdef __cplusplus
extern "C" {
#endif
char *strdup(const char *s);
int strcasecmp(const char *a, const char *b);
int strncasecmp(const char *a, const char *b, size_t n);
int strcmpi(const char *a, const char *b);
char *strupr(char *s);
char *strlwr(char *s);
char *itoa(int value, char *buf, int base);
#ifdef __cplusplus
}
#endif
#endif
