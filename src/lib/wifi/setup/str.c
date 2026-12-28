/* str.c: the Wi-Fi setup utility's string helpers (overlay 6). Library code. */
#include <nitro/types.h>
#include "str.h"

int DWCi_STRlNLen(char *s, int maxlen)
{
    int len;

    for (len = 0; len < maxlen; len++)
    {
        if (s[len] == '\0')
        {
            break;
        }
    }
    return len;
}

int DWCi_STRlConvertStringAsciiToUnicode(u16 *dst, const char *src, int n)
{
    int i;

    for (i = 0; i < n - 1; i++)
    {
        if (src[i] == '\0')
        {
            break;
        }
        dst[i] = src[i];
    }
    dst[i] = '\0';
    return i;
}
