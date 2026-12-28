/* loader.cpp: the loaded-resource caches (system/filesystem/resource_cache.hpp) and the loaders
 * that fill them: images, palettes, cell banks and animation banks are looked up by name and by
 * CRC32 key, loaded from a file on a miss, uploaded to VRAM and reference-counted. */
#include "system/filesystem/loader.hpp"

#include <nitro/math/crc.h>
#include <nitro/os/ARM9/cache.h>
#include <nnsys/g2d/g2d_Image.h>
#include <nnsys/g2d/load/g2d_NAN_load.h>
#include <nnsys/g2d/load/g2d_NCE_load.h>
#include <nnsys/g2d/load/g2d_NCG_load.h>
#include <nnsys/g2d/load/g2d_NCL_load.h>
#include <nnsys/gfd/VramManager/gfd_TexVramMan_Types.h>
#include <nnsys/gfd/VramManager/gfd_PlttVramMan_Types.h>
#include <nnsys/gfd/VramTransferMan/gfd_VramTransferManager.h>
#include <string.h>

#include "common/heap.h"

#include "system/filesystem/File.hpp"
#include "system/filesystem/resource_cache.hpp"
#include "system/render/texture_size.hpp"

// --------------------
// CONSTANTS
// --------------------

/* A palette's bytes: 16 colors, or an extended palette's 256 (GXRgb, two bytes each). */
#define PLTT16_BYTES 32
#define PLTT256_BYTES 512

/* An image entry's VRAM key when it has no VRAM of its own: only loads that bring their VRAM may
 * hit it. (A load without one would point its picture at whatever is at the key's address.) */
#define IMAGE_VRAM_PRIVATE 0xFFFF

// --------------------
// DATA
// --------------------

ImageCache g_image_cache;
PaletteCache g_palette_cache;
CellCache g_cell_cache;
AnimCache g_anim_cache;
int unk_02107CC0; /* cleared by the CRC table setup, read nowhere: unused, purpose unknown */
MATHCRC32Table resource_cache_crc32_table; /* the CRC32 table every cache hashes file names with */

// --------------------
// FUNCTIONS
// --------------------

/* Clear a word nothing reads and build the CRC32 table (FarmMain's start-up). */
void resource_cache_crc32_init(void)
{
    unk_02107CC0 = 0;
    MATH_CRC32POSIXInitTable(&resource_cache_crc32_table);
}

/* Load a picture through g_image_cache. With vram_size 0 every user of the file shares one VRAM
 * block; otherwise this user gets its own block of that size. Returns the file's buffer when this
 * call used one, 0 on a plain cache hit and also when the file cannot be loaded. */
u8 *image_cache_load(NNSG2dImageProxy *proxy, NNSG2dCharacterData **chr, const char *name,
                     u32 *out_vram_key, u32 *out_key, unsigned char *out_type,
                     unsigned int vram_size)
{
    u32 key;
    unsigned char type;
    int found;
    int key_found;
    unsigned char i;
    unsigned char *file_data;
    NNSG2dCharacterData *character;
    u32 vram_key;
    u32 addr;

    key = MATH_CalcCRC32POSIX(&resource_cache_crc32_table, name, strlen(name));
    type = 0;
    found = g_image_cache.find_by_name(name);
    key_found = g_image_cache.find_by_key(key, type);
    if (found == 0 && key_found != 0) {
        for (i = 1; i < RESOURCE_KEY_TYPES; i++) {
            if (!g_image_cache.find_by_key(key, i)) {
                type = i;
                break;
            }
        }
    } else if (found != 0 && key_found == 0) {
        g_image_cache.find_by_name(name);
        type = g_image_cache.current->type;
        key = g_image_cache.current->key;
    }
    *out_key = key;
    *out_type = type;
    NNS_G2dInitImageProxy(proxy);
    if (vram_size != 0 || found == 0) {
        File file;
        file.open(name);
        if (file.is_closed())
            return 0;
        if (found == 0) {
            file_data = new ("loader.cpp(149)") unsigned char[file.length()];
            file.read(file.length(), file_data);
            if (NNS_G2dGetUnpackedCharacterData(file_data, chr) == 0) {
                delete file_data;
                return 0;
            }
        } else {
            file_data = reinterpret_cast<u8 *>(g_image_cache.current->payload);
        }
        if (vram_size != 0) {
            vram_key = NNS_GfdDefaultFuncAllocTexVram(vram_size, 0, 0);
            if (found != 0)
                g_image_cache.image_proxy_set(chr, proxy);
            character = *chr;
            DC_FlushRange(character->pRawData, character->szByte);
            NNS_G2dLoadImageVramTransfer(*chr, NNS_GfdGetTexKeyAddr(vram_key),
                                         NNS_G2D_VRAM_TYPE_3DMAIN, proxy);
            *out_vram_key = vram_key;
            if (found == 0)
                g_image_cache.insert(name, IMAGE_VRAM_PRIVATE, file_data, &proxy->attr, character,
                                     key, type, 0);
        } else {
            character = *chr;
            DC_FlushRange(character->pRawData, character->szByte);
            vram_key = NNS_GfdDefaultFuncAllocTexVram(character->szByte, 0, 0);
            addr = NNS_GfdGetTexKeyAddr(vram_key);
            NNS_GfdRegisterNewVramTransferTask(NNS_GFD_DST_3D_TEX_VRAM, addr, character->pRawData,
                                               character->szByte);
            NNSi_G2dSetupImageProxyPrams(*chr, addr, NNS_G2D_VRAM_TYPE_3DMAIN, proxy);
            g_image_cache.insert(name, vram_key, file_data, &proxy->attr, character, key, type, 0);
            *out_vram_key = vram_key;
        }
        return file_data;
    }
    if (!g_image_cache.image_proxy_set(chr, proxy))
        return 0;
    *out_vram_key = g_image_cache.current->vram_key;
    {
        NNSG2dImageAttr attr = g_image_cache.current->image_attr;
        proxy->attr = attr;
    }
    return 0;
}

