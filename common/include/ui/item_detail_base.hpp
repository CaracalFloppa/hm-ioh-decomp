/* An empty polymorphic base of the item detail panel. */
#ifndef IOH_ITEM_DETAIL_BASE_HPP
#define IOH_ITEM_DETAIL_BASE_HPP

#include "common/types.h"

/* An empty polymorphic base of SubItemDetail, the only class that uses it. Deleting one frees it
 * with the global operator delete. */
struct UnkClass_020688B0 {
    UnkClass_020688B0();
    virtual ~UnkClass_020688B0();
};

IOH_CHECK_SIZE(UnkClass_020688B0, 0x04);

#endif
