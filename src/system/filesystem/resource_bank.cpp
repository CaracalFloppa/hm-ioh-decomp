/* resource_bank.cpp: the resource bank family (system/filesystem/resource_bank.hpp) and the u8 /
 * u32 HeapArray instances its banks hold. */
#include "system/filesystem/resource_bank.hpp"

#include <nitro/os/ARM9/cache.h>
#include <string.h>

#include "system/filesystem/File.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* Nothing in the game calls it. */
ResourceBankInMemory::ResourceBankInMemory(const char *path)
{
    load(path);
}

/* Reads the whole file into memory. */
void ResourceBankInMemory::load(const char *path)
{
    File file;
    u32 len;

    file.open(path);
    len = file.length();
    buffer.resize(len);
    file.read(len, buffer.begin());
}

u32 ResourceBankInMemory::size(u32 seg) const
{
    u32 first = offset(seg);
    return offset(seg + 1) - first;
}

u32 ResourceBankInMemory::offset(u32 seg) const
{
    return *(const u32 *)&buffer[(seg + 1) * sizeof(u32)];
}

/* Copies the whole segment; maxlen is not consulted. */
void ResourceBankInMemory::read(u32 seg, u32 maxlen, void *dst)
{
    u8 *begin = buffer.begin() + offset(seg);
    u8 *end = begin + size(seg);
    memmove(dst, begin, end - begin);
}

ResourceFileBank::ResourceFileBank(const char *path) : id(File::path_to_id(path))
{
}

void ResourceFileBank::read(u32 seg, u32 maxlen, void *dst)
{
    File file;
    u32 len;

    file.open_fast(&id);
    file.seek(offset(seg), FS_SEEK_SET);
    len = size(seg);
    if (maxlen <= len)
        len = maxlen;
    file.read(len, dst);
    DC_FlushRange(dst, len);
}

u32 ResourceBankCached::size(u32 seg) const
{
    return offsets[seg + 1] - offsets[seg];
}

u32 ResourceBankCached::offset(u32 seg) const
{
    return offsets[seg];
}

bool ResourceBankCached::valid(u32 seg) const
{
    return !empty() && seg < offsets.size() - 1;
}

bool ResourceBankCached::empty() const
{
    return offsets.empty();
}

/* The offset table stays empty: nothing in the game uses this class. */
ResourceBankCached::ResourceBankCached(const char *path) : ResourceFileBank(path)
{
}

ResourceBank::ResourceBank(const char *path) : ResourceFileBank(path)
{
    count = 0;
    File file;
    file.open_fast(&id);
    file.read(4, &count);
    DC_FlushRange(&count, 4);
}

/* The next offset minus this one; the last segment (or the only one) runs to the end of the
 * file. */
u32 ResourceBank::size(u32 seg) const
{
    File file;
    u32 offsets[2];

    file.open_fast(&id);
    /* The same as the last-segment case below. */
    if (seg == 0 && count == 1) {
        file.seek(sizeof(u32), FS_SEEK_SET);
        file.read(4, &offsets[0]);
        return file.length() - offsets[0];
    }
    if (seg == count - 1) {
        file.seek((seg + 1) * sizeof(u32), FS_SEEK_SET);
        file.read(4, &offsets[0]);
        return file.length() - offsets[0];
    }
    file.seek((seg + 1) * sizeof(u32), FS_SEEK_SET);
    file.read(8, offsets);
    DC_FlushRange(offsets, 8);
    return offsets[1] - offsets[0];
}

u32 ResourceBank::offset(u32 seg) const
{
    File file;
    u32 off;

    file.open_fast(&id);
    file.seek((seg + 1) * sizeof(u32), FS_SEEK_SET);
    file.read(4, &off);
    DC_FlushRange(&off, 4);
    return off;
}

bool ResourceBank::valid(u32 seg) const
{
    return seg < count;
}
