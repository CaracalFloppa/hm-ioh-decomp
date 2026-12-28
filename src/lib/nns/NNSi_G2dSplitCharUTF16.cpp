/* NitroSystem g2d/internal/g2di_SplitChar.c's NNSi_G2dSplitCharUTF16, the only function of that file that the game has:
 * the next UTF-16 unit of a text, with the text's pointer moved past it. */
extern "C" {
unsigned short NNSi_G2dSplitCharUTF16(unsigned short **p)
{
    unsigned short *q = *p;
    unsigned short v = *q++;
    *p = q;
    return v;
}
}
