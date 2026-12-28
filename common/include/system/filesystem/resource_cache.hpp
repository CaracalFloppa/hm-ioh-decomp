/* The loaded-resource caches of loader.cpp.
 *
 * Four fixed-size caches of loaded NNS 2D resources, each an array of entries and a `current`
 * pointer that the find functions set. Every entry class derives from ResourceCacheEntry, whose
 * only virtual function is the destructor. The four caches are globals of loader.cpp, built by its
 * static initializer:
 *   g_image_cache    192 images (NCGR character data and image proxy attributes)
 *   g_palette_cache  192 palettes (NCLR); the font loader uses it too
 *   g_cell_cache     128 cell banks (NCER)
 *   g_anim_cache     128 animation banks (NANR)
 * An entry's `name` is the resource name from its last '/' on; `key` (a CRC32 of the full name) and
 * `type` are the numeric lookup pair.
 *
 * Each cache's constructor clears its entries after their own constructors have run, and that wipes
 * their virtual table pointers too: never call a virtual function on an entry. */
#ifndef IOH_RESOURCE_CACHE_H
#define IOH_RESOURCE_CACHE_H

#include <nitro/mi/memory.h>
#include <nnsys/g2d/fmt/g2d_Character_data.h>
#include <nnsys/g2d/fmt/g2d_Common_data.h>
#include <nnsys/g2d/g2d_Image.h>
#include <nnsys/g2d/fmt/g2d_Cell_data.h>
#include <nnsys/g2d/fmt/g2d_Anim_data.h>

#include "common/types.h"

/* The types one key's entries can take: a load whose key is cached under another name takes the
 * first type from 1 not in use (loader.cpp). */
#define RESOURCE_KEY_TYPES 16

class ResourceCacheEntry
{
  public:
    virtual ~ResourceCacheEntry()
    {
    }

    u32 key;
    char name[32];
    u16 refcount; /* nonzero: the entry is live */
    NNSG2dBinaryFileHeader *payload;
    u8 caller_owns_payload; /* 0: a release frees payload */
    u8 type;
};

class ImageCacheEntry : public ResourceCacheEntry
{
  public:
    ImageCacheEntry()
    {
        payload = 0;
    }
    virtual ~ImageCacheEntry()
    {
    }

    u32 vram_key; /* NitroSystem's VRAM key (NNS_GfdGetTexKeyAddr gives the address) */
    /* the character data's attributes (insert stores them, the loader copies them out) */
    NNSG2dImageAttr image_attr;
    NNSG2dCharacterData image;
};

class PaletteCacheEntry : public ResourceCacheEntry
{
  public:
    PaletteCacheEntry()
    {
        payload = 0;
    }
    virtual ~PaletteCacheEntry()
    {
    }

    u32 vram_key; /* NitroSystem's VRAM key (NNS_GfdGetPlttKeyAddr gives the address) */
    NNSG2dPaletteData palette;
};

class CellCacheEntry : public ResourceCacheEntry
{
  public:
    CellCacheEntry()
    {
        payload = 0;
    }
    virtual ~CellCacheEntry()
    {
    }

    NNSG2dCellDataBank bank;
};

class AnimCacheEntry : public ResourceCacheEntry
{
  public:
    AnimCacheEntry()
    {
        payload = 0;
    }
    virtual ~AnimCacheEntry()
    {
    }

    NNSG2dAnimBankData bank;
};

class ImageCache
{
  public:
    ImageCache() : current(0)
    {
        MIi_CpuClearFast(0, entries, sizeof(entries));
    }

    void insert(const char *name, u32 handle, void *payload, NNSG2dImageAttr *attr,
                NNSG2dCharacterData *image, u32 key, u8 type, u8 caller_owns_payload);
    bool find_by_name(const char *name);
    bool image_proxy_set(NNSG2dCharacterData **out, NNSG2dImageProxy *proxy);
    bool find_by_key(u32 key, int type);
    bool release_current();

    ImageCacheEntry entries[192];
    ImageCacheEntry *current;
};

class PaletteCache
{
  public:
    PaletteCache() : current(0)
    {
        MIi_CpuClearFast(0, entries, sizeof(entries));
    }

    void insert(const char *name, u32 handle, void *payload, NNSG2dPaletteData *palette, u32 key,
                u8 type, u8 caller_owns_payload);
    bool find_by_name(const char *name);
    bool palette_proxy_set(NNSG2dImagePaletteProxy *proxy);
    bool find_by_vram_key(u32 handle);
    bool find_by_key(u32 key, int type);
    bool release_current();

    PaletteCacheEntry entries[192];
    PaletteCacheEntry *current;
};

class CellCache
{
  public:
    CellCache() : current(0)
    {
        MIi_CpuClearFast(0, entries, sizeof(entries));
    }

    void insert(const char *name, void *payload, NNSG2dCellDataBank bank, u32 key, u8 type);
    bool find_by_name(const char *name);
    bool find_by_key(u32 key, int type);
    bool release_current();

    CellCacheEntry entries[128];
    CellCacheEntry *current;
};

class AnimCache
{
  public:
    AnimCache() : current(0)
    {
        MIi_CpuClearFast(0, entries, sizeof(entries));
    }

    void insert(const char *name, void *payload, NNSG2dAnimBankData bank, u32 key, u8 type);
    bool find_by_name(const char *name);
    bool find_by_key(u32 key, int type);
    bool release_current();

    AnimCacheEntry entries[128];
    AnimCacheEntry *current;
};

extern ImageCache g_image_cache;
extern PaletteCache g_palette_cache;
extern CellCache g_cell_cache;
extern AnimCache g_anim_cache;

#endif
