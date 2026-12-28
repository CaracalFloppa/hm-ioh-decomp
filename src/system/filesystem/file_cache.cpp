/* file_cache.cpp: the file cache, g_file_cache's file buffers keyed by path. */
#include "system/filesystem/file_cache.hpp"

#include <string.h>

#include "common/heap.h"

#include "system/filesystem/File.hpp"

// --------------------
// DATA
// --------------------

/* Set by file_cache_reset and cleared by file_cache_unload_all; nothing reads it. */
static bool s_file_cache_active;
FileCache g_file_cache;

// --------------------
// FUNCTIONS
// --------------------

CachedFile::CachedFile()
{
    data = 0;
    size = 0;
    users = 0;
    reset();
}

CachedFile::~CachedFile()
{
    unload();
}

/* Forgets every entry (the game's start-up). */
void file_cache_reset(void)
{
    CachedFile *entry = g_file_cache.begin();
    CachedFile *end = g_file_cache.end();
    s_file_cache_active = true;
    for (; entry != end; entry++)
        entry->reset();
}

/* Frees every entry's buffer. */
void file_cache_unload_all(void)
{
    s_file_cache_active = false;
    CachedFile *entry = g_file_cache.begin();
    CachedFile *end = g_file_cache.end();
    for (; entry != end; entry++)
        entry->unload();
}

/* The entry holding the file `name`, loading it into a free entry on first use; the caller holds
 * it. 0 when every entry is taken. */
CachedFile *file_cache_acquire(const char *name)
{
    CachedFile *entry = g_file_cache.begin();
    CachedFile *end = g_file_cache.end();
    for (; entry != end; entry++) {
        /* The first free entry takes the file before the later entries are checked, so a file
         * already held further on loads a second copy here. */
        if (!entry->is_loaded())
            entry->load(name);
        if (entry->name_match(name)) {
            entry->retain();
            return entry;
        }
    }
    return 0;
}

/* Drops the reference a holder's slot keeps. */
void file_cache_release(CachedFile **slot)
{
    if (*slot == 0)
        return;
    (*slot)->release();
    *slot = 0;
}

void CachedFile::reset()
{
    unload();
    name[0] = 0;
    users = 0;
}

void CachedFile::load(const char *path)
{
    File file;
    data = file.load_all(path);
    size = file.length();
    strcpy(name, path);
}

void CachedFile::release()
{
    if (users <= 0)
        return;
    if (--users == 0)
        unload();
}

void CachedFile::unload()
{
    if (data == 0)
        return;
    delete[] (u8 *)data;
    data = 0;
    size = 0;
}

void CachedFile::retain()
{
    users++;
}

bool CachedFile::is_loaded() const
{
    return data != 0;
}

bool CachedFile::name_match(const char *path) const
{
    return strcmp(name, path) == 0;
}

/* Never used. Many files have such a word: docs/architecture.md, "Memory". */
static u32 s_unk_0216b7e8;