/* Load a palette through g_palette_cache. Returns the file's buffer on a first load, 0 on a cache
 * hit and also when the file cannot be loaded. */
u8 *palette_cache_load(NNSG2dImagePaletteProxy *proxy, const char *name, u32 *out_palette_key)
{
    u32 key;
    int found;
    int key_found;
    unsigned char type;
    unsigned char i;
    NNSG2dPaletteCompressInfo *cmp;
    NNSG2dPaletteData *palette;
    int compression;
    u32 palette_key;
    unsigned char *file_data;

    key = MATH_CalcCRC32POSIX(&resource_cache_crc32_table, name, strlen(name));
    type = 0;
    found = g_palette_cache.find_by_name(name);
    key_found = g_palette_cache.find_by_key(key, type);
    if (found == 0 && key_found != 0) {
        for (i = 1; i < RESOURCE_KEY_TYPES; i++) {
            if (!g_palette_cache.find_by_key(key, i)) {
                type = i;
                break;
            }
        }
    }
    cmp = 0;
    NNS_G2dInitImagePaletteProxy(proxy);
    if (found == 0) {
        File file;
        file.open(name);
        if (file.is_closed())
            return 0;
        file_data = new ("loader.cpp(355)") unsigned char[file.length()];
        file.read(file.length(), file_data);
        compression = NNS_G2dGetUnpackedPaletteCompressInfo(file_data, &cmp);
        if (NNS_G2dGetUnpackedPaletteData(file_data, &palette) == 0) {
            delete file_data;
            return 0;
        }
        DC_FlushRange(palette->pRawData, palette->szByte);
        if (compression != 0) {
            /* Sized as numPalette 16-color slots from 0, but palette_strips_queue puts each slot at
             * its own index and size: an extended or gapped compressed palette runs past this. */
            palette_key = NNS_GfdDefaultFuncAllocPlttVram(cmp->numPalette * PLTT16_BYTES, 0, 1);
            palette_proxy_strips_set(palette, cmp, NNS_GfdGetPlttKeyAddr(palette_key),
                                     NNS_G2D_VRAM_TYPE_3DMAIN, proxy);
        } else {
            palette_key = NNS_GfdDefaultFuncAllocPlttVram(palette->szByte, 0, 1);
            palette_proxy_strip_set(palette, NNS_GfdGetPlttKeyAddr(palette_key),
                                    NNS_G2D_VRAM_TYPE_3DMAIN, proxy);
        }
        g_palette_cache.insert(name, palette_key, file_data, palette, key, type, 0);
        *out_palette_key = palette_key;
        return file_data;
    }
    if (!g_palette_cache.palette_proxy_set(proxy))
        return 0;
    *out_palette_key = g_palette_cache.current->vram_key;
    return 0;
}

/* Load a cell bank file, uncached (the key it returns finds nothing to release); the buffer, or 0
 * when the file does not open or parse. */
u8 *cell_file_load(NNSG2dCellDataBank **bank, const char *name, u32 *out_transfer_size,
                   u32 *out_key, unsigned char *out_type)
{
    unsigned char *file_data;

    *out_key = MATH_CalcCRC32POSIX(&resource_cache_crc32_table, name, strlen(name));
    *out_type = 0;
    {
        File file;

        file.open(name);
        if (file.is_closed())
            return 0;
        file_data = new ("loader.cpp(479)") unsigned char[file.length()];
        file.read(file.length(), file_data);
        if (NNS_G2dGetUnpackedCellBank(file_data, bank) == 0) {
            delete file_data;
            return 0;
        }
        if ((*bank)->pVramTransferData != 0)
            *out_transfer_size = (*bank)->pVramTransferData->szByteMax;
        else
            *out_transfer_size = 0;
    }
    return file_data;
}

/* Load an animation bank file, uncached like cell_file_load's; the buffer, or 0 when the file does
 * not open or parse. */
