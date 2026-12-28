/* MSL's <stdlib.h>, as much as the game's sources use. It also declares atof, which GameSpy's gpiInfo.c needs: C
 * takes a function without a declaration as returning int. */
#ifndef _C_STRLIB_H
#define _C_STRLIB_H

#ifdef __cplusplus
extern "C" {
#endif

void abort(void); /* MSL declares it through abort_exit.h (sprite.cpp's allocation failure) */
int abs(int n);
long labs(long n);
double atof(const char *str);
int atoi(const char *str);

#ifdef __cplusplus
}
#endif

#endif
