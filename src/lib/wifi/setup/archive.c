/* archive.c: the Wi-Fi setup utility's file archive (overlay 6). Library code.
 *
 * The utility's files sit in one ROM file, rom:/dwc/utility.bin, which starts with the CARDRomRegion of its file
 * name table and that of its allocation table. DWCi_ARClInit registers it as the FS archive "dwc", read through
 * CARD with the ROM locked while the archive is active, and makes it the current directory. DWCi_ARClReadEx loads
 * a file into the heap, uncompressing a ".l" (LZ77) file from a copy at the back of the heap; `unused` is a queue
 * of the 32 slots in `file`. */
#include <stdbool.h>
#include <string.h>
#include "archive.h"
#include "deque.h"
#include "heap.h"
#include <nitro.h>

typedef struct tagMEMARCHIVE
{
    void *table;   /* the archive's FAT and FNT, loaded into memory */
    void *file[32];
    void *unused;  /* the queue of the free entries of file */
    FSArchive archive;
    u16 lockId;    /* the lock held on the ROM while the archive is active */
} MEMARCHIVE;

static FSResult userProc(FSFile *, FSCommandType cmd);
static FSResult cbRead(FSArchive *arc, void *dst, u32 pos, u32 size);
static void cbReadRom(void *arc);
static FSResult cbWrite(FSArchive *, const void *, u32, u32);
static bool cmpBack(char *str0, char *str1, int n);

static const char ARCHIVE_NAME[] = "dwc";
static MEMARCHIVE *MemArchive;

void DWCi_ARClInit(void)
{
    FSFile file;
    CARDRomRegion fnt;
    CARDRomRegion fat;
    u32 size;
    int rs;

    MemArchive = DWCi_HEAPlAllocEx(sizeof(MEMARCHIVE), 4);

    FS_InitFile(&file);
    if (!FS_OpenFile(&file, "rom:/dwc/utility.bin"))
    {
        OS_Terminate();
    }
    MemArchive->lockId = (u16)OS_GetLockID();
    size = file.prop.file.top;
    FS_ReadFile(&file, &fnt, sizeof(CARDRomRegion));
    FS_ReadFile(&file, &fat, sizeof(CARDRomRegion));
    FS_CloseFile(&file);

    FS_InitArchive(&MemArchive->archive);
    rs = FS_RegisterArchiveName(&MemArchive->archive, ARCHIVE_NAME, 3);
    if (!rs)
    {
        OS_Terminate();
    }
    FS_SetArchiveProc(&MemArchive->archive, userProc,
                      FS_ARCHIVE_PROC_WRITEFILE | FS_ARCHIVE_PROC_ACTIVATE | FS_ARCHIVE_PROC_IDLE);
    rs = FS_LoadArchive(&MemArchive->archive, size, fat.offset, fat.length, fnt.offset, fnt.length, cbRead, cbWrite);
    if (!rs)
    {
        OS_Terminate();
    }
    size = FS_LoadArchiveTables(&MemArchive->archive, NULL, 0);
    MemArchive->table = DWCi_HEAPlAllocEx(size, 4);
    FS_LoadArchiveTables(&MemArchive->archive, MemArchive->table, size);

    MemArchive->unused = DWCi_QUElFormEx(32, MemArchive->file, 4);

    {
        char pass[128];

        OS_SPrintf(pass, "%s:/", ARCHIVE_NAME);
        FS_ChangeDir(pass);
    }
}

void DWCi_ARClEnd(void)
{
    FS_ChangeDir("rom:/");
    FS_UnloadArchiveTables(&MemArchive->archive);
    FS_UnloadArchive(&MemArchive->archive);
    FS_ReleaseArchiveName(&MemArchive->archive);
    OS_ReleaseLockID(MemArchive->lockId);
    MemArchive->lockId = 0;
    DWCi_HEAPlFree_(&MemArchive->table);
    MemArchive->table = NULL;
    DWCi_HEAPlFree_((void **)&MemArchive);
}

static FSResult userProc(FSFile *, FSCommandType cmd)
{
    switch (cmd)
    {
    case FS_COMMAND_ACTIVATE:
        CARD_LockRom(MemArchive->lockId);
        return FS_RESULT_SUCCESS;
    case FS_COMMAND_IDLE:
        CARD_UnlockRom(MemArchive->lockId);
        return FS_RESULT_SUCCESS;
    case FS_COMMAND_WRITEFILE:
        return FS_RESULT_UNSUPPORTED;
    default:
        return FS_RESULT_PROC_UNKNOWN;
    }
}

static FSResult cbRead(FSArchive *arc, void *dst, u32 pos, u32 size)
{
    CARD_ReadRomAsync(FS_DMA_NOT_USE, (const void *)(pos + arc->base), dst, size, cbReadRom, arc);
    return FS_RESULT_PROC_ASYNC;
}

static void cbReadRom(void *arc)
{
    FS_NotifyArchiveAsyncEnd(arc, FS_RESULT_SUCCESS);
}

static FSResult cbWrite(FSArchive *, const void *, u32, u32)
{
    return FS_RESULT_FAILURE;
}

void *DWCi_ARClReadEx(char *path, u32 *size, int alignment)
{
    void *buf;
    void *fle;
    FSFile file;
    int align;
    u32 len;

    DWCi_QUElPopBack(MemArchive->unused);

    FS_InitFile(&file);
    if (!FS_OpenFile(&file, path))
    {
        OS_Terminate();
    }
    len = FS_GetLength(&file);
    if (size != NULL)
    {
        *size = len;
    }
    if (cmpBack(path, ".l", 2))
    {
        align = -4;
    }
    else
    {
        align = alignment;
    }
    buf = DWCi_HEAPlAllocEx(len, align);
    FS_ReadFile(&file, buf, (s32)len);
    FS_CloseFile(&file);
    if (align > 0)
    {
        return buf;
    }

    len = MI_GetUncompressedSize(buf);
    if (size != NULL)
    {
        *size = len;
    }
    fle = DWCi_HEAPlAllocEx(len, alignment);
    MI_UncompressLZ8(buf, fle);
    DWCi_HEAPlFree_(&buf);
    return fle;
}

void DWCi_ARClRelease(void *file)
{
    DWCi_HEAPlFree_(&file);
    DWCi_QUElPushBack(MemArchive->unused, file);
}

static bool cmpBack(char *str0, char *str1, int n)
{
    int len1, len0;
    int rs;

    len0 = (int)strlen(str0);
    len1 = (int)strlen(str1);
    if (len0 < n || len1 < n)
    {
        return false;
    }
    rs = memcmp(&str0[len0 - n], &str1[len1 - n], (size_t)n);
    return rs == 0 ? true : false;
}
