/* MSL's <string.h> as the Wi-Fi libraries saw it: vendor/msl-include's copy declares only some str* functions,
 * not the mem* ones. mwcc treats memcpy and memset declared from <string.h> as builtins and expands the small
 * constant ones inline (memset of 0 as word or byte stores, memcpy as byte copies), as the retail objects have
 * them; called undeclared they stay calls. */
#ifndef WIFI_STUB_STRING_H
#define WIFI_STUB_STRING_H
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
void *memchr(const void *s, int c, size_t n);
int memcmp(const void *s1, const void *s2, size_t n);
void *memcpy(void *dst, const void *src, size_t n);
void *memmove(void *dst, const void *src, size_t n);
void *memset(void *dst, int c, size_t n);
char *strcat(char *dst, const char *src);
char *strchr(const char *s, int c);
int strcmp(const char *s1, const char *s2);
int strcoll(const char *s1, const char *s2);
char *strcpy(char *dst, const char *src);
size_t strcspn(const char *s, const char *reject);
char *strerror(int errnum);
size_t strlen(const char *s);
char *strncat(char *dst, const char *src, size_t n);
int strncmp(const char *s1, const char *s2, size_t n);
char *strncpy(char *dst, const char *src, size_t n);
char *strpbrk(const char *s, const char *accept);
char *strrchr(const char *s, int c);
size_t strspn(const char *s, const char *accept);
char *strstr(const char *haystack, const char *needle);
char *strtok(char *s, const char *delim);
size_t strxfrm(char *dst, const char *src, size_t n);
#ifdef __cplusplus
}
#endif
#endif