u8 *anim_file_load(NNSG2dAnimBankData **bank, const char *name, u32 *out_key,
                   unsigned char *out_type)
{
    unsigned char *file_data;

    *out_key = MATH_CalcCRC32POSIX(&resource_cache_crc32_table, name, strlen(name));
    *out_type = 0;
    {
        File file;

        file.open(name);
        if (file.is_closed())
            return 0;
        file_data = new ("loader.cpp(534)") unsigned char[file.length()];
        file.read(file.length(), file_data);
        if (NNS_G2dGetUnpackedAnimBank(file_data, bank) == 0) {
            delete file_data;
            return 0;
        }
    }
    return file_data;
}

/* Load a picture from the caller's buffer through g_image_cache; vram_size, when not 0, gives the
 * image a VRAM block of its own of that size, even on a cache hit. */
void image_cache_load_ex(NNSG2dImageProxy *proxy, NNSG2dCharacterData **chr, void *file_data,
                         u32 *out_vram_key, const char *name, u32 *out_key, unsigned char *out_type,
                         unsigned int vram_size)
{
    u32 key;
    unsigned char type;
    int found;
    int key_found;
    unsigned char i;
    NNSG2dCharacterData *character;
    u32 vram_key;

    key = MATH_CalcCRC32POSIX(&resource_cache_crc32_table, name, strlen(name));
    type = 0;
    found = g_image_cache.find_by_name(name);
    key_found = g_image_cache.find_by_key(key, type);
    if (found == 0 && key_found != 0) {
        for (i = 1; i < RESOURCE_KEY_TYPES; i++) {
            if (!g_image_cache.find_by_key(key, i)) {
                type = i;
                break;
            }
        }
    } else if (found != 0 && key_found == 0) {
        g_image_cache.find_by_name(name);
        type = g_image_cache.current->type;
        key = g_image_cache.current->key;
    }
    *out_key = key;
    *out_type = type;
    NNS_G2dInitImageProxy(proxy);
    if (vram_size != 0 || found == 0) {
        if (found == 0)
            NNS_G2dGetUnpackedCharacterData(file_data, chr);
        character = *chr;
        if (vram_size != 0) {
            vram_key = NNS_GfdDefaultFuncAllocTexVram(vram_size, 0, 0);
            if (found != 0)
                g_image_cache.image_proxy_set(chr, proxy);
            NNS_G2dLoadImageVramTransfer(*chr, NNS_GfdGetTexKeyAddr(vram_key),
                                         NNS_G2D_VRAM_TYPE_3DMAIN, proxy);
            if (found == 0)
                g_image_cache.insert(name, IMAGE_VRAM_PRIVATE, file_data, &proxy->attr, character,
                                     key, type, 1);
            *out_vram_key = vram_key;
            return;
        }
        vram_key = NNS_GfdDefaultFuncAllocTexVram(character->szByte, 0, 0);
        if (character->mappingType == 0)
            NNS_G2dLoadImage2DMapping(*chr, NNS_GfdGetTexKeyAddr(vram_key),
                                      NNS_G2D_VRAM_TYPE_3DMAIN, proxy);
        else
            NNS_G2dLoadImage1DMapping(*chr, NNS_GfdGetTexKeyAddr(vram_key),
                                      NNS_G2D_VRAM_TYPE_3DMAIN, proxy);
        g_image_cache.insert(name, vram_key, file_data, &proxy->attr, character, key, type, 1);
        *out_vram_key = vram_key;
        return;
    }
    g_image_cache.image_proxy_set(chr, proxy);
    *out_vram_key = g_image_cache.current->vram_key;
    {
        NNSG2dImageAttr attr = g_image_cache.current->image_attr;
        proxy->attr = attr;
    }
}

/* Load a picture from the caller's buffer into the VRAM another image already holds
 * (vram_key_from), and hand that key on (vram_key_to). */
void image_cache_load_shared_vram(NNSG2dImageProxy *proxy, NNSG2dCharacterData **chr,
                                  void *file_data, u32 *vram_key_from, u32 *vram_key_to,
                                  const char *name, u32 *out_key, unsigned char *out_type)
{
    ImageCacheEntry *entry;
    u32 key;
    unsigned char type;
    int found;
    int key_found;
    unsigned char i;
    NNSG2dCharacterData *character;
    u32 vram_key;

    key = MATH_CalcCRC32POSIX(&resource_cache_crc32_table, name, strlen(name));
    type = 0;
    found = g_image_cache.find_by_name(name);
    key_found = g_image_cache.find_by_key(key, 0);
    if (found == 0 && key_found != 0) {
        for (i = 1; i < RESOURCE_KEY_TYPES; i++) {
            if (!g_image_cache.find_by_key(key, i)) {
                type = i;
                break;
            }
        }
    } else if (found != 0 && key_found == 0) {
        g_image_cache.find_by_name(name);
        entry = g_image_cache.current;
        type = entry->type;
        key = entry->key;
    }
    *out_key = key;
    *out_type = type;
    NNS_G2dInitImageProxy(proxy);
    if (found == 0)
        NNS_G2dGetUnpackedCharacterData(file_data, chr);
    character = *chr;
    vram_key = *vram_key_from;
    if (found != 0)
        g_image_cache.image_proxy_set(chr, proxy);
    NNS_G2dLoadImageVramTransfer(*chr, NNS_GfdGetTexKeyAddr(vram_key), NNS_G2D_VRAM_TYPE_3DMAIN,
                                 proxy);
    if (found == 0)
        g_image_cache.insert(name, IMAGE_VRAM_PRIVATE, file_data, &proxy->attr, character, key,
                             type, 1);
    *vram_key_to = vram_key;
}

