/* message.c: the Wi-Fi setup utility's message files, BMG files read from its archive (overlay 6). Library
 * code.
 *
 * Eight files may be open at once (a queue over MemMsg's records). A file's INF1 block follows its 0x20-byte
 * header: its message offsets, then the DAT1 block they index. */
#include "message.h"
#include "archive.h"
#include "deque.h"
#include "heap.h"
#include <nitro.h>

typedef struct MessageBlockHeader
{
    u32 kind;
    u32 size;
} MessageBlockHeader;

typedef struct MessageIndexHeader
{
    MessageBlockHeader header;
    u16 num;
    u16 size;
    u16 fileId;
    u8 color;
    u8 reserved;
} MessageIndexHeader;

typedef struct MessageEntry
{
    u32 textOffset;
} MessageEntry;

typedef struct MessageFile
{
    MessageEntry *entry;
    u8 *data;
    void *file;
} MessageFile;

typedef struct MessageWork
{
    MessageFile msg[8];
    void *unused;                                       /* the queue of free records */
} MessageWork;

static MessageWork *MemMsg;

void DWCi_MSGlInit(void)
{
    MemMsg = DWCi_HEAPlAllocEx(sizeof(MessageWork), 4);
    MemMsg->unused = DWCi_QUElFormEx(8, MemMsg->msg, sizeof(MessageFile));
}

void DWCi_MSGlEnd(void)
{
    DWCi_HEAPlFree_((void **)&MemMsg);
}

void *DWCi_MSGlRead(char *file)
{
    MessageFile *msg;
    MessageIndexHeader *info;
    u32 size;

    msg = DWCi_QUElPopBack(MemMsg->unused);
    msg->file = DWCi_ARClReadEx(file, &size, 4);
    info = (MessageIndexHeader *)((u8 *)msg->file + 0x20);
    msg->entry = (MessageEntry *)(info + 1);
    msg->data = (u8 *)info + info->header.size + sizeof(MessageBlockHeader);

    return msg;
}

void DWCi_MSGlRelease(void *msg)
{
    DWCi_ARClRelease(((MessageFile *)msg)->file);
    DWCi_QUElPushBack(MemMsg->unused, msg);
}

u16 *DWCi_MSGlGet(void *msg, int id)
{
    MessageFile *messages = msg;

    return (u16 *)(messages->data + messages->entry[(u16)id].textOffset);
}

u16 *DWCi_MSGlGetEx(void *msg, int id, int n, int num)
{
    u16 *str;
    MessageFile *ms = msg;

    str = (u16 *)(ms->data + ms->entry[(u16)id].textOffset);
    if (n >= 0)
    {
        str[n] = (u16)(num + '0');
    }

    return str;
}
