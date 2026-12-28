/* file_cache.hpp: the file cache: one static FileCache (g_file_cache), whose entries are file
 * buffers loaded on demand and keyed by their path. file_cache_acquire finds the entry
 * holding a file, loading it into a free entry on first use; file_cache_release drops a
 * holder's reference. */
#ifndef IOH_FILE_CACHE_HPP
#define IOH_FILE_CACHE_HPP

#include "common/static_array.hpp"
#include "common/types.h"

/* One entry: the file's buffer and length, its name and its holders. */
struct CachedFile {
    CachedFile();
    ~CachedFile(); /* unloads */
    void reset();  /* unloads, forgets the name and the holders */
    void load(const char *path);
    void release(); /* the last holder unloads */
    void unload();  /* frees the buffer */
    void retain();
    bool is_loaded() const;
    bool name_match(const char *path) const;

    void *data;    /* the file's bytes (File::load_all); 0 = not loaded */
    u32 size;      /* the file's length */
    char name[64]; /* the file's path */
    s32 users;     /* holders (retain / release) */
};

IOH_CHECK_OFFSET(CachedFile, data, 0x00);
IOH_CHECK_OFFSET(CachedFile, size, 0x04);
IOH_CHECK_OFFSET(CachedFile, name, 0x08);
IOH_CHECK_OFFSET(CachedFile, users, 0x48);
IOH_CHECK_SIZE(CachedFile, 0x4C);

/* The file cache. The one instance is g_file_cache. */
#define FILE_CACHE_ENTRIES 64
typedef StaticArray<CachedFile, FILE_CACHE_ENTRIES> FileCache;
IOH_CHECK_SIZE(FileCache, 0x1304);

void file_cache_reset(void);      /* forgets every entry */
void file_cache_unload_all(void); /* frees every entry's buffer */
CachedFile *file_cache_acquire(const char *name);
void file_cache_release(CachedFile **slot);

#endif