/* Load a palette into VRAM through g_palette_cache. */
void palette_cache_load_ex(NNSG2dImagePaletteProxy *proxy, void *file_data, u32 *out_palette_key,
                           const char *name)
{
    u32 key;
    int found;
    int key_found;
    unsigned char type;
    unsigned char i;
    NNSG2dPaletteCompressInfo *cmp;
    NNSG2dPaletteData *palette;
    u32 palette_key;
    int compression;

    key = MATH_CalcCRC32POSIX(&resource_cache_crc32_table, name, strlen(name));
    type = 0;
    found = g_palette_cache.find_by_name(name);
    key_found = g_palette_cache.find_by_key(key, 0);
    if (found == 0 && key_found != 0) {
        for (i = 1; i < RESOURCE_KEY_TYPES; i++) {
            if (!g_palette_cache.find_by_key(key, i)) {
                type = i;
                break;
            }
        }
    }
    cmp = 0;
    NNS_G2dInitImagePaletteProxy(proxy);
    if (found == 0) {
        compression = NNS_G2dGetUnpackedPaletteCompressInfo(file_data, &cmp);
        NNS_G2dGetUnpackedPaletteData(file_data, &palette);
        if (compression != 0) {
            palette_key = NNS_GfdDefaultFuncAllocPlttVram(cmp->numPalette * PLTT16_BYTES, 0, 1);
            NNS_G2dLoadPaletteEx(palette, cmp, NNS_GfdGetPlttKeyAddr(palette_key),
                                 NNS_G2D_VRAM_TYPE_3DMAIN, proxy);
        } else {
            palette_key = NNS_GfdDefaultFuncAllocPlttVram(palette->szByte, 0, 1);
            NNS_G2dLoadPalette(palette, NNS_GfdGetPlttKeyAddr(palette_key),
                               NNS_G2D_VRAM_TYPE_3DMAIN, proxy);
        }
        g_palette_cache.insert(name, palette_key, file_data, palette, key, type, 1);
        *out_palette_key = palette_key;
        return;
    }
    g_palette_cache.palette_proxy_set(proxy);
    *out_palette_key = g_palette_cache.current->vram_key;
}

/* Take a cell bank from the caller's buffer through g_cell_cache. */
void cell_cache_acquire(NNSG2dCellDataBank **out_bank, void *file_data, u32 *out_transfer_size,
                        const char *name, u32 *out_key, unsigned char *out_type)
{
    u32 key;
    unsigned char type;
    int found;
    int key_found;
    unsigned char i;
    NNSG2dCellDataBank *bank;

    key = MATH_CalcCRC32POSIX(&resource_cache_crc32_table, name, strlen(name));
    type = 0;
    found = g_cell_cache.find_by_name(name);
    key_found = g_cell_cache.find_by_key(key, type);
    if (found == 0 && key_found != 0) {
        for (i = 1; i < RESOURCE_KEY_TYPES; i++) {
            if (!g_cell_cache.find_by_key(key, i)) {
                type = i;
                break;
            }
        }
    }
    *out_key = key;
    *out_type = type;
    if (found == 0) {
        NNS_G2dGetUnpackedCellBank(file_data, out_bank);
        bank = *out_bank;
        if (bank->pVramTransferData != 0)
            *out_transfer_size = bank->pVramTransferData->szByteMax;
        else
            *out_transfer_size = 0;
        g_cell_cache.insert(name, file_data, *bank, key, type);
    } else {
        NNSG2dCellDataBank *hit = &g_cell_cache.current->bank;
        if (hit->pVramTransferData != 0)
            *out_transfer_size = hit->pVramTransferData->szByteMax;
        else
            *out_transfer_size = 0;
        *out_bank = hit;
        g_cell_cache.current->refcount++;
    }
}

/* Take an animation bank from the caller's buffer through g_anim_cache. */
void anim_cache_acquire(NNSG2dAnimBankData **bank, void *file_data, const char *name, u32 *out_key,
                        unsigned char *out_type)
{
    u32 key;
    unsigned char type;
    int found;
    int key_found;
    unsigned char i;

    key = MATH_CalcCRC32POSIX(&resource_cache_crc32_table, name, strlen(name));
    type = 0;
    found = g_anim_cache.find_by_name(name);
    key_found = g_anim_cache.find_by_key(key, type);
    if (found == 0 && key_found != 0) {
        for (i = 1; i < RESOURCE_KEY_TYPES; i++) {
            if (!g_anim_cache.find_by_key(key, i)) {
                type = i;
                break;
            }
        }
    }
    *out_key = key;
    *out_type = type;
    if (found == 0) {
        NNS_G2dGetUnpackedAnimBank(file_data, bank);
        g_anim_cache.insert(name, file_data, **bank, key, type);
    } else {
        *bank = &g_anim_cache.current->bank;
        g_anim_cache.current->refcount++;
    }
}

