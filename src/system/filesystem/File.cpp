/* File.cpp: the file reader (the fs archive table and the file context). */

#include "system/filesystem/File.hpp"

#include <nitro/fs/file.h>
#include <nitro/os/ARM9/cache.h>

#include "common/heap.h"

// --------------------
// DATA
// --------------------

static u8 *s_archive_table; /* the loaded archive table */

// --------------------
// FUNCTIONS
// --------------------

void fs_archive_table_init(u32 default_dma_no)
{
    u32 size;

    FS_Init(default_dma_no);
    size = FS_GetTableSize();
    s_archive_table = new ("File.cpp(35)") u8[size];
    FS_LoadTable(s_archive_table, size);
}

/* Convert a path to the file id and return it by value.
 */
FSFileID File::path_to_id(const char *path)
{
    FSFileID id;

    FS_ConvertPathToFileID(&id, path);
    return id;
}

/* True when no file is open (FS_FILE_STATUS_IS_FILE clear). */
bool File::is_closed() const
{
    return !FS_IsFile(&m_file);
}

/* Re-initialize the FSFile. */
void File::init()
{
    FS_InitFile(&m_file);
}

/* Open `path`, closing a still-open file first. */
bool File::open(const char *path)
{
    if (!is_closed())
        close();
    return FS_OpenFile(&m_file, path) != 0;
}

/* Like open but by a file id already converted (FS_OpenFileFast), closing a still-open file
 * first.
 */
bool File::open_fast(const FSFileID *id)
{
    if (!is_closed())
        close();
    return FS_OpenFileFast(&m_file, *id) != 0;
}

/* Close the file if it is open and re-initialize m_file: whether FS_CloseFile succeeded, false
 * when nothing was open. */
bool File::close()
{
    bool result;

    if (!is_closed()) {
        result = FS_CloseFile(&m_file) != 0;
        init();
        return result;
    }
    return false;
}

/* The open file's length. */
u32 File::length() const
{
    return FS_GetLength(&m_file);
}

/* Read `len` bytes into `dst` with `read_fn` (FS_ReadFile or FS_ReadFileAsync); true when
 * the file is open and the read returned no more than `len`. */
bool File::read_impl(s32 len, void *dst, s32 (*read_fn)(FSFile *, void *, s32))
{
    int result;

    if (!is_closed()) {
        result = read_fn(&m_file, dst, len);
        return result >= 0 && (unsigned int)result <= (unsigned int)len;
    }
    return false;
}

bool File::read(s32 len, void *dst)
{
    return read_impl(len, dst, FS_ReadFile);
}

bool File::read_async(s32 len, void *dst)
{
    return read_impl(len, dst, FS_ReadFileAsync);
}

/* True while an asynchronous read is in flight (FS_FILE_STATUS_BUSY). */
bool File::is_busy() const
{
    return FS_IsBusy(&m_file);
}

/* Seek to `offset` from `origin`; whether FS_SeekFile accepted it. */
bool File::seek(s32 offset, FSSeekFileMode origin)
{
    return FS_SeekFile(&m_file, offset, origin) != 0;
}

/* Rewind to offset 0; report success. */
bool File::seek_top()
{
    return FS_SeekFile(&m_file, 0, FS_SEEK_SET) != 0;
}

/* The whole file, its length dropped. */
void *File::load_all(const char *path)
{
    u32 size;

    return load_all(path, &size);
}

/* Open the file, allocate a buffer of its length, read it, flush the destination range for DMA and
 * store the length through the caller's out pointer. Returns the buffer.
 */
void *File::load_all(const char *path, u32 *len)
{
    u32 size;
    u8 *file_data;

    open(path);
    size = length();
    file_data = new ("File.cpp(348)") u8[size];
    read(size, file_data);
    DC_FlushRange(file_data, size);
    *len = size;
    return file_data;
}

/* The whole file read asynchronously, its length dropped. */
void *File::load_all_async(const char *path)
{
    u32 size;

    return load_all_async(path, &size);
}

/* Open the file, allocate a buffer of its length, start the asynchronous read and store the length
 * through the caller's out pointer. Returns the buffer while the read is still in flight.
 */
void *File::load_all_async(const char *path, u32 *len)
{
    u32 size;
    u8 *file_data;

    open(path);
    size = length();
    file_data = new ("File.cpp(372)") u8[size];
    read_async(size, file_data);
    *len = size;
    return file_data;
}

/* Never used. Many files have such a word: docs/architecture.md, "Memory". */
static u32 s_unk_02107c24;
