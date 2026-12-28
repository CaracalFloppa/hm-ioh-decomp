/* A class of unknown purpose and its one global object. */
#ifndef IOH_UNKNOWN_CLASS_HPP
#define IOH_UNKNOWN_CLASS_HPP

#include "common/types.h"

/* A polymorphic class whose purpose is not known. Its one object is a global built at
 * startup and referenced nowhere else. */
class UnkClass_02057578
{
  public:
    UnkClass_02057578();
    virtual ~UnkClass_02057578();
    void clear(); /* zeroes the four data words */

    u32 unk_04;
    u32 unk_08;
    u32 unk_0C;
    u32 unk_10;
};

IOH_CHECK_OFFSET(UnkClass_02057578, unk_04, 0x04);
IOH_CHECK_OFFSET(UnkClass_02057578, unk_10, 0x10);
IOH_CHECK_SIZE(UnkClass_02057578, 0x14);

/* The class's one object, built by the static initializer; no code reads it. */
extern UnkClass_02057578 unk_0216934C;

#endif
