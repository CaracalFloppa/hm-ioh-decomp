/* Host-test stand-in for NitroSDK's nitro/fs/file.h: the file calls the tested sources make, over files the test
 * defines in memory (tools/test_host_systems.py). */
#ifndef HOST_NITRO_FS_FILE_H
#define HOST_NITRO_FS_FILE_H

typedef struct {
    void *arc;
    unsigned long file_id;
} FSFileID;

/* The SDK's FSFile is 0x48 bytes; the stand-in keeps the size (File is 0x4C with its vtable). */
typedef struct {
    int open;      /* a file is open */
    int index;     /* the test's file */
    long pos;      /* the read position */
    int busy;      /* an asynchronous read in flight */
    unsigned char rest[0x48 - 16];
} FSFile;

typedef enum {
    FS_SEEK_SET,
    FS_SEEK_CUR,
    FS_SEEK_END,
} FSSeekFileMode;

#ifdef __cplusplus
extern "C" {
#endif

void FS_Init(unsigned long default_dma_no);
unsigned long FS_GetTableSize(void);
int FS_LoadTable(void *mem, unsigned long size);
int FS_ConvertPathToFileID(FSFileID *p_fileid, const char *path);
void FS_InitFile(FSFile *p_file);
int FS_IsFile(const FSFile *p_file);
int FS_IsBusy(const FSFile *p_file);
int FS_OpenFile(FSFile *p_file, const char *path);
int FS_OpenFileFast(FSFile *p_file, FSFileID file_id);
int FS_CloseFile(FSFile *p_file);
unsigned long FS_GetLength(const FSFile *p_file);
int FS_SeekFile(FSFile *p_file, long offset, FSSeekFileMode origin);
long FS_ReadFile(FSFile *p_file, void *dst, long len);
long FS_ReadFileAsync(FSFile *p_file, void *dst, long len);

#ifdef __cplusplus
}
#endif

#endif
