/* File.hpp: the engine's file class File. A File wraps the NitroSDK's FSFile. Callers keep one
 * on the stack around a load: open(path) or open_fast(&id), then seek, read and length;
 * load_all(path) opens the file, allocates a buffer for it and reads it in one call. The
 * destructor closes the file. */
#ifndef IOH_FILE_HPP
#define IOH_FILE_HPP

#include <nitro/fs/file.h>

#include "common/types.h"

/* The DMA channel the game gives the file system for its card reads (FS_Init's default_dma_no,
 * through fs_archive_table_init at start-up). */
#define FILE_DMA_NO 2

void fs_archive_table_init(u32 default_dma_no);

class File
{
  public:
    File()
    {
        init();
    }
    virtual ~File()
    {
        close();
    }

    static FSFileID path_to_id(const char *path);
    bool is_closed() const;
    void init();
    bool open(const char *path);
    bool open_fast(const FSFileID *id);
    bool close();
    u32 length() const;
    bool read_impl(s32 len, void *dst, s32 (*read_fn)(FSFile *, void *, s32));
    bool read(s32 len, void *dst);
    bool read_async(s32 len, void *dst);
    bool is_busy() const;
    bool seek(s32 offset, FSSeekFileMode origin);
    bool seek_top();
    void *load_all(const char *path);
    void *load_all(const char *path, u32 *len);
    void *load_all_async(const char *path);
    void *load_all_async(const char *path, u32 *len);

    FSFile m_file;
};

IOH_CHECK_SIZE(File, 0x4C);

#endif