/* Release an image by key. The last reference frees its VRAM; the caller's block, when it is
 * another, is freed each time. */
bool image_cache_release_by_key(unsigned int key, unsigned char type, int vram_key)
{
    if (g_image_cache.find_by_key(key, type)) {
        int h = g_image_cache.current->vram_key;
        if (g_image_cache.release_current()) {
            NNS_GfdDefaultFuncFreeTexVram(h);
            if (vram_key != h)
                NNS_GfdDefaultFuncFreeTexVram(vram_key);
            return true;
        }
        if (vram_key != h)
            NNS_GfdDefaultFuncFreeTexVram(vram_key);
        return false;
    }
    NNS_GfdDefaultFuncFreeTexVram(vram_key);
    return true;
}

/* Release an image by key, its VRAM left to the caller; nothing to release counts as success. */
bool image_cache_release_by_key_keep_vram(unsigned int key, int type)
{
    if (!g_image_cache.find_by_key(key, type))
        return true;
    return g_image_cache.release_current();
}

/* Release a palette by its VRAM key; the last reference frees the VRAM. False while others hold
 * it. */
bool palette_cache_release_by_vram_key(unsigned int vram_key)
{
    if (g_palette_cache.find_by_vram_key(vram_key)) {
        if (!g_palette_cache.release_current())
            return false;
        NNS_GfdDefaultFuncFreePlttVram(vram_key);
        return true;
    }
    NNS_GfdDefaultFuncFreePlttVram(vram_key);
    return true;
}

/* Release a cell bank by key; nothing to release counts as success. */
bool cell_cache_release_by_key(unsigned int key, unsigned char type)
{
    if (!g_cell_cache.find_by_key(key, type))
        return true;
    return g_cell_cache.release_current();
}

/* Release an animation bank by key; nothing to release counts as success. */
bool anim_cache_release_by_key(unsigned int key, unsigned char type)
{
    if (!g_anim_cache.find_by_key(key, type))
        return true;
    return g_anim_cache.release_current();
}

/* With every entry in use the resource is not recorded: it still shows, and a second user loads it
 * again. Cell::release still frees its buffer; a CellSprite's is never freed. The other three
 * caches' insert does the same. */
void ImageCache::insert(const char *name, u32 handle, void *payload, NNSG2dImageAttr *attr,
                        NNSG2dCharacterData *image, u32 key, u8 type, u8 caller_owns_payload)
{
    unsigned int i;

    for (i = 0; i < ARRAY_COUNT(entries); i++) {
        const char *file_name;

        if (entries[i].refcount != 0)
            continue;
        strlen(name); /* the length is not used, here and in the other inserts */
        file_name = strrchr(name, '/');
        if (file_name != 0)
            strncpy(entries[i].name, file_name, sizeof(entries[i].name));
        else
            strncpy(entries[i].name, name, sizeof(entries[i].name));
        entries[i].refcount = 1;
        entries[i].payload = static_cast<NNSG2dBinaryFileHeader *>(payload);
        entries[i].vram_key = handle;
        entries[i].image_attr = *attr;
        entries[i].image = *image;
        entries[i].caller_owns_payload = caller_owns_payload;
        entries[i].key = key;
        entries[i].type = type;
        return;
    }
}

bool ImageCache::find_by_name(const char *name)
{
    unsigned int i;

    for (i = 0; i < ARRAY_COUNT(entries); i++) {
        if (entries[i].refcount != 0) {
            const char *file_name = strrchr(name, '/');
            if (file_name == 0)
                file_name = name;
            if (strcmp(entries[i].name, file_name) == 0) {
                current = &entries[i];
                return true;
            }
        }
    }
    return false;
}

/* Point an image proxy at the current entry's VRAM and take a reference. */
bool ImageCache::image_proxy_set(NNSG2dCharacterData **out, NNSG2dImageProxy *proxy)
{
    NNSG2dCharacterData *character = &current->image;

    *out = character;
    if (character->mappingType == 0) {
        proxy->attr.sizeS = (GXTexSizeS)texture_size_s(character->W);
        proxy->attr.sizeT = (GXTexSizeT)texture_size_t(character->H);
    } else {
        proxy->attr.sizeS = (GXTexSizeS)character->W;
        proxy->attr.sizeT = (GXTexSizeT)character->H;
    }
    proxy->attr.fmt = character->pixelFmt;
    proxy->attr.bExtendedPlt = 0;
    proxy->attr.plttUse = GX_TEXPLTTCOLOR0_TRNS;
    proxy->attr.mappingType = character->mappingType;
    NNS_G2dSetImageLocation(proxy, NNS_G2D_VRAM_TYPE_3DMAIN,
                            NNS_GfdGetTexKeyAddr(current->vram_key));
    current->refcount++;
    return true;
}

