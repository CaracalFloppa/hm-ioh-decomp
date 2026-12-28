/* Texture sizes from sizes in 8-pixel tiles (texture_size_s, texture_size_t), the palette's
 * transparent-color switch, and a class nothing uses. */
#ifndef IOH_TEXTURE_SIZE_HPP
#define IOH_TEXTURE_SIZE_HPP

#include <nnsys/g2d/g2d_Image.h>

#include "common/types.h"

/* A polymorphic class whose purpose is not known. It owns two heap blocks, which its destructor
 * frees. Nothing in the game builds one. */
class UnkClass_020CF888
{
  public:
    UnkClass_020CF888(); /* nothing calls it */
    virtual ~UnkClass_020CF888();

    u8 *unk_04;
    u8 unk_08[0x1C];
    u8 *unk_24;
};

IOH_CHECK_OFFSET(UnkClass_020CF888, unk_04, 0x04);
IOH_CHECK_OFFSET(UnkClass_020CF888, unk_24, 0x24);

void image_attr_pltt_use_set(NNSG2dImageAttr *attr, bool transparent);
unsigned int texture_size_s(unsigned int width);
unsigned int texture_size_t(unsigned int height);

#endif
