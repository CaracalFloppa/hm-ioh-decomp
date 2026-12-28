/* aoss_cipher.c: the AOSS client's ciphers (included by aoss.c): RC4 keyed by a random IV and the session key, an
 * 8-bit CRC (the low byte of a CRC-32) over the plain text, and the sequence-number scrambler. */

static unsigned char TANE[100];     /* the RC4 key: the packet's IV, then the session key */

static void RC4init(ArcfourContext *ctx, unsigned char *key, unsigned int key_len, unsigned int size);
static void RC4encrypt(ArcfourContext *ctx, unsigned char *dest, unsigned char *src, unsigned int len);
static unsigned int arcfour_byte(ArcfourContext *ctx);
static unsigned char crc(unsigned char *buf, int len);
static unsigned long update_crc(unsigned long crc, unsigned char *buf, int len, int crc_table_computed,
                                unsigned long *crc_table);
static void make_crc_table(int, unsigned long *crc_table);
static void MakeKey(int ID, char *Key, int maclen, char *Wep, int weplen);
static void AddKey(char *Key, unsigned char *mac, int maclen);
static void Rotate(unsigned char *mac, int maclen, char *wBuff);

static int EncodeRC4(unsigned char *srcData, unsigned char *EncodeData, int SizeOfData, unsigned char *CRC,
                     unsigned char *iv, unsigned char *key, int keylen)
{
    ArcfourContext ctx;
    unsigned short now;
    unsigned short wrk;

    *CRC = crc(srcData, SizeOfData);
    ctx.state = AOSS_MALLOC(SizeOfData);
    if (ctx.state == NULL)
    {
        return -1;
    }
    now = AOSS_Rand();
    AOSS_Memcpy(iv, &now, 2);
    AOSS_Memcpy(TANE, iv, 2);
    AOSS_Memcpy(TANE + 2, key, keylen);
    RC4init(&ctx, TANE, keylen + 2, SizeOfData);
    RC4encrypt(&ctx, EncodeData, srcData, SizeOfData);
    AOSS_FREE(ctx.state);
    return 0;
}

static int DecodeRC4(unsigned char *srcData, unsigned char *DecodeData, int SizeOfData, unsigned char CRC,
                     unsigned char *iv, unsigned char *key, int keylen)
{
    ArcfourContext ctx;
    unsigned char retCRC;

    ctx.state = AOSS_MALLOC(SizeOfData);
    if (ctx.state == NULL)
    {
        aoss_set_error(2);
        return -1;
    }
    AOSS_Memcpy(TANE, iv, 2);
    AOSS_Memcpy(TANE + 2, key, keylen);
    RC4init(&ctx, TANE, keylen + 2, SizeOfData);
    RC4encrypt(&ctx, DecodeData, srcData, SizeOfData);
    retCRC = crc(DecodeData, SizeOfData);
    if (retCRC != CRC)
    {
        aoss_set_error(18);
        AOSS_FREE(ctx.state);
        return -1;
    }
    AOSS_FREE(ctx.state);
    return 0;
}

static void RC4init(ArcfourContext *ctx, unsigned char *key, unsigned int key_len, unsigned int size)
{
    unsigned int counter, stateindex, keyindex;
    unsigned char *state, u, t;

    state = ctx->state;
    ctx->x = ctx->y = 0;
    ctx->SizeOfState = size;
    for (counter = 0; counter < size; counter++)
    {
        state[counter] = counter;
    }
    keyindex = stateindex = 0;
    for (counter = 0; counter < size; counter++)
    {
        t = state[counter];
        stateindex = (stateindex + key[keyindex] + t) % ctx->SizeOfState;
        u = state[stateindex];
        state[stateindex] = t;
        state[counter] = u;
        if (++keyindex >= key_len)
        {
            keyindex = 0;
        }
    }
}

static void RC4encrypt(ArcfourContext *ctx, unsigned char *dest, unsigned char *src, unsigned int len)
{
    unsigned int i;
    unsigned char state;

    for (i = 0; i < len; i++)
    {
        state = arcfour_byte(ctx);
        dest[i] = src[i] ^ state;
    }
}

static unsigned int arcfour_byte(ArcfourContext *ctx)
{
    unsigned char *state, sy, sx, y, x;

    state = ctx->state;
    x = (ctx->x + 1) % ctx->SizeOfState;
    sx = state[x];
    y = (sx + ctx->y) % ctx->SizeOfState;
    sy = state[y];
    ctx->x = x;
    ctx->y = y;
    state[y] = sx;
    state[x] = sy;
    return state[(sx + sy) % ctx->SizeOfState];
}

static unsigned char crc(unsigned char *buf, int len)
{
    static unsigned long crc_table[256];
    unsigned long c;

    c = update_crc(0xffffffffL, buf, len, 0, crc_table) ^ 0xffffffffL;
    return c;
}

static unsigned long update_crc(unsigned long crc, unsigned char *buf, int len, int crc_table_computed,
                                unsigned long *crc_table)
{
    unsigned long c = crc;
    int n;

    if (!crc_table_computed)
    {
        make_crc_table(crc_table_computed, crc_table);
    }
    for (n = 0; n < len; n++)
    {
        c = crc_table[(c ^ buf[n]) & 0xff] ^ (c >> 8);
    }
    return c;
}

static void make_crc_table(int, unsigned long *crc_table)
{
    unsigned long c;
    int n, k;

    for (n = 0; n < 256; n++)
    {
        c = (unsigned long)n;
        for (k = 0; k < 8; k++)
        {
            if (c & 1)
            {
                c = 0xedb88320L ^ (c >> 1);
            }
            else
            {
                c = c >> 1;
            }
        }
        crc_table[n] = c;
    }
}

static int CryptSeqNo(unsigned char *Data, int Datalen, char *KeyData, int Keylen)
{
    int i;
    char *wBuff, *Key;

    Key = AOSS_MALLOC(Datalen / 2);
    if (Key == NULL)
    {
        return -1;
    }
    wBuff = AOSS_MALLOC(Datalen);
    if (wBuff == NULL)
    {
        AOSS_FREE(Key);
        return -1;
    }
    for (i = 0; i < 2; i++)
    {
        MakeKey(i, Key, Datalen, KeyData, Keylen);
        AddKey(Key, Data, Datalen);
        Rotate(Data, Datalen, wBuff);
    }
    AOSS_FREE(Key);
    AOSS_FREE(wBuff);
    return 0;
}

static void MakeKey(int ID, char *Key, int maclen, char *Wep, int weplen)
{
    int pos, size, i;

    size = maclen / 2;
    pos = ID % weplen;
    for (i = 0; i < size; i++)
    {
        Key[i] = i;
        Key[i] ^= Wep[pos];
        if (++pos >= weplen)
        {
            pos = 0;
        }
    }
}

static void AddKey(char *Key, unsigned char *mac, int maclen)
{
    int i, size;

    size = maclen / 2;
    for (i = 0; i < size; i++)
    {
        mac[size + i] ^= Key[i];
    }
}

static void Rotate(unsigned char *mac, int maclen, char *wBuff)
{
    int size;

    size = maclen / 2;
    AOSS_Memcpy(wBuff, mac + size, size);
    AOSS_Memcpy(wBuff + size, mac, size);
    AOSS_Memcpy(mac, wBuff, maclen);
}
