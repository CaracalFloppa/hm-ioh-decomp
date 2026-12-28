/* aoss_platform.h: the AOSS client's DS port: its socket, memory and byte-order layer (aoss_platform.c) over
 * NitroWiFi and the link layer's allocator. */
#ifndef AOSS_AOSS_PLATFORM_H_
#define AOSS_AOSS_PLATFORM_H_

#include <nitro/types.h>
#include <nitro/math/rand.h>
#include <nitroWiFi.h>
#include "aoss_wireless.h"

struct timeval
{
    int tv_sec;
    int tv_usec;
};

typedef struct timeval AOSS_timeval;

static int AOSS_SetIPAddr(unsigned long ip, unsigned long sm, unsigned long gw);
static int AOSS_Disconnect(void);
static int AOSS_Memcmp(void *s1, void *s2, int n);
static void *AOSS_Memcpy(void *dest, void *src, int n);
static void *AOSS_Memset(void *s, int c, int n);
static int AOSS_Recvfrom(int s, void *buf, int len, int flags, struct SOCSockAddr *from, int *fromlen);
static int AOSS_Select(int, struct SOCPollFD *readfds, struct SOCPollFD *, struct SOCPollFD *,
                       struct timeval *timeout);
static int AOSS_Sendto(int s, void *msg, int len, int flags, struct SOCSockAddr *to, int tolen);
static int AOSS_Setsockopt(int, int, int, void *, int);
static int AOSS_Socket(int domain, int type, int protocol);
static int AOSS_Bind(int s, struct SOCSockAddr *name, int addressSize);
static int AOSS_Close(int fd);
static unsigned long AOSS_Htonl(unsigned long hostlong);
static unsigned short AOSS_Htons(unsigned short hostshort);
static unsigned long AOSS_Ntohl(unsigned long netlong);
static unsigned short AOSS_Ntohs(unsigned short netshort);
static int AOSS_Strlen(char *s);
static int AOSS_Rand(void);
static void AOSS_FD_ZERO(struct SOCPollFD *pollEntry);
static void AOSS_FD_SET(int socket, struct SOCPollFD *pollEntry);

static void *AOSS_MALLOC(int a)
{
    return AOSSi_Alloc(a);
}

static void AOSS_FREE(void *a)
{
    AOSSi_Free(a);
}

#endif
