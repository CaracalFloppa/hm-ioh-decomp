/* BoxBase.hpp: the base class of the box consoles. */
#ifndef IOH_BOXBASE_HPP
#define IOH_BOXBASE_HPP

#include "common/message_ids.hpp"
#include "common/types.h"

#include "ui/rucksack/ConsoleBase.hpp"
#include "ui/rucksack/console_kind.hpp"

class FieldScene;
struct ItemCell;
struct XbbTable;

/* BoxBase: the box consoles' base, a ConsoleBase. It overrides update() and make_drag() (a
 * BoxDragCell over the picked-up cell), adds handle_keys(), and loads the screen's
 * rom/console/<name>.bin (gfx_load). BoxCook, BoxSuteki and BoxTool derive from it. */
struct BoxBase : ConsoleBase {
    BoxBase(FieldScene *scene, ConsoleKind kind, int with_return);
    virtual ~BoxBase();
    virtual bool update();
    virtual ItemCell *make_drag(ItemCell *cell);
    virtual void handle_keys();

    void question_show(int message, MessageBank bank);
    XbbTable *gfx_table_get();
    void gfx_load(const char *path);

    u8 *gfx;             /* the .bin contents */
    XbbTable *gfx_table; /* over gfx */
};

IOH_CHECK_OFFSET(BoxBase, gfx, 0x44);
IOH_CHECK_OFFSET(BoxBase, gfx_table, 0x48);
IOH_CHECK_SIZE(BoxBase, 0x4C);

#endif
