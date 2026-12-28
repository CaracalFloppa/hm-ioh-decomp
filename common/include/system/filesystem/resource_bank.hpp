/* resource_bank.hpp: the header of resource_bank.cpp. A resource bank is a segmented file: a u32
 * segment count, a u32 offset table, then the segments. ResourceBankInterface is the abstract
 * reader; ResourceFileBank keeps only the file's FSFileID and reads a segment through a stack File;
 * ResourceBank also reads the count once (the game's banks: messages, scripts, item pictures);
 * ResourceBankCached keeps the offset table in memory and ResourceBankInMemory the whole file.
 * Nothing in the game constructs the last two. */
#ifndef IOH_RESOURCE_BANK_H
#define IOH_RESOURCE_BANK_H

#include "common/heap_array.hpp"
#include "common/types.h"

#include "system/filesystem/File.hpp"

/* Reads a file's numbered segments: `seg` counts from 0, sizes and offsets are in bytes. */
class ResourceBankInterface
{
  public:
    virtual ~ResourceBankInterface()
    {
    }
    virtual bool empty() const = 0;
    virtual u32 segment_count() const = 0;
    virtual u32 size(u32 seg) const = 0;
    virtual void read(u32 seg, u32 maxlen, void *dst) = 0;
    virtual u32 offset(u32 seg) const = 0; /* from the start of the file */
    virtual bool valid(u32 seg) const = 0;
};

/* The whole file in one heap block (its word 0 is the count, offsets from word 1). */
class ResourceBankInMemory : public ResourceBankInterface
{
  public:
    ResourceBankInMemory(const char *path);
    virtual ~ResourceBankInMemory()
    {
    }
    virtual bool empty() const
    {
        bool result = true;
        if (!buffer.empty()) {
            if (buffer.size() != 0)
                result = false;
        }
        return result;
    }
    virtual u32 segment_count() const
    {
        if (empty())
            return 0;
        return *(const u32 *)&buffer[0];
    }
    virtual u32 size(u32 seg) const;
    virtual void read(u32 seg, u32 maxlen, void *dst);
    virtual u32 offset(u32 seg) const;
    virtual bool valid(u32 seg) const
    {
        return seg < segment_count() - 1;
    }

    HeapArray<u8> buffer;
};
IOH_CHECK_OFFSET(ResourceBankInMemory, buffer, 0x04);
IOH_CHECK_SIZE(ResourceBankInMemory, 0x10);

/* A bank read from a file on the card, re-opened by id for every read. */
class ResourceFileBank : public ResourceBankInterface
{
  public:
    ResourceFileBank(const char *path);
    virtual ~ResourceFileBank()
    {
    }
    virtual void read(u32 seg, u32 maxlen, void *dst);

    FSFileID id;
};
IOH_CHECK_OFFSET(ResourceFileBank, id, 0x04);
IOH_CHECK_SIZE(ResourceFileBank, 0x0C);

/* A file bank whose offset table (count + 1 words) sits in memory. The constructor does not load
 * the table: nothing in the game uses this class. */
class ResourceBankCached : public ResourceFileBank
{
  public:
    ResourceBankCached(const char *path);
    virtual ~ResourceBankCached()
    {
    }
    virtual bool empty() const;
    virtual u32 segment_count() const
    {
        if (empty())
            return 0;
        return offsets.size() - 1;
    }
    virtual u32 size(u32 seg) const;
    virtual u32 offset(u32 seg) const;
    virtual bool valid(u32 seg) const;

    HeapArray<u32> offsets;
};
IOH_CHECK_OFFSET(ResourceBankCached, offsets, 0x0C);
IOH_CHECK_SIZE(ResourceBankCached, 0x18);

/* The game's bank (MessageManager, the script player, the item pictures): the count is read once,
 * every size and offset comes from the file. */
class ResourceBank : public ResourceFileBank
{
  public:
    ResourceBank(const char *path);
    virtual ~ResourceBank()
    {
    }
    virtual bool empty() const
    {
        return count == 0;
    }
    virtual u32 segment_count() const
    {
        return count;
    }
    virtual u32 size(u32 seg) const;
    virtual u32 offset(u32 seg) const;
    virtual bool valid(u32 seg) const;

    u32 count; /* read from file offset 0 by the constructor */
};
IOH_CHECK_OFFSET(ResourceBank, count, 0x0C);
IOH_CHECK_SIZE(ResourceBank, 0x10);

#endif
