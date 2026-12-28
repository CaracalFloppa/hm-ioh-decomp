/* aoss_platform.c: the AOSS client's DS port (included by aoss.c): NitroWiFi's socket layer brought up on the
 * address AOSS asks for, BSD-style socket calls over NitroWiFi's SOC_*, byte order, and a random number from the
 * RTC. */

static void *Alloc(unsigned long, long size);
static void Free(unsigned long, void *ptr, long);

static SOCConfig soconfig = {
    SOC_VENDOR_NINTENDO,
    SOC_VERSION,
    Alloc,
    Free,
    0,
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    0x1000,
    0x1000,
};

static void *Alloc(unsigned long, long size)
{
    void *ptr;

    if (size > 0)
    {
        ptr = AOSSi_Alloc(size);
    }
    else
    {
        ptr = NULL;
    }
    return ptr;
}

static void Free(unsigned long, void *ptr, long)
{
    AOSSi_Free(ptr);
}

static int AOSS_SetIPAddr(unsigned long ip, unsigned long sm, unsigned long gw)
{
    int ret;

    soconfig.addr.addr = AOSS_Htonl(ip);
    soconfig.netmask.addr = AOSS_Htonl(sm);
    soconfig.router.addr = AOSS_Htonl(gw);
    ret = SOC_Startup(&soconfig);
    if (ret < 0)
    {
        return -1;
    }
    while (CPSMyIp == 0)
    {
        OS_Sleep(100);
    }
    return 0;
}

static int AOSS_Disconnect(void)
{
    if (SOC_Cleanup() < 0)
    {
        return -1;
    }
    return -(AOSSi_Disconnect() != 0);
}

static int AOSS_Memcmp(void *s1, void *s2, int n)
{
    unsigned char *c1 = s1;
    unsigned char *c2 = s2;
    int diff = 0;

    while (n-- > 0 && (diff = *c1 - *c2) == 0)
    {
        c1++;
        c2++;
    }
    return diff;
}

static void *AOSS_Memcpy(void *dest, void *src, int n)
{
    MI_CpuCopy8(src, dest, n);
}

static void *AOSS_Memset(void *s, int c, int n)
{
    MI_CpuFill8(s, c, n);
}

static int AOSS_Recvfrom(int s, void *buf, int len, int flags, struct SOCSockAddr *from, int *fromlen)
{
    from->len = *fromlen;
    return SOC_RecvFrom(s, buf, len, flags, from);
}

static int AOSS_Select(int, struct SOCPollFD *readfds, struct SOCPollFD *, struct SOCPollFD *,
                       struct timeval *timeout)
{
    struct SOCPollFD fds[1];
    unsigned long long timuout_tic;

    fds[0] = *readfds;
    timuout_tic = 0;
    timuout_tic += OS_SecondsToTicks(timeout->tv_sec);
    timuout_tic += OS_SecondsToTicks(timeout->tv_usec);
    return SOC_Poll(fds, 1, timuout_tic);
}

static int AOSS_Sendto(int s, void *msg, int len, int flags, struct SOCSockAddr *to, int tolen)
{
    to->len = tolen;
    return SOC_SendTo(s, msg, len, flags, to);
}

static int AOSS_Setsockopt(int, int, int, void *, int)
{
}

static int AOSS_Socket(int domain, int type, int protocol)
{
    return SOC_Socket(domain, type, protocol);
}

static int AOSS_Bind(int s, struct SOCSockAddr *name, int addressSize)
{
    name->len = addressSize;
    return SOC_Bind(s, name);
}

static int AOSS_Close(int fd)
{
    return SOC_Close(fd);
}

static unsigned long AOSS_Htonl(unsigned long hostlong)
{
    return SOC_HtoNl(hostlong);
}

static unsigned short AOSS_Htons(unsigned short hostshort)
{
    return SOC_HtoNs(hostshort);
}

static unsigned long AOSS_Ntohl(unsigned long netlong)
{
    return SOC_NtoHl(netlong);
}

static unsigned short AOSS_Ntohs(unsigned short netshort)
{
    return SOC_NtoHs(netshort);
}

static int AOSS_Strlen(char *s)
{
    int len = 0;

    while (s[len] != '\0')
    {
        len++;
    }
    return len;
}

static int AOSS_Rand(void)
{
    static int initflg;
    static MATHRandContext16 randContext;
    RTCTime time;
    int sheed;

    if (initflg == 0)
    {
        sheed = 0;
        AOSS_Memset(&time, 0, sizeof(time));
        if (RTC_GetTime(&time) == RTC_RESULT_SUCCESS)
        {
            sheed += time.hour << 10;
            sheed += time.minute << 3;
            sheed += time.second;
        }
        MATH_InitRand16(&randContext, sheed);
        initflg = 1;
    }
    return MATH_Rand16(&randContext, 0x7fff);
}

static void AOSS_FD_ZERO(struct SOCPollFD *pollEntry)
{
    pollEntry->fd = 0;
    pollEntry->events = 0;
    pollEntry->revents = 0;
}

static void AOSS_FD_SET(int socket, struct SOCPollFD *pollEntry)
{
    pollEntry->fd = socket;
    pollEntry->events = 1;
}
