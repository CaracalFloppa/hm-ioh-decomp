/* dwc_ranksession.c: the session that NitroDWC's ranking calls (DWC_Rnk*, nitro-dwc/libraries/base/src/dwc_ranking.c)
 * talk to the gamestats server through (overlay 5).
 *
 * One transfer is two GETs of the same URL,
 *   <server><game>/web/client/<put or get>.asp?pid=<pid>&hash=<40 hex digits>&data=<base64>
 * The first is cut off before "&hash=" and is answered with a 32-byte token. The hash is the SHA-1 of the game's secret
 * key and that token; the second GET has it filled in and carries the data.
 *
 * Library code, rebuilt so that it compiles to the game's bytes. The reference was another build of the file, the
 * prebuilt libdwcranking.a of NitroDWC 2.2 with its debug information: all functions but DWCi_RankingSessionProcess are
 * the same there, byte for byte. The game's version of that one also reports a failed transfer through DWCi_SetError.
 *
 * Where the names are published:
 * - ntrtwl/NitroDWC@9136bfa0, include/ranking/dwc_ranksession.h: the file, the functions other files call, their
 *   parameters, the states and results.
 * - yannicksuter/mscharged-decomp@b843f01b, src/RVL_SDK/dwc/dwc_encsession.c (the Wii's later form of this session):
 *   g_session and its members, s_local_seed, b64size, my_randinit, my_rand, the static functions' parameters and the
 *   locals; dwc_ranksession.c beside it: getheader and the members of the two request headers.
 * - RushRE/SonicRushAdventure-Decomp@fb9b7e4d, lib/NitroDWC/asm/ARM9/dwci_ranking.s: the two callbacks.
 * g_gamestats_server_url and ranking_payload_encode are this project's names. */
#include <nitro.h>
#include <dwc.h>
#include <ranking/dwc_ranksession.h>
#include <string.h>
#include <extras.h>