bool ImageCache::find_by_key(u32 key, int type)
{
    unsigned int i;

    for (i = 0; i < ARRAY_COUNT(entries); i++) {
        if (entries[i].refcount != 0 && key == entries[i].key && type == entries[i].type) {
            current = &entries[i];
            return true;
        }
    }
    return false;
}

/* Drop a reference to the current entry; the last one frees it. */
bool ImageCache::release_current()
{
    ImageCacheEntry *entry = current;

    entry->refcount--;
    if (entry->refcount == 0) {
        entry = current;
        if (entry->caller_owns_payload == 0 && entry->payload != 0)
            ::operator delete(entry->payload);
        entry->payload = 0;
        current = 0;
        return true;
    }
    return false;
}

void PaletteCache::insert(const char *name, u32 handle, void *payload, NNSG2dPaletteData *palette,
                          u32 key, u8 type, u8 caller_owns_payload)
{
    unsigned int i;

    for (i = 0; i < ARRAY_COUNT(entries); i++) {
        const char *file_name;

        if (entries[i].refcount != 0)
            continue;
        strlen(name);
        file_name = strrchr(name, '/');
        if (file_name != 0)
            strncpy(entries[i].name, file_name, sizeof(entries[i].name));
        else
            strncpy(entries[i].name, name, sizeof(entries[i].name));
        entries[i].refcount = 1;
        entries[i].payload = static_cast<NNSG2dBinaryFileHeader *>(payload);
        entries[i].vram_key = handle;
        entries[i].palette = *palette;
        entries[i].caller_owns_payload = caller_owns_payload;
        entries[i].key = key;
        entries[i].type = type;
        return;
    }
}

/* Matches the name from the last '/' only: same-named files in two folders share one entry
 * (rom/font/window.NCLR and rom/mes/window.NCLR do; whichever loads first serves both). */
bool PaletteCache::find_by_name(const char *name)
{
    unsigned int i;

    for (i = 0; i < ARRAY_COUNT(entries); i++) {
        if (entries[i].refcount != 0) {
            const char *file_name = strrchr(name, '/');
            if (file_name == 0)
                file_name = name;
            if (strcmp(entries[i].name, file_name) == 0) {
                current = &entries[i];
                return true;
            }
        }
    }
    return false;
}

/* Point a palette proxy at the current entry's VRAM and take a reference. */
bool PaletteCache::palette_proxy_set(NNSG2dImagePaletteProxy *proxy)
{
    PaletteCacheEntry *entry = current;

    proxy->fmt = entry->palette.fmt;
    proxy->bExtendedPlt = entry->palette.bExtendedPlt;
    NNS_G2dSetImagePaletteLocation(proxy, NNS_G2D_VRAM_TYPE_3DMAIN,
                                   NNS_GfdGetPlttKeyAddr(current->vram_key));
    current->refcount++;
    return true;
}

bool PaletteCache::find_by_vram_key(u32 handle)
{
    unsigned int i;

    for (i = 0; i < ARRAY_COUNT(entries); i++) {
        if (entries[i].refcount != 0 && handle == entries[i].vram_key) {
            current = &entries[i];
            return true;
        }
    }
    return false;
}

bool PaletteCache::find_by_key(u32 key, int type)
{
    unsigned int i;

    for (i = 0; i < ARRAY_COUNT(entries); i++) {
        if (entries[i].refcount != 0 && key == entries[i].key && type == entries[i].type) {
            current = &entries[i];
            return true;
        }
    }
    return false;
}

bool PaletteCache::release_current()
{
    PaletteCacheEntry *entry = current;

    entry->refcount--;
    if (entry->refcount == 0) {
        entry = current;
        if (entry->caller_owns_payload == 0 && entry->payload != 0)
            ::operator delete(entry->payload);
        entry->payload = 0;
        current = 0;
        return true;
    }
    return false;
}

void CellCache::insert(const char *name, void *payload, NNSG2dCellDataBank bank, u32 key, u8 type)
{
    unsigned int i;

    for (i = 0; i < ARRAY_COUNT(entries); i++) {
        const char *file_name;

        if (entries[i].refcount != 0)
            continue;
        {
            NNSG2dCellDataBank bank_copy = bank;
            strlen(name);
            file_name = strrchr(name, '/');
            if (file_name != 0)
                strncpy(entries[i].name, file_name, sizeof(entries[i].name));
            else
                strncpy(entries[i].name, name, sizeof(entries[i].name));
            entries[i].refcount = 1;
            entries[i].payload = static_cast<NNSG2dBinaryFileHeader *>(payload);
            entries[i].caller_owns_payload = 1;
            entries[i].key = key;
            entries[i].type = type;
            entries[i].bank = bank_copy;
        }
        return;
    }
}

bool CellCache::find_by_name(const char *name)
{
    unsigned int i;

    for (i = 0; i < ARRAY_COUNT(entries); i++) {
        if (entries[i].refcount != 0) {
            const char *file_name = strrchr(name, '/');
            if (file_name == 0)
                file_name = name;
            if (strcmp(entries[i].name, file_name) == 0) {
                current = &entries[i];
                return true;
            }
        }
    }
    return false;
}

