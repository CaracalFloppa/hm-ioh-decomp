/* str.h: the setup utility's string helper. */
#ifndef DWCUTIL_STR_H_
#define DWCUTIL_STR_H_

int DWCi_STRlNLen(char *s, int maxlen);
/* Copies the char string src into the u16 string dst, at most n - 1 characters and a terminating 0; returns the
 * characters copied. */
int DWCi_STRlConvertStringAsciiToUnicode(u16 *dst, const char *src, int n);

#endif
