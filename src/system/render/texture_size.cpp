/* texture_size.cpp: texture sizes from sizes in tiles, the palette's transparent-color switch, and
 * a class nothing uses. */
#include "system/render/texture_size.hpp"

#include "common/heap.h"

#include "system/filesystem/File.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* Nothing calls this constructor. It uses a File local. */
UnkClass_020CF888::UnkClass_020CF888()
{
    File file;
}

UnkClass_020CF888::~UnkClass_020CF888()
{
    delete unk_04;
    delete unk_24;
}

void image_attr_pltt_use_set(NNSG2dImageAttr *attr, bool transparent)
{
    attr->plttUse = (GXTexPlttColor0)transparent;
}

/* The GXTexSizeS of a width in characters (8 pixels): an 8-word table indexed by
 * floor(log2(width)), GX_TEXSIZE_S8 (0) .. GX_TEXSIZE_S1024 (7). ImageCache::image_proxy_set's only
 * use. */
unsigned int texture_size_s(unsigned int width)
{
    const unsigned int table[] = {0, 1, 2, 3, 4, 5, 6, 7};
    unsigned char i = 0;

    do {
        if (!(width >>= 1))
            break;
        i++;
    } while (1);
    return table[i];
}

/* The same lookup with its own table for a height: the GXTexSizeT. */
unsigned int texture_size_t(unsigned int height)
{
    const unsigned int table[] = {0, 1, 2, 3, 4, 5, 6, 7};
    unsigned char i = 0;

    do {
        if (!(height >>= 1))
            break;
        i++;
    } while (1);
    return table[i];
}
