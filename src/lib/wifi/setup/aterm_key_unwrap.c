/* aterm_key_unwrap.c: the AES key wrap of RFC 3394 (included by atermset.c), which seals the setup frames: n 64-bit
 * blocks under a 128-bit key, six rounds, the initial value A6A6A6A6A6A6A6A6. */

/* The wrap's counter t, big-endian. */
#define KEYWRAP_SWAP64(x)                                                                                          \
    ((((x) & 0x00000000000000ffULL) << 56) | (((x) & 0x000000000000ff00ULL) << 40)                                 \
     | (((x) & 0x0000000000ff0000ULL) << 24) | (((x) & 0x00000000ff000000ULL) << 8)                                \
     | (((x) & 0x000000ff00000000ULL) >> 8) | (((x) & 0x0000ff0000000000ULL) >> 24)                               \
     | (((x) & 0x00ff000000000000ULL) >> 40) | (((x) & 0xff00000000000000ULL) >> 56))

static void aeskw_xor64(u8 *srcA, u8 *srcB, u8 *dst);

static int keywrap_encrypt(char *dest, char *src, u32 buflen, char *keyptr, u32 keylen)
{
    u64 xort;
    u64 iv = 0xa6a6a6a6a6a6a6a6ULL;
    u8 aes_data[16];
    int i, j, n, rounds;
    u32 aes_rk[80];

    if ((buflen & 7) != 0 || (keylen & 7) != 0)
    {
        return 0;
    }
    n = buflen / 8;
    if (n < 2)
    {
        return 0;
    }
    rounds = rijndaelKeySetupEnc(aes_rk, (u8 *)keyptr, keylen * 8);
    memcpy(dest + 8, src, buflen);
    memcpy(aes_data, &iv, 8);
    for (i = 0; i < 6; i++)
    {
        for (j = 1; j <= n; j++)
        {
            memcpy(aes_data + 8, dest + j * sizeof(u64), 8);
            rijndaelEncrypt(aes_rk, rounds, aes_data, aes_data);
            xort = KEYWRAP_SWAP64((u64)n * i + j);
            aeskw_xor64(aes_data, (u8 *)&xort, aes_data);
            memcpy(dest + j * sizeof(u64), aes_data + 8, 8);
        }
    }
    memcpy(dest, aes_data, 8);
    return 1;
}

static int keywrap_decrypt(char *dest, char *src, u32 buflen, char *keyptr, u32 keylen)
{
    u64 xort;
    u8 aes_data[16];
    int i, j, n, rounds;
    u32 aes_rk[80];
    int status = 1;
    u64 iv = 0xa6a6a6a6a6a6a6a6ULL;

    if ((buflen & 7) != 0 || (keylen & 7) != 0)
    {
        return 0;
    }
    n = (buflen - 1) / 8;
    if (n < 2)
    {
        return 0;
    }
    rounds = rijndaelKeySetupDec(aes_rk, (u8 *)keyptr, keylen * 8);
    memcpy(aes_data, src, 8);
    src += 8;
    memcpy(dest, src, buflen - 1);
    for (i = 5; i >= 0; i--)
    {
        for (j = n; j > 0; j--)
        {
            xort = KEYWRAP_SWAP64((u64)n * i + j);
            aeskw_xor64(aes_data, (u8 *)&xort, aes_data);
            memcpy(aes_data + 8, dest + (j - 1) * sizeof(u64), 8);
            rijndaelDecrypt(aes_rk, rounds, aes_data, aes_data);
            memcpy(dest + (j - 1) * sizeof(u64), aes_data + 8, 8);
        }
    }
    if (memcmp(&iv, aes_data, 8) != 0)
    {
        status = 0;
    }
    return status;
}

static void aeskw_xor64(u8 *srcA, u8 *srcB, u8 *dst)
{
    dst[0] = srcA[0] ^ srcB[0];
    dst[1] = srcA[1] ^ srcB[1];
    dst[2] = srcA[2] ^ srcB[2];
    dst[3] = srcA[3] ^ srcB[3];
    dst[4] = srcA[4] ^ srcB[4];
    dst[5] = srcA[5] ^ srcB[5];
    dst[6] = srcA[6] ^ srcB[6];
    dst[7] = srcA[7] ^ srcB[7];
}