bool CellCache::find_by_key(u32 key, int type)
{
    unsigned int i;

    for (i = 0; i < ARRAY_COUNT(entries); i++) {
        if (entries[i].refcount != 0 && key == entries[i].key && type == entries[i].type) {
            current = &entries[i];
            return true;
        }
    }
    return false;
}

bool CellCache::release_current()
{
    CellCacheEntry *entry = current;

    entry->refcount--;
    if (entry->refcount == 0) {
        entry = current;
        if (entry->caller_owns_payload == 0 && entry->payload != 0)
            ::operator delete(entry->payload);
        entry->payload = 0;
        current = 0;
        return true;
    }
    return false;
}

void AnimCache::insert(const char *name, void *payload, NNSG2dAnimBankData bank, u32 key, u8 type)
{
    unsigned int i;

    for (i = 0; i < ARRAY_COUNT(entries); i++) {
        const char *file_name;

        if (entries[i].refcount != 0)
            continue;
        {
            NNSG2dAnimBankData bank_copy = bank;
            strlen(name);
            file_name = strrchr(name, '/');
            if (file_name != 0)
                strncpy(entries[i].name, file_name, sizeof(entries[i].name));
            else
                strncpy(entries[i].name, name, sizeof(entries[i].name));
            entries[i].refcount = 1;
            entries[i].payload = static_cast<NNSG2dBinaryFileHeader *>(payload);
            entries[i].caller_owns_payload = 1;
            entries[i].key = key;
            entries[i].type = type;
            entries[i].bank = bank_copy;
        }
        return;
    }
}

bool AnimCache::find_by_name(const char *name)
{
    unsigned int i;

    for (i = 0; i < ARRAY_COUNT(entries); i++) {
        if (entries[i].refcount != 0) {
            const char *file_name = strrchr(name, '/');
            if (file_name == 0)
                file_name = name;
            if (strcmp(entries[i].name, file_name) == 0) {
                current = &entries[i];
                return true;
            }
        }
    }
    return false;
}

bool AnimCache::find_by_key(u32 key, int type)
{
    unsigned int i;

    for (i = 0; i < ARRAY_COUNT(entries); i++) {
        if (entries[i].refcount != 0 && key == entries[i].key && type == entries[i].type) {
            current = &entries[i];
            return true;
        }
    }
    return false;
}

bool AnimCache::release_current()
{
    AnimCacheEntry *entry = current;

    entry->refcount--;
    if (entry->refcount == 0) {
        entry = current;
        if (entry->caller_owns_payload == 0 && entry->payload != 0)
            ::operator delete(entry->payload);
        entry->payload = 0;
        current = 0;
        return true;
    }
    return false;
}

/* The game's NNS_G2dLoadImageVramTransfer through g_image_cache: a miss allocates texture
 * VRAM, queues the character data's transfer and caches it; a hit takes the cached entry's
 * VRAM key and image attributes. */
void image_cache_load_transfer(NNSG2dImageProxy *proxy, NNSG2dCharacterData **chr, void *file_data,
                               u32 *out_vram_key, const char *name, u32 *out_key,
                               unsigned char *out_type)
{
    u32 key;
    unsigned char type;
    int found;
    int key_found;
    unsigned char i;
    NNSG2dCharacterData *character;
    u32 vram_key;
    u32 addr;

    key = MATH_CalcCRC32POSIX(&resource_cache_crc32_table, name, strlen(name));
    type = 0;
    found = g_image_cache.find_by_name(name);
    key_found = g_image_cache.find_by_key(key, type);
    if (found == 0 && key_found != 0) {
        for (i = 1; i < RESOURCE_KEY_TYPES; i++) {
            if (!g_image_cache.find_by_key(key, i)) {
                type = i;
                break;
            }
        }
    } else if (found != 0 && key_found == 0) {
        g_image_cache.find_by_name(name);
        type = g_image_cache.current->type;
        key = g_image_cache.current->key;
    }
    *out_key = key;
    *out_type = type;
    NNS_G2dInitImageProxy(proxy);
    if (found == 0) {
        NNS_G2dGetUnpackedCharacterData(file_data, chr);
        character = *chr;
        vram_key = NNS_GfdDefaultFuncAllocTexVram(character->szByte, 0, 0);
        DC_FlushRange(character->pRawData, character->szByte);
        addr = NNS_GfdGetTexKeyAddr(vram_key);
        NNS_GfdRegisterNewVramTransferTask(NNS_GFD_DST_3D_TEX_VRAM, addr, character->pRawData,
                                           character->szByte);
        NNSi_G2dSetupImageProxyPrams(*chr, addr, NNS_G2D_VRAM_TYPE_3DMAIN, proxy);
        g_image_cache.insert(name, vram_key, file_data, &proxy->attr, character, key, type, 1);
        *out_vram_key = vram_key;
    } else {
        g_image_cache.image_proxy_set(chr, proxy);
        *out_vram_key = g_image_cache.current->vram_key;
        {
            NNSG2dImageAttr attr = g_image_cache.current->image_attr;
            proxy->attr = attr;
        }
    }
}

