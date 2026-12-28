/* RegionBox: an axis-aligned box on the field, for picking and placement. */

#ifndef IOH_REGION_BOX_HPP
#define IOH_REGION_BOX_HPP

#include <nitro/fx/fx.h>

#include "common/types.h"

class RegionBox
{
  public:
    RegionBox() : left(0), top(0), right(0), bottom(0)
    {
    }
    RegionBox(fx32 left, fx32 top, fx32 right, fx32 bottom)
        : left(left), top(top), right(right), bottom(bottom)
    {
    }
    virtual ~RegionBox()
    {
    }
    bool contains(fx32 x, fx32 z) const
    {
        return left < x && x < right && top < z && z < bottom;
    }

    fx32 left;
    fx32 top;
    fx32 right;
    fx32 bottom;
};
IOH_CHECK_SIZE(RegionBox, 0x14);

#endif
