/* loader.hpp: loading of cell, animation, picture and palette files through the resource
 * caches, and their release. */
#ifndef IOH_LOADER_HPP
#define IOH_LOADER_HPP

#include <nnsys/g2d/g2d_Image.h>
#include <nnsys/g2d/fmt/g2d_Cell_data.h>
#include <nnsys/g2d/fmt/g2d_Anim_data.h>

bool anim_cache_release_by_key(unsigned int key, unsigned char type);
bool cell_cache_release_by_key(unsigned int key, unsigned char type);
bool image_cache_release_by_key(unsigned int key, unsigned char type, int vram_key);
bool image_cache_release_by_key_keep_vram(unsigned int key, int type);
bool palette_cache_release_by_vram_key(unsigned int vram_key);
void resource_cache_crc32_init(void);

/* The loaders of the banks and pictures. */
u8 *cell_file_load(NNSG2dCellDataBank **bank, const char *name, u32 *out_transfer_size,
                   u32 *out_key, unsigned char *out_type);
u8 *anim_file_load(NNSG2dAnimBankData **bank, const char *name, u32 *out_key,
                   unsigned char *out_type);
u8 *image_cache_load(NNSG2dImageProxy *proxy, NNSG2dCharacterData **chr, const char *name,
                     u32 *out_vram_key, u32 *out_key, unsigned char *out_type,
                     unsigned int vram_size);
void image_cache_load_ex(NNSG2dImageProxy *proxy, NNSG2dCharacterData **chr, void *file_data,
                         u32 *out_vram_key, const char *name, u32 *out_key, unsigned char *out_type,
                         unsigned int vram_size);
void image_cache_load_shared_vram(NNSG2dImageProxy *proxy, NNSG2dCharacterData **chr,
                                  void *file_data, u32 *vram_key_from, u32 *vram_key_to,
                                  const char *name, u32 *out_key, unsigned char *out_type);
u8 *palette_cache_load(NNSG2dImagePaletteProxy *proxy, const char *name, u32 *out_palette_key);
void palette_cache_load_ex(NNSG2dImagePaletteProxy *proxy, void *file_data, u32 *out_palette_key,
                           const char *name);
bool palette_cache_load_transfer(NNSG2dImagePaletteProxy *proxy, void *file_data,
                                 u32 *out_palette_key, const char *name);
void cell_cache_acquire(NNSG2dCellDataBank **out_bank, void *file_data, u32 *out_transfer_size,
                        const char *name, u32 *out_key, unsigned char *out_type);
void anim_cache_acquire(NNSG2dAnimBankData **bank, void *file_data, const char *name, u32 *out_key,
                        unsigned char *out_type);
void image_cache_load_transfer(NNSG2dImageProxy *proxy, NNSG2dCharacterData **chr, void *file_data,
                               u32 *out_vram_key, const char *name, u32 *out_key,
                               unsigned char *out_type);

/* The palette setters. */
void palette_proxy_strip_set(NNSG2dPaletteData *palette, int addr, NNS_G2D_VRAM_TYPE type,
                             NNSG2dImagePaletteProxy *proxy);
void palette_proxy_strips_set(NNSG2dPaletteData *palette, NNSG2dPaletteCompressInfo *cmp, int addr,
                              NNS_G2D_VRAM_TYPE type, NNSG2dImagePaletteProxy *proxy);
void palette_strip_queue(NNSG2dPaletteData *palette, int offset, int addr, int size, int type);
void palette_strips_queue(NNSG2dPaletteData *palette, const NNSG2dPaletteCompressInfo *cmp,
                          int addr, int type);

#endif