/* The game's NNS_G2dLoadPaletteEx through g_palette_cache. Returns 0 on a cache hit. */
bool palette_cache_load_transfer(NNSG2dImagePaletteProxy *proxy, void *file_data,
                                 u32 *out_palette_key, const char *name)
{
    u32 key;
    int found;
    int key_found;
    unsigned char type;
    unsigned char i;
    NNSG2dPaletteCompressInfo *cmp;
    NNSG2dPaletteData *palette;
    u32 palette_key;
    int compression;

    key = MATH_CalcCRC32POSIX(&resource_cache_crc32_table, name, strlen(name));
    type = 0;
    found = g_palette_cache.find_by_name(name);
    key_found = g_palette_cache.find_by_key(key, 0);
    if (found == 0 && key_found != 0) {
        for (i = 1; i < RESOURCE_KEY_TYPES; i++) {
            if (!g_palette_cache.find_by_key(key, i)) {
                type = i;
                break;
            }
        }
    }
    cmp = 0;
    NNS_G2dInitImagePaletteProxy(proxy);
    if (found == 0) {
        compression = NNS_G2dGetUnpackedPaletteCompressInfo(file_data, &cmp);
        NNS_G2dGetUnpackedPaletteData(file_data, &palette);
        if (compression != 0) {
            palette_key = NNS_GfdDefaultFuncAllocPlttVram(cmp->numPalette * PLTT16_BYTES, 0, 1);
            palette_proxy_strips_set(palette, cmp, NNS_GfdGetPlttKeyAddr(palette_key),
                                     NNS_G2D_VRAM_TYPE_3DMAIN, proxy);
        } else {
            palette_key = NNS_GfdDefaultFuncAllocPlttVram(palette->szByte, 0, 1);
            palette_proxy_strip_set(palette, NNS_GfdGetPlttKeyAddr(palette_key),
                                    NNS_G2D_VRAM_TYPE_3DMAIN, proxy);
        }
        g_palette_cache.insert(name, palette_key, file_data, palette, key, type, 1);
        *out_palette_key = palette_key;
    } else {
        g_palette_cache.palette_proxy_set(proxy);
        *out_palette_key = g_palette_cache.current->vram_key;
        return false;
    }
    return true;
}

/* Queue a compressed palette's strips and point the proxy at them. */
void palette_proxy_strips_set(NNSG2dPaletteData *palette, NNSG2dPaletteCompressInfo *cmp, int addr,
                              NNS_G2D_VRAM_TYPE type, NNSG2dImagePaletteProxy *proxy)
{
    palette_strips_queue(palette, cmp, addr, type);
    proxy->fmt = palette->fmt;
    proxy->bExtendedPlt = palette->bExtendedPlt;
    NNS_G2dSetImagePaletteLocation(proxy, type, addr);
}

/* Queue a whole palette and point the proxy at it. */
void palette_proxy_strip_set(NNSG2dPaletteData *palette, int addr, NNS_G2D_VRAM_TYPE type,
                             NNSG2dImagePaletteProxy *proxy)
{
    palette_strip_queue(palette, 0, addr, palette->szByte, type);
    proxy->fmt = palette->fmt;
    proxy->bExtendedPlt = palette->bExtendedPlt;
    NNS_G2dSetImagePaletteLocation(proxy, type, addr);
}

/* Queue each of a compressed palette's used slots (16 colors, or 256 for an extended
 * palette) for transfer to its place after `addr`. */
void palette_strips_queue(NNSG2dPaletteData *palette, const NNSG2dPaletteCompressInfo *cmp,
                          int addr, int type)
{
    int stride = (palette->fmt == GX_TEXFMT_PLTT16) ? PLTT16_BYTES : PLTT256_BYTES;
    u16 i;
    u16 count = cmp->numPalette;

    for (i = 0; i < count; i++)
        palette_strip_queue(palette, stride * i, addr + stride * ((const u16 *)cmp->pPlttIdxTbl)[i],
                            stride, type);
}

/* Flush a palette and, for 3D main VRAM, queue `size` bytes at `offset` for
 * transfer to `addr`. */
void palette_strip_queue(NNSG2dPaletteData *palette, int offset, int addr, int size, int type)
{
    u8 *src = (u8 *)palette->pRawData;

    DC_FlushRange(src, palette->szByte);
    switch (type) {
    case NNS_G2D_VRAM_TYPE_3DMAIN:
        NNS_GfdRegisterNewVramTransferTask(NNS_GFD_DST_3D_TEX_PLTT, addr, src + offset, size);
        break;
    case NNS_G2D_VRAM_TYPE_2DMAIN:
    case NNS_G2D_VRAM_TYPE_2DSUB:
        break;
    }
}

/* Never used. Many files have such a word: docs/architecture.md, "Memory". */
static u32 s_unk_02115104;
