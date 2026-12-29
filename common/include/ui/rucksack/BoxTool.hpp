/* BoxTool.hpp: the tool storage console. */
#ifndef IOH_BOX_TOOL_HPP
#define IOH_BOX_TOOL_HPP

#include "common/types.h"

#include "ui/rucksack/BoxBase.hpp"
#include "ui/SubItemDetail.hpp"

struct FieldScene;
struct ItemCell;
struct SubItemDetail;

/* BoxTool: a BoxBase. Its trunks are the rucksack's and the storage piece's or the Quality
 * Improver's (`kind`, CONSOLE_KIND_TOOL_BOX .. _QUALITY_IMPROVER); the detail panel shows the held
 * cell's stack. Built by SceneRequest::screen_create. */
struct BoxTool : BoxBase {
    BoxTool(struct FieldScene *scene, ConsoleKind kind);
    virtual ~BoxTool();
    virtual void detail_show(ItemCell *cell);
    virtual void detail_clear();

    SubItemDetail *detail;
};

IOH_CHECK_OFFSET(BoxTool, detail, 0x4C);
IOH_CHECK_SIZE(BoxTool, 0x50);

#endif