#ifdef __cplusplus
extern "C" {
#endif

static int s_local_seed;

/* What every request's URL starts with; DWCi_RankingSessionInitialize chooses the server. The game has this NULL in
 * .data, in front of the session, where mwcc puts an explicit zero only under this pragma. */
#pragma explicit_zero_data on
char *g_gamestats_server_url = NULL;
#pragma explicit_zero_data reset

struct {
    DWCiRankingSessionState state;
    int reqid;
    BOOL validated;
    char gamename[32];
    char secretkey[20];
    u32 key1;
    u32 key2;
    u32 key3;
    u32 key4;
    char *request;
    char *hash;
    char *data;
    void *resbuf;
    u32 resbuflen;
} g_session = { DWCi_RANKING_SESSION_STATE_INITIAL };

/* How many characters len bytes take in base64, without the NUL. */
static u32 b64size(u32 len)
{
    return (len / 3 + (len % 3 != 0)) * 4;
}

static void DWCi_RankingSessionProgressCallback(DWCGHTTPState, const char *, int, int, int, void *)
{
}

static void DWCi_RankingSessionCompleteCallback(const char *buf, int len, DWCGHTTPResult result, void *)
{
    g_session.reqid = -1;
    if (g_session.state == DWCi_RANKING_SESSION_STATE_ERROR)
        return;
    if (result == DWC_GHTTP_SUCCESS) {
        switch (g_session.state) {
        case DWCi_RANKING_SESSION_STATE_GETTING_TOKEN:
            if (len == 32) {
                /* The digest goes 20 bytes into the 40 hex digits it is written out as; each digit pair is stored
                 * after its own byte has been read. */
                u8 *hash = (u8 *)g_session.hash + 20;
                u8 tmpbuf[52];
                char hextbl[] = "0123456789abcdef";
                int i;

                memcpy(tmpbuf, g_session.secretkey, 20);
                memcpy(tmpbuf + 20, buf, 32);
                MATH_CalcSHA1(hash, tmpbuf, sizeof(tmpbuf));
                for (i = 0; i < 20; i++) {
                    g_session.hash[i * 2] = hextbl[hash[i] >> 4];
                    g_session.hash[i * 2 + 1] = hextbl[hash[i] & 0xf];
                }
                *(g_session.hash - strlen("&hash=")) = '&';
                g_session.state = DWCi_RANKING_SESSION_STATE_GOT_TOKEN;
            } else {
                g_session.state = DWCi_RANKING_SESSION_STATE_ERROR;
            }
            DWC_Free(DWC_ALLOCTYPE_AUTH, (void *)buf, 0);
            break;
        case DWCi_RANKING_SESSION_STATE_SENDING_DATA:
            if (strncmp(buf, "error:", strlen("error:")) == 0) {
                DWC_Free(DWC_ALLOCTYPE_AUTH, (void *)buf, 0);
                g_session.state = DWCi_RANKING_SESSION_STATE_ERROR;
            } else {
                if (g_session.resbuf != NULL)
                    DWC_Free(DWC_ALLOCTYPE_AUTH, g_session.resbuf, 0);
                g_session.resbuf = (void *)buf;
                g_session.resbuflen = (u32)len;
                g_session.state = DWCi_RANKING_SESSION_STATE_COMPLETED;
            }
            break;
        }
    } else {
        g_session.state = DWCi_RANKING_SESSION_STATE_ERROR;
    }
}

static void my_randinit(u32 seed)
{
    s_local_seed = seed | (seed << 16);
}

static u8 my_rand(void)
{
    s_local_seed = (g_session.key1 * s_local_seed + g_session.key2) % g_session.key3;
    return (u8)(s_local_seed >> 16);
}

/* Writes the URL's data value to outbuf, as base64 with a NUL: 4 bytes of checksum (the sum of all bytes of header and
 * src, xor key4, high byte first), then header and src, xored with the my_rand stream that the plain sum seeds. */
static DWCiRankingSessionResult ranking_payload_encode(u8 *outbuf, const u8 *header, u32 headerlen, const u8 *srcbuf,
                                                       u32 srclen)
{
    int i;
    u8 *tmpbuf;
    u32 sum;

    sum = 0;
    tmpbuf = (u8 *)DWC_Alloc(DWC_ALLOCTYPE_AUTH, srclen + headerlen + 4);
    if (tmpbuf == NULL)
        return DWCi_RANKING_SESSION_ERROR_NOMEMORY;
    for (i = 0; i < headerlen; i++)
        tmpbuf[4 + i] = header[i];
    for (i = 0; i < srclen; i++)
        tmpbuf[4 + headerlen + i] = srcbuf[i];
    for (i = 0; i < srclen + headerlen; i++)
        sum += tmpbuf[4 + i];
    my_randinit(sum);
    for (i = 0; i < srclen + headerlen; i++)
        tmpbuf[4 + i] ^= my_rand();
    sum ^= g_session.key4;
    tmpbuf[0] = (u8)(sum >> 24);
    tmpbuf[1] = (u8)(sum >> 16);
    tmpbuf[2] = (u8)(sum >> 8);
    tmpbuf[3] = (u8)sum;
    B64Encode((const char *)tmpbuf, (char *)outbuf, (int)(srclen + headerlen + 4), 2);
    DWC_Free(DWC_ALLOCTYPE_AUTH, tmpbuf, 0);
    outbuf[b64size(srclen + headerlen + 4)] = '\0';
    return DWCi_RANKING_SESSION_SUCCESS;
}

void DWCi_RankingSessionInitialize(BOOL releaseserver)
{
    g_session.reqid = -1;
    g_session.request = NULL;
    g_session.hash = NULL;
    g_session.data = NULL;
    g_session.resbuf = NULL;
    g_session.resbuflen = 0;
    if (releaseserver)
        g_gamestats_server_url = "http://gamestats2.gs.nintendowifi.net/";
    else
        g_gamestats_server_url = "http://sdkdev.gamespy.com/games/";
    DWC_InitGHTTP(NULL);
    g_session.state = DWCi_RANKING_SESSION_STATE_INITIALIZED;
}

DWCiRankingSessionState DWCi_RankingSessionProcess(void)
{
    int result;

    switch (g_session.state) {
    case DWCi_RANKING_SESSION_STATE_ERROR:
        if (!DWCi_IsError())
            DWCi_SetError(DWC_ERROR_NETWORK, DWC_ECODE_SEQ_ETC + DWC_ECODE_TYPE_DATA);
        break;
    case DWCi_RANKING_SESSION_STATE_REQUEST:
        result = DWC_GetGHTTPDataEx(g_session.request, 0, FALSE, DWCi_RankingSessionProgressCallback,
                                    DWCi_RankingSessionCompleteCallback, NULL);
        g_session.reqid = result;
        if (result >= 0)
            g_session.state = DWCi_RANKING_SESSION_STATE_GETTING_TOKEN;
        else
            g_session.state = DWCi_RANKING_SESSION_STATE_ERROR;
        break;
    case DWCi_RANKING_SESSION_STATE_GETTING_TOKEN:
        if (!DWC_ProcessGHTTP())
            g_session.state = DWCi_RANKING_SESSION_STATE_ERROR;
        break;
    case DWCi_RANKING_SESSION_STATE_GOT_TOKEN:
        result = DWC_GetGHTTPDataEx(g_session.request, 0, FALSE, DWCi_RankingSessionProgressCallback,
                                    DWCi_RankingSessionCompleteCallback, NULL);
        g_session.reqid = result;
        if (result >= 0)
            g_session.state = DWCi_RANKING_SESSION_STATE_SENDING_DATA;
        else
            g_session.state = DWCi_RANKING_SESSION_STATE_ERROR;
        break;
    case DWCi_RANKING_SESSION_STATE_SENDING_DATA:
        if (!DWC_ProcessGHTTP())
            g_session.state = DWCi_RANKING_SESSION_STATE_ERROR;
        break;
    case DWCi_RANKING_SESSION_STATE_COMPLETED:
        break;
    default:
        break;
    }
    return g_session.state;
}

void DWCi_RankingSessionCancel(void)
{
    if (g_session.reqid >= 0)
        DWC_CancelGHTTPRequest(g_session.reqid);
    g_session.state = DWCi_RANKING_SESSION_STATE_CANCELED;
}

void DWCi_RankingSessionShutdown(void)
{
    if (g_session.request != NULL) {
        DWC_Free(DWC_ALLOCTYPE_AUTH, g_session.request, 0);
        g_session.request = NULL;
    }
    if (g_session.resbuf != NULL) {
        DWC_Free(DWC_ALLOCTYPE_AUTH, g_session.resbuf, 0);
        g_session.resbuflen = 0;
        g_session.resbuf = NULL;
    }
    DWC_ShutdownGHTTP();
    g_session.state = DWCi_RANKING_SESSION_STATE_INITIAL;
}

void *DWCi_RankingSessionGetResponse(u32 *size)
{
    *size = g_session.resbuflen;
    return g_session.resbuf;
}

DWCiRankingSessionResult DWCi_RankingSessionPutAsync(u32 category, s32 pid, DWCRnkRegion region, s32 score,
                                                     void *data, u32 size)
{
    DWCiRankingSessionResult res;
    struct {
        s32 pid;
        u32 region;
        u32 category;
        s32 score;
        u32 size;
    } putheader;
    char buf[16];

    if (g_session.validated != TRUE)
        return DWCi_RANKING_SESSION_ERROR_INVALID_KEY;
    if (g_session.request != NULL) {
        DWC_Free(DWC_ALLOCTYPE_AUTH, g_session.request, 0);
        g_session.request = NULL;
    }
    g_session.request = (char *)DWC_Alloc(DWC_ALLOCTYPE_AUTH,
                                          strlen(g_gamestats_server_url) + strlen(g_session.gamename) +
                                              strlen("/web/client/put.asp") + strlen("?pid=") +
                                              strlen(itoa(pid, buf, 10)) + strlen("&hash=") +
                                              strlen("0000000000000000000000000000000000000000") +
                                              strlen("&data=") + b64size(4 + sizeof(putheader) + size) + 1);
    if (g_session.request == NULL)
        return DWCi_RANKING_SESSION_ERROR_NOMEMORY;
    OS_SPrintf(g_session.request, "%s%s%s?pid=%d&hash=%s&data=", g_gamestats_server_url, g_session.gamename,
               "/web/client/put.asp", pid, "0000000000000000000000000000000000000000", "");
    g_session.data = g_session.request + strlen(g_session.request);
    g_session.hash =
        g_session.data - strlen("&data=") - strlen("0000000000000000000000000000000000000000");
    putheader.pid = pid;
    putheader.region = (u32)region;
    putheader.category = category;
    putheader.score = score;
    putheader.size = size;
    res = ranking_payload_encode((u8 *)g_session.data, (const u8 *)&putheader, sizeof(putheader),
                                 (const u8 *)data, size);
    if (res == DWCi_RANKING_SESSION_ERROR_NOMEMORY) {
        DWC_Free(DWC_ALLOCTYPE_AUTH, g_session.request, 0);
        g_session.request = NULL;
        return DWCi_RANKING_SESSION_ERROR_NOMEMORY;
    }
    *(g_session.hash - strlen("&hash=")) = '\0';
    g_session.state = DWCi_RANKING_SESSION_STATE_REQUEST;
    return DWCi_RANKING_SESSION_SUCCESS;
}

DWCiRankingSessionResult DWCi_RankingSessionGetAsync(DWCRnkGetMode mode, u32 category, s32 pid,
                                                     DWCRnkRegion region, DWCRnkGetParam *param)
{
    DWCiRankingSessionResult res;
    struct {
        s32 pid;
        u32 region;
        u32 category;
        u32 mode;
        u32 size;
    } getheader;
    char buf[16];

    if (g_session.validated != TRUE)
        return DWCi_RANKING_SESSION_ERROR_INVALID_KEY;
    if (g_session.request != NULL) {
        DWC_Free(DWC_ALLOCTYPE_AUTH, g_session.request, 0);
        g_session.request = NULL;
    }
    g_session.request = (char *)DWC_Alloc(DWC_ALLOCTYPE_AUTH,
                                          strlen(g_gamestats_server_url) + strlen(g_session.gamename) +
                                              strlen("/web/client/get.asp") + strlen("?pid=") +
                                              strlen(itoa(pid, buf, 10)) + strlen("&hash=") +
                                              strlen("0000000000000000000000000000000000000000") +
                                              strlen("&data=") + b64size(4 + sizeof(getheader) + param->size) + 1);
    if (g_session.request == NULL)
        return DWCi_RANKING_SESSION_ERROR_NOMEMORY;
    OS_SPrintf(g_session.request, "%s%s%s?pid=%d&hash=%s&data=", g_gamestats_server_url, g_session.gamename,
               "/web/client/get.asp", pid, "0000000000000000000000000000000000000000", "");
    g_session.data = g_session.request + strlen(g_session.request);
    g_session.hash =
        g_session.data - strlen("&data=") - strlen("0000000000000000000000000000000000000000");
    getheader.pid = pid;
    getheader.region = (u32)region;
    getheader.category = category;
    getheader.mode = (u32)mode;
    getheader.size = param->size;
    res = ranking_payload_encode((u8 *)g_session.data, (const u8 *)&getheader, sizeof(getheader),
                                 (const u8 *)&param->data, param->size);
    if (res == DWCi_RANKING_SESSION_ERROR_NOMEMORY) {
        DWC_Free(DWC_ALLOCTYPE_AUTH, g_session.request, 0);
        g_session.request = NULL;
        return DWCi_RANKING_SESSION_ERROR_NOMEMORY;
    }
    *(g_session.hash - strlen("&hash=")) = '\0';
    g_session.state = DWCi_RANKING_SESSION_STATE_REQUEST;
    return DWCi_RANKING_SESSION_SUCCESS;
}

/* Keeps the game's name and its keys for the session; FALSE if one of them can't be right. key1 (5 more than a
 * multiple of 8), key2 (odd) and key3 (a power of two) are my_rand's multiplier, addend and modulus; key4, which
 * isn't checked, hides the checksum. */
BOOL DWCi_RankingValidateKey(const char *gamename, const char *secretkey, u32 key1, u32 key2, u32 key3, u32 key4)
{
    int i;
    int bitcount;

    g_session.validated = FALSE;
    if (strlen(gamename) >= sizeof(g_session.gamename))
        return FALSE;
    if (strlen(secretkey) != sizeof(g_session.secretkey))
        return FALSE;
    if ((key1 - 5) % 8 != 0)
        return FALSE;
    if (key2 % 2 == 0)
        return FALSE;
    bitcount = 0;
    for (i = 0; i < 32; i++) {
        if (((key3 >> i) & 1) == 1)
            bitcount++;
    }
    if (bitcount != 1)
        return FALSE;
    memcpy(g_session.gamename, gamename, sizeof(g_session.gamename));
    memcpy(g_session.secretkey, secretkey, sizeof(g_session.secretkey));
    g_session.key1 = key1;
    g_session.key2 = key2;
    g_session.key3 = key3;
    g_session.key4 = key4;
    g_session.validated = TRUE;
    return TRUE;
}

#ifdef __cplusplus
}
#endif
